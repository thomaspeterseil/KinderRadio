# Drittanbieterhinweise

Stand: 2026-11-27. Dieses Inventar dokumentiert den vorliegenden Quellbaum. Es ist **keine Bestätigung**, dass sämtliche Lizenzketten bereits geklärt sind. Originale Copyright-/Lizenzangaben bleiben in den Dateien erhalten; Drittanbieterrechte werden durch die GPL-Hauptdatei nicht ersetzt.

## Mitgelieferte externe Bibliotheken

| Pfad / Version | Lizenz laut vorhandenem Text | Nachweis |
|---|---|---|
| libraries/ArduinoJson 7.3.1 | MIT, Benoît Blanchon | libraries/ArduinoJson/LICENSE.txt |
| libraries/Adafruit_GFX_Library 1.12.0 | BSD, Adafruit und Mitwirkende | libraries/Adafruit_GFX_Library/license.txt |
| libraries/Adafruit_BusIO 1.17.0 | MIT, Adafruit | libraries/Adafruit_BusIO/LICENSE |
| libraries/Adafruit_SH110X 2.1.12 | BSD, Adafruit und Mitwirkende | libraries/Adafruit_SH110X/license.txt |

Die genannten Dateien sind unverändert erhalten und zusätzlich in LICENSES/ kopiert. Änderungen an einzelnen Bibliotheks-/Fontdateien können aus der bereitgestellten Entwicklungsumgebung stammen; Versionsangaben sind nicht als Nachweis eines unveränderten offiziellen Library-ZIPs zu verstehen.

## Eingebettete Komponenten

| Bereich | Lizenz-/Prüfstatus | Herkunft | Beleg / noch nötig |
|---|---|---|---|
| `yoRadio/src/Adafruit_GC9106Ex` | BSD-Hinweise vorhanden; vollständige Zuordnung OFFEN | Autoren laut unverändert erhaltenen Dateiheadern | Nicht pauschal als neue KinderRadio-GPL-Dateien kennzeichnen |
| `yoRadio/src/Adafruit_GC9A01A` | BSD-Hinweise vorhanden; vollständige Zuordnung OFFEN | Autoren laut unverändert erhaltenen Dateiheadern | Nicht pauschal als neue KinderRadio-GPL-Dateien kennzeichnen |
| `yoRadio/src/Adafruit_ILI9225` | OFFEN: kein eindeutig zugeordneter vollständiger Lizenznachweis | Autoren laut unverändert erhaltenen Dateiheadern | Nicht pauschal als neue KinderRadio-GPL-Dateien kennzeichnen |
| `yoRadio/src/Adafruit_ST7796S` | BSD-Hinweise vorhanden; vollständige Zuordnung OFFEN | Autoren laut unverändert erhaltenen Dateiheadern | Nicht pauschal als neue KinderRadio-GPL-Dateien kennzeichnen |
| `yoRadio/src/AsyncWebServer` | LGPL-2.1-or-later laut erhaltenen Headern | Hristo Gochkov / ESPAsyncWebServer und AsyncTCP | LICENSES/LGPL-2.1-or-later.txt; versionsgenaue Herkunft ergänzen |
| `yoRadio/src/GT911_Touchscreen` | Apache-2.0-Upstreamreferenz, Zuordnung der lokalen Version OFFEN | TAMCTec / TAMC_GT911 | LICENSES/upstream-reference/TAMC_GT911-LICENSE.txt |
| `yoRadio/src/ILI9488` | OFFEN: kein eindeutig zugeordneter vollständiger Lizenznachweis | Autoren laut unverändert erhaltenen Dateiheadern | Nicht pauschal als neue KinderRadio-GPL-Dateien kennzeichnen |
| `yoRadio/src/IRremoteESP8266` | LGPL-Referenz beigefügt; lokale Version zuordnen | Ken Shirriff, David Conran und weitere Mitwirkende | Originalhinweise in Headern; LICENSES/upstream-reference/IRremoteESP8266-LICENSE.txt |
| `yoRadio/src/LiquidCrystalI2C` | OFFEN: kein eindeutig zugeordneter vollständiger Lizenznachweis | Autoren laut unverändert erhaltenen Dateiheadern | Nicht pauschal als neue KinderRadio-GPL-Dateien kennzeichnen |
| `yoRadio/src/MFRC522` | Unlicense | MFRC522-Autoren, u. a. Miguel Balboa und Community | Originaltext: yoRadio/src/MFRC522/UNLICENSE |
| `yoRadio/src/OneButton` | BSD-Stil laut Header; Referenz von Matthias Hertel beigefügt | Matthias Hertel | LICENSES/upstream-reference/OneButton-LICENSE.txt; Versionsabgleich offen |
| `yoRadio/src/SSD1322` | BSD-Hinweise vorhanden; vollständige Zuordnung OFFEN | Autoren laut unverändert erhaltenen Dateiheadern | Nicht pauschal als neue KinderRadio-GPL-Dateien kennzeichnen |
| `yoRadio/src/ST7920` | OFFEN: kein eindeutig zugeordneter vollständiger Lizenznachweis | Autoren laut unverändert erhaltenen Dateiheadern | Nicht pauschal als neue KinderRadio-GPL-Dateien kennzeichnen |
| `yoRadio/src/async-mqtt-client` | MIT-Upstreamreferenz, Zuordnung der lokalen Version OFFEN | Marvin Roger | LICENSES/upstream-reference/AsyncMqttClient-LICENSE.txt |
| `yoRadio/src/audioI2S` | GPLv3 auf Repository-Ebene; Decoder-Lizenzkette OFFEN | schreibfaul1 / Wolle; Helix/RealNetworks-Anteile separat prüfen | AudioEx.h und Decoder-Kopfzeilen; historische GPL-Referenz unter LICENSES/upstream-reference/ |
| `yoRadio/src/audioVS1053` | OFFEN: kein eindeutig zugeordneter vollständiger Lizenznachweis | Autoren laut unverändert erhaltenen Dateiheadern | Nicht pauschal als neue KinderRadio-GPL-Dateien kennzeichnen |
| `yoRadio/src/core` | yoRadio GPLv3 und KinderRadio-Anpassungen; enthaltene Einzelherkünfte beachten | e2002, yoRadio-Mitwirkende, KinderRadio-Projekt | LICENSE; CHANGELOG.md; docs/MODIFIED_FILES.json |
| `yoRadio/src/displays` | yoRadio-Integration plus bibliotheksabhängige Treiber | yoRadio und jeweilige Bibliotheksautoren | LICENSE und erhaltene Dateiheader; Schrift-/Treiberherkunft teilweise offen |
| `yoRadio/src/plugins` | yoRadio-Basis, einzelne Plugin-Hinweise beachten | yoRadio und Plugin-Autoren | LICENSE / erhaltene Header |
| `yoRadio/src/pluginsManager` | yoRadio-Basis | yoRadio-Autoren | LICENSE / erhaltene Header |
| `yoRadio/src/tinyxml2` | zlib-artige Bedingungen im erhaltenen LICENSE.txt | TinyXML2-Projekt / Lee Thomason und Mitwirkende | yoRadio/src/tinyxml2/LICENSE.txt; genaue Version nicht dokumentiert |
| `yoRadio/src/yoEncoder` | OFFEN: Header verweist auf ai-esp32-rotary-encoder | yoRadio / Igor Antolic als genannte Basis | Originalhinweise erhalten; genaue Bedingungen/Revision ergänzen |

## Build-Umgebung und Web-Flasher

Arduino-ESP32 3.1.1: https://github.com/espressif/arduino-esp32/tree/3.1.1 . Dessen Core, SDK und Bibliotheken enthalten unterschiedliche Lizenzbedingungen; sie werden vom Boardmanager installiert und nicht pauschal unter unsere Projektlizenz gestellt. Bei der Veröffentlichung fertiger Images ist auch deren jeweiliger Notice-/Quellcodeumfang zu berücksichtigen.

Der Web-Flasher lädt ESP Web Tools 10.1.0 zur Laufzeit von unpkg. Apache-2.0-Lizenzreferenz: LICENSES/upstream-reference/ESP-Web-Tools-LICENSE.txt, Quelle https://github.com/esphome/esp-web-tools/tree/10.1.0 . Der externe JavaScript-Import und seine weiteren Abhängigkeiten sind nicht im Firmwarequellbaum enthalten.

Webdateien unter web/ stammen aus der yoRadio-Basis oder den KinderRadio-Anpassungen; bearbeitbare Fassungen sind mitgeliefert. Originalnamen in Copyright-/Herkunftsangaben wurden nicht durch KinderRadio ersetzt. Logos/Schriften benötigen ihre eigene Herkunftsprüfung, soweit nicht eindeutig durch vorhandene Hinweise abgedeckt.

## Referenzdateien sind keine pauschale Lizenzänderung

LICENSES/local-copies.json enthält Hashes der bereits vorhandenen Lizenzdateien. LICENSES/upstream-reference/sources.json dokumentiert die recherchierten Original-URLs und Hashes. Die Referenzen enthalten auch aktuelle Upstreamtexte; deren Anwendung auf ältere vendorte Revisionen bleibt dort offen, wo kein Versionsnachweis vorliegt.

Besonders Helix-MP3/AAC darf nicht allein durch Kopieren der GPL-Datei als erledigt gelten. Siehe docs/LICENSING_REVIEW.md.

## Ergänzung zur Decoder-Herkunft

MP3 und AAC sind bereits in der bereitgestellten yoRadio-Originalkopie vorhanden. AAC ist bytegleich; die MP3-Implementierung enthält bestehende MPEG-2.5-/Header-Prüfungskorrekturen. Details: docs/PROVENANCE.md; Prüfsummen: evidence/decoder-provenance.json. Die Weiterführung stellt keine abschließende Klärung der Decoder-Lizenzkette dar.
