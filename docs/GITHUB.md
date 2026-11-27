# Als echten yoRadio-Fork auf GitHub vorbereiten

Vor öffentlicher Veröffentlichung zunächst die offenen Punkte in LICENSING_REVIEW.md klären. Dieses Paket lädt nichts hoch und erstellt keinen GitHub-Fork.

1. https://github.com/e2002/yoradio öffnen und GitHubs Fork-Funktion verwenden; Repository kann z. B. KinderRadio heißen.
2. Den Fork lokal klonen und einen Arbeitsbranch anlegen. Die `.git`-Historie niemals durch dieses Paket ersetzen.
3. Die Dateien dieses Pakets in den Checkout übernehmen. Vorhandene Upstream-Dateien nicht pauschal löschen. Im lokalen Checkout insbesondere den übernommenen `yoRadio/`-Baum mit dem hier vorbereiteten Stand vergleichen, damit inzwischen hinzugekommene Upstream-Dateien nicht unbeabsichtigt mitkompiliert werden. Das ist eine Integration, kein blindes Überkopieren in den neuesten Upstream.
4. Den Diff prüfen. README ersetzt die Startseite; die Originalfassung steht zusätzlich in docs/UPSTREAM-README.md. Lizenzdateien und Copyright-Angaben erhalten.
5. Den exakt integrierten Baum mit tools/build.py und tools/run_checks.py prüfen. Keine privaten WLAN-Dateien, lokalen Backups, `.env`-Dateien, personenbezogenen Einstellungen oder SD-Inhalte hinzufügen.
6. Die geprüften Änderungen können bereits lokal in einem Arbeitsbranch committed werden. Vor dem öffentlichen Push die offenen Lizenzfragen klären. Den tatsächlich veröffentlichten Quellstand anschließend z. B. mit `v2.1.10` taggen. Ein gleichnamiges Release nur dann verwenden, wenn es wirklich dieser Quellstand ist; ansonsten neue Versionsnummer wählen.
7. Für Firmware-Downloads das zugehörige Quellarchiv anbieten. Auf kinderradio.eu direkt beim Flasher einen Link auf dieses versionierte Archiv oder den passenden Release-Quellstand setzen.

Das vorbereitete ZIP ist ein Import-/Prüfpaket, kein Ersatz für die Upstream-Git-Historie. Build-Artefakte gehören in Releases, nicht in jeden Quellcode-Commit. Ein zusätzlicher „Nicht kommerziell“-Vorbehalt darf nicht an die GPL-Software angehängt werden.

## Vorbereiteter Commit

Vorschlag: `Prepare KinderRadio 2.1.10 fork with provenance and build documentation`. Die übernommenen Decoder bleiben im vorhandenen KinderRadio-Stand erhalten. Keine neue Upstream-Version beim Import nebenbei einmischen. Dieses Paket enthält keine Git-Historie und ist noch nicht auf GitHub veröffentlicht.
