# Jalalla ohjattava komppi / v25

**v24:** [Mixer ja asetusten pysyvä tallennus](MIXER_SETTINGS.md). Tallennetut
käyttäjäasetukset palautuvat käynnistyksessä; keskeneräinen soittotilanne ei palaudu.

Valitse päävalikosta **Groove**, sitten **Foot mode**, **Foot rate** ja
tarvittaessa **BPM** tai **Tap tempo**. Koko komppi, myös kick ja snare,
voi soida automaattisesti. Polkaisu ei silloin tarkoita yhtä rumpuääntä.
Pinnit, viisi samplea, hihat/ride-valinta ja miksaustaso säilyvät v16:sta.

## Neljä ohjaustilaa

| Foot mode | Polkaisu | Kun polkeminen loppuu |
|---|---|---|
| Manual step | Yksi komppiaskeleen aloitus kuten v16:ssa | Ei uusia ääniä |
| Foot follow | Ensimmäinen aloittaa tahdin, seuraavat tarkentavat tempoa | Pysähtyy, kun viimeisestä polkaisusta kuluu 2,5 odotettua polkaisuväliä |
| Auto continue | Aloittaa ja tarkentaa tempoa; pysäytyksen ollessa viritetty polkaisu pysäyttää | Komppi jatkaa opitulla tempolla |
| Loop start/stop | Vuorotellen käynnistys ja pysäytys | Komppi jatkaa asetetulla BPM:llä |

Pysäytys estää uusien nuottien aloituksen heti audiokeskeytyksessä. Aloitetut
samplet saavat soida loppuun. Uudelleenkäynnistys alkaa aina tahdin
ensimmäisestä askeleesta ja nollaa crash-laskennan.

Foot follow ja Auto continue aloittavat heti muistissa olevalla BPM:llä.
Toinen kelvollinen polkaisu antaa ensimmäisen tempoarvion. Tavalliset välit
suodatetaan kolmen välin mediaanilla ja tasoitetaan. v18 tunnistaa selvän
(vähintään 10 %) temponmuutoksen kahdesta peräkkäisestä uudesta välistä,
kun ne ovat keskenään enintään 12,5 % erossa ja molemmat nykyistä tempoa
hitaampia tai nopeampia. Tällöin tempo vaihdetaan niiden keskiarvoon heti.
Esimerkiksi 200 → 120 BPM asettuu kahdessa uudessa polkaisuvälissä.
Yksittäinen puuttuva tai ylimääräinen polkaisu ei vahvista uutta tempoa. Tahdin askellaskuria ei
nollata kesken soiton tempoa korjattaessa. Jos haluat oikean tempon jo
ensimmäisestä tahdista lähtien, aseta BPM, käytä ensin Tap tempoa tai
nollaa vanha tempo kotinäytön BACK-painikkeella alla kuvatusti.
Foot follow odottaa nyt 2,5 polkaisuväliä ennen pysäytystä, jotta hitaampi
polkaisu ehtii perille. Tätä suurempi kertahidastus voi edelleen pysäyttää
Follow-tilan; seuraava polkaisu aloittaa silloin tahdin alusta.

Auto continue virittää pysäytyksen **Auto stop delay** -valinnan mukaisesti
(**1–10 sekuntia**, oletus 4 s) viimeisestä
hyväksytystä ohjauspolkaisusta: kotinäytössä lukee **TAP TO STOP**.
Seuraava polkaisu pysäyttää; sitä seuraava käynnistää tahdin alusta.
Ennen viritystä polkaisut päivittävät tempoa. Erittäin hitaalla Foot rate
-asetuksella viritysaika on vähintään 2,5 odotettua polkaisuväliä. Esimerkiksi
1/1 ja 20 BPM: polkaisuväli 12 s, viritysaika 30 s. Näin normaali polkaisu
ei tulkinnu stopiksi vain pitkän nuottiarvon vuoksi.

## Foot rate ja BPM

| Foot rate | Yksi polkaisu | Polkaisuväli 120 BPM:llä |
|---|---|---|
| 1/8 | Kahdeksasosa | 0,25 s |
| 1/4 | Neljäsosa, suositus alkuun | 0,5 s |
| 1/2 | Puolinuotti | 1 s |
| 1/1 | Kokonuotti eli neljä neljäsosaa | 2 s |

BPM tarkoittaa aina **neljäsosia minuutissa**, alue **20–300**, oletus 120.
Foot rate vaikuttaa Follow- ja Continue-tilan tempoarvioon. Manual step
etenee edelleen yhden askeleen polkaisusta; Loop start/stop käyttää BPM:ää
ilman polkaisuvälien mittausta.

Rock: 1/4 ja 120 BPM → jalka polkee puolen sekunnin välein, hihat soi
neljäsosasekunnin välein ja kick/snare seuraavat valittua komppia.
Funkin kuudestoistaosat ja Shufflen triolit ajastuvat samalla periaatteella.
6/8 Ballad ja 3/4 Waltz kestävät kolme neljäsosaa; 1/1 on silti neljä
neljäsosaa, joten se ei tarkoita näissä yhtä tahtia.

## Tap tempo

1. Avaa **Tap tempo**. Soitto pysähtyy, näytteet eivät laukea opetuksessa.
2. Polje piezoa tasaisina **neljäsosina**, esimerkiksi 4–8 kertaa.
   Näytössä päivittyvät BPM ja kelvollisten välien määrä (`gaps`).
3. **PSH**, **CON** tai **BACK** tallentaa opitun BPM:n ja palaa kotiin.
4. Seuraava polkaisu käynnistää valitun Foot mode -tilan tahdin alusta.

Tap tempo käyttää aina neljäsosapolkaisuja Foot rate -asetuksesta riippumatta.
Yksi polkaisu ei vielä muuta BPM:ää. Alueen 20–300 ulkopuolinen väli hylätään.
Opittu BPM päivittyy ensin RAM:iin. Pysyvä tallennus tapahtuu
pysähdyksissä tai Save settings -valinnalla; katso v24:n tallennusohje.

## Valikko ja oletukset

Päävalikko: Play mode, Groove, Hihat / Ride, Crash every, **Foot mode**,
**Foot rate**, **BPM**, **Tap tempo**, Tempo indicator, Crash on stop,
**Home BACK**, **Auto stop delay**, **Start counter**, **Count-in beats**,
**Mixer**, **Save settings**, Input test, **Output mode**, **Info**, LIVE / LATENCY.
Valitse encoderilla, vahvista PSH/CON:lla. BACK peruu tavallisen valinnan;
Tap tempo -näkymässä se tallentaa ja poistuu.

Foot mode-, Foot rate- ja BPM-valinnan vahvistus siirtyy Groove/LIVE-soittoon
ja jättää sen odottamaan ensimmäistä polkaisua. Muutkin soittoasetusten
vahvistukset pysäyttävät kompin ja aloittavat laskennan alusta. Pelkkä
valikon selaus ei muuta soittoa tai keskeytä automaattista ajastusta.

Ilman kelvollista Flash-tallennetta käytettävät oletukset: Kick / Snare -vuorottelu kuten aiemmin; kompin ohjaus
Manual step, Foot rate 1/4, 120 BPM. Komppiohjaus koskee vain Groove-soittotapaa.
LATENCY palaa Kick / Snare -vuorotteluun; ADC-viivemittausta ei ajeta
automaattisen kompin kanssa.

Crash every lasketaan edelleen **kompin ruudukon askeleista**, myös tauoista,
ei enää automaattitiloissa fyysisistä polkaisuista. Rock + 8 = kerran
kahdeksan askeleen tahdissa; Funk + 16 = kerran kuudentoista askeleen tahdissa.

## Kotinäytön BACK ja tempo reset / v20

**Home BACK** valitsee vain kotinäytön BACK-painikkeen toiminnon:

- **Tempo reset** (oletus): ensimmäinen painallus pysäyttää soiton ja
  unohtaa opitun tempon; odotuksen aikana lisäpainallukset vaihtavat seuraavan
  aloituksen count-inin päälle/pois.
- **None**: ei toimintoa.
- **Groove menu**: avaa komppiluettelon suoraan. Selailu ei vaihda soittoa.
- **Input test**: avaa aiemman tulotestin.

Alavalikoissa BACK palaa edelleen edelliselle tasolle; Tap tempo -opetuksessa
se tallentaa opetetun tempon ja poistuu. Home BACK -valinnan vaihtaminen ei
pysäytä soittoa. Valinta tallennetaan muiden asetusten mukana Flashiin.

Tempo reset säilyttää kompin, Foot moden, Foot raten ja muut soittoasetukset.
Automaattitiloissa (Follow, Continue, Loop) näyttöön tulee **-- BPM LEARN TEMPO**:

1. Ensimmäinen polkaisu aloittaa uuden polkaisuvälin mittauksen, vielä hiljaa.
2. Toinen kelvollinen polkaisu määrittää tempon valitun **Foot raten** mukaan
   ja käynnistää kompin tahdin ensimmäisestä askeleesta, tai aloittaa
   alla kuvatun alkulaskennan, jos Start counter on päällä.
3. Follow ja Continue jatkavat tempon seurantaa. Loop jatkaa uudella tempolla;
   seuraava polkaisu pysäyttää normaalisti.

Vanhaa nopeaa tempoa ei soiteta oppimisen aikana. Virheellinen tai alueen
20–300 BPM ulkopuolinen väli ei käynnistä soittoa, vaan seuraava väli yritetään
uudelleen. Tempo reset ei soita loppucrashia ja tyhjentää soivat äänet sekä
odottavat ohjaustapahtumat. Manual step ei tarvitse tempo-opetusta: reset
nollaa sen askellaskurin. Vanhojen Kick/Snare-soittotapojen valinta säilyy.

### BACK-pikavalinta seuraavan aloituksen count-inille / v23

Kun Home BACK on Tempo reset ja Groove käyttää automaattitilaa:

1. Paina BACK: tempo reset, ja seuraava count-in ottaa lähtökohdaksi valikon
   Start counter -oletuksen.
2. Paina BACK uudelleen ennen soiton alkamista: **count-in vaihtuu On/Off**.
3. Jokainen seuraava painallus vaihtaa valinnan uudelleen. Kotinäytön
   alarivillä lukee **Next count-in:ON** tai **Next count-in:OFF**.

Valinta koskee vain tätä seuraavaa aloitusta. Valikon Start counter -asetus
ja laskennan määrä eivät muutu. Soiton alettua seuraava BACK tekee uuden
resetin ja käyttää jälleen valikon oletusta. None-, Groove menu- ja Input test
-BACK-valinnat sekä alavalikoiden paluutoiminto säilyvät ennallaan.

Jos aloit jo polkea laskentaa/tempoa, BACK-vaihto tyhjentää keskeneräisen
laskennan, mitatun välin, hihatin hännän ja jonotetut polkaisut. Aloita siis
uudella ensimmäisellä polkaisulla. Vaihto onnistuu myös viimeisen laskentaäänen
ja kompin ykkösen välissä: odottava aloitus perutaan, count-in vaihtuu ja
uusi opetus alkaa alusta. Vaihto ei soita loppucrashia. Sarjaportin `z`
on aina varsinainen tempo reset, ei tämä BACK-pikavalinta.

**Auto stop delay** valitsee 1–10 s kokonaisin sekunnein, oletus 4 s.
Se koskee Auto continue -tilan TAP TO STOP -viritystä, ei Follow-tilan
pysähtymistä eikä Loop-tilan välitöntä play/stop-ohjausta. Hitaan poljennan
suoja säilyy: todellinen viritysaika on vähintään 2,5 odotettua polkaisuväliä.
Esimerkiksi 200 BPM + 1/4 sallii 1 s asetuksen; 120 BPM + 1/4 käyttää silloin
1,25 s suojaa. Asetuksen vahvistus pysäyttää ja nollaa kompin kuten muutkin
soittoasetukset.

## Hihat-alkulaskenta tempo resetin jälkeen / v22

Valitse **Start counter → On (hihat)** ja **Count-in beats → 1–16**.
Oletus on **Off**, määrä **4**. Toiminto koskee Tempo resetin jälkeistä
käynnistystä automaattitiloissa Follow, Continue ja Loop. Tavallinen
play/stop-uudelleenkäynnistys ja Manual step säilyvät ennallaan.

Kun Home BACK on Tempo reset ja määrä on 4:

1. Paina kotona BACK: soitto ja vanha tempo nollataan.
2. Polje **kaikki neljä laskentaiskua itse**. Jokainen soittaa hihatin heti,
   myös ensimmäinen. Näytössä etenee COUNT 1/4, 2/4, 3/4, 4/4.
3. **Vain kolmannen ja neljännen polkaisun väli** määrää aloitustempon.
   Ensimmäisten polkaisujen vaihtelu ei vaikuta laskettuun tempoon.
4. Viimeisestä polkaisusta odotetaan yksi uuden tempon neljäsosa, sitten
   komppi alkaa tahdin ensimmäisestä askeleesta.

Suositus **Foot rate 1/4**: neljännen polkaisun jälkeen 120 BPM:n komppi
alkaa 0,5 s myöhemmin. Muilla Foot rate -asetuksilla viimeinen polkaisuväli
muunnetaan BPM:ksi valitun nuottiarvon mukaan. Aloitus odottaa silti yhden
neljäsosan. Esimerkiksi 1/2-polkaisuväli 1 s vastaa 120 BPM:ää, ja aloitus
on 0,5 s viimeisestä polkaisusta.

v22 ei ajasta laskennan loppua automaattisesti ensimmäisistä polkaisuista.
Soittaja saa hakea tempoa kaikilla aiemmilla iskuilla. Sama sääntö pätee
määriin 2–16: viimeiset kaksi laskentapolkaisua määräävät tempon. Määrällä 1
kuuluu ensimmäisen polkaisun hihat ja toinen, hiljainen tempoa mittaava
polkaisu käynnistää kompin heti kuten aiemmin. Yhdestä aikaleimasta ei voi
mitata tempoa.

Jos viimeinen väli jää alueen 20–300 BPM ulkopuolelle, soitto ei ala.
Seuraava polkaisu soittaa jälleen hihatin ja uutta viimeistä väliä kokeillaan.
Laskenta käyttää aina hihat1:tä, vaikka kompin symbaaliksi on valittu ride.
Kick, snare ja automaattinen crash eivät soi laskennassa. Laskenta ei kuluta
kompin askelia tai Crash every -laskuria. Start counter Off säilyttää v20:n
toiminnan: ensimmäinen opetuspolkaisu on hiljainen, toinen käynnistää kompin.

Viimeisen laskentapolkaisun ja kompin aloituksen välissä ylimääräisiä
polkaisuja ei käsitellä play/stop-komentoina. Kompin alettua normaalit
Foot mode -toiminnot palaavat. Tempo reset keskeyttää laskennan ja palaa
uuden tempon opetukseen. Foot follow -aikakatkaisu ja Auto continue
-pysäytysviive alkavat kompin ensimmäiseltä iskulta; laskenta ei itse
aiheuta stopia. Laskentavalintojen vahvistus nollaa soiton kuten muutkin
soittoasetukset. Valinnat tallennetaan v24:n tallennusohjeen mukaisesti.

## Tempoindikaattori ja loppucrash / v19

**Tempo indicator** valitsee oikean ylänurkan merkin:

- **Circle** (oletus): täysi ympyrä neljäsosan ensimmäisellä puoliskolla,
  tyhjä toisella. Pysähtyneenä tyhjä ympyrä.
- **Line**: pystyviiva ensimmäisellä puoliskolla, vaakaviiva toisella.
- **Off**: ei merkkiä.

Merkki seuraa audiokellon neljäsosia myös kompin taukojen kohdalla, kaikissa
valikkonäkymissä. Foot rate ei muuta sen nuottiarvoa. Manual step -tilassa
merkki pulssittaa polkaisusta; Tap tempo -näkymässä opetustapista. Näyttö
päivitetään myös merkin vaihtuessa, jotta aiempi 4 Hz päivitys ei peitä
nopeaa tempoa. Piirto on pääsilmukassa ja audiokeskeytykset pysyvät päällä.
Indikaattorin vaihto ei pysäytä komppia.

**Crash on stop → On** soittaa crash1:n kerran, kun Loop start/stop tai
Auto continue pysäytetään polkaisulla tai Foot follow pysähtyy aikakatkaisuun.
Muut äänet saavat soida loppuun; jo soiva crash aloitetaan uudelleen.
Asetus on oletuksena **Off** ja erillinen Crash every -asetuksesta.
Valikon asetusten vaihdot, Tap tempo -opetuksen aloitus ja reset eivät
laukaise loppucrashia. Crash on stop -valinnan vahvistus nollaa soiton
kuten muutkin kompin soittoasetukset. Valinnat palautuvat viimeisestä kelvollisesta Flash-tallenteesta.

Näytön alareunan painikeohjeet on poistettu. Valikoissa on nyt viisi
näkyvää riviä neljän sijasta. Kotinäkymän alarivi näyttää loppucrashin asetuksen.

## Sarjaportti

| Komento | Toiminta |
|---|---|
| `z` | Tempo reset, sama kuin kotinäytön oletus-BACK |
| `g` | Valittu Groove odottamaan ensimmäistä polkaisua |
| `f` | Seuraava Foot mode, tulostaa valitun tilan |
| `n` | Seuraava Foot rate |
| `+` / `-` | BPM ylös/alas yhdellä |
| `T` | Tap tempo -opetus päälle / tallenna ja poistu |
| `t` | Ohjelmallinen polkaisu, myös Tap tempo -opetuksessa |

Vanhat komennot säilyvät. `e`-reunaloki näyttää edelleen fyysiset reunat,
mutta automaattitilan polkaisu ei vastaa yhtä nimettyä samplea: siinä
`voices=none` on ohjaustapahtuma. LIVE `accepted` on polkaisuja ja `started`
komppiaskeleita, joten luvut voivat erota normaalisti.

## Ajastus ja varmennus

Ajastin käyttää 48 kHz:n audiokehyslaskuria I2S/DMA-puskurin täytössä.
Näytön, USB:n tai pääsilmukan viiveet eivät pysäytä kompin kelloa.
Polkaisut siirretään EXTI:stä rajattuun jonoon aikaleimoineen. Jonon täyttyminen
kasvattaa overflow-laskuria; muistia ei varata dynaamisesti. Aiempi 15 ms:n
piezosuoja säilyy. Automaattisen ohjauksen lisäsuoja on 80 ms, Loop-tilan
play/stop-vaihdon 200 ms. Manual step säilyttää aiemman suojan.

21 host-testiä läpäisi (v24 mukaan lukien mikseri ja Flash-journali). Uudet ajastintestit tarkistavat neljä tilaa,
väli-iskut, kaikkien foot ratejen tempomuunnokset, tahtilajit, 2 s stopin,
uudelleenkäynnistyksen ykköseltä, tap tempon, yksittäisen poikkeavan välin
suodatuksen ja kehyslaskurin ylivuodon. Lisäksi 200 → 120 ja 120 → 200 BPM
testataan molemmissa seuraavissa tiloissa kaikilla neljällä Foot rate -asetuksella
audiokellon edetessä, ilman tahdin uudelleenkäynnistystä. Testit tarkistavat myös loppucrashin kertalaukaisun ja Off-valinnan
kaikissa kolmessa automaattitilassa sekä tempoindikaattorin vaiheistuksen
kahdeksasosa-, trioli- ja kuudestoistaosaruudukoissa. Fyysinen
soitto-/kuuntelutesti tarvitaan. v20:n lisätestit varmistavat, että tempo
reset odottaa hiljaa kahta uutta polkaisua kaikilla foot rateilla ja kolmessa
automaattitilassa, hylkää virheellisen välin sekä tukee kaikkia 1–10 s viiveitä. v22 testaa myös alkulaskennan
määrät 1–16 kaikissa kolmessa automaattitilassa ja neljällä foot ratella,
välittömän hihatin jokaisella polkaisulla, vain viimeisen välin käytön,
oikean kompin aloitushetken, virheellisen loppuvälin ja laskennan perumisen.
v23 testaa myös BACK-pikavalinnan kertaluonteisuuden, osittaisen laskennan
tyhjennyksen, odottavan aloituksen perumisen sekä valikon oletuksen palautumisen.
Kaikki kolme ympäristöä kääntyivät: `weact_f405_panel`, `weact_f405` ja
`weact_f405_live`. Nykyiset v24:n muistikoot ja Flash-varaus on kuvattu
[Mixer/tallennusohjeessa](MIXER_SETTINGS.md).

Sulje monitori ja lataa:

```powershell
pio run -d Prototype_2_STM32F405/audio_latency -t upload
```

Ensimmäinen laitetesti:

1. Groove Rock, Foot rate 1/4, BPM 120, Foot mode Foot follow.
   Polje tasaisesti puolen sekunnin välein: hihat täyttää välit.
   Lopeta: uusien nuottien pitää loppua noin 1,25 s viimeisestä polkaisusta.
2. Auto continue: polje 4–8 kertaa, lopeta, odota TAP TO STOP,
   pysäytä ja käynnistä uudelleen. Uuden tahdin pitää alkaa kickistä.
3. Loop start/stop: varmista toistettavat aloitus/pysäytys-polkasut.
4. Tap tempo: opeta hitaampi tempo, tallenna ja kuuntele Loop-tilassa.
5. Testaa Foot rate 1/2 sekä Shuffle, Funk ja 6/8; selaa valikkoa soiton aikana.
6. Muuta Foot follow- ja Auto continue -tiloissa 200 → 120 → 200 BPM
   polkemalla. Näytön pitää asettua uuteen tempoon kahdessa tasaisessa välissä.
7. Vaihda Tempo indicator: Circle / Line / Off soiton aikana. Tarkista
   myös 200 BPM ja valikoiden viiden rivin näkyvyys.
8. Crash on stop: testaa Off ja On kaikissa kolmessa automaattitilassa.
   Crashin pitää soida vain kerran pysähtyessä, ei asetuksia vaihtaessa.
9. Tarkista monitorista `queue_overflow=0` ja ettei `dma_errors` kasva.

10. Soita 200 BPM, paina kotona BACK, odota ja polje kaksi kertaa 120 BPM:n
    tahtiin: ensimmäisellä ei saa kuulua vanhaa tempoa, toisella alkaa uusi tahti.
    Kokeile Home BACK: None, Groove menu ja Input test sekä Auto stop delay 1/5/10 s.

11. Start counter On + Count-in beats 4 + Foot rate 1/4: BACK ja neljä
    polkaisua. Jokaisella kuuluu hihat heti. Kokeile ensin kaksi nopeaa ja
    lopuksi kaksi hitaampaa: vain viimeisen parin pitää määrätä tempo.
    Komppi alkaa yhden neljäsosan kuluttua viimeisestä polkaisusta. Testaa myös Off, 1 ja 16 sekä reset kesken laskennan.

12. Aseta Home BACK = Tempo reset. BACK kerran ja tarkista Next count-in.
    BACK uudelleen vaihtaa On/Off. Testaa molemmat valikon oletukset, vaihto
    kesken laskennan sekä uusi reset soiton alettua: valikon oletus palautuu.
