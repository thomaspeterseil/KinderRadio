# Offene Lizenzprüfung – Stand 2026-11-27

**Status: offen. Dieses Paket ist noch nicht abschließend für eine öffentliche Gesamtveröffentlichung geprüft.** Eine fehlende Zuordnung wird nicht durch eine pauschale GPL-Kopfzeile geheilt.

## Entscheidung für diesen Repository-Stand

Die vorhandenen Decoder werden weitergeführt; kein vorsorglicher Austausch und keine Änderung der Audiowiedergabe. Ihre Herkunft aus der bereitgestellten yoRadio-Originalkopie und die bestehenden MP3-Anpassungen sind in PROVENANCE.md mit Dateiprüfsummen dokumentiert. Diese Entscheidung schließt die offenen Lizenzfragen nicht. Eine Maintainer-Anfrage bleibt ein möglicher Schritt zur Ergänzung der Nachweise; sie wurde nicht versandt.

## Belegte Punkte

- yoRadio enthält GPLv3; die lokale Lizenz ist unverändert erhalten.
- Für ESP32-audioI2S wurde auch eine historische GPLv3-Lizenz gefunden (LICENSE-Commit 2e43c4089fd571d776e95d2a9f625eb4d7a80e16, 2019-09-05). Das beseitigt allein nicht die mögliche gesonderte Lizenzkette der eingebauten Decoder.
- Original-Lizenztexte von ArduinoJson, Adafruit-Bibliotheken, MFRC522 und TinyXML2 sind im Paket vorhanden.
- AsyncTCP/AsyncWebServer nennen LGPL 2.1 oder später im Quelltext; der passende vollständige Standardtext wurde ergänzt.

## Vor Veröffentlichung noch klären

1. **Helix-MP3/AAC:** Die Dateien nennen selbst libhelix. Vergleichsquellen enthalten RPSL/RCSL-Hinweise. Die FSF beschreibt RPSL 1.0 als GPL-inkompatibel. Für genau diese integrierte/angepasste Fassung muss daher eine passende Lizenzkette oder eine alternative Berechtigung belegt werden. Es wird weder ein festgestellter Verstoß noch eine bestätigte GPL-Freigabe behauptet. Bloßes Beilegen einer RPSL-Datei reicht nicht aus.
2. **Alte eingebettete Bibliotheken:** Bei einigen Displaytreibern, FLAC-/VS1053-Code, MQTT-/Touch-/Encoder-Komponenten fehlen im übernommenen Baum eindeutige vollständige Lizenzbelege oder die genaue Version. Die Tabelle in THIRD_PARTY_NOTICES.md benennt sie. Auch im S3-Build nicht benutzter, aber öffentlich mitgelieferter Quellcode benötigt eine geklärte Weitergabegrundlage.
3. **Webassets/Fonts:** Originalhinweise erhalten. Bei bearbeiteten Schriften, Logo-Dateien und älteren eingebetteten Webressourcen ist die Herkunft im Rahmen des Upstream-Pakets zusätzlich zu prüfen; keine fremden Senderlogos oder Mediendateien mitveröffentlichen.
4. **Build-Abhängigkeiten:** Die Espressif-Core-Version ist festgehalten. Für die Weitergabe kompletter Binärimages deren enthaltene Bibliotheken/SDK-Komponenten und gegebenenfalls zusätzliche Source-/Notice-Pflichten separat berücksichtigen. Der Installationsbefehl allein ersetzt solche Pflichten nicht.

Neu heruntergeladene Lizenzdateien unter LICENSES/upstream-reference/ sind mit URL und SHA-256 dokumentierte **Referenzen**. Eine heutige Lizenz darf nicht ohne Versionszuordnung als Beweis für alte vendorte Dateien verwendet werden. Die vorhandenen Originaltexte wurden nicht überschrieben.

## Quellen

- https://github.com/e2002/yoradio/blob/main/LICENSE
- https://github.com/schreibfaul1/ESP32-audioI2S/blob/2e43c4089fd571d776e95d2a9f625eb4d7a80e16/LICENSE
- https://github.com/earlephilhower/ESP8266Audio/blob/master/src/libhelix-aac/aacdec.c
- https://github.com/earlephilhower/ESP8266Audio/blob/master/src/libhelix-mp3/mp3dec.c
- https://www.gnu.org/licenses/license-list.html#RPSL
- GPLv3 Abschnitte 1, 4, 5 und 6: siehe LICENSE.

Nächster konkreter Schritt: Herkunft/Lizenz der betroffenen Fassungen bei den jeweiligen Maintainerinnen/Maintainern erfragen und die Antwort mit Versionsbezug dokumentieren. Ein unveröffentlichter Nachrichtenvorschlag liegt in MAINTAINER_QUESTION.txt. Falls keine passende Berechtigung nachweisbar ist, betroffene Komponenten durch eindeutig kompatible Implementierungen ersetzen und neu testen. Keine Nachricht wurde versandt.
