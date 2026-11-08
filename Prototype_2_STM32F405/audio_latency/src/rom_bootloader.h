#pragma once

// Called before normal clock/USB initialization after a requested soft reset.
void checkRomBootloaderRequest();
[[noreturn]] void requestRomBootloader();
