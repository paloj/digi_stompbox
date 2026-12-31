# Mainboard V1.1 · nastarekisteri

U1 ylhäältä, USB-C alhaalla. NC tarkoittaa emolevyllä kytkemätöntä nastaa. Moduulin sisäinen kytkentä voi silti olla käytössä.
J6–J9 ovat FS1–4 (1 = signaali, 2 = GND). J2.31–34 on jaettu niiden kanssa. PD10 on radiotulo, PD8 TX → RX GPIO5, PD9 RX ← RX GPIO6. Kameraliitintä ei käytetä. BOOT0, 25 MHz HSE ja 32,768 kHz LSE on varattu moduulille.

[Kaikki komponentit ja nastat CSV-muodossa](components.csv) · [Radiolisäosa](../RemoteTrigger/README.md)

| U1 | WeAct | Nasta | Käyttö | Liitin | UP / DN / C |
|---:|---|---|---|---|---|
| 1 | P2.2 | 3V3 | 3V3 |  |  |
| 2 | P2.1 | GND | GND |  |  |
| 3 | P2.4 | PE3 | LED |  |  |
| 4 | P2.3 | PE2 | q2 |  |  |
| 5 | P2.6 | PE5 | GPIO | J1.6 | R9 / R10 / C5 |
| 6 | P2.5 | PE4 | GPIO | J1.5 | R11 / R12 / C6 |
| 7 | P2.8 | Vbat | VBAT |  |  |
| 8 | P2.7 | PE6 | GPIO | J1.7 | R15 / R16 / C8 |
| 9 | P2.10 | NRST | Reset |  |  |
| 10 | P2.9 | PC13 | key |  |  |
| 11 | P2.12 | PC1 | GPIO | J1.12 | R21 / R22 / C11 |
| 12 | P2.11 | PC0 | GPIO | J1.11 | R23 / R24 / C12 |
| 13 | P2.14 | PC3 | GPIO | J1.14 | R25 / R26 / C13 |
| 14 | P2.13 | PC2 | GPIO | J1.13 | R27 / R28 / C14 |
| 15 | P2.16 | VREF+ | Reference |  |  |
| 16 | P2.15 | GND | GND |  |  |
| 17 | P2.18 | PA1 | piezo | J5.3 |  |
| 18 | P2.17 | PA0 | GPIO | J1.17 | R35 / R36 / C18 |
| 19 | P2.20 | PA3 | GPIO | J1.20 | R37 / R38 / C19 |
| 20 | P2.19 | PA2 | GPIO | J1.19 | R39 / R40 / C20 |
| 21 | P2.22 | PA5 | GPIO | J1.22 | R41 / R42 / C21 |
| 22 | P2.21 | PA4 | GPIO | J1.21 | R43 / R44 / C22 |
| 23 | P2.24 | PA7 | GPIO | J1.24 | R45 / R46 / C23 |
| 24 | P2.23 | PA6 | GPIO | J1.23 | R47 / R48 / C24 |
| 25 | P2.26 | PC5 | GPIO | J1.26 | R49 / R50 / C25 |
| 26 | P2.25 | PC4 | GPIO | J1.25 | R51 / R52 / C26 |
| 27 | P2.28 | PB1 | GPIO | J1.28 | R53 / R54 / C27 |
| 28 | P2.27 | PB0 | GPIO | J1.27 | R55 / R56 / C28 |
| 29 | P2.30 | PE7 | GPIO | J1.30 | R57 / R58 / C29 |
| 30 | P2.29 | PB2 | qCK |  |  |
| 31 | P2.32 | PE9 | GPIO | J1.32 | R61 / R62 / C31 |
| 32 | P2.31 | PE8 | GPIO | J1.31 | R63 / R64 / C32 |
| 33 | P2.34 | PE11 | tftCS |  |  |
| 34 | P2.33 | PE10 | tftBL |  |  |
| 35 | P2.36 | PE13 | tftDC |  |  |
| 36 | P2.35 | PE12 | tftCK |  |  |
| 37 | P2.38 | PE15 | GPIO | J1.38 | R73 / R74 / C37 |
| 38 | P2.37 | PE14 | tftDO |  |  |
| 39 | P2.40 | PB11 | GPIO | J1.40 | R77 / R78 / C39 |
| 40 | P2.39 | PB10 | GPIO | J1.39 | R79 / R80 / C40 |
| 41 | P2.42 | 5V | 5V |  |  |
| 42 | P2.41 | 3V3 | 3V3 |  |  |
| 43 | P2.44 | GND | GND |  |  |
| 44 | P2.43 | GND | GND |  |  |
| 45 | P1.44 | PB12 | ws | J4.4 |  |
| 46 | P1.43 | PB13 | bck | J4.2 |  |
| 47 | P1.42 | PB14 | GPIO | J2.42 | R93 / R94 / C47 |
| 48 | P1.41 | PB15 | din | J4.3 |  |
| 49 | P1.40 | PD8 | wifiTX | J2.40 | R97 / R98 / C49 |
| 50 | P1.39 | PD9 | wifiRX | J2.39 | R99 / R100 / C50 |
| 51 | P1.38 | PD10 | GPIO / radiotulo | J2.38 | R101 / R102 / C51 |
| 52 | P1.37 | PD11 | q0 |  |  |
| 53 | P1.36 | PD12 | q1 |  |  |
| 54 | P1.35 | PD13 | q3 |  |  |
| 55 | P1.34 | PD14 | fs4 | J2.34, J9.1 | R109 / R110 / C55 |
| 56 | P1.33 | PD15 | fs3 | J2.33, J8.1 | R111 / R112 / C56 |
| 57 | P1.32 | PC6 | fs2 | J2.32, J7.1 | R113 / R114 / C57 |
| 58 | P1.31 | PC7 | fs1 | J2.31, J6.1 | R115 / R116 / C58 |
| 59 | P1.30 | PC8 | d0 |  |  |
| 60 | P1.29 | PC9 | d1 |  |  |
| 61 | P1.28 | PA8 | GPIO | J2.28 | R121 / R122 / C61 |
| 62 | P1.27 | PA9 | GPIO | J2.27 | R123 / R124 / C62 |
| 63 | P1.26 | PA10 | GPIO | J2.26 | R125 / R126 / C63 |
| 64 | P1.25 | PA11 | USB D− |  |  |
| 65 | P1.24 | PA12 | USB D+ |  |  |
| 66 | P1.23 | PA15 | GPIO | J2.23 | R131 / R132 / C66 |
| 67 | P1.22 | PC10 | d2 |  |  |
| 68 | P1.21 | PC11 | d3 |  |  |
| 69 | P1.20 | PC12 | sdCK |  |  |
| 70 | P1.19 | PD0 | GPIO | J2.19 | R139 / R140 / C70 |
| 71 | P1.18 | PD1 | GPIO | J2.18 | R141 / R142 / C71 |
| 72 | P1.17 | PD2 | sdCMD |  |  |
| 73 | P1.16 | PD3 | GPIO | J2.16 | R145 / R146 / C73 |
| 74 | P1.15 | PD4 | SD detect / SB2 |  |  |
| 75 | P1.14 | PD5 | back | J3.9 |  |
| 76 | P1.13 | PD6 | flashCS |  |  |
| 77 | P1.12 | PD7 | flashDO |  |  |
| 78 | P1.11 | PB3 | flashCK |  |  |
| 79 | P1.10 | PB4 | flashDI |  |  |
| 80 | P1.9 | PB5 | ok | J3.8 |  |
| 81 | P1.8 | PB6 | qCS |  |  |
| 82 | P1.7 | PB7 | push | J3.7 |  |
| 83 | P1.6 | PB8 | scl | J3.3 |  |
| 84 | P1.5 | PB9 | sda | J3.4 |  |
| 85 | P1.4 | PE0 | encA | J3.5 |  |
| 86 | P1.3 | PE1 | encB | J3.6 |  |
| 87 | P1.2 | 5V | 5V |  |  |
| 88 | P1.1 | GND | GND |  |  |
| 89 | P3.1 | 3V3 | 3V3 |  |  |
| 90 | P3.2 | SWDIO | PA13 SWDIO |  |  |
| 91 | P3.3 | SWCLK | PA14 SWCLK |  |  |
| 92 | P3.4 | GND | GND |  |  |
