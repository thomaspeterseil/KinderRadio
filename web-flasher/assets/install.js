const status = document.querySelector('#release-status');
const browser = document.querySelector('#browser-status');
const installer = document.querySelector('#installer');
const supported = window.isSecureContext && 'serial' in navigator;
browser.textContent = !window.isSecureContext
  ? 'Für die USB-Installation muss diese Seite über HTTPS geöffnet werden.'
  : !('serial' in navigator)
    ? 'Dieser Browser bietet kein Web Serial. Bitte am Computer einen kompatiblen Browser verwenden.'
    : 'Dein Browser unterstützt die USB-Verbindung.';

async function json(url) {
  const response = await fetch(url, {cache:'no-store'});
  if (!response.ok) throw new Error('Datei nicht verfügbar.');
  return response.json();
}
async function init() {
  try {
    const releaseURL = new URL('../firmware/release.json', import.meta.url);
    const release = await json(releaseURL);
    if (release.status !== 'ready') { status.textContent = 'Vorbereitetes Paket: Lizenzprüfung noch offen. Kein freigegebenes Installationspaket.'; return; }
    if (!release.version || !release.manifest) throw new Error('Firmware-Freigabe unvollständig.');
    const manifestURL = new URL(release.manifest, releaseURL);
    if (manifestURL.origin !== location.origin) throw new Error('Firmware muss auf derselben Webseite liegen.');
    const manifest = await json(manifestURL);
    if (manifest.name !== 'KinderRadio' || manifest.version !== release.version || manifest.builds?.length !== 1 || manifest.builds[0].chipFamily !== 'ESP32-S3') throw new Error('Firmware passt nicht zur Freigabe.');
    const parts = manifest.builds[0].parts;
    if (!Array.isArray(parts) || !parts.length) throw new Error('Firmware-Dateien fehlen.');
    let end = 0;
    for (const part of [...parts].sort((a,b)=>a.offset-b.offset)) {
      if (!Number.isSafeInteger(part.offset) || part.offset < end || typeof part.path !== 'string' || !part.path.endsWith('.bin')) throw new Error('Ungültige Flash-Aufteilung.');
      const url = new URL(part.path, manifestURL);
      if (url.origin !== location.origin) throw new Error('Ungültiger Firmware-Pfad.');
      const response = await fetch(url, {cache:'no-store'});
      if (!response.ok) throw new Error('Firmware-Datei fehlt.');
      const bytes = await response.arrayBuffer();
      if (!bytes.byteLength) throw new Error('Firmware-Datei ist leer.');
      const hash = Array.from(new Uint8Array(await crypto.subtle.digest('SHA-256', bytes)), n=>n.toString(16).padStart(2,'0')).join('');
      if (release.sha256?.[part.path] !== hash) throw new Error('Firmware-Prüfsumme stimmt nicht.');
      end = part.offset + bytes.byteLength;
    }
    document.querySelector('#version').textContent = 'Version ' + release.version;
    status.textContent = 'Firmware-Paket geprüft und zum Installieren bereit. Bitte vorher vorhandene Einstellungen sichern.';
    if (!supported) return;
    status.textContent = 'USB-Flasher wird geladen …';
    await import('https://unpkg.com/esp-web-tools@10.1.0/dist/web/install-button.js?module');
    await customElements.whenDefined('esp-web-install-button');
    const widget = document.createElement('esp-web-install-button');
    widget.setAttribute('manifest', manifestURL.href);
    const button = document.createElement('button');
    button.slot = 'activate'; button.textContent = 'Mit Radio verbinden';
    widget.append(button); installer.replaceChildren(widget);
    status.textContent = 'Firmware-Paket geprüft. Du kannst dein Radio jetzt per USB verbinden.';
  } catch (error) {
    status.textContent = 'Installation nicht verfügbar: ' + error.message;
  }
}
init();
