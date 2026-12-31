#pragma once
#ifdef MAINBOARD_H743
#define STOMPBOX_FIRMWARE_VERSION "v32-h7"
#else
#define STOMPBOX_FIRMWARE_VERSION "v26"
#endif
// Versions pinned in platformio.ini; core version is read from its own macros.
#define STOMPBOX_PLATFORM_VERSION "20.0.0"
#define STOMPBOX_OLED_LIBRARY_VERSION "2.36.18"
