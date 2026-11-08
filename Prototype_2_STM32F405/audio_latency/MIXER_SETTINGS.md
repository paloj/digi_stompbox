# Mixer ja pysyvät asetukset / v26

## Volume

Päävalikko → **Mixer** → Kick, Snare, Hihat, Ride, Crash, Count-in tai Master.
Valitse säädin PSH/CON:lla, säädä encoderilla, palaa PSH/CON:lla tai BACKilla.
Arvot ovat **0–100 %**, oletus jokaiselle **100 %**. Nolla mykistää, 100 %
vastaa v23:n tasoa. Vahvistusta yli alkuperäisen tason ei tehdä.

Muutos kuuluu heti soivaan ääneen. Valikon selaaminen tai volumen säätö ei
pysäytä komppia, nollaa laskureita tai aloita samplea uudelleen. Gain muuttuu
lineaarisesti **480 audiokehyksen eli 10 ms:n** aikana; myös uuden suunnan
voi valita kesken rampin. 50 % tarkoittaa puolta amplitudia (noin −6 dB).

- Kick, Snare, Hihat, Ride ja Crash vaimentavat kyseistä kompin ääntä.
- **Count-in** ohjaa alkulaskennan hihatia erillään kompin Hihat-arvosta.
  Hihat 0 % ei mykistä Count-in 100 %:n laskentaa. Käytössä on edelleen yksi
  hihat-toistoääni, joten saman hihatin uusi liipaisu aloittaa sen alusta.
- **Master** vaimentaa koko summaa, myös count-iniä ja loppucrashia.
- Crash every ja Crash on stop käyttävät kumpikin Crash-volumea.

Nykyinen summa / 5 -vaimennus säilyy. Kaikki kanavat ja Master voivat olla
100 % ilman digitaalista leikkausta myös viidellä täystasoisella samplella.
Mono-tilassa L/R sisältävät saman miksauksen. Stereo-tilassa kanavat
muodostetaan pan-asetuksista. WAV-tiedostot säilyvät muuttumattomina.
LATENCY-tilassa gain vaikuttaa ADC-kynnyksen ylityshetkeen; täysin mykistetty
ääni ei voi tuottaa mitattavaa onsetia. Vertaa viiveitä samoilla volumeilla.

## Output mode ja pan / v25

Päävalikko → **Output mode → Mono / Stereo**. Oletus on **Mono**.
Valinta kuuluu heti eikä pysäytä komppia. Mono lähettää saman miksauksen
molempiin DAC-kanaviin. Stereo sijoittaa nykyiset monoääniset samplet L/R-
kanaviin alla olevien pan-asetusten mukaan; stereolähde-WAVien tuontia ei muutettu.
I2S:n 48 kHz:n stereoformaatti ja PCM5102A:n kytkentä säilyvät ennallaan.

Mixerin seitsemän volumen jälkeen tulevat kuusi pan-säädintä:
**Kick pan, Snare pan, Hihat pan, Ride pan, Crash pan, Count-in pan**.
Master on edelleen yhteinen volume eikä sillä ole omaa panorointia.
Valitse pan-säädin PSH/CON:lla, muuta encoderilla ja palaa PSH/CON:lla tai BACKilla.

- **L100**: vain vasen kanava.
- **Center**: sama ääni molemmissa kanavissa, nykyinen taso säilyy.
- **R100**: vain oikea kanava.
- Väliarvot vaimentavat vastakkaista kanavaa lineaarisesti, esimerkiksi
  R50 = vasen 50 %, oikea 100 %. Puolia ei vahvisteta.

Kaikki panit ovat oletuksena keskellä. Myös Stereo kuulostaa silloin
keskeltä, kunnes panorointeja säädetään. Mono ohittaa panit mutta säilyttää
niiden arvot myöhempää Stereo-valintaa varten. Pan ja Mono/Stereo-vaihto
pehmennetään 10 ms:n aikana, myös jo soiville hännille. Sampleja ei aloiteta
uudelleen eikä nuottijonoa tai tahtilaskuria tyhjennetä.

Count-in käyttää omaa panorointiaan kompin Hihat-panista riippumatta.
Crash every ja Crash on stop käyttävät kumpikin Crash-pania. Master vaikuttaa
molempiin kanaviin. Summa / 5 -headroom säilyy kummassakin kanavassa.
LATENCY-mittauksessa suositus on Mono: jos sample panoroidaan pois siitä
DAC-kanavasta, johon ADC-palaute on kytketty, onsetia ei voi mitata siitä.

## Info / v25

Päävalikko → **Info**. Selaa rivejä encoderilla, BACK palaa päävalikkoon.
Infoa voi selata soiton aikana. Rivin vahvistus ei muuta asetuksia.

- **FW:** projektin firmwareversio v26, sama version lähde kuin USB-bannerissa.
- **SW:** STM32duino-core-versio luetaan käännöksen omista versionumeroista
  (tässä 3.0.0).
- Platform STM32 20.0.0 ja U8g2 2.36.18: projektissa lukitut versiot.
- WeAct STM32F405RG, PCM5102A I2S, LM393 DO, OLED cfg SH1106 ja EC11 + keys.
- Audio 48 kHz PCM16, viisi monoäänistä samplea ja asetusten kirjoitusformaatti v2 / 64 B.

Moduulirivit kuvaavat käytettyä/koodiin määritettyä kokoonpanoa. Esimerkiksi
OLEDin SH1106 on ajuriasetus, ei I2C-osoitteesta luettu piirimallin tunnistus.
Erillistä fyysisen moduulilevyn revisiota ei päätellä ohjelmallisesti.

## Tallennus ja palautus

Kaikki käyttäjän soittoasetukset tallennetaan:

- Play mode ja LIVE/LATENCY.
- Groove, Hihat/Ride ja Crash every.
- Foot mode, Foot rate, viimeisin asetettu/opittu BPM.
- Crash on stop, Auto stop delay, Start counter ja Count-in beats.
- Tempo indicator ja Home BACK.
- Viisi samplevolumea, Count-in-volume ja Master-volume.
- Output mode sekä viisi samplepania ja erillinen Count-in-pan.

Tallennus on automaattinen, kun asetukset ovat olleet muuttumatta vähintään
2 s ja soitto on pysähtynyt: ei soivia sampleja, jonoa, onset-mittausta,
käynnissä olevaa komppia, Tap tempo -opetusta tai Tempo resetin jälkeistä
tempon hakua. Myös viimeisistä fyysisistä reunoista odotetaan vähintään 2 s.
Jo tallennettua samaa sisältöä ei kirjoiteta uudelleen.

**Save settings** päävalikossa pysäyttää soiton ja tallentaa heti. Käytä tätä
ennen virtojen katkaisua, jos muutit asetuksia automaattisen soiton aikana
tai olet parhaillaan LEARN TEMPO -tilassa. Save settings nollaa tahdin ja
lopettaa tämänhetkisen opetuksen; seuraava aloitus on tahdin ykköseltä.
Pysäytyksestä ei soiteta loppucrashia asetuksia tallennettaessa.

Oikeassa yläreunassa, tempoindikaattorin vieressä:

- **`*`** = muutoksia on vielä tallentamatta. Soiton aikana tämä on normaalia.
- **`!`** = tallennus epäonnistui. Asetukset ovat RAM:ssa ja kirjoitusta
  yritetään uudelleen pysähdyksissä aikaisintaan 5 s kuluttua.
- Ei merkkiä = nykyiset asetukset vastaavat pysyvää tallennetta.

Monitori tulostaa `SETTINGS SAVED`, `SETTINGS RESTORED` tai
`SETTINGS DEFAULTS`. Käynnistys palauttaa tallennetut asetukset ennen audion
aloitusta. Komppi jää odottamaan polkaisua; virtojen kytkeminen ei käynnistä
automaattista soittoa itsestään. Näyttöversio ei v26:ssa odota USB-monitoria edes tallennetussa
LATENCY-tilassa. Näyttöä käyttämätön LATENCY-ympäristö odottaa monitoria
kuten aiemmin. OLED alustetaan ennen kalibrointia. Ensimmäinen käynnistys ilman kelvollista
tallennetta käyttää aiempia oletuksia ja volumeissa 100 %:a.

Soittotilanne ei ole asetus: keskeneräinen laskenta, tahdin vaihe, jonot,
soivat äänet, tilastot, reunaloki ja BACKin kertaluonteinen Next count-in
-poikkeus eivät palaudu. BACK-pikavalinta ei muuta valikon tallennettavaa
Start counter -oletusta.

## Tilankäyttö

Asetuspaketin hyötykuorma on **32 tavua**, mukana varaa laajennuksille.
Yksi versioitu tallenne on **64 tavua**: tunniste, versio, järjestysnumero,
payload, CRC32 ja viimeiseksi ohjelmoitava commit-sana. Tallennus ei käytä
JSON:ia, merkkijonoja tai tiedostojärjestelmää. v25:n Output mode ja kuusi
pan-arvoa käyttävät seitsemän aiemmin varattua tavua: tallenne on yhä 64 B.
Formaatti v2 lukee myös v24:n v1-tallenteet, säilyttää kaikki vanhat asetukset
ja käyttää uusille kentille Mono / Center -oletuksia. Seuraava tallennus
kirjoitetaan v2:na; sektorin tyhjennystä ei tarvita päivityksen yhteydessä.

STM32F405RG:n Flashin loppusektori **11**, osoite **0x080E0000–0x080FFFFF**,
on fyysiseltä pyyhintäkooltaan 128 KiB. Sen sisällä ei voi pyyhkiä vain yhtä
64 tavun asetusta. Se varataan siksi erilleen firmwaresta; tämä ei tarkoita,
että asetusten sisältö olisi 128 KiB. Sektoriin lisätään **2 048 tallennetta**
peräkkäin ennen sektorin uudelleenpyyhintää. Rakenne ja pyyhintärajat on
varmistettu [ST:n RM0090-ohjekirjasta](https://www.st.com/resource/en/reference_manual/rm0090-stm32f4xx-reference-manual-stmicroelectronics.pdf)
ja käytössä olevan STM32 HALin lähdekoodista.

`board_upload.maximum_size = 917504` rajoittaa ohjelman **896 KiB:iin**.
STM32duinon linkkeri käyttää samaa rajaa `LD_MAX_SIZE`:lle, joten ohjelma
ja samplet eivät voi linkittyä asetussektorille. Tavallinen nykyinen
DFU-upload ohjelmoi vain firmwarekuvan kattamat sektorit; mass erase tai
vanhempi firmware, joka käyttää loppusektoria, voi poistaa asetukset.

Tavallinen keskeytynyt tallennuksen lisäys jättää aiemman sitoutuneen
tallenteen voimaan; vaillinainen tai CRC-virheinen tallenne ohitetaan.
Täyden sektorin uudelleenpyyhinnässä on tämän **yhden sektorin** toteutuksen
rajoitus: jos virta katkeaa pyyhinnän ja uuden tallenteen valmistumisen
välissä, asetukset voivat palautua oletuksiin. Täysin katkoksia sietävä
sektorinvaihto tarvitsisi toisen itsenäisen sektorin tai ulkoisen EEPROM/FRAMin.
Flash-kirjoitus tehdään vain hiljaisena, koska F405:n saman Flash-pankin
ohjelmointi voi pysäyttää koodin suorittamisen hetkeksi.

## Varmennus

22 host-testiä läpäisi (mukana OLEDin viivästetty ACK ja puuttuva näyttö). Volumetestit suorittavat oikean mikserikoodin
constexpr-testeinä: 100 %:n entinen tulos, yksittäisten äänten vaimennus,
Count-in/Hihat-erottelu, Master, rampin kesto ja suunnanvaihto sekä
PCM16-rajoissa pysyminen. v25 testaa myös kovat L/R-panoinnit, Monon
yhtäläiset kanavat, Stereo-summan rajat, Count-inin oman panin ja elävän
pan-/tilavaihdon 10 ms rampin. Tallennustestit käyttävät samaa journalikoodia
kuin laite: asetusten round-trip, CRC/versio/rajat, kirjoituksen keskeytys
jokaisessa 16 sanan vaiheessa, uudelleenkäynnistys, sektorin täyttyminen ja
pyyhinnän epäonnistuminen sekä v1 → v2 -siirtymän ja pan/Output mode -rajojen tarkistukset.

Kaikki kolme ympäristöä kääntyivät. Panel: Flash 902 716 B / 917 504 B
(98,4 % ohjelmalle varatusta alueesta), SRAM 8 788 B. Linkitettyjen Flashiin ladattavien
osioiden loppu tarkistetaan erikseen asetussektorin alapuolelle.
Fyysisen Flash-kirjoituksen, USB:n, kuuntelun ja virrankatkaisun testit
tarvitaan vielä oikealla kortilla.

Laitetesti:

1. Soita komppia ja säädä Mixer → Kick 100 → 50 → 0 sekä takaisin. Snaren,
   symbaalien ja laskurin pitää jatkua; 0 % ei saa vahvistaa tai leikata ääntä.
2. Hihat 0, Count-in 100: reset ja laskenta kuuluu silti. Master 0 mykistää
   myös laskennan. Palauta Master ennen seuraavaa testiä.
3. Muuta komppia, foot ratea, BPM:ää, näyttö- ja BACK-asetuksia sekä volumeja.
   Save settings → varmista `SETTINGS SAVED` ja `*`-merkin katoaminen.
4. Katkaise virta ja kytke takaisin: samat asetukset ja volumet palautuvat,
   mutta komppi odottaa polkaisua. Tarkista myös asetettu LATENCY/LIVE.
5. Muuta volumea soiton aikana: `*` jää näkyviin. Pysäytä soitto ja odota
   häntien loppumista sekä tallennusta. Uudelleenkäynnistys palauttaa arvon.
6. Tee BACKin Next count-in -pikavalinta, tallenna ja käynnistä uudelleen:
   valikon oletuksen pitää säilyä, kertaluonteista poikkeusta ei palauteta.

7. Output mode Stereo: Kick pan L100, Snare pan R100. Varmista kuuntelemalla,
   että kanavat erottuvat. Säädä panit soiton aikana; häntien ja tahdin pitää jatkua.
8. Output mode Mono: molemmista kanavista pitää kuulua sama miksaus myös
   edellisillä pan-arvoilla. Palaa Stereoon: arvot ovat säilyneet.
9. Aseta Hihat L100 ja Count-in R100: laskenta kuuluu oikealta, kompin hihat
   vasemmalta. Save settings ja virrankatkaisu: Output mode ja panit palautuvat.
10. Info: varmista v26, core 3.0.0 ja moduulirivien näkyminen 5 rivin näkymässä.
    Selaaminen tai rivin painaminen ei saa pysäyttää soittoa.
