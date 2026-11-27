#!/usr/bin/env python3
"""Тесты для converter и comparer.

Запуск: python3 test/test_bmp.py <каталог со сборкой>
"""

import os
import struct
import subprocess
import sys
import tempfile

BUILD_DIR = sys.argv[1] if len(sys.argv) > 1 else "build"
CONVERTER = os.path.join(BUILD_DIR, "converter")
COMPARER = os.path.join(BUILD_DIR, "comparer")

failures = 0


def row_size(width, bits):
    return (width * bits + 31) // 32 * 4


def make_bmp(width, height, bits, pixels, palette=None, top_down=False, **override):
    """pixels[y][x], y = 0 — нижняя строка. Для 24 бит — (r, g, b), для 8 бит — индекс."""
    rs = row_size(width, bits)
    if bits == 8:
        palette = palette if palette is not None else [(i, i, i) for i in range(256)]
        pal_bytes = b"".join(bytes([b, g, r, 0]) for (r, g, b) in palette)
        colors_used = override.pop("colors_used", len(palette) if len(palette) != 256 else 0)
    else:
        pal_bytes = b""
        colors_used = override.pop("colors_used", 0)
    rows = []
    order = range(height - 1, -1, -1) if top_down else range(height)
    for y in order:
        row = bytearray()
        for x in range(width):
            if bits == 8:
                row.append(pixels[y][x])
            else:
                r, g, b = pixels[y][x]
                row += bytes([b, g, r])
        row += b"\0" * (rs - len(row))
        rows.append(bytes(row))
    data = b"".join(rows)
    offset = override.pop("offset", 54 + len(pal_bytes))
    gap = b"\0" * (offset - 54 - len(pal_bytes)) if offset >= 54 + len(pal_bytes) else b""
    info = struct.pack(
        "<IiiHHIIiiII",
        override.pop("header_size", 40),
        override.pop("hdr_width", width),
        override.pop("hdr_height", -height if top_down else height),
        override.pop("planes", 1),
        override.pop("hdr_bits", bits),
        override.pop("compression", 0),
        override.pop("image_size", len(data)),
        2835,
        2835,
        colors_used,
        override.pop("colors_important", 0),
    )
    body = info + pal_bytes + gap + data + override.pop("trailer", b"")
    size = override.pop("file_size", 14 + len(body))
    offset = override.pop("hdr_offset", offset)
    header = override.pop("signature", b"BM") + struct.pack("<IHHI", size, 0, 0, offset)
    assert not override, override
    return header + body


def run(args):
    proc = subprocess.run(args, capture_output=True, text=True)
    return proc.returncode, proc.stdout, proc.stderr


def check(name, condition, details=""):
    global failures
    if condition:
        print(f"ok   {name}")
    else:
        failures += 1
        print(f"FAIL {name} {details}")


def gradient24(w, h, shift=0):
    return [[((x * 7 + shift) % 256, (y * 13) % 256, (x + y) % 256) for x in range(w)] for y in range(h)]


def main():
    tmp = tempfile.mkdtemp()

    def write(name, content):
        path = os.path.join(tmp, name)
        with open(path, "wb") as f:
            f.write(content)
        return path

    def read(path):
        with open(path, "rb") as f:
            return f.read()

    # ---------- converter ----------
    w, h = 5, 3
    px = gradient24(w, h)
    src = write("a24.bmp", make_bmp(w, h, 24, px))
    out = os.path.join(tmp, "a24_neg.bmp")
    code, _, err = run([CONVERTER, src, out])
    neg = make_bmp(w, h, 24, [[tuple(255 - c for c in p) for p in row] for row in px])
    check("converter 24bit", code == 0 and read(out) == neg, err)

    pal = [(i, 255 - i, (i * 3) % 256) for i in range(16)]
    idx = [[(x + y) % 16 for x in range(7)] for y in range(4)]
    src8 = write("a8.bmp", make_bmp(7, 4, 8, idx, palette=pal))
    out8 = os.path.join(tmp, "a8_neg.bmp")
    code, _, err = run([CONVERTER, src8, out8])
    neg_pal = [tuple(255 - c for c in p) for p in pal]
    check("converter 8bit", code == 0 and read(out8) == make_bmp(7, 4, 8, idx, palette=neg_pal), err)

    code, _, err = run([CONVERTER, out, os.path.join(tmp, "twice.bmp")])
    check("converter twice gives original", code == 0 and read(os.path.join(tmp, "twice.bmp")) == read(src))

    for args, name in [([CONVERTER], "no args"), ([CONVERTER, src], "one arg"),
                       ([CONVERTER, src, out, out], "extra arg"),
                       ([CONVERTER, os.path.join(tmp, "missing.bmp"), out], "missing input"),
                       ([CONVERTER, src, os.path.join(tmp, "no", "dir.bmp")], "bad output path"),
                       ([CONVERTER, tmp, out], "directory as input")]:
        code, _, err = run(args)
        check(f"converter error: {name}", code == 1 and err.strip() != "", f"code={code}")

    # ---------- некорректные изображения ----------
    bad = {
        "signature": make_bmp(w, h, 24, px, signature=b"XX"),
        "file size": make_bmp(w, h, 24, px, file_size=1000),
        "header size": make_bmp(w, h, 24, px, header_size=108),
        "zero width": make_bmp(w, h, 24, px, hdr_width=0),
        "negative width": make_bmp(w, h, 24, px, hdr_width=-5),
        "zero height": make_bmp(w, h, 24, px, hdr_height=0),
        "planes": make_bmp(w, h, 24, px, planes=2),
        "16 bit": make_bmp(w, h, 24, px, hdr_bits=16),
        "32 bit": make_bmp(w, h, 24, px, hdr_bits=32),
        "compression": make_bmp(w, h, 24, px, compression=1),
        "image size": make_bmp(w, h, 24, px, image_size=7),
        "huge width": make_bmp(w, h, 24, px, hdr_width=100000),
        "huge height": make_bmp(w, h, 24, px, hdr_height=-2147483648),
        "offset inside header": make_bmp(w, h, 24, px, hdr_offset=20),
        "offset past end": make_bmp(w, h, 24, px, hdr_offset=10000),
        "offset cuts pixels": make_bmp(w, h, 24, px, hdr_offset=60),
        "colors used > 256": make_bmp(7, 4, 8, idx, palette=pal, colors_used=300),
        "palette overlaps pixels": make_bmp(7, 4, 8, idx, palette=pal, colors_used=200),
        "index outside palette": make_bmp(7, 4, 8, [[20] * 7] * 4, palette=pal),
        "colors important": make_bmp(7, 4, 8, idx, palette=pal, colors_important=17),
        "truncated": make_bmp(w, h, 24, px)[:-5],
        "empty": b"",
        "only BM": b"BM",
        "only file header": make_bmp(w, h, 24, px)[:14],
    }
    for name, content in bad.items():
        data = bytearray(content)
        if name == "truncated" or name == "only file header":
            data[2:6] = struct.pack("<I", len(data))
        path = write("bad.bmp", bytes(data))
        code, _, err = run([CONVERTER, path, out])
        check(f"invalid image: {name} (converter)", code == 1 and err.strip() != "", f"code={code} {err}")
        code, _, err = run([COMPARER, path, src])
        check(f"invalid image: {name} (comparer)", code == 1 and err.strip() != "", f"code={code} {err}")

    # ---------- comparer ----------
    code, outp, err = run([COMPARER, src, src])
    check("comparer same", code == 0 and outp == "Images are same\n", f"{code} {outp!r} {err}")

    td = write("td.bmp", make_bmp(w, h, 24, px, top_down=True))
    code, outp, _ = run([COMPARER, src, td])
    check("comparer bottom-up vs top-down", code == 0 and outp == "Images are same\n")

    pal_a = [(10, 20, 30), (40, 50, 60)]
    pal_b = [(40, 50, 60), (10, 20, 30), (1, 1, 1)]
    ia = [[(x + y) % 2 for x in range(3)] for y in range(3)]
    ib = [[1 - v for v in row] for row in ia]
    pa = write("pa.bmp", make_bmp(3, 3, 8, ia, palette=pal_a))
    pb = write("pb.bmp", make_bmp(3, 3, 8, ib, palette=pal_b, top_down=True))
    code, outp, _ = run([COMPARER, pa, pb])
    check("comparer different palettes, same colors", code == 0 and outp == "Images are same\n")

    px2 = [row[:] for row in px]
    px2[0][3] = (0, 0, 0)
    px2[2][1] = (1, 2, 3)
    d = write("d.bmp", make_bmp(w, h, 24, px2, top_down=True))
    code, outp, err = run([COMPARER, src, d])
    expected = "Next pixels are different:\nx3      y0     \nx1      y2     \n"
    check("comparer different", code == 2 and err == expected and outp == "", f"{code} {err!r}")

    big_a = write("ba.bmp", make_bmp(20, 10, 24, [[(0, 0, 0)] * 20 for _ in range(10)]))
    big_b = write("bb.bmp", make_bmp(20, 10, 24, [[(1, 0, 0)] * 20 for _ in range(10)]))
    code, _, err = run([COMPARER, big_a, big_b])
    lines = err.splitlines()
    check("comparer limits output to 100 pixels",
          code == 2 and len(lines) == 101 and lines[1] == "x0      y0     " and lines[-1] == "x19     y4     ",
          f"{code} {len(lines)}")

    small = write("small.bmp", make_bmp(4, 3, 24, gradient24(4, 3)))
    code, _, err = run([COMPARER, src, small])
    check("comparer different size", code == 1 and err.strip() != "")

    gray24 = write("g24.bmp", make_bmp(2, 2, 24, [[(5, 5, 5)] * 2] * 2))
    gray8 = write("g8.bmp", make_bmp(2, 2, 8, [[5] * 2] * 2))
    code, _, err = run([COMPARER, gray24, gray8])
    check("comparer different bit depth", code == 1 and err.strip() != "")

    for args, name in [([COMPARER], "no args"), ([COMPARER, src], "one arg"),
                       ([COMPARER, src, src, src], "extra arg"),
                       ([COMPARER, src, os.path.join(tmp, "missing.bmp")], "missing file")]:
        code, _, err = run(args)
        check(f"comparer error: {name}", code == 1 and err.strip() != "", f"code={code}")

    # ---------- изображения, сохранённые Pillow ----------
    try:
        from PIL import Image
    except ImportError:
        Image = None
    if Image is not None:
        img = Image.new("RGB", (13, 9))
        img.putdata([((i * 37) % 256, (i * 11) % 256, (i * 5) % 256) for i in range(13 * 9)])
        p24 = os.path.join(tmp, "pil24.bmp")
        img.save(p24)
        pneg = os.path.join(tmp, "pil24neg.bmp")
        code, _, err = run([CONVERTER, p24, pneg])
        ok = code == 0 and Image.open(pneg).convert("RGB").tobytes() == bytes(
            255 - c for c in img.tobytes())
        check("pillow 24bit negative", ok, err)

        p8 = os.path.join(tmp, "pil8.bmp")
        img.convert("P").save(p8)
        pneg8 = os.path.join(tmp, "pil8neg.bmp")
        code, _, err = run([CONVERTER, p8, pneg8])
        check("pillow 8bit image is palette-based", Image.open(p8).mode == "P")
        ok = code == 0 and Image.open(pneg8).convert("RGB").tobytes() == bytes(
            255 - c for c in Image.open(p8).convert("RGB").tobytes())
        check("pillow 8bit negative", ok, err)

    print(f"\n{failures} failure(s)")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
