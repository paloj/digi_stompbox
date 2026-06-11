cmake_minimum_required(VERSION 3.13)

project(digi_stompbox C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# TODO: set PICO_SDK_PATH in your environment or include pico_sdk_import.cmake.
# include(pico_sdk_import.cmake)

# pico_sdk_init()

add_executable(digi_stompbox
    src/main.c
)

# target_link_libraries(digi_stompbox
#     pico_stdlib
# )

# pico_add_extra_outputs(digi_stompbox)
