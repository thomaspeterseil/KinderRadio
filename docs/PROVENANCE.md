# Herkunft

Die lokale Basis stammt aus dem vom Projektbetreiber bereitgestellten Originalarchiv kinderradio072026.zip. Der Basisbaum enthält YOVERSION 0.9.720 und verweist auf https://github.com/e2002/yoradio. Ein exakt zugeordneter Upstream-Commit wurde für diese Archivkopie nicht nachgewiesen. Deshalb wird keine erfundene Commit-ID oder Upstream-Versionsgleichheit behauptet.

MODIFIED_FILES.json vergleicht die Firmwaredateien mit dieser vorhandenen Originalkopie. Unveränderte Fremdkomponenten werden dadurch nicht zu eigenen KinderRadio-Werken. Neu im Vergleich zur Originalkopie heißt ebenfalls nicht automatisch selbst geschrieben (z. B. MFRC522 und TinyXML2).

Der konkrete Firmware-Stand wurde aus dem geprüften KinderRadio-Paket 2.1.10 übernommen. Unter evidence/FIRMWARE_REFERENCE.json ist der Hash der zuvor erzeugten Firmware dokumentiert. Ein erneuter Build kann wegen Pfaden/Toolchain/Metadaten abweichende Binärbytes ergeben; es wird keine bitidentische Reproduzierbarkeit behauptet.

Originale Kommentare und Copyright-Angaben bleiben im Quellcode erhalten. Der Upstream-README ist als docs/UPSTREAM-README.md unverändert archiviert. Beim tatsächlichen GitHub-Fork dessen Git-Historie erhalten; dieses Verzeichnis allein ist noch kein GitHub-Fork.

Für zukünftige Releases: Quellstand taggen, Build-Umgebung festhalten, vollständiges Quellarchiv neben Firmware und Web-Flasher anbieten. Nicht auf einen beliebigen späteren main-Stand als Quelle einer älteren Firmware verweisen.

## Übernommene Helix-Decoder

MP3 und AAC waren bereits in der bereitgestellten yoRadio-Originalkopie enthalten. KinderRadio führt diese Decoder weiter; für die Repository-Aufbereitung werden sie nicht ausgetauscht oder erneut verändert. Die Herkunft ist damit anhand der lokalen Originalkopie belegt, nicht eine abschließende Lizenzfreigabe.

Der Vergleich in [decoder-provenance.json](../evidence/decoder-provenance.json) enthält SHA-256-Prüfsummen beider Stände:

- AAC: Implementierung und Header sind bytegleich zur Originalkopie.
- MP3: Der Header ist bytegleich. In der Implementierung sind bereits zwei funktionale KinderRadio-Anpassungen enthalten: die Syncwort-Maske wurde von `0xf0` auf `0xe0` erweitert (MPEG-2.5), und die reservierte MPEG-Version wird zurückgewiesen. Außerdem unterscheiden sich teilweise Zeilenenden. Diese Änderungen bleiben erhalten.

Die Decoder sind daher als übernommene und im MP3-Fall angepasste Fremdkomponenten ausgewiesen, nicht als vollständig neu entwickelte KinderRadio-Software. Die offenen Lizenzbelege bleiben in [LICENSING_REVIEW.md](LICENSING_REVIEW.md) dokumentiert.

## Lokale Fork-Integration

Dieser Arbeitsbranch basiert auf dem GitHub-Fork https://github.com/thomaspeterseil/KinderRadio und dessen Commit `2fd3e388d528756f7db666b2261326a6ff234dc7`. Die Git-Historie bleibt erhalten. Dies belegt den Integrationsausgangspunkt; der exakte Commit des ursprünglich bereitgestellten ZIP-Archivs bleibt davon unabhängig ungeklärt. Im Firmware-Verzeichnis mussten keine zusätzlichen Upstream-Dateien entfernt werden.
