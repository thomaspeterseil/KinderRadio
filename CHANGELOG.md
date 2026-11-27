# KinderRadio-Änderungen

Zusammengestellter und als modifiziert gekennzeichneter Stand: 2026-11-27. Keine Behauptung einer vollständigen ursprünglichen Git-Historie.

## 2.1.10

- Podcast-Wiederverbindung in einem separaten Task mit sicherem Verbindungsbesitz bei Abbruch.
- Kein vorzeitiges Dateiende während noch ausstehender Podcast-Dateifinalisierung.
- Interne Stream-Neustarts umgehen die begrenzte Fehlerbehandlung nicht mehr.
- I²S-Initialisierungsstille gilt nicht als gestartete Wiedergabe.
- Vorgemerkte Encoder-Eingaben werden beim Stoppen verworfen.

## 2.1.9

- Pause/Fortsetzen bei Podcasts und lokalen Dateien.
- Wiedergabesymbol und Statusanzeigen.
- Begrenzte Wiederholungen bei ausgewählten SD- und Netzwerkfehlern.

## Frühere KinderRadio-Erweiterungen gegenüber der vorhandenen yoRadio-Basis

WLAN-Assistent, KinderRadio-Benennung, österreichische Zeit, Admin-Oberfläche, Podcasts und Abspielpositionen, progressive MP3-Downloads, SD-Verwaltung und Uploads, Playlists, RFID-Zuordnungen, Akkuanzeige, QR-Code zum Webinterface, CSV-Senderverwaltung und zahlreiche Stabilitätskorrekturen.

## Repository-Aufbereitung vom 2026-11-27

README, Lizenzinventar und Prüfstatus, Kopien vorhandener Lizenztexte, recherchierte Lizenzreferenzen, portable Build-/Paket-Werkzeuge, editierbare Webdateien, Fork-Anleitung und Herkunftsnachweise ergänzt. Firmwarefunktionalität gegenüber 2.1.10 unverändert. Generierte gzip-Dateien wurden aus den mitgelieferten Textquellen reproduzierbar neu erstellt.

### Ergänzte Herkunftsdokumentation

Weiterführung der übernommenen Helix-Decoder ausdrücklich dokumentiert; AAC-Identität und bestehende MP3-Anpassungen gegen das Originalarchiv mit Prüfsummen belegt. Keine Änderungen an Firmware, Bibliotheken oder Hardwarekonfiguration.
