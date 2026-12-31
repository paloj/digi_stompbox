# Koputustriggeri kitaraan · ESP-NOW

Tämä on valinnainen kahden ESP32-C3-DevKitM-1-kortin prototyyppi. Lähetin kytketään kitaraan kiinnitettävän piezon etuasteeseen. Vastaanotin yhdistetään Mainboard V1:n **J2.37–38**-pariin. Perusfirmware jättää PD10:n vapaaksi. Nykyinen piirilevy riittää, ja radiolisäosan transistorikytkentä rakennetaan erikseen.

## Kytkentä

![Kitaran lähettimen ja pedaalin vastaanottimen kytkentä](wiring.svg)

| Osa | Kytkentä |
|---|---|
| TX, ESP32-C3 | GPIO4 saa nousevan reunan 3,3 V:n LM393-piezomoduulin DO-lähdöstä. VCC → TX 3V3, GND → TX GND. |
| RX, ESP32-C3 | GPIO4 → R_RX1 (10 kΩ) → Q_RX:n kanta. GND → J2.37. |
| Q_RX | Pieni NPN, esim. 2N3904. Emitteriltä J2.37:ään, kollektorilta J2.38:aan. Tarkista kotelon jalkajärjestys ostetun osan datalehdestä. |
| R_RX2 | 100 kΩ kannasta emitteriin. |
| Emolevy | J2.38 → PD10, laskeva reuna. Sisäinen ylösveto. R101:een voi asentaa 10 kΩ 0805 -ylösvedon. R102 ja C51 jätetään tyhjiksi. |

Molemmille ESP-korteille oma USB-syöttö, esimerkiksi lähettimelle varavirtalähde. Älä yhdistä ESP-korttien 5 V tai 3V3 -syöttöjä emolevyyn. RX ja emolevy tarvitsevat yhteisen maan. Älä kytke raakaa piezoa suoraan GPIO:hon. Aseta vastaanotin aluksi metallikotelon ulkopuolelle. Katso [Espressifin korttikuva ja liitinrivit](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32c3/esp32-c3-devkitm-1/user_guide.html).

## Käyttöönotto

1. Aseta molemmille korteille sama oma `TAP_GROUP` tiedostossa platformio.ini. Kanava on 6. Ryhmätunnus on häiriöiden erottelua varten. Lähetys on salaamaton ja ilman tunnistautumista.
2. Käännä tässä kansiossa `pio run`. Lataa yksi kortti kerrallaan komennoilla `pio run -e transmitter -t upload` ja `pio run -e receiver -t upload`. Käytä H743:ssa kohdetta `mainboard_h743_radio`.
3. Testaa ennen piezon kiinnittämistä. Lähetä TX:n sarjaporttiin `t` (115200). RX:n GPIO4 on ylhäällä 400 µs ja Q_RX vetää PD10:n alas. H743:n TFT:n RF-laskurin tulee kasvaa kerran. Kokeile paikallista piezoa erikseen.
4. Säädä kynnys niin, ettei tavallinen soitto laukaise lyöntiä. Mittaa viive ja kadonneet iskut myös kotelo asennettuna. TX torjuu 25 ms:n sisällä toistuvat reunat, RX tarkistaa ryhmän, istunnon ja järjestysnumeron. Yli 10 ms paikalliseen jonoon jäänyt tapahtuma pudotetaan. Radio ei takaa toimitusta.

Yksi ryhmä on tarkoitettu yhdelle lähettimelle. Koputus toimii kuten polkaisu, myös tempon opetuksessa. Voimakkuustietoa ei välitetä. Tätä kytkentää ei ole vielä testattu fyysisesti.
