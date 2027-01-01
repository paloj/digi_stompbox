# Koputustriggeri ja Wi-Fi-editori · ESP32-C3

Tämä on valinnainen kahden ESP32-C3-DevKitM-1-kortin prototyyppi. Lähetin kytketään kitaraan kiinnitettävän piezon etuasteeseen. Vastaanotin yhdistetään Mainboard V1.1:n **J2.37–40**-nastoihin. Ilman kitaralähetintä vastaanotinta voi käyttää pelkkänä Wi-Fi-editorina. Nykyinen piirilevy riittää, ja radiolisäosan transistorikytkentä rakennetaan erikseen.

## Kytkentä

![Kitaran lähettimen ja pedaalin vastaanottimen kytkentä](wiring.svg)

| Osa | Kytkentä |
|---|---|
| TX, ESP32-C3 | GPIO4 saa nousevan reunan 3,3 V:n LM393-piezomoduulin DO-lähdöstä. VCC → TX 3V3, GND → TX GND. |
| RX, ESP32-C3 | GPIO4 → R_RX1 (10 kΩ) → Q_RX:n kanta. GND → J2.37. |
| Q_RX | Pieni NPN, esim. 2N3904. Emitteriltä J2.37:ään, kollektorilta J2.38:aan. Tarkista kotelon jalkajärjestys ostetun osan datalehdestä. |
| R_RX2 | 100 kΩ kannasta emitteriin. |
| UART 460800 8N1 | J2.40 PD8 TX → GPIO5 RX ja GPIO6 TX → J2.39 PD9 RX. Yhteinen maa J2.37. |
| Emolevy | J2.38 → PD10, laskeva reuna. Sisäinen ylösveto. R101:een voi asentaa 10 kΩ 0805 -ylösvedon. R102 ja C51 jätetään tyhjiksi. |

Lähettimelle oma USB-syöttö, esimerkiksi varavirtalähde. Vastaanottimen ja WeActin USB-portit saavat virran [pedaalin virtamoduulista](../DigiStompBox_Mainboard_V1/README.md#virransyöttö). Älä yhdistä ESP-korttien 5 V tai 3V3 -syöttöjä emolevyyn. RX ja emolevy tarvitsevat yhteisen maan. Älä kytke raakaa piezoa suoraan GPIO:hon. Aseta vastaanotin aluksi metallikotelon ulkopuolelle. Katso [Espressifin korttikuva ja liitinrivit](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32c3/esp32-c3-devkitm-1/user_guide.html).

## Käyttöönotto

1. Aseta molemmille korteille sama oma `TAP_GROUP` tiedostossa platformio.ini. Kanava on 6. Ryhmätunnus on häiriöiden erottelua varten. Lähetys on salaamaton ja ilman tunnistautumista.
2. Käännä tässä kansiossa `pio run`. Lataa yksi kortti kerrallaan komennoilla `pio run -e transmitter -t upload` ja `pio run -e receiver -t upload`. Käytä H743:ssa kohdetta `mainboard_h743_radio`.
3. Testaa ennen piezon kiinnittämistä. Lähetä TX:n sarjaporttiin `t` (115200). RX:n GPIO4 on ylhäällä 400 µs ja Q_RX vetää PD10:n alas. H743:n TFT:n RF-laskurin tulee kasvaa kerran. Kokeile paikallista piezoa erikseen.
4. Säädä kynnys niin, ettei tavallinen soitto laukaise lyöntiä. Mittaa viive ja kadonneet iskut myös kotelo asennettuna. TX torjuu 25 ms:n sisällä toistuvat reunat, RX tarkistaa ryhmän, istunnon ja järjestysnumeron. Yli 10 ms paikalliseen jonoon jäänyt tapahtuma pudotetaan. Radio ei takaa toimitusta.

Yksi ryhmä on tarkoitettu yhdelle lähettimelle. Koputus toimii kuten polkaisu, myös tempon opetuksessa. Voimakkuustietoa ei välitetä. Tätä kytkentää ei ole vielä testattu fyysisesti.

## Puhelinyhteys

1. Käytä H743:n radioversiota ja vastaanottimen `receiver`-ohjelmaa samasta lähdeversiosta. Käynnistä kortit ja odota, että TFT näyttää soittotilan. Jätä vastaanottimen BOOT-painike käytettäväksi kotelossa.
2. Pidä **vastaanottimen** BOOT-painiketta pohjassa 1,5 sekuntia käynnistyksen jälkeen. GPIO9 on myös käynnistystilan valintanasta. Soitto, poljenta ja jalkakytkimet pysyvät käytössä. Näytön salasanan tulee vaihtua jokaisella avauskerralla.
3. Liity puhelimella verkkoon **DigiStompBox** ja käytä pedaalin TFT:llä näkyvää 12-merkkistä salasanaa. Pysy verkossa, vaikka puhelin ilmoittaisi internetin puuttuvan. Avaa [paikallinen editori](http://192.168.4.1). Yksi puhelin kerrallaan. HTTP-liikenne kulkee paikallisessa Wi-Fi-verkossa. Älä jaa salasanaa.
4. Muokkaa nykyistä soittoa tai valitse yksi kahdeksasta paikasta ja paina **Load**. Vaihtoehto **Try without saving** muuttaa muistissa olevaa pankkia. **Save preset and switches** kirjoittaa valittuun paikkaan ja tallentaa koko pankin kytkinmäärityksineen FAT32-kortille. Soiton aikana Load käyttää presetin vaihtoajoitusta. Viimeiset aktiiviset soittoasetukset voivat tallentua myös normaaliin SPI-muistiin LIVE-tilassa.
5. Valitse **Close Wi-Fi** tai pidä BOOT pohjassa uudelleen. Verkko sammuu myös kymmenen minuutin käyttämättömyyden jälkeen. Jos UART-yhteys katkeaa, H743 poistuu asetuksista noin 20 sekunnissa. Wi-Fi-yhteyden sulkeminen ei nollaa kompin kelloa.

## Live edit

H743:n **mainboard_h743_radio** ja ESP32-C3:n **receiver** pitää kääntää ja päivittää samasta v34-lähdeversiosta. Kitaralähetin käyttää aiempaa pakettimuotoa. Fyysisen laitteen ajoitus ja ESP-NOW-yhteyden toiminta Wi-Fi-kuormassa odottavat mittauksia.

- **Live edit** on oletuksena päällä. Se lähettää aktiiviseen presettiin tehdyt muutokset RAM-muistiin. Selain kokoaa lähekkäiset muutokset 65 ms:n jaksoissa ja odottaa kuittausta. Verkon viive lisätään tähän. Muokkaa komppia, fillejä, tempoa, kytkimiä tai mikseriä soiton aikana. Muutos koskee tulevia iskuja. Poljettu tempo säilyy, kunnes muutat tempoa.
- **Save preset and switches** kirjoittaa koko RAM-pankin SD-kortille, myös muiden paikkojen aiemmat RAM-muutokset. Pelkkä kohdepaikan valinta ei vaihda soivaa presettiä. Käytä **Load** vaihtoon. Poista **Live edit** käytöstä, jos haluat tehdä useita muutoksia ennen **Try without saving** -painallusta.
- **Count in** aloittaa uuden tempon opettelun. Polje laskenta pedaalilla. **Stomp** lähettää yksittäisen ohjausiskun verkon kautta. Tarkkaan ajoitukseen kannattaa käyttää fyysistä poljentaa. **Fill A/B** noudattaa presetin ajoitusta, kun taas **Listen A/B** kokeilee filliä heti. **Pause** jäädyttää kellon, **Stop** pysäyttää sen. Myös siirtyminen yksittäisääneen tai manuaaliseen askellukseen päättää automaattisoiton.
- Rumpusetin vaihto onnistuu soiton aikana, kun setti on QSPI-välimuistissa tai mahtuu nykyisen rinnalle vapaaseen samplemuistiin. Jos editori pyytää pysäyttämään soiton, valmistele setti pysäytettynä. Älä siirrä suuria WAV-paketteja keikan aikana. Siirto ja SD-tallennus voivat viivästyttää painikkeiden lukua ja editorin vastauksia.
- Editorin tilarivi lukee pedaalin tilan noin neljästi sekunnissa. Ruudukon korostus on suuntaa antava. Pedaalin oma audiokello ajoittaa äänet.

### Testaus laitteella

Käynnistä komppi polkemalla, avaa Wi-Fi ja muuta yhden tulevan iskun ääntä, tempoa ja mikseriä. Kokeile molemmat fillit, presettivaihto, jalkakytkimet, radiotriggeri ja tallennus. Sulje Wi-Fi kesken tahdin. Tarkista ettei tule uutta alkulaskua, tahdin hyppäystä tai toistuvaa iskua. Vertaa H743:n sarjaportin `?`-komennon DMA-virheiden, pudotusten ja radioiskujen laskureita ennen testiä ja sen jälkeen.

## Jalkakytkimet

FS1 ja FS2 vaihtavat oletuksena presettiä kiertäen kumpaankin suuntaan. FS3 ja FS4 ovat pois käytöstä. Jokaiselle voi valita kytkintyypin, kaksi tilakohtaista toimintoa ja yhteisen kaksoispainalluksen. Avaa **Switches** ja valitse **Paused / stopped** sekä **While playing**. Oletusarvo **Same as paused** seuraa ensimmäistä valintaa. Valinnat koskevat kaikkia presettejä.

Pysäytetyn kompin loppucrash ja muut jälkisoinnit käyttävät pysäytetyn tilan valintoja. Käynnissä oleva komppi, erillinen sample sampletilassa tai aktiivinen filli käyttää soittotoimintoa. Tauko on etusijalla. Kytkimen toiminto valitaan kosketuksen alussa ja suoritetaan 20 ms:n suodatuksen jälkeen. Kesken painalluksen tapahtuva tilanvaihto ei laukaise toista toimintoa.

| Esimerkki | Tauko / pysäytetty | Soiton aikana |
|---|---|---|
| FS1 | Edellinen preset | Filli A |
| FS2 | Seuraava preset | Filli B |
| FS3 | Soita / tauko | Sama kuin tauolla |
| FS4 | Tap tempo | Pysäytä |

**Double press** valitaan erikseen jokaiselle kytkimelle. Sama kaksoistoiminto toimii kummassakin tilassa. Disabled ei lisää viivettä. Muulloin ensimmäinen painallus odottaa 280 ms. Toinen hyväksytty painallus ennen määräaikaa suorittaa vain kaksoistoiminnon. Lukittuvalla kytkimellä kaksi tilanvaihtoa vastaa kahta painallusta. Pidä Stop ja Tap tempo ilman kaksoistoimintoa, jos niiden pitää reagoida heti.

**Foot mode → Tempo only** jättää kompin käyntiin pitkänkin tauon jälkeen. Ensimmäinen isku asettaa uuden lähtöajan, seuraavat määräävät tempon. Aseta ensin yhdelle kytkimelle Stop. Auto continue säilyttää vanhan pysäytysviiveen.

**Long press → Repeat · finish bar** soittaa ensimmäisen fillin kokonaan ja lopettaa synkronoidun toiston tahdin lopussa. Vapaasti käynnistetty filli päättää oman kierroksensa. **Repeat · cut on release** katkaisee toiston seuraavalla ajoituspulssilla.

Päivitä sekä vastaanotin että H743 versioon v34. Vanha v28–v33-pankki luetaan säilyttäen aiemmat valinnat. Ota kortista varmuuskopio ennen uuden pankin tallentamista.

Palautuva kytkin laukeaa suljettaessa ja lukittuva kummallakin tilanvaihdolla. Käynnistyksessä luetaan nykytila ilman keinotekoista painallusta.

- Edellinen, seuraava tai suora valinta presetille 1–8.
- Soita/tauko käynnistää valitun grooven Loop-tilassa tai jäädyttää ja jatkaa nykyisen grooven vaihetta. Pysäytys palauttaa alun. Mykistys pysäyttää ja estää triggerit, toinen painallus vapauttaa ne.
- Kick, snare, hi-hat, ride tai crash soittaa yhden äänen nykyisestä setistä. Fillin asetukset tallennetaan presettiin. Symbaalivaihto vaihtaa grooven hi-hatin ja riden välillä.
- Äänenvoimakkuus muuttuu viiden prosenttiyksikön askelin. Tap tempo käyttää kahta peräkkäistä painallusta välillä 20–300 BPM ja palauttaa rytmin alkuun.

## Komppieditori

Avaa **Groove** ja valitse 6 askelta (3/4), 8 tai 16 askelta (4/4) tai 12 askelta (4/4-triolit). Jokaisella presetillä on yksi toistuva tahti ja kahdeksan raitaa. Napauta ruutua lisätäksesi tai poistaaksesi iskun. Samaan sarakkeeseen voi valita useita ääniä. Kapealla näytöllä ruudukko vierii vaakasuunnassa. Lyhyempi ruudukko piilottaa sen ulkopuoliset iskut.

**Load groove** avaa tehtaan tai selaimen kirjaston kompin. Esimerkiksi **Factory · Rock** näyttää alkuperäisen kompin. Muokkaa ruudukkoa, anna nimi ja paina **Save groove**. Oma versio löytyy luettelosta kohdasta **Saved**. Alkuperäinen säilyy, vaikka käyttäisit samaa nimeä. **Transfer a groove** siirtää kuvion JSON-tiedostona toiseen selaimeen.

Muokkaus valitsee **Custom groove** -kompin ja säilyttää poljentatilan, tempon ja rumpusetin. **Listen** siirtää nykyiset asetukset kokeilupankkiin ja käynnistää toiston. Paina pysäytystä ja käynnistä kuuntelu uudelleen muutosten jälkeen. Askelosoitin perustuu selaimen kelloon. **Save preset and switches** kirjoittaa pankin SD-kortille. Jos käytät muuta soittotapaa, voit palata ohjelmoituun kuvioon valitsemalla myöhemmin **Custom groove**. Tom drive on toinen, valmiiksi ohjelmoitu tomikomppi.

## Fillit ja presetin vaihto

Jokaisella kahdeksalla presetillä on kaksi itsenäistä filliä. Avaa **Presets**, valitse paikka ja paina **Load** ennen muokkausta. Avaa sitten **Fills**.

1. Valitse **Fill A** tai **Fill B**. Molemmat käyttävät presetin rumpusettiä. Oletuspituus on yksi tahti. A:n lähtökuvio käyttää virveliä ja B:n tomeja. Napauta ruutuja muokataksesi rytmiä.
2. Yksi sarake on kuudestoistaosa. Nelijakoisessa tahdissa on pituuden mukaan 4, 8, 16 tai 32 saraketta, kolmijakoisessa 3, 6, 12 tai 24. Lyhentäminen piilottaa ylimenevät askeleet. Tyhjennys poistaa valitun fillin kaikki 32 askelta.
3. **Listen** kokeilee filliä heti. **Copy A → B** kopioi kuvion ja fillin asetukset aktiiviseen B-paikkaan. Valitse A kopioidaksesi toiseen suuntaan.
4. Valitse **While playing FS1 → A and FS2 → B** tai määritä kytkimet erikseen Switches-välilehdellä. Oikotie säilyttää taukotoiminnot. Kytkinvalinnat ovat yhteiset, kuviot ja filliasetukset vaihtuvat presetin mukana. Simulaattorin oletuksena on tämä kytkinpari.
5. Paina **Save preset and switches** tallentaaksesi molemmat fillit SD-kortille. Kokeilu ja kuuntelu käyttävät RAM-pankkia. Uusi fillipyyntö korvaa soivan tai jonossa olevan fillin. Vanhassa pankissa alkuperäinen filli siirtyy A:ksi ja B saa tomit.

- Fills-sivulla valitaan aloitus heti, seuraavalla neljäsosalla, seuraavalla puolitahtirajalla, tahdin loppuun tai seuraavan tahdin alussa. Ilman käyvää komppikelloa filli alkaa heti. Tahdin loppuun odottaa ensimmäistä alkukohtaa, jossa koko filli ehtii päättyä tahtirajalle.
- Pituus on ¼, ½, 1 tai 2 tahtia. Taustakomppi voidaan korvata tai jättää alle. Lopun crash valitaan erikseen.
- Vanhat erillistä WAV-ääntä käyttävät fillit säilyvät. Ruudukon muokkaus vaihtaa tällaisen fillin käyttämään rumpusettiä. Palautuvan kytkimen pitäminen pohjassa voi toistaa filliä. Lyhyt painallus soittaa vähintään valitun pituuden. Lukittuvalla kytkimellä tehdään yksi filli per tilanvaihto.
- Presetinvaihto käyttää lähtöpresetin valintaa heti, seuraava isku, puolitahti tai tahti. Viimeinen pyyntö voittaa. Tauko ja pysäytys peruuttavat jonon. Uusi preset korvaa kesken olevan fillin. Suuri setti on valmisteltava [välimuistiin](../Prototype_2_STM32F405/audio_latency/H743.md#tahdistus-ja-tomit) ennen tahdistettua vaihtoa.

## Rumpusetit kappaleiden välillä

1. Avaa **Samples**, valitse tallennuspaikka 1 ja lähetä oma Rock-paketti. Avaa **Presets**, valitse preset 1 ja setti 1, kirjoita nimeksi Rock ja tallenna. Setin nimi on yhteinen kaikille sitä käyttäville preseteille. Käytä enintään 16 tulostuvaa ASCII-merkkiä ilman pystyviivaa.
2. Lähetä toinen paketti paikkaan 5. Liitä se presettiin 2 nimellä 80's Pop. Numerot lisätään näyttönimiin automaattisesti. **Load** palauttaa tallennetun presetin, kun taas pelkkä preset-valikon valinta vaihtaa tallennuskohdetta.
3. Sulje Wi-Fi ja kokeile FS1/FS2-vaihtoa molempiin suuntiin. Pysäytettynä vaihto tapahtuu heti. Tarkista nimi näytöltä ennen seuraavaa kappaletta. Testaa erityisesti [suurten settien välimuisti](../Prototype_2_STM32F405/audio_latency/H743.md#preset-ja-rumpusetti) ennen keikkaa.

## Samplet ja tiedostot

Koekuuntelu soittaa pedaalin nykyisen äänen. Siirrä valmis KIT.DSB tai valitse viisi PCM16 WAV-tiedostoa järjestyksessä kick, snare, hi-hat, ride ja crash. Lisää halutessasi korkea, keskimmäinen ja matala tomi. Tyhjä tomipaikka käyttää synteesiä. Selain muuntaa 44,1/48 kHz mono- ja stereoäänet 48 kHz monoksi. Käytä omia ääniä. Aktivoi uusi setti lataamalla siihen liitetty preset tai käyttämällä Kokeile- tai Tallenna-painiketta. [H743:n muistirajat ja CACHE.OK](../Prototype_2_STM32F405/audio_latency/H743.md) koskevat myös puhelinta.

Varmuuskopioi kortti. Älä katkaise virtaa kesken siirron. Laite vastaanottaa enintään 512 tavua UART-kehystä kohti, tarkistaa järjestyksen ja CRC:n sekä lukee DSB.NEW-tiedoston takaisin ennen vaihtoa. Paikat 1–8 käyttävät tiedostoja K01.DSB–K08.DSB sekä varakopioita K01.OLD–K08.OLD. Oletuspaikan edellinen kelvollinen KIT.DSB säilyy nimellä DSB.OLD. Jos KIT.DSB puuttuu, laite yrittää lukea DSB.OLD-tiedoston. FAT32:n tiedostojen vaihto voi keskeytyä sähkökatkossa. Tarkista siinä tapauksessa kortti tietokoneella ja siirrä mahdollinen DSB.NEW talteen ennen uutta siirtoa. Pankki käyttää vuorotellen DSB0.CFG- ja DSB1.CFG-tiedostoja. Vioittunut kohdetiedosto voi estää seuraavan tallennuksen. Säilytä toimiva kopio.

Editorissa ei ole yleistä tiedostoselainta, Bluetoothia eikä langatonta firmwarepäivitystä. Säädä LM393:n analoginen kynnys moduulista.

Paikallinen esikatselu syntyy projektin juuresta komennolla `python RemoteTrigger/preview.py`. Avaa `build/DigiStompBox-preview.html` selaimessa. Esikatselu käyttää simuloitua tilaa ja voi tallentaa WAV-tiedostoista luodun KIT.DSB:n tietokoneelle.

## Jatka-tilan pysäytysviive

Valitse **Presets → Auto stop delay** tai pedaalin **Auto stop delay**. Säätöalue on 1–10 sekuntia ja uusien presettien oletus 4 sekuntia. Aiemmin tallennettu arvo säilyy. Kun viimeisestä polkaisusta on kulunut vähintään asetettu viive ja 2,5 polkaisuväliä, näytölle tulee TAP TO STOP. Seuraava polkaisu pysäyttää kompin. Tallenna viive, alkulaskun pituus ja pysäytyksen crash presetin mukana. Päivitä H743 ja ESP32-vastaanotin yhdessä, koska asetusviestiin lisättiin kolme kenttää.


## Fillikirjasto

Avaa **Fills → Fill presets**, nimeä aktiivinen filli ja paina **Save fill**. Valitse toisesta presetistä Fill A tai Fill B ja lataa tallennettu kuvio asetuksineen valitsemalla **Load into A** tai **Load into B**. Tallenna muutos pedaalin SD-kortille painamalla **Save preset and switches**.

Kirjasto on selain- ja sivustokohtainen. Siirrä fillit simulaattorista pedaalin Wi-Fi-editoriin painikkeilla **Export to file** ja **Import from file**. JSON-tiedosto sisältää kaikki 32 askelta ja kuusi filliasetusta. Kohteen rumpusetti, tahtilaji, tempo ja yhteinen WAV säilyvät. Uudet fillit alkavat seuraavan tahdin alussa ilman automaattista loppucrashia.
