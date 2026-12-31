# OLED + EC11 + painikkeet / v26

v24: [Mixer ja pysyvät asetukset](MIXER_SETTINGS.md).

v17: [Jalkaohjauksen neljä tilaa, Foot rate, BPM ja Tap tempo](FOOT_CONTROL.md).

v16 lisää [kymmenen komppia, hihat/ride-valinnan ja crash-välin](GROOVES.md).
Kytkentä säilyy. LIVE-piezon 15 ms:n uudelleenliipaisusuoja ja `e`-reunaloki
säilyvät: ensimmäistä reunaa ei viivytetä.
Katso [reunalokin käyttö](README.md#v15-piezon-uudelleenliipaisusuoja-ja-reunaloki).

Käyttäjän kuvassa OLED, encoder ja painikkeet ovat samalla levyllä mutta
käyttävät erillisiä signaaleja. Kytke virrat pois johtojen ajaksi.

## Kytkentä korttiin painetuilla nimillä

| Moduulin merkintä | WeActin merkintä | Käyttö |
|---|---|---|
| **VCC** | **3V3** | Kuvan mukainen 3,3 V:n syöttö |
| **GND** | **GND** | Yhteinen maa |
| **SCL** | **B6** | I2C1-kello |
| **SDA** | **B7** | I2C1-data |
| **TRA** | **B8** | Encoderin vaihe A |
| **TRB** | **B9** | Encoderin vaihe B |
| **PSH** | **C0** | Encoderin painallus |
| **CON** / KEY1 | **C1** | CONFIRM |
| **BAK** / KEY0 | **C2** | BACK |

WeActin B6 tarkoittaa PB6:ta jne. Kytke silkkipainatuksen **nimien** mukaan:
tuotekuvien katselusuunta vaihtelee. Älä syötä moduulille 5 V:ta. I2C-vetojen
pitää olla 3,3 V:iin. Encoderille ja painikkeille käytetään sisäisiä pull-up-vetoja.
Odotus on aktiivinen LOW: painallus yhdistää tulon GND:hen. Tämä varmistetaan
tulotestissä oikealla moduulilla.

Aiempi kytkentä säilyy: LM393 DO **A1**, ADC-paluu **A0** sovitusverkon kautta,
DAC BCK **B13**, LRCK **B12**, DIN **B15**, SCK **GND**. Kaikilla on yhteinen maa.
A13/A14 jäävät SWD:lle. Encoderin B8/B9 eivät törmää piezon A1:n EXTI1-linjaan;
encoderille ei pidä vaihtaa B1:tä käyttämällä samoja keskeytysasetuksia.

## Kylmäkäynnistys / v26

HR/RESET käynnisti näytön, mutta täysi virrankatkaisu jätti sen pimeäksi.
Tämä sopii tilanteeseen, jossa MCU ehti alustaa OLEDin ennen sen syötön tai
I2C-tilakoneen asettumista. v26 muuttaa käynnistystä:

- OLED alustetaan ennen USB-monitorin odotusta ja audion/ADC:n alustusta.
- Näyttöversion käynnistys ei odota USB-monitoria edes tallennetussa LATENCY-tilassa.
  Näyttöä käyttämätön LATENCY-ympäristö säilyttää aiemman monitoriodotuksen.
- Virtojen asettumista odotetaan 250 ms. Osoitteet 0x3C/0x3D tutkitaan
  enintään viidellä yrityksellä, yritysten välissä 100 ms.
- Ennen I2C:n aloitusta johdot vapautetaan open drain -tilassa. Jos SDA on
  alhaalla, tehdään yhdeksän SCL-pulssia ja STOP-tilanne ennen Wire.begin():ä.
  Wire.end() kutsutaan vain aiemman Wire.begin():n jälkeen.
- Löytynyt näyttö saa heti `STOMPBOX v26 / Starting...` -ruudun.
  Jos näyttö puuttuu, muut toiminnot voivat jatkua ja haku uusitaan 2 s välein.
- Audioalustuksen fatal-virhe näytetään myös OLEDissa, jos se on käytettävissä.

Asetusten Flash-formaatti ja tallennetut arvot säilyvät ennallaan.
Testaa virtakatko vähintään muutaman sekunnin ajan, käynnistys ilman
USB-monitoria ja HR-painallusta, sekä uusi virtakatko tallennuksen jälkeen.
Testaa halutessasi myös tallennettu LATENCY-tila: boot-ruudun pitää näkyä
ennen ADC-kalibrointia. Kalibrointivirhe voi edelleen estää normaalin soiton.

22 host-testiä läpäisi, mukaan lukien myöhäisen ACK:n ja puuttuvan OLEDin
rajattu käynnistyshaku. Kaikki kolme ympäristöä kääntyivät. Sähköisen
virrannousun ja fyysisen näytön toiminnan vahvistus tehdään kortilla.

## Lataus

`weact_f405_panel` on uusi oletusympäristö. Se käynnistyy LIVE-tilaan ilman
USB-monitorin odotusta tai ADC-kalibrointia. Sulje monitori ennen uploadia.

```powershell
pio run -d Prototype_2_STM32F405/audio_latency -e weact_f405_panel -t upload
pio device monitor -p COM4 -b 115200
```

Tavallinen Upload ilman `-e`-valintaa käyttää myös panel-ympäristöä.
Automaattinen COM4 → ROM-DFU toimii kuten aiemmin. Vanha näyttöä käyttämätön
mittaustila on `-e weact_f405`; näyttöä käyttämätön LIVE on `-e weact_f405_live`.

## Valikko

- Käynnistys: **Kick / Snare**, ensimmäinen isku kick.
- Kierrä: avaa valikko ja siirrä korostusta.
- **PSH** tai **CON**: avaa valikko / vahvista valinta.
- **BAK** valikossa: peruuta ja palaa yhden tason taakse. Selailu ei vaihda aktiivista tapaa.
- Päävalikko: Play mode, Groove, Hihat / Ride, Crash every, Foot mode, Foot rate, BPM, Tap tempo, Tempo indicator, Crash on stop, Home BACK, Auto stop delay, Start counter, Count-in beats, Mixer, Save settings, Input test, Output mode, Info, LIVE / LATENCY.
- **BAK** kotona: oletuksena Tempo reset. Home BACK -valikko: Tempo reset,
  None, Groove menu tai Input test. Tempo resetin jälkeen lisäpainallukset
  vaihtavat seuraavan aloituksen count-inin On/Off (valikon oletusta muuttamatta).
  BAK tulotestissä palaa kotiin.
- **Auto stop delay**: 1–10 s, oletus 4 s. Hitaan foot raten suoja säilyy.
- Valikon `LIVE / LATENCY` vaihtaa soittotilan ja viivemittauksen välillä.

| Soittotapa | Iskut järjestyksessä |
|---|---|
| Kick | K, K, K, K |
| Snare | S, S, S, S |
| Kick / Snare | K, S, K, S |
| Kick+Snare /2 | K, K+S, K, K+S |
| Kick+Snare | K+S, K+S, K+S |
| Groove | Valittu komppi; [askeleet ja asetukset](GROOVES.md) |

K+S aloittaa molemmat samalla audiokehyksellä. Kummallakin on oma ääni:
uusi kick katkaisee vain vanhan kickin ja snare vain vanhan snaren.
Jokaisella viidellä näytteellä on oma ääni; miksaus on niiden summa / 5.
Yksittäisen äänen taso on noin 8 dB aiempaa hiljaisempi.

Vahvistus katkaisee vanhat hännät, tyhjentää jonon ja tilastot ja aloittaa
kaavan alusta. Groove-valinta siirtyy LIVE-tilaan; LATENCY-valinta palauttaa
Groovesta Kick / Snare -vuorottelun. LATENCY tekee uuden hiljaisuuden kalibroinnin.
v24 tallentaa käyttäjäasetukset Flashiin ja palauttaa ne käynnistyksessä.
Mixerin volume/pan ja Output mode -vaihto kuuluvat heti katkaisematta soittoa.
Info näyttää firmware/core-/kirjastoversiot ja moduulit. Save settings pysäyttää
soiton ja tallentaa; muuten tallennetaan automaattisesti pysähdyksissä.
Yläreunan * tarkoittaa tallennusta odottavia muutoksia ja ! tallennusvirhettä.

Kotisivulla näkyvät soittotapa, LIVE/LATENCY, äänten aktiivisuus ja laskuri.
Valikon tähti kertoo aktiivisen tavan. Tulotestissä näkyvät A/B ja encoderin
sijainti, PSH/CON/BAK:n raakatilat sekä painalluslaskurit. Nolla tarkoittaa
painettua painiketta; laskurit nollataan resetillä.

Sarjaportin `1`..`5` valitsevat samat soittotavat taulukon järjestyksessä.
`g` aktivoi valitun kompin. `p`/`m`, `t`, `b` ja `?` säilyvät. `t` käyttää nykyistä soittokaavaa.
Ohitetut/ylivuotaneet reunat eivät kuluta kaavan askelta. K+S:lle on oma
viivemittaustilasto kickin/snaren rinnalla; se mittaa summasignaalin alun.

## Ensimmäinen testi ja vianrajaus

1. Tarkista, että koti ja koko valikko näkyvät.
2. Päävalikko → Input test: PSH ja CON kasvattavat omaa laskuria kerran painalluksesta,
   pohjassa pitäminen ei toista. BAK palaa kotiin.
3. Pyöritä kumpaankin suuntaan hitaasti ja nopeasti: yksi naksu = yksi askel.
   Väärä suunta: vaihda `PANEL_ENCODER_DIRECTION=1` arvoksi `-1`.
   Jos naksusuhde on väärä, kokeile `PANEL_ENCODER_EDGES=4` sijaan `2`.
4. Vahvista kaikki viisi tapaa ja kuuntele. `/2` lisää snaren toiselle iskulle.
5. Selaa valikkoa soiton aikana: pelkkä selailu ei saa pysäyttää ääntä.

Monitorin `PANEL encoder...` ja `PANEL PSH/CON/BAK pressed` näyttävät tulot.
`PANEL OLED SH1106 at 0x3C` tai `0x3D` kertoo ACK-vastauksesta. Jos näyttöä ei
löydy, audio ja tulot jatkavat; tarkista 3V3/GND/SCL/SDA. Käynnistysrivit näkee
pitämällä monitorin auki resetin aikana.

Tuotekuva mainitsee **SH1106 / SH1116**. Koodi käyttää **128×64 SH1106** -ajuria
ja osoitteita 0x3C/0x3D; osoite ei tunnista ohjainpiiriä. Jos osoite vastaa
mutta kuva puuttuu tai on väärä, varmista oman moduulin ohjain/resoluutio.
SH1116-yhteensopivuutta ei ole vielä vahvistettu tällä laitteella.

## Toteutus ja varmennus

U8g2 on lukittu rekisterin versioon **2.36.18**. Kehyspuskuri on 1024 tavua,
I2C 400 kHz ja tavallinen päivitys 4 Hz. Valikko ja tempoindikaattorin
vaihtuminen voivat päivittää näytön nopeammin (vähintään 30 ms piirtojen väli).
Valikkonäkymässä on viisi riviä ja oikean ylänurkan tempoindikaattori.
Alareunan painikeohjeita ei piirretä.
Näyttöä ei käsitellä audiokeskeytyksessä eikä uutta siirtoa aloiteta kesken
onset-odotuksen; jo alkanut siirto voi jatkua iskun jälkeen. Keskeytykset
pysyvät päällä: I2C:n prioriteetti 5 on audio-DMA:ta 2 ja piezoa 1 alempi.
Encoderin EXTI8/9 on prioriteetilla 4. Painikkeiden 20 ms debounce ei lisää
piezon liipaisuviivettä.

22 host-testiä läpäisi: jalkaohjauksen ajastin, soittokaavat, komppien silmukat ja crash-välit,
viiden äänen miksaus, samplejen vastaavuus, encoder, painikkeet ja piezosuoja.
Kaikki kolme ympäristöä kääntyivät. Nykyinen Flash-varaus ja muistikoot:
[Mixer/tallennusohje](MIXER_SETTINGS.md). Uuden jalkaohjauksen kuuntelu ja valikkonäkymät
varmistetaan vielä fyysisellä laitteella; [testiohje](FOOT_CONTROL.md#ajastus-ja-varmennus).

Lähteet: käyttäjän tuotekuvan pinni-/syöttömääritys,
[U8g2:n SH1106-ajuri](https://github.com/olikraus/u8g2/wiki/u8g2setupcpp),
[STM32duinon I2C-pinnivalinta](https://github.com/stm32duino/Arduino_Core_STM32/wiki/API#i2c).
