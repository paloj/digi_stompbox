# DigiStompBox Mainboard V1

KiCad 11 • WeAct STM32H743VIT6 + 0,96″ TFT • modulaarinen pedaali

![KiCad 11, komponenttipuoli](review/front.png)

**Prototyyppi, ei vielä tilausvalmis.** [Kaavio](review/sch.pdf) · [Nastakartta](pin-map.csv) · [Varapinnit](expansion.csv) · [ERC](review/erc.txt) · [DRC](review/drc.txt)

[Pinnien käyttötarkoitukset](PINS.md) · [Komponentit ja liitännät](components.csv) · [H743-firmware](../Prototype_2_STM32F405/audio_latency/H743.md)

## Valinnainen radioliitäntä

J2.37 (GND) ja J2.38 (PD10) muodostavat kaksinapaisen liitännän [erilliselle radiovastaanottimelle](../RemoteTrigger/README.md).
Asenna tarvittaessa vain tätä paria vastaava 1×2-piikkirima. Myös R101 (10 kΩ, 0805) on valinnainen.
R102 ja C51 jätetään tyhjiksi. Radioversiossa muuhun käyttöön jää 38 GPIO:ta.
Liitin on signaalitulo, vastaanotin saa käyttövirran erikseen.

## Kytkentäkaavio

[![Mainboard V1:n kytkentäkaavio ja varapinnien komponenttipaikat](review/schematic.png)](review/sch.pdf)

[Avaa suurennettava PDF](review/sch.pdf). Punaiset rastit merkitsevät ensimmäisestä kokoonpanosta pois jätettäviä osia.

## Piirilevyn reititys

![Mainboard V1:n ulkokerrosten reititys komponenttipuolelta katsottuna](review/layout.png)

Etupuolen kupari näkyy punaisena ja takapuolen sinisenä. Sisäkerrosten maa- ja 3,3 V:n tasot on piilotettu kuvasta.

## Ensimmäinen kokoonpano

104 × 78 mm, 1,6 mm FR4. Neljä kuparikerrosta järjestyksessä signaalit, GND,
3V3, signaalit. Sisätasot pitävät paluureitit lyhyinä kahden puolen varapaikoille.
Signaalit 0,20 mm, DAC:n syöttö 0,26 mm, läpiviennit 0,65/0,30 mm.
JLCPCB:n [nelikerroslevyjen ominaisuudet](https://jlcpcb.com/features/4-layer-pcb).
Varmista valmistajan valitun kerrosrakenteen rajat ennen tilausta.

1. Sovita U1:n kaksi 2×22-kantaosaa ja moduuli ensin ilman juottamista.
   Jako 2,54 mm, liitinparien keskilinjat 35,56 mm, poraus 0,90 mm
   valmistajan THT-kirjastosta. Tarkista valitun naarasliittimen juotostappien
   poikkileikkaus ja toleranssit. 3D-mallin pohjan korkeus on oletuksena 11 mm.
   USB ja microSD tulevat alareunalle. 89–92 ovat SWD:n kohdistusreiät
   ilman reititystä. Jätä ohjelmointiliitin moduulin puolelle.
2. Kotelokiinnitys 4 × Ø3,2 mm, keskipisteet vasemmasta yläkulmasta
   X = 4 ja 100 mm, Y = 4 ja 74 mm. Moduulin neljä Ø3,1 mm reikää ovat erillisiä.
   Tarkista välipilarit, ruuvinkannat, eristys, kotelon korkeus, jalkakytkimet,
   johtojen taivutusvara ja USB- sekä korttiaukot. Polkaisuvoima kuuluu kotelolle.
3. Asenna J3–J5, suorat yksiriviset 2,54 mm piikkirimat, Ø1,0 mm poraus.
   Käytä lyhyitä välijohtoja. J4 on johtosarjan liitin. PCM5102A-kortin
   fyysinen pinnijärjestys täytyy tarkistaa ennen kytkentää. Linjalähtö
   kulkee DAC-moduulilta suoraan kotelon lähtöjakille. Tarkista moduulin
   SCK-maadoitus ja VIN-alue. J5 on 3,3 V:n LM393-moduulille.
4. Syöttö vain U1:n USB-C:stä. J4:n VIN tulee U1:n nastasta 41 moduulin
   syöttöpolun jälkeen. Se voi jäädä alle 5 V:n. Tarkista SB6/D10, jännitteet
   ja virrankulutus kuormalla. Älä kytke pedaalin 9 V:n syöttöä tähän levyyn.
5. J1 ja J2 sekä kaikki 117 R/C-paikkaa jäävät ensimmäisessä kokoonpanossa
   tyhjiksi. Mittaa syöttöjen ja maan välit ennen moduulien asentamista.

## Johdotus ja firmware

Nasta 1 on neliö. J3–J5 etenevät komponenttipuolelta vasemmalta oikealle.

| Liitin | Nastat alkaen nastasta 1 |
|---|---|
| J3 paneeli | 3V3, GND, PB8/SCL, PB9/SDA, PE0/TRA, PE1/TRB, PB7/PSH, PB5/CON, PD5/BAK |
| J4 DAC | GND/SCK, PB13/BCK, PB15/DIN, PB12/LCK, GND, 5V/VIN |
| J5 piezo | 3V3, GND, PA1/DO |

Tavoitteena I2C1 ja I2S2. Paneelilla käytetään sen omia 3,3 V väylävetoja
sekä painikkeille ja enkooderille MCU:n sisäisiä ylösvetoja. Varmista
I²C-vetojen olemassaolo. DCMI-kameraa ei voi käyttää samaan aikaan.
H743-firmware on käännetty. Laitetesti odottaa fyysistä kokoonpanoa.
PA0 on saatavilla J1:llä. Erillistä FSR-jännitteenjakoa tai analogista
viivemittauskytkentää ei ole asennettu. Älä kytke linjatasoa suoraan PA0:aan.

J1/J2 eivät ole U1:n suoria kopioita. Molemmissa parittomat ovat vasemmalla ja
parilliset oikealla ylhäältä alas. J1.2 ja J2.1 ovat 3V3. Muut
[taulukosta](expansion.csv) puuttuvat liitinasemat ovat GND. Etupuolen F-rivi
palvelee lähempänä U1:tä olevaa saraketta, takapuolen B-rivi ulompaa.
UP kytkee signaalin 3V3:een vastuksella, DN vastuksella maahan ja C
kondensaattorilla maahan. Arvot valitaan tulevan oheislaitteen perusteella.
USB-, SD-, QSPI-, SPI-muisti-, TFT-, LED-, painike-, reset-, referenssi- ja
varmennusparistonastat on jätetty moduulille. PD4 ja PD6 on varattu SB2/SB3:lle.

## Lähteet ja tarkistus

[WeActin V1.2-aineisto](https://github.com/WeActStudio/MiniSTM32H7xx/tree/master/Hardware)
sisältää SchDocin s. 1–2, BoardShape-mittakuvan, STEP-mallin sekä IntLibin.
Käytössä on IntLibin läpireikäversio. Altiumin jatkuva numerointi eroaa
SchDocin P1/P2-numeroinnista. Kartassa moduulia katsotaan ylhäältä USB alhaalla.
Verrattu kaikki 88 sivunastaa kaavioon sekä kaikki 92 sähköisen padin
koordinaattia STEP-geometriaan. Valmistajan STEP ei näytä TFT-paneelia.
Tarkista myös [ST:n vaihtoehtoiset toiminnot](https://www.st.com/resource/en/datasheet/stm32h743zi.pdf)
firmwaren käyttöönotossa.

KiCad 11:n tallennetut tiedostot ovat suunnittelun lähtökohta.
`verify.ps1` muodostaa tarkistusraportit build-kansioon ja ajaa
`check.py`-verkkolistatestin. Review-kansio sisältää alkuperäisen ajon tulokset.
Kaavion moduuli- ja liitinnastat on mallinnettu passiivisina. ERC ei todenna
jännitetasoja, lähtöjen suuntaa eikä käynnistyksen aikaista toimintaa.
`generate.py` on ensimmäisen version luontiskripti. Se ylikirjoittaa
kaavion, levyn ja paikalliskirjaston, joten aja se vain erillisessä kopiossa.
Sen jälkeen päivitä kaavio KiCad 11:een ja täytä tasot uudelleen ennen tarkistusta.

## Prototyypistä siirrettävät rajapinnat

| Toiminto | Liitäntä | Tarkistettava ennen kytkentää |
|---|---|---|
| Ohjauspaneeli | 3V3, GND, SCL, SDA, TRA, TRB, PSH, CON, BAK | I²C-vedot 3,3 volttiin. Painikkeet sulkeutuvat maahan. |
| LM393 | 3V3, GND, DO | Käytä moduulin digitaalilähtöä. Raaka piezo tarvitsee oman sovituksen. |
| PCM5102A | SCK, BCK, DIN, LCK, GND, VIN | Käytetyn moduulin SCK maahan. Varmista VIN moduulin versiosta. |
| Laajennus | Käyttämättömät I/O:t | Tyhjät paikat ylösvetoa, alasvetoa ja maahan kytkettävää kondensaattoria varten. |

F405:n nastanumeroita ei voi siirtää suoraan H743:lle. Valitse H743:n
oheislaitefunktiot moduulin omien näyttö-, muisti- ja SD-kytkentöjen perusteella.
Älä johda PCM5102A:n linjalähtöä suoraan mikro-ohjaimen ADC-tuloon.

Alkuperäiset kytkennät ovat [paneelin ohjeessa](../Prototype_2_STM32F405/audio_latency/PANEL_WIRING.md)
ja [audiotestin ohjeessa](../Prototype_2_STM32F405/audio_latency/README.md).
