#include "protocol.h"
#include <string.h>

#define FLAG 0x7E
#define FLAG_BITS 8
#define MAX_ONES 5 /* после пяти единиц подряд вставляется нулевой бит */

/* байты заполняются от старшего бита к младшему, чтение и запись должны совпадать */
static int put_bit(FILE *stream, int bit, unsigned char *cur, int *nbits) {
    *cur = (unsigned char)((*cur << 1) | (bit & 1));
    (*nbits)++;
    if (*nbits == 8) {
        if (putc(*cur, stream) == EOF) {
            return -1;
        }
        *cur = 0;
        *nbits = 0;
    }
    return 0;
}

static int get_bit(FILE *stream, unsigned char *cur, int *nbits) {
    int c;
    if (*nbits == 0) {
        c = getc(stream);
        if (c == EOF) {
            return -1;
        }
        *cur = (unsigned char)c;
        *nbits = 8;
    }
    (*nbits)--;
    return (*cur >> *nbits) & 1;
}

/* ------------------------------------------------------------------ */
/* write_message: автомат                                              */
/*                                                                    */
/*   W_START --8 бит маркера--> W_DATA                                */
/*   W_DATA  --5 единиц подряд--> W_STUFF --(пишем 0)--> W_DATA       */
/*   W_DATA  --данные кончились--> W_END --8 бит маркера--> W_PAD     */
/*   W_PAD   --(дописываем единицами до целого байта)--> W_DONE       */
/*                                                                    */
/* на каждом шаге состояние выдаёт максимум один бит                  */
/* ------------------------------------------------------------------ */
typedef enum {
    W_START,
    W_DATA,
    W_STUFF,
    W_END,
    W_PAD,
    W_DONE
} write_state;

ssize_t write_message(FILE* stream, const void *buf, size_t nbyte) {
    const unsigned char *msg = (const unsigned char *)buf;
    write_state state = W_START;
    unsigned char cur = 0;
    int nbits = 0;
    int ones = 0;   /* сколько единиц подряд уже записано */
    int fbit = 0;   /* сколько бит маркера уже записано */
    size_t i = 0;   /* номер текущего байта сообщения */
    int j = 7;      /* номер текущего бита в байте */
    int out;        /* бит, который нужно записать на этом шаге, -1 если никакого */

    while (state != W_DONE) {
        out = -1;

        switch (state) {
        case W_START:
        case W_END:
            /* маркеры идут без стаффинга, иначе они перестанут быть маркерами */
            out = (FLAG >> (FLAG_BITS - 1 - fbit)) & 1;
            fbit++;
            if (fbit == FLAG_BITS) {
                fbit = 0;
                state = (state == W_START) ? W_DATA : W_PAD;
            }
            break;

        case W_DATA:
            if (i == nbyte) {
                state = W_END;
                break;
            }
            out = (msg[i] >> j) & 1;
            if (j == 0) {
                j = 7;
                i++;
            } else {
                j--;
            }
            if (out == 1) {
                ones++;
            } else {
                ones = 0;
            }
            if (ones == MAX_ONES) {
                state = W_STUFF;
            }
            break;

        case W_STUFF:
            out = 0;
            ones = 0;
            state = W_DATA;
            break;

        case W_PAD:
            if (nbits == 0) {
                state = W_DONE;
            } else {
                out = 1;
            }
            break;

        case W_DONE:
            break;
        }

        if (out >= 0 && put_bit(stream, out, &cur, &nbits) < 0) {
            fprintf(stderr, "write_message: write error\n");
            return -1;
        }
    }

    return (ssize_t)nbyte;
}

/* ------------------------------------------------------------------ */
/* read_message: автомат                                               */
/*                                                                    */
/*   R_HUNT --прочитан маркер 01111110--> R_DATA                      */
/*   R_DATA --шесть единиц после записанного нуля--> R_END            */
/*   R_END  --0--> R_DONE                                             */
/*                                                                    */
/* в R_HUNT ones это длина серии единиц после последнего нуля         */
/* (-1, пока нуля ещё не было), так находится 0 111111 0 без буфера   */
/*                                                                    */
/* в R_DATA каждый бит сразу записывается в сообщение, а вставленный  */
/* нуль после пяти единиц выбрасывается. Конечный маркер узнаётся     */
/* только по шестой единице, к этому моменту его 0 и 5 единиц уже     */
/* записаны как данные, поэтому их откатываем                         */
/* ------------------------------------------------------------------ */
typedef enum {
    Z_MARKER, /* нуль из стартового маркера */
    Z_STUFFED, /* вставленный после пяти единиц, в данные не попал */
    Z_DATA /* обычный нуль данных */
} zero_origin;

typedef enum {
    R_HUNT,
    R_DATA,
    R_END,
    R_DONE
} read_state;

static void store_bit(unsigned char *dst, size_t pos, int bit) {
    unsigned char mask = (unsigned char)(0x80 >> (pos % 8));
    if (bit) {
        dst[pos / 8] |= mask;
    } else {
        dst[pos / 8] &= (unsigned char)~mask;
    }
}

ssize_t read_message(FILE *stream, void *buf) {
    /* один лишний байт: пока не увидели конечный маркер, его 6 бит лежат тут как данные */
    unsigned char msg[MAX_MESSAGE_LEN + 1];
    const size_t max_bits = ((size_t)MAX_MESSAGE_LEN + 1) * 8;
    read_state state = R_HUNT;
    unsigned char cur = 0;
    int nbits = 0;
    int ones = -1;
    int zero_kind = Z_MARKER; /* откуда взялся последний нуль */
    size_t len = 0;    /* длина сообщения в битах */
    int bit;

    while (state != R_DONE) {
        bit = get_bit(stream, &cur, &nbits);
        if (bit < 0) {
            if (state == R_HUNT) {
                fprintf(stderr, "read_message: start marker not found\n");
            } else {
                fprintf(stderr, "read_message: end marker not found\n");
            }
            return -1;
        }

        switch (state) {
        case R_HUNT:
            if (bit == 0) {
                if (ones == FLAG_BITS - 2) {
                    state = R_DATA;
                    zero_kind = Z_MARKER;
                }
                ones = 0;
            } else if (ones >= 0) {
                ones++;
                if (ones > FLAG_BITS - 2) {
                    ones = -1;
                }
            }
            break;

        case R_DATA:
            if (bit == 1 && ones == MAX_ONES) {
                /* шестая единица подряд: это конечный маркер, а его нуль уже позади:
                   либо обычный нуль данных (откатываем и его), либо вставленный,
                   который сам стал началом маркера */
                if (zero_kind == Z_MARKER) {
                    fprintf(stderr, "read_message: bad bit sequence\n");
                    return -1;
                }
                len -= (zero_kind == Z_DATA) ? MAX_ONES + 1 : MAX_ONES;
                state = R_END;
            } else if (bit == 0 && ones == MAX_ONES) {
                /* вставленный нуль, это не данные */
                ones = 0;
                zero_kind = Z_STUFFED;
            } else {
                if (len == max_bits) {
                    fprintf(stderr, "read_message: message is too long\n");
                    return -1;
                }
                store_bit(msg, len++, bit);
                if (bit == 1) {
                    ones++;
                } else {
                    ones = 0;
                    zero_kind = Z_DATA;
                }
            }
            break;

        case R_END:
            if (bit != 0) {
                fprintf(stderr, "read_message: bad bit sequence\n");
                return -1;
            }
            state = R_DONE;
            break;

        case R_DONE:
            break;
        }
    }

    if (len % 8 != 0) {
        fprintf(stderr, "read_message: payload is not a whole number of bytes\n");
        return -1;
    }
    if (len / 8 > MAX_MESSAGE_LEN) {
        fprintf(stderr, "read_message: message is too long\n");
        return -1;
    }

    memcpy(buf, msg, len / 8);
    return (ssize_t)(len / 8);
}
