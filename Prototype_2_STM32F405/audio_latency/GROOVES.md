# Komppivalikko / v16–v24

**v24:** [Mixer ja pysyvät asetukset](MIXER_SETTINGS.md).

**v17:** [Jalkaohjaus, neljä tilaa, Foot rate, BPM ja Tap tempo](FOOT_CONTROL.md).
Alla kuvattu yksi napautus = yksi askel koskee Manual step -tilaa.
Automaattitiloissa kompin välit ajastetaan opitun tai asetetun tempon mukaan.

Viisi Flash-näytettä: kick1, snare1, hihat1, ride1 ja crash1. Hihat on 0,5 s,
muut 2 s; kaikki nykyiset lähteet ovat 48 kHz / mono PCM16. Alkuperäisiä
WAV-tiedostoja ei muuteta. Vanhojen viiden soittotavan rinnalle tulee Groove.
Pinnit, OLED, EC11, painikkeet, bootloader-komento ja automaattinen upload
säilyvät samoina. Myös 15 ms:n piezosuoja säilyy.

## Käyttö

1. Encoder/CON → päävalikko → **Groove** → valitse komppi → vahvista.
   Valinta asettaa LIVE-tilan; seuraava napautus soittaa kompin ensimmäisen askeleen.
2. Päävalikko → **Hihat / Ride** → valitse kompin symbaaliraita.
3. Päävalikko → **Crash every** → Off tai mikä tahansa kokonaisluku **1–64**.
4. Napauta piezoa. Jokainen hyväksytty napautus etenee yhden askeleen.

BACK palaa yhden valikkotason taakse vahvistamatta keskeneräistä valintaa.
Pelkkä selailu ei muuta soittoa. Vahvistaminen katkaisee vanhat hännät ja
aloittaa askel- ja crash-laskennan alusta. Valinnat tallentuvat v24:ssä Flashiin ja palautuvat käynnistyksessä.
Ilman kelvollista tallennetta oletuksena on Kick / Snare -vuorottelu,
Rock-komppi, hihat ja crash pois.
Play mode → Groove käyttää viimeksi valittuja komppiasetuksia. Sarjaportin
`g` aktivoi sen myös; `1`..`5` valitsevat aiemmat soittotavat.

Hihat/ride ja automaattinen crash vaikuttavat **vain Groove-soittotapaan**.
Niitä voi valita valmiiksi myös muita tapoja käytettäessä.

## Yksi napautus = yksi askel

Tämä versio on ulkoisesti askellettu sekvensseri. Se **ei** arvioi BPM:ää eikä
ajasta ylimääräisiä iskuja piezoiskujen väliin. Säännöllinen naputtaminen
tuottaa säännöllisen kompin; tauko pysäyttää uusien nuottien aloituksen.
Jo aloitettujen näytteiden hännät saavat soida loppuun.

Kotinäyttö kertoo seuraavan askeleen, askelmäärän ja jaon. Esimerkkejä:

- Rock: 8 askelta / 4/4-tahti, yksi napautus = kahdeksasosa.
  Kun napautat 4 kertaa sekunnissa, neljäsosatempo on 120 BPM.
- Funk: 16 askelta / 4/4-tahti, yksi napautus = kuudestoistaosa.
- Shuffle: 12 askelta / 4/4-tahti, yksi napautus = yksi kahdeksasosatriolin osa.
  Soita kaikki kolme tasavälistä askelta per neljäsosa; symbaali soi ensimmäisellä
  ja kolmannella ja luo pitkän/lyhyen shuffle-jaon.
- 6/8 ja 3/4: 6 askelta, kahdeksasosaruudukko.

Myös taulukon tyhjä askel kuluttaa napautuksen. Näin synkooppien ja shufflejen
tauot säilyvät. Niitä ei täytetä ylimääräisillä sampleilla.

## Kymmenen komppityyliä

Nämä ovat omia yksinkertaisia, tyylien peruspiirteitä havainnollistavia kaavoja,
eivät kappaletranskriptioita tai tilastollinen kymmenen suosituimman lista.
K = kick, S = snare, C = valittu hihat tai ride. Samalla askeleella olevat
äänet aloitetaan samalla I2S-audiokehyksellä. Ensimmäinen askel on vasemmalla.

| Komppi | Jako | K-askelmat (1-pohjainen) | S-askelmat | C-askelmat |
|---|---|---|---|---|
| Rock | 4/4, 8 askelta | 1, 5 | 3, 7 | kaikki |
| Pop | 4/4, 8 askelta | 1, 4, 5 | 3, 7 | kaikki |
| Disco | 4/4, 8 askelta | 1, 3, 5, 7 | 3, 7 | 2, 4, 6, 8 |
| Half time | 4/4, 8 askelta | 1, 4, 7 | 5 | kaikki |
| Punk | 4/4, 8 askelta | 1, 2, 5, 6 | 3, 7 | kaikki |
| Funk | 4/4, 16 askelta | 1, 4, 7, 11 | 5, 13 | 1, 3, 5, 7, 9, 11, 13, 15 |
| Reggae | 4/4, 8 askelta | 5 | 5 | 1, 3, 5, 7 |
| Shuffle | 4/4, 12 trioliaskelta | 1, 7 | 4, 10 | 1, 3, 4, 6, 7, 9, 10, 12 |
| 6/8 Ballad | 6/8, 6 askelta | 1 | 4 | kaikki |
| 3/4 Waltz | 3/4, 6 askelta | 1 | 3, 5 | kaikki |

Tyyliviitteet: [Drumeon peruskompit](https://www.drumeo.com/beat/?p=24956),
[Drumeon groove-tyylit](https://www.drumeo.com/must-know-grooves).
Tässä käytetyt askeltaulukot ovat yllä dokumentoidut, yksinkertaistetut toteutukset.

## Crash

Off poistaa automaattisen crashin. Arvo N soittaa crashin **N:nnellä, 2N:nnellä,
3N:nnellä... hyväksytyllä napautuksella**. Esimerkiksi 8 tarkoittaa iskuja
8, 16, 24...; ensimmäiselle iskulle crash tulee vain asetuksella 1.
Tämä ei tarkoita tahtien määrää. Rockissa 8 napautusta on tahti, Funkissa 16.
Crash voi soida myös kompin muuten tyhjällä askeleella. Se lisätään kyseisen
askeleen muihin ääniin eikä korvaa symbaalia. Suojan hylkäämät DO-lisäreunat
eivät etene kompin tai crashin laskennassa. `t` on hyväksytty ohjelmallinen askel.

## Miksaus ja mittaus

Jokaiselle näytteelle on oma toistokohta ja pituus. Uusi saman äänen isku
aloittaa vain sen alusta; muut äänet jatkavat. Hihatin 0,5 s loppu ei vaikuta
kahden sekunnin ääniin. Soiva crash ei katkea kickin tai snaren alkaessa.

Viiden äänen summa jaetaan **viidellä** 32-bittisenä ennen PCM16-ulostuloa.
Näin kaikki viisi ääntä voivat olla täystasoisia ilman digitaalista leikkausta.
Yksittäisen äänen taso on -13,98 dB; v15:n -6,02 dB:stä se hiljenee noin 8 dB.
Taso on vakio myös yhden äänen soidessa. WAV-tiedostojen tasoja ei muuteta.
L/R sisältävät saman monomiksauksen. Puskurikokoa tai tahallista viivettä ei lisätty.

Groove on LIVE-toiminto. LATENCY-valinta vaihtaa soittotavaksi Kick / Snare
-vuorottelun, koska kompin tauot ja päällekkäiset soittavat hännät eivät sovi
vanhaan yhden alun ADC-kynnysmittaukseen. Komppiasetukset säilyvät RAM:ssa.
Myös perussoittotapojen taso on nyt 1/5, joten vanhoihin viivelukuihin ei pidä
verrata suoraan huomioimatta amplitudi- ja onset-kynnyseroa.

## Käännös ja varmennus

```powershell
pio run -d Prototype_2_STM32F405/audio_latency -t upload
```

Nykyisten samplejen PCM-koko on yhteensä **816 000 B**. Build tarkistaa
900 000 tavun näytebudjetin ja linkkeri v24:ssä 896 KiB:n ohjelmarajan.
Viimeinen 128 KiB on eristetty asetusten tallennukseen.
Kaikki kolme ympäristöä kääntyivät. Nykyiset muistikoot: [Mixer/tallennus](MIXER_SETTINGS.md). Kunkin lähteen
oma kehysmäärä, nimi ja SHA256 tulostuvat käynnistyksessä.

19 host-testiä tarkistavat muun muassa:

- Kaikkien viiden PCM-taulukon bittitarkan vastaavuuden lähteisiin.
- Kymmenen kaavan silmukat, tauot ja hihat/ride-korvauksen.
- Kaikki crash-välit 0–64 ja hylättyjen reunojen vaikutuksettomuuden.
- Viiden äänen summan rajat ja lyhyen hihatin itsenäisen uudelleenliipaisun.

Laitteella seuraavaksi: Rock + hihat, Rock + ride, crash joka 8. askel,
naputtelun pysäytys ja jatkaminen sekä kaikkien kymmenen kaavan koko kierros.
Varmista, että valikkoa selatessa soitto jatkuu ja asetuksen vahvistus aloittaa
kaavan hallitusti alusta. Näitä kuuntelu- ja ajoituskokeita ei ole vielä tehty.
