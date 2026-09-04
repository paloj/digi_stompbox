cmake_minimum_required(VERSION 3.13)

project(digi_stompbox C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# TODO: Uncomment after setting PICO_SDK_PATH environment variable
# include(pico_sdk_import.cmake)
# pico_sdk_init()

add_executable(digi_stompbox
    src/main.c
    src/detector.c
    src/audio_playback.c
    src/settings.c
    src/ui.c
    src/modes.c
    src/tempo.c
)

# Enable latency measurement for development testing
target_compile_definitions(digi_stompbox PRIVATE ENABLE_LATENCY_MEASUREMENT=1)

# Uncomment to enable USB serial stdio
# target_compile_definitions(digi_stompbox PRIVATE PICO_STDIO_USB=1)

# Uncomment after SDK inclusion
# target_link_libraries(digi_stompbox
#     pico_stdlib
#     pico_multicore
# )

# pico_add_extra_outputs(digi_stompbox)
