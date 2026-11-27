# KinderRadio

Ein einfach bedienbares Internetradio für Kinder und Erwachsene, mit Podcasts, lokalen Audiodateien, Encoder-Bedienung und optionalem RFID-Leser.

KinderRadio ist eine eigenständig angepasste Variante von [yoRadio von e2002](https://github.com/e2002/yoradio), kein offizielles yoRadio-Release. Die ursprünglichen Autorinnen und Autoren und die Autoren der enthaltenen Bibliotheken behalten ihre Rechte. Betreuung des KinderRadio-Projekts: Thomas Peterseil. Projektseite: https://kinderradio.eu/

**Vorbereiteter Repository-Stand: 2.1.10, 27. November 2026. Lizenzprüfung noch offen.** Dieses Paket ist noch keine abschließend geprüfte Veröffentlichung. Insbesondere die Lizenzkette der übernommenen Helix-Decoder und einiger älterer eingebetteter Bibliotheken ist ungeklärt. Details und nächste Schritte: [offene Lizenzfragen](docs/LICENSING_REVIEW.md).

## Funktionen

- Internetradio und Senderverwaltung mit CSV-Import/-Export
- Podcasts mit Episodenauswahl, Abspielpositionen und bei geeigneten Servern Wiedergabe während des Downloads
- SD-Dateiverwaltung, Uploads, Ordnerwiedergabe und Playlists
- Pause/Fortsetzen von Podcasts und lokalen Audiodateien per Encoder
- Optionaler RC522 mit RFID-Zuordnungen
- WLAN-Assistent, OLED-Statusanzeigen und optionale Akkuanzeige
- Österreichische Zeit mit Sommer-/Winterzeit

## Hardware dieses Standes

ESP32-S3-Zero mit QSPI-PSRAM, SH1106-OLED, MAX98357A und Drehencoder. Diese Konfiguration gilt nicht für das große klassische ESP32-Board. Die verbindliche Pinbelegung steht in [myoptions.h](yoRadio/myoptions.h).

## Herkunft und Lizenz

Die Softwarebasis yoRadio wird unter der GNU GPL Version 3 veröffentlicht; der unveränderte Lizenztext liegt in [LICENSE](LICENSE). Eigenständige KinderRadio-Ergänzungen und die hier hinzugefügten Build-Werkzeuge werden unter GPLv3 bereitgestellt. Enthaltene Drittkomponenten behalten ihre jeweiligen Bedingungen; die GPL-Datei ersetzt keine abweichenden oder noch ungeklärten Drittanbieterrechte.

[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) enthält die Zuordnung und den Prüfstatus. Die Software wird ohne Gewährleistung im Umfang der jeweiligen Lizenz bereitgestellt. Weitergabe und Änderungen sind nach deren Bedingungen möglich. Gehäuse, Logos, Fotos und Medieninhalte sind durch diese Softwarelizenz nicht automatisch mitlizenziert; CAD-Dateien und Medien sind nicht Bestandteil dieses Pakets.

Die MP3-/AAC-Decoder stammen bereits aus der übernommenen yoRadio-Basis und werden weitergeführt. Vorhandene MP3-Korrekturen sind im [Herkunftsnachweis](docs/PROVENANCE.md#übernommene-helix-decoder) aufgeführt. Diese Repository-Aufbereitung verändert die Audiowiedergabe nicht.

## Einstieg

- [Build-Anleitung](docs/BUILD.md)
- [GitHub-Fork vorbereiten](docs/GITHUB.md)
- [Änderungsübersicht](CHANGELOG.md)
- [Dateibezogene Änderungsnachweise](docs/MODIFIED_FILES.json)
- [Provenienz und Abgrenzung](docs/PROVENANCE.md)
- [Upstream-README, unverändert archiviert](docs/UPSTREAM-README.md)

Alle dokumentierten KinderRadio-Änderungen gegenüber der vorhandenen Originalkopie sind in MODIFIED_FILES.json als geändert/neu gekennzeichnet. Das Datum dokumentiert diesen zusammengestellten Stand, nicht erfundene historische Commit-Daten.

## Prüfumfang

Die Firmwarebasis 2.1.10 wurde kompiliert und mit 28 Host-Regressionsprüfungen geprüft. Tests simulieren Netzwerk, Dateisystem und Teile der Hardware. Das ist kein Hör- oder Hardware-Dauertest. Die Ergebnisse der ursprünglichen Firmwareprüfung liegen unter evidence/. Neu erzeugte Build-Ergebnisse liegen lokal unter .build/ oder im angegebenen Build-Verzeichnis.
