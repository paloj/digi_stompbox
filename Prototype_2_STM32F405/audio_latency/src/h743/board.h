#pragma once
#include <Arduino.h>
namespace Board {
constexpr uint32_t fs1=PC7, fs2=PC6, fs3=PD15, fs4=PD14, wifiTX=PD8, wifiRX=PD9;
constexpr uint32_t scl=PB8, sda=PB9, encA=PE0, encB=PE1, push=PB7, ok=PB5, back=PD5;
constexpr uint32_t piezo=PA1, remote=PD10, key=PC13;
constexpr uint32_t bck=PB13, din=PB15, ws=PB12;
constexpr uint32_t tftBL=PE10, tftCS=PE11, tftCK=PE12, tftDC=PE13, tftDO=PE14;
constexpr uint32_t sdCK=PC12, sdCMD=PD2, d0=PC8, d1=PC9, d2=PC10, d3=PC11;
constexpr uint32_t flashCS=PD6, flashCK=PB3, flashDO=PD7, flashDI=PB4;
constexpr uint32_t qCS=PB6, qCK=PB2, q0=PD11, q1=PD12, q2=PE2, q3=PD13;
}
#include "storage.h"
void panelEncoderTick();
