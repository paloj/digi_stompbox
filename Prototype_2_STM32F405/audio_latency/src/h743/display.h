#pragma once
#include <stdint.h>
enum : uint16_t { ST77XX_WHITE=0xffff, ST77XX_RED=0xf800, ST77XX_GREEN=0x07e0,
                  ST77XX_CYAN=0x07ff, ST77XX_YELLOW=0xffe0 };
void displayBegin();
void displayClear();
void row(int y,int size,const char *s,uint16_t color);
void displayFlush(bool beat);
