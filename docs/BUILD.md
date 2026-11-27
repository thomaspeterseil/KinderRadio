# Bauen und Paket erzeugen

## Voraussetzungen

Python 3, Arduino CLI und Arduino-ESP32 **3.1.1**. Die vier externen Bibliotheken in `libraries/` sind Bestandteil dieses Quellstands und werden explizit verwendet: ArduinoJson 7.3.1, Adafruit GFX 1.12.0, BusIO 1.17.0, SH110X 2.1.12. Die GFX-Dateien nicht blind gegen neue Versionen austauschen (Schrift-/Zeichenanpassungen).

Arduino-Boardmanager-URL: https://espressif.github.io/arduino-esp32/package_esp32_index.json

```sh
arduino-cli core update-index --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core install esp32:esp32@3.1.1 --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
python3 tools/build.py
```

Bei einer anderen CLI-Installation: `python3 tools/build.py --cli /pfad/arduino-cli --config /pfad/arduino-cli.yaml`. Es werden keine persönlichen absoluten Pfade vorausgesetzt. Plattform-/Toolchain-Quellen und Lizenzen kommen aus der angegebenen Espressif-Version; siehe THIRD_PARTY_NOTICES.md.

FQBN: `esp32:esp32:esp32s3:PartitionScheme=min_spiffs,CDCOnBoot=cdc,PSRAM=enabled`.

## Webdateien bearbeiten

Die editierbaren Dateien liegen in `web/`. `python3 tools/generate_web.py` erzeugt gzip-Dateien und den eingebetteten Header `yoRadio/src/core/classic_page.h`. Das Build-Skript führt dies automatisch aus. `--check` prüft den Stand ohne Schreiben. Keine Änderung nur an komprimierten Dateien oder nur am Header vornehmen.

## Lokales Flash-Paket

```sh
python3 tools/package_release.py --esp32-package /pfad/zum/Arduino-Datenverzeichnis/packages/esp32
```

Unter macOS liegt dieses Verzeichnis häufig unter `~/Library/Arduino15/packages/esp32`; der tatsächliche Ort hängt von der CLI-Konfiguration ab. Die Werkzeuge können mit `--esptool` und `--mkspiffs` explizit angegeben werden. Für andere Betriebssysteme sind ggf. andere Programmdateinamen nötig. Das Paket wurde unter macOS geprüft; eine plattformübergreifende Prüfung wird nicht behauptet.

Ergebnis unter `dist/2.1.10/`: Web-Flasher, Firmware, Manifest, Prüfsummen und **vollständiges Quellarchiv einschließlich Build-Werkzeugen und Lizenzdokumentation**. Flash-Adressen werden gegen die echte Partitionstabelle geprüft: zusammengeführtes Image ab 0, SPIFFS ab 0x3d0000. Die einzelne Application-Datei ist für das vorhandene OTA-Update vorgesehen, nicht zum Flashen ab Adresse 0.

Wegen offener Lizenzfragen bleibt ein neu zusammengestelltes Release im Status `draft`; der Flasher bietet es nicht automatisch an. Nach tatsächlicher Klärung die Belege ergänzen und `licenseReview` in release-info.json auf `closed` setzen; erst dann ein neues Paket erzeugen. Das Feld ist eine organisatorische Kennzeichnung, kein automatisches Rechtsgutachten.

## Tests

Benötigt Python 3, clang++ mit AddressSanitizer/UndefinedBehaviorSanitizer sowie Node.js:

```sh
python3 tools/run_checks.py
```

Ein eigener Node-Pfad ist über `--node` möglich. Die 28 aufgerufenen Prüfungen laufen ohne Radio. Weitere UI-/Versuchsskripte unter tests/ sind nicht Teil dieser geprüften Suite und teils historische Entwicklungswerkzeuge.
