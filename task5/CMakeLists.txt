cmake_minimum_required(VERSION 3.10)
project(bmp_tools C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(ENABLE_SANITIZERS "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
    if(ENABLE_SANITIZERS)
        add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer -g)
        add_link_options(-fsanitize=address,undefined)
    endif()
endif()

add_library(bmp STATIC src/bmp.c)
target_include_directories(bmp PUBLIC src)

add_executable(converter src/converter.c)
target_link_libraries(converter PRIVATE bmp)

add_executable(comparer src/comparer.c)
target_link_libraries(comparer PRIVATE bmp)
