# PCM5102A audio latency / audioviivetesti

**Mainboard V1 / STM32H743** käyttää [omaa v34-h7-ohjetta](H743.md). Valitse PlatformIO:ssa
`mainboard_h743` tai `mainboard_h743_radio`. Alla oleva F405-kytkentä ei sovi H743:lle.

**v26:** OLEDin kylmäkäynnistyksen korjaus: virtojen asettumisaika,
I2C-väylän vapautus ja uusintayritykset. Näyttö alustetaan ennen USB-/ADC-
odotuksia; näyttöversio ei odota USB-monitoria tallennetussa LATENCY-tilassa.
[Kylmäkäynnistyksen testiohje](PANEL_WIRING.md#kylmäkäynnistys--v26).

**v25:** Output mode Mono/Stereo, Mixerissä samplekohtainen Pan sekä erillinen
Count-in-pan. Säädöt kuuluvat heti 10 ms pehmennyksellä ja tallentuvat pysyvästi.
Info näyttää firmware-, core-/kirjastoversiot ja käytetyt moduulit.
[Tarkempi käyttöohje](MIXER_SETTINGS.md#output-mode-ja-pan--v25).

**v24:** [Mixer-volumet ja pysyvät asetukset](MIXER_SETTINGS.md).
Kick/Snare/Hihat/Ride/Crash, Count-in ja Master 0–100 %, 10 ms pehmennys.
Automaattinen tallennus pysähdyksissä tai Save settings.
Kaikki käyttäjän asetukset palautetaan Flashista käynnistyksessä.

**v23:** Tempo resetin jälkeen kotinäytön BACK vaihtaa count-inin On/Off
vain seuraavaa aloitusta varten. Näyttö kertoo Next count-in:ON/OFF.
Valikon oletus säilyy; kesken opetuksen vaihto aloittaa laskennan alusta.

**v22:** Start counter käyttää kaikki valitut laskentaiskut fyysisinä
polkaisuina. Jokainen soittaa hihatin heti, ja vain viimeisten kahden
polkaisun väli määrää aloitustempon. Komppi alkaa seuraavalla neljäsosalla.
Katso [alkulaskennan ohje](FOOT_CONTROL.md#hihat-alkulaskenta-tempo-resetin-jälkeen--v22).

**v21 (aiempi toiminta):** Start counter On/Off ja Count-in beats 1–16 (oletus Off / 4).
Tempo resetin jälkeen ensimmäinen polkaisu soittaa hihatin heti; toinen
opettaa tempon ja loppulaskenta jatkuu automaattisesti ennen kompin aloitusta.
Katso [alkulaskennan ohje](FOOT_CONTROL.md#hihat-alkulaskenta-tempo-resetin-jälkeen--v22).

**v20:** Kotinäytön BACK-toiminto valittavissa (oletus Tempo reset). Resetin
jälkeen automaattitilat mittaavat uuden tempon kahdesta polkaisusta ennen
soittoa. Auto stop delay säädettävissä 1–10 s, hitaan foot raten suoja säilyy.
Katso [käyttöohje](FOOT_CONTROL.md#kotinäytön-back-ja-tempo-reset--v20).

**v19:** Auto continue -pysäytyksen viritys 2 s (hitailla foot rateilla
vähintään 2,5 polkaisuväliä), tempoindikaattori Circle / Line / Off,
Crash on stop -valinta ja viisi valikkoriviä ilman alareunan painikeohjeita.
Katso [jalkaohjauksen käyttöohje](FOOT_CONTROL.md).

**v18:** Foot follow ja Auto continue omaksuvat selvän temponmuutoksen
kahdesta yhtäpitävästä polkaisuvälistä. Foot follow odottaa 2,5 väliä ennen
pysähtymistä, jotta myös hidastaminen onnistuu kesken soiton.

**v17:** [Jalkaohjaus: Manual step, Foot follow, Auto continue, Loop start/stop,
Foot rate, BPM ja Tap tempo](FOOT_CONTROL.md).

**v16:** kymmenen piezolla askellettavaa komppia, hihat/ride-valinta ja crash
joka 1–64. iskulle. Katso [komppivalikon käyttö ja kaavat](GROOVES.md).
Viisi itsenäistä toistoääntä, kiinteä 1/5-miksaustaso. Näyttö ja kytkentä:
[OLED + encoder + painikkeet ja soittotapavalikko](PANEL_WIRING.md).
Oletusympäristö on nyt `weact_f405_panel`: LIVE-soitto ilman USB-monitorin
odotusta tai ADC-kalibrointia. Vanhat ympäristöt säilyvät `-e`-valinnalla.

Kickillä ja snarella on omat yhtäaikaiset toistoäänet. Vuorottelutilassa iskut
vuorottelevat **kick1 → snare1 → kick1 → snare1**. Uusi kick aloittaa vain
kickin alusta, ja uusi snare vain snaren. USB-komento ja automaattinen
ROM-DFU-upload säilyvät käytössä.
Molemmat nykyiset [kick1.wav](../../audiofiles/kick1.wav) ja
[snare1.wav](../../audiofiles/snare1.wav) ovat 2 s / 48 kHz / mono PCM16.
Kytkentä ja mittauskynnykset säilyvät samoina.

## Tilat ja komennot

| Komento monitorissa | Toiminta |
|---|---|
| `m` | LATENCY: vuorottelu ja ADC-viivemittaus, odota aina READY |
| `p` | LIVE: kick/snare soivat päällekkäin, vain saman äänen uudelleenliipaisu katkaisee sen |
| `t` | Ohjelmallinen isku; käyttää ja vaihtaa vuorottelun seuraavan samplen |
| `d` | Paluusignaalin diagnostiikka, vain LATENCY-tilan READY-vaiheessa; poistu resetillä |
| `b` | Pysäytä soitto ja siirry resetin kautta STM32:n ROM-DFU-bootloaderiin |
| `?` | Vastaa `DIGI_STOMPBOX_F405 BOOT_API=1`, jota upload-skripti käyttää tunnistukseen |
| `1`..`5` | Kick, Snare, vuorottelu, snare joka toisella kickillä, molemmat yhdessä |
| `g` | Valittu komppi LIVE-tilassa; ohjaus Foot mode -asetuksen mukaan |
| `f` / `n` | Seuraava Foot mode / Foot rate |
| `+` / `-` | BPM ylös / alas yhdellä |
| `z` | Tempo reset: odota kahden polkaisun uusi tempo |
| `T` | Tap tempo -opetus päälle / tallenna ja poistu |
| `e` | LIVE-reunaloki päälle/pois, ei Serial-tulostusta ISR:ssä |

## v15: piezon uudelleenliipaisusuoja ja reunaloki

Jos LM393 antaa yhdestä fyysisestä iskusta useamman nousevan reunan, jokainen
reuna kulutti v14:ssa soittokaavan askeleen. Tällöin snare voi kuulua kahdella
peräkkäisellä napautuksella, vaikka ohjelman hyväksymät reunat vuorottelevat.
Tämä on tutkittava selitys käyttäjän noin kerran 40 iskussa havaitsemalle
ilmiölle, ei vielä varmistettu laitevika. Myös jonon eteneminen tarkastettiin:
täysi jono ei kuluta soittokaavan askelta.

v15 LIVE-suodatus on **15 000 µs hyväksytystä fyysisestä reunasta**. Ensimmäinen
reuna jonotetaan heti; ohjelma ei odota suodatusikkunan loppua ennen soittoa.
Liian aikainen uusi reuna hylätään eikä se muuta vuorottelun vaihetta, jonon
sisältöä tai viimeisen hyväksytyn reunan aikaa. Hylätty häiriö ei siis pidennä
ikkunaa. Myös aito uusi isku alle 15 ms:n sisällä hylätään. Tämä on eri asia
kuin aiempi kolmen sekunnin mittausodotus, jota LIVE ei edelleenkään käytä.

Säädä tarvittaessa `platformio.ini`:n yhteistä `PIEZO_RETRIGGER_US=15000`
-build-lippua. Arvo `0` poistaa suojan raakasignaalin tutkimiseksi. Tämä ei ole
osoitus siitä, että 15 ms suodattaisi kaikki juuri tämän moduulin jälkireunat;
reunaloki kertoo myös pidemmistä väleistä. `t` ohittaa fyysisen piezon suojan
ja käyttää silti yhden askeleen kaavasta. LATENCY-tilan vanha READY-viritys
säilyy, eikä siihen lisätä uutta 15 ms:n ehtoa.

Kuuntelutesti:

1. Lataa v15, valitse Kick / Snare ja LIVE, avaa COM4 ja lähetä `e`.
2. Soita 50–100 napautusta muuttamatta valintaa tai lähettämättä `t`:tä välissä.
3. Lähetä loki, varsinkin jos kuulet saman snaren kahdesti. `e` uudelleen sulkee lokin.
4. Vertaa tarvittaessa erillistä `t`-komentosarjaa: jos sekin tekee virheen,
   selvitys ei rajoitu piezon ylimääräisiin reunoihin.

```text
EDGE us=100000 gap_us=0 result=ACCEPT phase=0 voices=kick1.wav
EDGE us=100400 gap_us=400 result=GUARD phase=1 voices=none
EDGE us=300000 gap_us=199600 result=ACCEPT phase=1 voices=snare1.wav
```

`phase` on kaavan indeksi ennen reunan käsittelyä. ACCEPT kuluttaa askeleen,
GUARD ja QUEUE_FULL eivät. SOFTWARE merkitsee `t`-komentoa. `gap_us` mittaa
kahden peräkkäisen **raakareunan** väliä; suodatus käyttää aikaa viimeisestä
hyväksytystä fyysisestä reunasta. `PIEZO raw/retrigger_rejected` kertoo
fyysiset reunat ja suojan hylkäykset. `min_raw_gap_us` kertoo lyhimmän välin.
Tilan tai soittotavan vaihto nollaa laskurit. Trace on 16 tapahtuman rengas;
`trace_dropped` pitää olla nolla, jotta tapahtumalokia voidaan pitää kattavana.
Serial-tulostus tapahtuu pääsilmukassa, ei piezo- tai audio-ISR:ssä.

17 host-testiä läpäisi, myös 100 hyväksytyn iskun sarjat ylimääräisillä reunoilla
40. ja 80. iskun jälkeen molemmissa käyttäjän mainitsemissa kaavoissa.
Testit kattavat myös ensimmäisen iskun, raja-ajan ja mikrosekuntilaskurin
kiertymisen. Suojan riittävyys ja audion ajoitus pitää vielä varmistaa kortilla.

## Automaattinen DFU uploadissa (v12)

**Ensimmäinen v12-asennus tehdään vielä BOOT0 + RESET -painikkeilla.** Vanha
firmware ei ymmärrä `b`-komentoa. Kun kortti on jo DFU:ssa, uusi upload-hook
ohittaa sarjakomennon ja tavallinen lataus onnistuu kuten ennenkin.

Sen jälkeen normaali käyttö on:

1. Sulje COM4-monitori esimerkiksi Ctrl+C:llä. Skripti ei sulje toisten
   prosessien varaamaa porttia.
2. Suorita tavallinen upload tai PlatformIO IDE:n Upload-painike:

```powershell
pio run -d Prototype_2_STM32F405/audio_latency -t upload
```

`post:scripts/dfu_upload.py` rekisteröi `upload`-esitoiminnon. Se tarkistaa ensin,
onko USB ROM-DFU (`0483:df11`) jo auki. Muuten se avaa määritetyn COM-portin,
asettaa DTR:n, lähettää `?` ja odottaa tämän projektin tunnistetta. Vasta oikean
tunnisteen saatuaan se lähettää `b`. Se sulkee portin, odottaa DFU:n ilmestymistä
ja antaa PlatformIO:n normaalin dfu-util-latauksen jatkua. Pelkkä Build ei lähetä
komentoja. ST-Link-lataus ei avaa sarjaporttia eikä pyydä DFU:ta.

Portti ja automaatio säädetään `platformio.ini`:ssä:

```ini
custom_boot_auto = yes
custom_boot_port = COM4
custom_boot_baud = 115200
custom_dfu_wait = 15
```

Vaihda `custom_boot_port`, jos Windows vaihtaa sovelluksen COM-porttia.
Myös `--upload-port COM5` ohittaa porttiasetuksen. `custom_boot_auto = no`
palauttaa manuaalisen DFU-siirtymisen. Tuki on molemmissa DFU-ympäristöissä,
myös `weact_f405_live`:ssä.

Manuaalinen ohjelmallinen vaihtoehto: lähetä monitorissa `b`. COM-portti katoaa
ja tilalle ilmestyy STM32 BOOTLOADER. Sulje monitori ja käynnistä upload.
ROM-siirtyminen pitää vielä varmistaa fyysisellä kortilla ensimmäisen asennuksen
jälkeen. BOOT0 + RESET toimii palautuskeinona, jos sovellus ei käynnisty tai
USB-komentoon ei saada vastausta. Myös nimenomaisesti varattuun COM-porttiin
liittyvä virhe ja DFU-ajuriongelma ilmoitetaan uploadin yhteydessä.

### Bootloader-toteutuksen rajaus

Komento vaimentaa audiopuskurin, irrottaa USB CDC:n ja asettaa kahden
RTC-varmistusrekisterin kertaluonteisen pyynnön. System reset pysäyttää
oheislaitteet. Seuraavan käynnistyksen oman `SystemClock_Config`-funktion
alku kuluttaa pyynnön **ennen HSE/PLL:n ja USB:n alustusta**. Se varmistaa
ROM-vektorit, poistaa SysTickin/keskeytykset, mapittaa system memoryn ja
siirtää MSP:n/ohjauksen ROM:iin osoitteessa `0x1FFF0000`.

Tämä on rajattu STM32F405:een. Se varaa **RTC BKP0R/BKP1R** -rekisterit;
niitä ei saa käyttää samaan aikaan muuhun pysyvään tilaan. Se ei kirjoita
Flashia, OTP:tä, option bytejä tai pysyvää omaa bootloaderia. Nykyinen
firmware ei käytä IWDG/WWDG-watchdogia; sellaisen lisääminen vaatii tämän
siirtymän uuden tarkastelun. Komennot toimivat myös palautediagnostiikassa
ja ohjelman FATAL-silmukassa, jos USB ja keskeytykset edelleen toimivat.

Lähteet: [ST:n ROM-siirtymän ohje](https://community.st.com/stm32-mcus-60/how-to-jump-to-system-bootloader-from-application-code-on-stm32-microcontrollers-71),
[PlatformIO upload-esitoiminnot](https://docs.platformio.org/en/latest/scripting/actions.html).

Host-testit eivät avaa oikeaa COM-porttia eivätkä kirjoita laitteelle.
14 testiä läpäisi; v12:n molemmat DFU-ympäristöt kääntyivät onnistuneesti.
LATENCY Flash 427 908 B / SRAM 6 084 B; LIVE Flash 427 876 B / SRAM 6 084 B.

Näyttöympäristön oletustila on LIVE; `weact_f405` käynnistyy LATENCY-tilaan.
Molemmat tilanvalintakomennot
katkaisevat nykyisen toiston, nollaavat tilastot/jonon ja aloittavat valitun
soittokaavan alusta.
LATENCY-tilaan siirtyminen kalibroi A0:n uudelleen; älä lyö piezoa kalibroinnissa.
Muutoksen aikana tulevat reunat ohitetaan. LIVE-tilaan siirtyminen pysäyttää ADC:n,
joten soittotila ei tarvitse takaisinkytkentää eikä odota A0:n rauhoittumista.

### Viivemittaus

Vuorottelutilassa ensimmäinen hyväksytty isku soittaa kickin, toinen snaren jne. Varattuna ohitetut
reunat eivät vaihda seuraavaa samplea. Ohjelmallinen `t` vaihtaa samplea mutta
sen tulos jätetään piezotilastoista pois. Timeout vaihtaa järjestyksen normaalisti,
koska näyte käynnistettiin. Raportin `min/mean/max_us` kuuluu vain rivillä
nimettyyn sampleen, ja kickin/snaren laskurit ovat erilliset:

```text
PIEZO sample=kick1.wav threshold_latency_us=... piezo_count=1 sample_count=1 min/mean/max_us=...
READY next=snare1.wav
PIEZO sample=snare1.wav threshold_latency_us=... piezo_count=2 sample_count=1 min/mean/max_us=...
```

`piezo_count` on molempien yhteinen onnistuneiden mittausten määrä.
`sample_count` ja `sample_timeouts` ovat kyseisen samplen omat määrät.
Äänien erilainen atakki vaikuttaa ADC-kynnyksen ylitykseen, joten vertaile myös
näytteiden alkuja ennen johtopäätöksiä ohjelmistoviiveestä.

### Soittotila ilman testin odotusta

Lähetä `p` ja odota `MODE=LIVE`. Sen jälkeen ei odoteta READY-viestejä iskujen
välillä: jokainen nouseva DO-reuna jonottaa seuraavan äänen heti.
v15 suodattaa hyväksyttyä fyysistä iskua alle 15 ms seuraavat uudet reunat.
Ensimmäinen reuna käynnistää soiton ilman suodatusikkunan odotusta; yllä oleva
reunaloki auttaa tunnistamaan LM393:n ylimääräiset reunat ja liian pitkän jälkivärähtelyn.

Tämä versio on **viisiääninen**: kick, snare, hihat, ride ja crash luetaan
omista Flash-taulukoistaan omilla toistokohdillaan ja miksataan samaan
I2S/DMA-ulostuloon. Molemmissa DAC-kanavissa on sama mono-miksaus.
Uusi saman näytteen isku aloittaa vain sen alusta; muut hännät jatkuvat.
Yhtä näytettä kohden on yksi aktiivinen ääni. Uudelleenliipaisun katkosta
ei häivytetä, joten siitä voi kuulua napsahdus.

Miksaus on kaikkien viiden äänen summa / 5 käyttäen 32-bittistä välisummaa.
Kunkin äänen kerroin on aina **0,2 (-13,98 dB)** myös yksin soidessaan.
Taso on noin 8 dB hiljaisempi kuin v15:n kahden äänen miksauksessa.
Täystasoisten PCM16-näytteiden summa ei näin leikkaudu. Lähteitä ei muuteta.
Myös LATENCY-tilassa taso muuttuu, mutta ADC-kynnys pysyy ±80 countissa;
viivelukuja ei pidä verrata aiempiin huomioimatta tasoeroa.
Komppien tauot, ruudukot ja crash-laskenta on kuvattu [komppiohjeessa](GROOVES.md).

Normaalisti uusi ääni pääsee nykyisellä puskurilla ulos noin 0,67–1,33 ms:n
jonotusviiveellä, minkä lisäksi tulevat DAC:n viive ja näytteen oma atakki.
LIVE tarkoittaa testin keinotekoisen odotusajan poistamista, ei nollan mikrosekunnin
fysikaalista viivettä.

Kahdeksan tapahtuman jono säilyttää hyvin tiheiden reunojen järjestyksen.
DMA käsittelee yhden uuden liipaisun per 32-kehyksen puolipuskuri. Jonon täyttyessä
uusi reuna hylätään, eikä vuorottelu vaihdu hylätystä reunasta. Monitori tulostaa
enintään kerran sekunnissa `LIVE accepted/started/queue_overflow`, kun toistoja
on aloitettu. `active_voice_mask=1` tarkoittaa kickiä, `2` snarea, `3` molempia
ja `0` hiljaisuutta (tilanne tulostushetkellä). Jonotuspiikit voivat lisätä
viivettä; tämä tila ei raportoi ADC-viiveitä.

### LIVE suoraan käynnistyksessä

Jos haluat soittaa ilman USB-monitoria ja ADC-kalibrointia, lataa erillinen
käynnistysympäristö (sama koodi, eri oletustila):

```powershell
pio run -d Prototype_2_STM32F405/audio_latency -e weact_f405_live -t upload
```

Tämä käynnistyy LIVE-tilaan myös ilman COM-yhteyttä. Monitorin voi avata myöhemmin
ja siirtyä `m`:llä mittaukseen. `weact_f405`-ympäristö odottaa USB-yhteyttä
ja käynnistyy mittaustilaan.

Erillinen PlatformIO-projekti WeAct STM32F405RG:lle. Piezo tulee käyttäjän
3,3 V:lla toimivaksi testaaman LM393-moduulin kautta DO-tuloon. Tämä ohjelma
ei ota kantaa moduulin piezopuolen suojaukseen. Piezon raakajohtoa ei kytketä
WeActiin.

## Kytkentä (virrat pois kytkettäessä)

Irrota muut lisälaitteet testipinneistä. Käytä lyhyitä I2S-johtoja ja yhteistä
maata. WeAct saa virtansa USB:stä.

| Lähtö / moduuli | WeAct / kohde |
|---|---|
| LM393 VCC | WeAct 3V3 |
| LM393 GND | GND |
| LM393 DO | PA1 |
| PCM5102A SCK | GND (BCK-derived PLL; do not leave floating) |
| PCM5102A BCK | PB13 |
| PCM5102A LCK / LRCK | PB12 |
| PCM5102A DIN | PB15 |
| PCM5102A GND | GND |
| PCM5102A VIN | Moduulin vaatima syöttö; aiemmin käytetty 5 V vain jos juuri tämä moduuli hyväksyy sen |
| PCM5102A L OUT | Alla olevan sovitusverkon kautta PA0:aan |
| PCM5102A R OUT | Ei tarvita mittaukseen; sama monoääni myös oikealla |

DO:n oletus v9:stä alkaen on **lepotilassa LOW, liipaisu nousevalla reunalla**.
Käyttäjän lokissa DO pysyi levossa LOW-tilassa, joten kokeilemme HIGH-pulssia
aktiivisena signaalina. Varmista toiminta laitteella; jos moduulisi lepää HIGH-tilassa, muuta
`src/main.cpp`:n `activeLow = true` ja käännä uudelleen. Tämä muuttaa myös
reunan, sisäisen vedon ja uudelleenvirityksen lepotason. DO:n tulee pysyä
0–3,3 V:n alueella. Käynnistys tulostaa valitun reunan sekä odotetun ja havaitun lepotason.

DAC:n sirutason asetukset: FLT HIGH (low latency), DEMP LOW, XSMT HIGH
(unmute), FMT LOW (Philips I2S). Aiemman suunnitelman H1L/H2L/H3L/H4L-asetukset
olivat H/L/H/L; varmista omasta moduulista, että hyppylangat vastaavat näitä
signaaleja. Käytetään BCK:sta muodostettua sisäistä PLL-kelloa, ei MCLK-johtoa.
SCK:n tulee olla moduulin kytkennän mukaisesti maatasossa, ei kelluvana;
tarkista valmiin linkin/vastuksen olemassaolo. Älä yhdistä L- ja R-lähtöjä.
Tämän käyttäjän moduulissa SCK:n maadoitus palautti normaalin äänenvoimakkuuden.

## ADC-takaisinkytkentä: vaimennus ja biasointi

**DAC:n lähtöä ei kytketä suoraan PA0:aan.** Tee tämä verkko:

```text
PCM5102A L OUT ── 1 µF ── 22 kΩ ──┬── PA0 (ADC1_IN0)
                                  │
WeAct 3V3 ─────────────── 10 kΩ ────┤
                                  │
GND ──────────────────── 10 kΩ ────┘
```

1 µF voi olla bipolaarinen/kalvokondensaattori. Jos käytät elektrolyyttiä,
sen pluspuoli tulee kohti 22 kΩ:n vastusta / ADC:tä. Vastukset 1 %.
Älä laita suurta ohituskondensaattoria PA0-solmuun: se suodattaisi mitattavan
äänen pois. Lisää moduulien syöttöjen ohitukset niiden ohjeiden mukaisesti.

Verkko biasoi tulon noin 1,65 V:iin ja vaimentaa äänen noin 0,185-kertaiseksi.
PCM5102A:n nimellisellä 2,1 Vrms:n täystasolla PA0:n laskennallinen vaihtelu
on noin 1,10–2,20 V. Nämä ovat laskennallisia arvoja, eivät tämän moduulin mittauksia.

Tarkista ennen PA0:n yhdistämistä, että bias-solmu on levossa noin 1,65 V.
ADC:n käyttöalue on 0–VDDA (tässä noin 3,3 V); myös negatiivinen puolijakso
on pidettävä tällä alueella. Ohjelman bias-tarkistus ei korvaa oikeaa kytkentää.

## Käännös ja käyttö

Avaa **tämä audio_latency-kansio** VS Codessa PlatformIO-projektina.
Tai käytä repositorion juuresta:

```powershell
pio run -d Prototype_2_STM32F405/audio_latency
```

Siirry BOOT0 + RESET -menetelmällä DFU-tilaan ja lataa:

```powershell
pio run -d Prototype_2_STM32F405/audio_latency -t upload
```

Vapauta BOOT0, paina RESET ja avaa sovelluksen COM-portti:

```powershell
pio device list
pio device monitor -p COM7 -b 115200
```

Korvaa COM7 oikealla portilla. Ohjelma odottaa USB-monitorin DTR-yhteyttä
ennen laitteiden käynnistämistä. Älä lyö piezoa käynnistyksen kalibroinnin aikana.
Alussa näkyy ADC:n baseline/min/max: baselinen odotus noin 2048, rauhallinen
signaali. Versio v3 vertaa suurinta poikkeamaa keskiarvosta ±80 countin
liipaisukynnykseen. Alustus pysähtyy, jos poikkeama on vähintään 56 countia:
mittauskynnykseen jätetään yli 24 countin marginaali. Yli 20 countin poikkeama
tuottaa kohinavaroituksen. Näytteistetty kalibrointi ei takaa, ettei myöhemmin
esiinny suurempia häiriöitä tai vääriä tunnistuksia. Väärä bias pysäyttää myös
alustuksen erillisellä virheilmoituksella.
Kalibrointi tehdään erikseen käynnistetyillä
yksittäismuunnoksilla ja käynnistää jatkuvan ADC:n vasta niiden jälkeen.
Jos muunnos epäonnistuu, ohjelma tulostaa näyteindeksin, HAL-statuksen ja ADC:n
rekisterit. Lähetä nämä rivit vian selvitystä varten. Timeout ei yksin todista
väärää A0-kytkentää: väärä jännite tuottaa tavallisesti lukeman, ei timeoutia.

1. Odota `READY next=kick1.wav`-viesti. Lähetä `t`: DAC soittaa seuraavan näytteen ja
   paluusignaalista pitäisi tulla `SOFTWARE sample=... threshold_latency_us=...`.
2. Odota `READY`, sitten lyö piezoa. Onnistunut mittaus alkaa `PIEZO`-tekstillä.
3. Odota jokaisen testin jälkeen `READY` ennen seuraavaa iskua. Toiston ja
   asettumisen vuoksi iskujen väli on vähintään noin 3 sekuntia.
4. Kerää vähintään 100 iskua, kirjaa min/mean/max ja timeoutit sekä DMA-virheet.
   Ohjelmalliset testit eivät kerrytä piezomittausten tilastoja, mutta vaihtavat samplea.
   Reset ja tilanvalinta nollaavat tilastot. Nämä odotukset koskevat LATENCY-tilaa.

Kuunteluun käytä erillistä sopivaa linjatuloa/vahvistinta maltillisella
voimakkuudella. DAC:n lähtö ei ole kaiutinlähtö.

`TIMEOUT` tarkoittaa, ettei ADC ylittänyt kynnystä 100 ms:n aikana.
Tarkista ensin `t`-testi, DAC:n syöttö/mute/formaatti, I2S-johdot ja L-lähdön
takaisinkytkentä. Jos ohjelmallinen testi toimii mutta piezo ei, tarkista DO:n
polaarisuus, säätöpotentiometri ja PA1. `ignored_edges` sisältää ne DO-reunat,
jotka ohitettiin testin ollessa varattu; se ei ole laskuri kaikille piezoiskuille.
DMA error tai pysähtyneet callbackit aiheuttavat FATAL-tilan ja vaativat resetin.

### v4: paluusignaalin diagnostiikka

Liian suuri alkukohina estää edelleen viivemittauksen, mutta v4 siirtyy
`FEEDBACK DIAGNOSTICS` -tilaan pysyvän FATAL-silmukan sijaan. Tilaan pääsee
myös normaalista READY-tilasta komennolla `d`. Poistu resetillä.

- `d`: 4096 ADC-yksittäismuunnosta, tuloste `IDLE`.
- `t`: käynnistää nykyisen ääninäytteen ja mittaa sen aikana (`TONE`), odottaa näytteen
  loppumista ja asettumista sekä mittaa uudelleen (`AFTER`).

Tulosteessa ovat keskiarvo, min/max, vaihteluväli ja keskiarvon ympärille
laskettu RMS ADC-counteina. Capture_us kertoo näytteiden keruun keston.
Keruu on ohjelmallisesti ajoitettu, eikä se ole oskilloskooppi tai spektrimittaus.
Diagnostiikassa DO-liipaisu ja viivetilastot ovat pois käytöstä. Toistokomento
ei edellytä kohinarajan ohittamista viivemittauksessa.

Jos kondensaattorin DAC-pään yhdistäminen AGND:hen rauhoittaa tulon, mutta
L OUT -kytkentä aiheuttaa suuren vaihtelun, ota näillä komennoilla IDLE/TONE/AFTER
vertailu L OUT -kytkennällä. Vaihda kytkentä vain virrat katkaistuna.
Lähdön 0 V:n DC-lukema ei yksin kerro vaihtojännitteisestä häiriöstä.

### v5: watchdogin itsetesti ja timeoutin ADC-alue

Kalibroinnin jälkeen ohjelma asettaa hetkeksi watchdogin ylärajaksi nollan.
Biasoidun A0-tulon pitää silloin aiheuttaa ADC-keskeytys ilman DAC:n ääntä.
`PASS ADC watchdog IRQ self-test` varmistaa tämän keskeytyspolun; sen jälkeen
oikeat baseline ±80 -rajat palautetaan. Itsetesti ei varmista audiopaluukytkentää.

Pääsilmukka kuluttaa jatkuvan ADC:n tuloksia myös napautusten välillä ja kuittaa
overrun-lipun. Overrun-laskuri kertoo lukematta korvautuneista tuloksista, ei
I2S:n underruneista. Tarkoitus ei ole tallentaa kaikkia ADC-näytteitä; varsinainen
onset käyttää edelleen laitteiston watchdog-keskeytystä.

Timeoutin `ADC observed samples/min/max` kertoo pääsilmukan havaitseman alueen
100 ms:n odotuksessa. Raportti sisältää myös watchdogin rajat, SR/CR1/CR2-rekisterit
ja keskeytyslaskurin. Näin signaalin puuttuminen voidaan erottaa watchdogin viasta.

### v6: jatkuvan ADC:n DMA-siirto

v5:n laitelokissa näkyi `observed samples=0`, yksi aiempi overrun ja muuten
käynnissä olevaksi määritelty ADC. Pelkkä pääsilmukan lukeminen ei varmistanut
jatkuvien muunnosten etenemistä. v6 käyttää ADC1:n DMA2 Stream0 Channel0
-siirtoa 256 näytteen SRAM-rengaspuskuriin jatkuvalla DMA-pyynnöllä. ADC:n
tulosrekisteriä ei enää lueta pääsilmukasta DMA-siirron kanssa kilpaillen.

Käynnistyksessä pitää näkyä `PASS ADC circular DMA started` ja watchdogin
itsetestin PASS. ADC:n DMA/overrun-virhe tai pysähtyminen estää mittauksen.
Timeout-raportti sisältää myös DMA:n remaining/blocks/errors-arvot. Min/max
ovat pääsilmukan poimimista tuoreista puskurinäytteistä, eivät kaikkien
muunnosten kattava tallenne. Watchdog tarkkailee silti muunnoksia laitteistossa.
`d`-diagnostiikka pysäyttää ADC-DMA:n ja käyttää aiempia yksittäismuunnoksia.

v6 käännetty onnistuneesti: Flash 231,968 B, SRAM 5,960 B. Laitteella
varmennetaan seuraavaksi DMA:n eteneminen ja liipaisun aikainen tunnistus.

### v7: DMA-valvonnan ensimmäinen aikaväli

v6 vertasi ensimmäisellä pääsilmukan kierroksella DMA-lohkolaskuria nollaan,
koska käynnistyksen odotuksissa oli jo kulunut yli sekunti. ADC-DMA oli kuitenkin
käynnistetty vasta hetkeä aiemmin eikä välttämättä ehtinyt ensimmäiseen
puolipuskurikeskeytykseen. Tämä saattoi tuottaa virheellisen `DMA stopped` -tilan.
v7 ottaa aluksi laskurien ja ajan lähtöarvot ja tarkistaa edistymisen vasta
kokonaisen sekunnin jälkeen. Todellinen pysähtyminen tulostaa myös ADC/DMA-rekisterit.
Käännös onnistui; toiminta varmennetaan kortilla. Kytkentä pysyy samana.

### v8: uudelleenvirityksen diagnostiikka

READY edellyttää mittauksen jälkeen vähintään 3 sekunnin odotusta, DO:n
lepotasoa (v8:ssa oletuksena HIGH), A0:n palaamista baseline ±40 countin sisään sekä
näytteen loppumista. v8 tulostaa kerran sekunnissa `WAIT_REARM` ja ehdot, jos
jokin niistä estää virityksen odotusajan jälkeen. Jos DO pysyy LOW-tilassa,
selvitä moduulin lepotila ja potentiometrin säätö; tämä ei yksin todista, että
ohjelman liipaisupolaarisuus pitäisi vaihtaa. Tulosteet eivät muuta viiveen
aikaleimoja tai poista lepotason ehtoa.

### v9: käyttäjän DO-lepotason mukainen polaarisuus

v8:n loki osoitti DO:n pysyvän LOW-tilassa, kun kaikki muut viritysehdot
täyttyivät. Seuraava napautus vapautti virityksen ja saattoi liipaista saman
napautuksen paluureunalla. v9 vaihtaa oletukseksi `activeLow=false`: RISING
liipaisee, LOW sallii uudelleenvirityksen. Tavoite on yksi mittaus napautusta
kohti ja automaattinen READY noin 3 sekunnin jälkeen. Tämä varmennetaan laitteella.
Aiemmat FALLING-reunasta mitatut viiveet eivät välttämättä ala pulssin alusta;
kerää RISING-asetuksella uusi mittaussarja vertailua varten.

## Mitä aika tarkoittaa

Alku on PA1:n EXTI-keskeytyksessä luettu CPU:n DWT-aika. Loppu on PA0:n
ADC analog watchdog -keskeytyksessä luettu DWT-aika. ADC muuntaa jatkuvasti
12 bitin tarkkuudella: 21 MHz ADC-kello, 56 syklin näytteenotto + 12 sykliä
muunnosta, nimellisesti noin 3,24 µs/muunnos. Kynnys on baselinesta ±80 countia,
noin ±64 mV. Molemmat aikaleimat ovat **keskeytysohjelman aikaleimoja**, eivät
laitteistossa reunan hetkellä kaapattuja aikoja.

Raportoitu aika sisältää ohjelman jonotuksen, I2S/DMA:n, DAC:n suodatuksen ja
analogisen asettumisen sekä paluusovitusverkon ja kynnyksen tunnistusviiveen.
Se ei sisällä piezon/LM393:n viivettä ennen DO-reunaa. Näytteen oma nousu
kynnystasoon lisää myös aikaa; kickin tulokset eivät siksi ole suoraan samat
kuin aiemman 1 kHz:n sinin. Luku ei ole ensimmäisen I2S-bitin tai ensimmäisen
äärettömän pienen analogisen muutoksen ajankohta. Keskeytysviiveet, ADC:n
näytteenotto ja kohina aiheuttavat epävarmuutta. Desimaalit ovat esitysmuoto,
eivät lupaus sadasosamikrosekunnin tarkkuudesta. Vahvista tulos myöhemmin
oskilloskoopilla vertaamalla DO:ta ja DAC:n analogiulostuloa samalla kynnyskriteerillä.

I2S toimii jatkuvasti 48 kHz:llä, 16-bitin data 32-bitin kanavasloteissa:
LRCK 48 kHz, BCK 3,072 MHz. PLLI2S N=384/R=5 ja jakaja 25 muodostavat tämän
8 MHz:n HSE-kiteestä nimellisesti tarkasti. DMA-rengas on 64 stereokehystä,
kaksi 32-kehyksen puoliskoa. Vapautunut puolisko täytetään seuraavaa kierrosta
varten; tämä lisää noin 0,67–1,33 ms:n jonotusta liipaisun vaiheesta riippuen.
Ohjelma ei käynnistä I2S:ää tai DAC-mutea uudelleen jokaiselle iskulle.
DAC:n oma hiljaisuuden tunnistus voi silti vaikuttaa ensimmäisen äänen nousuun.

## Näyte ja varmennus

Nykyiset lähteet ovat repositorion `audiofiles/`-kansion kick1, snare1,
hihat1, ride1 ja crash1 WAV-tiedostot. Kaikki ovat mono PCM16 / 48 000 Hz.
Hihat on 24 000 kehystä (0,5 s), muut 96 000 kehystä (2 s). Lähteitä ei muokata, trimmata eikä normalisoida buildissä.
PCM-data säilyy näissä 48 kHz:n tiedostoissa bittitarkasti. SHA256:

- kick1: `bd7de9263e25f9fda5a8658ea7a0ad7b0e43d9dc412d2a8f0d1522446da3f7bf`
- snare1: `008a5dd898eff71c99a1f39115a07289795c8a71b53fd6094bbb4b031350395e`

Tiedostojen mitatut digitaaliset huiput ovat noin -0,235 ja -0,352 dBFS;
ohjelma käyttää näitä tasoja sellaisinaan.

`scripts/sample.py` muuntaa 44,1 kHz:n näytteen 48 kHz:iin 64-tappisella
Blackman-ikkunoidulla sinc-interpolaatiolla (160 vaihetta). Jos interpolaatio
ylittää PCM16-alueen, koko näytteelle käytetään yhtenäistä vaimennusta
leikkautumisen välttämiseksi. Nykyisissä 48 kHz:n näytteissä kerroin on 1,0.
48 kHz:n mono PCM16 hyväksytään suoraan. Tyhjät näytteet, väärä formaatti
tai yhteensä yli 900 000 tavun PCM-data hylätään selvällä virheellä.
Näytteiden pituudet voivat erota. Python-lisäpaketteja ei tarvita.

Build tuottaa `.pio/build/<ympäristö>/generated/`-kansioon kaikkien viiden
48 kHz WAV-kopiot ja `sample.h`-taulukot: yhteensä 408 000 kehystä /
816 000 tavua PCM-dataa. Taulukot linkitetään sisäiseen Flashiin, ei koko RAM-muistiin. WAV-otsaketta ei
lähetetä DAC:lle. DMA käyttää tavallisen SRAM:n pientä stereopuskuria.
Näytteen nimi, pituus, muunnoskerroin ja lähteen hash näkyvät käynnistyksessä.

Aiempi `assets/sine_1k_48k_mono.wav` on säilytetty vertailuäänitiedostona;
sitä ei enää generoida eikä linkitetä nykyiseen ohjelmaan. Diagnostiikan
`TONE`-otsake tarkoittaa nyt valitun näytteen toiston aikaista mittausta.

v11-käännökset onnistuivat 2026-11-08 molemmille käynnistystiloille:
LATENCY Flash 426 656 B / SRAM 6 084 B; LIVE Flash 426 624 B / SRAM 6 084 B.
Viisi host-testiä läpäisi: molempien lähteiden ja Flashiin menevien PCM-taulukoiden
bittitarkka vastaavuus, stereon/virheellisen pituuden/taajuuden hylkäys ja
44,1→48 kHz:n muunnoksen sävelkorkeus/aikaskaala.

```powershell
python -m unittest discover -s Prototype_2_STM32F405/audio_latency/tests -v
```

Laitteella tarkistetaan seuraavaksi:

1. LATENCY: vähintään 10 iskua READY-välillä; kick/snare vuorottelevat,
   kummankin oma laskuri kasvaa, timeout/DMA-virheitä ei tule.
2. `p`: soita useita iskuja alle kahden sekunnin välein. Äänen tulee vaihtua
   jokaisesta hyväksytystä DO-reunasta eikä odottaa READYä tai näytteen loppua.
3. `m`: nykyinen ääni loppuu, kalibrointi suoritetaan, järjestys alkaa kickistä
   ja kummankin näytteen mittauslaskurit ovat nollattu.
4. LIVE-käynnistysympäristö: reset ilman COM-monitoria; piezo soittaa vuorotellen.
   Mode-siirtymät ja nopea uudelleenliipaisu vaativat tämän fyysisen varmennuksen.

### v13:n varmennus

Molemmat ympäristöt kääntyivät onnistuneesti: LATENCY Flash 428 132 B,
LIVE Flash 428 100 B; SRAM 6 100 B kummassakin. Kaikki 15 host-testiä läpäisi.
`test_voice_mixer.cpp` suorittaa varsinaisen firmware-mikserin testit C++14:n
vakioevaluoinnilla ARM-kääntäjässä: toisen äänen aloitus ja loppuminen eivät
katkaise toista, vain valittu ääni alkaa uudelleen, äänten summa ei ylivuoda,
ja lopetettu ääni ei lue taulukon lopun yli. `test_mixer.py` sisällyttää tämän
normaaliin unittest-ajoon. Testit eivät avaa laitetta tai flashaa firmwarea.

Laitteella varmennettava kuuntelu: valitse `p` ja napauta kick → snare → kick
noin 200–400 ms:n välein. Snaren tulee soida ensimmäisen kickin päälle ja
jatkua seuraavan kickin alkaessa. Tarkista molemmilla äänillä ja toista myös
`t`-komennolla, jotta mahdolliset LM393:n ylimääräiset reunat voidaan erottaa
toisto-ongelmasta. Tämä kuuntelu ja prosessorin ajoitus oikealla kortilla ovat
vielä tekemättä; käännös ja mixeritestit eivät yksin varmista I2S:n ajoitusta.

Lähteet:

- [TI PCM5102A](https://www.ti.com/lit/ds/symlink/pcm5102a.pdf): I2S, lähtötaso, FLT ja kellotus.
- [ST STM32F405/407](https://www.st.com/resource/en/datasheet/stm32f405rg.pdf): sähköiset rajat ja oheislaitteet.
- [ST RM0090](https://www.st.com/resource/en/reference_manual/rm0090-stm32f405415-stm32f407417-stm32f427437-and-stm32f429439-advanced-armbased-32bit-mcus-stmicroelectronics.pdf): I2S, DMA1 Stream4 Channel0 SPI2_TX, ADC watchdog.

Työkalut: PlatformIO Core 6.2.0, ST STM32 20.0.0,
Arduino STM32 3.0.0, GCC 12.3.1. Aiempi kick-only-viivemittaus toimi käyttäjän
kortilla; v11:n vuorottelu ja tilanvaihdot odottavat laitevarmennusta.
