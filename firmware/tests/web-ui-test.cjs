// Prueba de la interfaz en Chromium con API simulada, sin ESP32 fisico.
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const { chromium } = require(process.env.PLAYWRIGHT_MODULE || 'playwright');
(async () => {
  const html = fs.readFileSync(path.join(__dirname, '../web/panel.html'), 'utf8');
  const values = [900, 0, 92, null, 12.34, null, 28, 0.35, 25, 3, 14.1, -2.3, 7.8, 12.5, 0.45, 0.62, 12.6, 4.61];
  const data = {
    state: 'OBD conectado', page: 0, mask: 0, rpmHz: 5.5, speedHz: 5,
    reference: 14.7, afr: null,
    fields: values.map((value, i) => ({
      support: value === null ? 0 : 1, value, age: value === null ? null : 100,
      stale: false, digits: [5, 14, 15].includes(i) ? 3 : [4, 7, 10, 17].includes(i) ? 2 : [11, 12, 13, 16].includes(i) ? 1 : 0
    }))
  };
  let failLive = false;
  const posts = [], errors = [];
  const browser = await chromium.launch({
    headless: true, executablePath: process.env.CHROMIUM_EXECUTABLE_PATH || undefined,
    args: ['--no-sandbox']
  });
  try {
    const page = await browser.newPage({ viewport: { width: 390, height: 844 }, isMobile: true });
    page.on('pageerror', error => errors.push(error.message));
    await page.route('http://golf.local/**', async route => {
      const request = route.request(), url = new URL(request.url());
      if (request.method() === 'POST') {
        assert.equal(request.headers()['x-golf-token'], 'test-token');
        posts.push({ path: url.pathname, data: new URLSearchParams(request.postData()) });
        return route.fulfill({ status: 200, contentType: 'text/plain', body: 'Guardado' });
      }
      if (url.pathname === '/api/live') {
        if (failLive) return route.abort();
        return route.fulfill({ status: 200, contentType: 'application/json', body: JSON.stringify(data) });
      }
      if (url.pathname === '/api/vag') return route.fulfill({ status: 200, contentType: 'application/json', body: JSON.stringify({ bloque: 2, estado: 'ok',
        valores: [{ texto: '1880 rpm', formula: 1, a: 200, b: 47 }, { texto: '25.0 %', formula: 2, a: 1, b: 125 }, { texto: '3.20 ms', formula: 15, a: 32, b: 10 }, { texto: '4.29 g/s', formula: 25, a: 1, b: 3 }],
        registro: 'ATPC -> OK ; 1089 -> 50 89 ; 2102 -> 61 02 ...' }) });
      if (url.pathname === '/api/token') return route.fulfill({ status: 200, contentType: 'text/plain', body: 'test-token' });
      if (url.pathname === '/api/config') return route.fulfill({
        status: 200, contentType: 'application/json', body: JSON.stringify({ name: 'ELM 327', mac: '', screens: '3,0,1,2,16;3,11,12,14,13;4,1,255,255,255' })
      });
      return route.fulfill({ status: 200, contentType: 'text/html', body: html });
    });
    await page.goto('http://golf.local/');
    await page.waitForFunction(() => document.querySelectorAll('#cards .card').length === 19);
    assert.equal(await page.locator('#cards .value').nth(0).textContent(), '900');
    assert.equal(await page.locator('#cards .value').nth(1).textContent(), '0');
    assert.equal(await page.locator('#cards .value').nth(3).textContent(), 'N/D');
    assert.equal(await page.locator('#cards .value').nth(4).textContent(), '12.34');
    assert.equal(await page.locator('#cards .value').nth(18).textContent(), 'N/D');
    // Datos nuevos del Golf 2.0 8V: correcciones, avance, sondas O2 y bateria.
    assert.equal(await page.locator('#cards .value').nth(11).textContent(), '-2.3');
    assert.equal(await page.locator('#cards .value').nth(14).textContent(), '0.450');
    assert.equal(await page.locator('#cards .value').nth(16).textContent(), '12.6');
    assert.equal(await page.locator('#cards .card').nth(16).locator('div').first().textContent(), 'Batería (medida por el ELM327)');
    assert(await page.locator('#extras input[value="5"]').isDisabled());
    assert(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth));
    await page.getByRole('button', { name: 'Pantalla 2' }).click();
    await page.waitForFunction(() => document.querySelector('#msg').textContent.includes('Pantalla 2 en la OLED'));
    assert.equal(posts.at(-1).path, '/api/page');
    assert.equal(posts.at(-1).data.get('page'), '1');
    // Marcar una casilla la aplica sola, sin otro boton.
    await page.locator('#extras input[value="4"]').check();
    await page.waitForFunction(() => document.querySelector('#msg').textContent.includes('se consulta'));
    assert.equal(posts.at(-1).data.get('mask'), '16');
    // Cada casilla dice si el auto no informa el dato.
    assert((await page.locator('#extras label').nth(5).textContent()).includes('este auto no lo informa'));
    await page.getByRole('button', { name: 'Quitar todas (priorizar velocidad)' }).click();
    await page.waitForTimeout(100);
    assert.equal(posts.at(-1).data.get('mask'), '0');
    await page.locator('#name').fill('OBDII');
    await page.locator('#pin').fill('0000');
    await page.getByRole('button', { name: 'Guardar', exact: true }).click();
    await page.waitForFunction(() => document.querySelector('#msg').textContent === 'Guardado');
    assert.equal(posts.at(-1).data.get('name'), 'OBDII');
    assert.equal(posts.at(-1).data.get('pin'), '0000');
    assert.equal(await page.locator('#pin').inputValue(), '');
    data.fields[5] = { support: 1, value: 1, age: 50, stale: false, digits: 3 };
    data.afr = 14.7;
    await page.waitForFunction(() => document.querySelectorAll('#cards .value')[18].textContent === '14.70');
    if (process.env.GOLF_SCREENSHOT) await page.screenshot({ path: process.env.GOLF_SCREENSHOT, fullPage: true });
    // Modo configuracion: Bluetooth apagado hasta pulsar Conectar.
    data.bt = false;
    await page.waitForFunction(() => document.querySelector('#status').textContent.includes('Bluetooth apagado'));
    posts.length = 0;
    await page.fill('#name', 'OBDII');
    await page.check('#solo');
    await page.evaluate(() => { document.querySelector('#msg').textContent = ''; });
    await page.getByRole('button', { name: 'Conectar al ELM327' }).click();
    for (let i = 0; i < 50 && posts.length < 2; i++) await page.waitForTimeout(100);
    await page.waitForFunction(() => document.querySelector('#msg').textContent === 'Guardado');
    assert.deepEqual(posts.map(p => p.path), ['/api/config', '/api/connect']);
    assert.equal(posts[0].data.get('name'), 'OBDII');
    assert.equal(posts[1].data.get('soloPantalla'), '1');
    assert.equal(posts[0].data.get('ble'), '1');  // BLE por defecto
    // Adaptadores BLE vistos cerca: se muestran para elegir el nombre.
    data.found = 'OBDII, SLEVE EVO';
    await page.waitForFunction(() => document.querySelector('#found').textContent.includes('OBDII, SLEVE EVO'));
    data.bt = true;
    // Actualizar firmware: la imagen completa de 4 MB se rechaza en la pagina.
    await page.setInputFiles('#fw', { name: 'GolfDashboard-ESP32-WROOM32-4MB.bin', mimeType: 'application/octet-stream', buffer: Buffer.alloc(4194304, 0xff) });
    await page.getByRole('button', { name: 'Actualizar firmware' }).click();
    await page.waitForFunction(() => document.querySelector('#msg').textContent.includes('archivo completo de 4 MB'));
    // Un archivo de actualizacion se sube con la clave de sesion.
    posts.length = 0;
    await page.setInputFiles('#fw', { name: 'GolfDashboard-actualizacion.bin', mimeType: 'application/octet-stream', buffer: Buffer.from([0xe9, 1, 2, 3]) });
    await page.getByRole('button', { name: 'Actualizar firmware' }).click();
    for (let i = 0; i < 50 && !posts.some(p => p.path === '/api/update'); i++) await page.waitForTimeout(100);
    assert(posts.some(p => p.path === '/api/update'), 'no se envio la actualizacion');
    // Editor de pantallas: 3 filas cargadas desde la configuracion.
    await page.waitForFunction(() => document.querySelectorAll('#screens .screen').length === 3);
    const third = page.locator('#screens .screen').nth(2);
    assert.equal(await third.locator('select').first().inputValue(), '4');           // tacometro
    assert.equal(await third.locator('select').nth(2).isHidden(), true);              // usa 1 dato
    await third.locator('select').first().selectOption('1');                          // 1 dato grande
    await third.locator('select').nth(1).selectOption('16');                          // bateria
    posts.length = 0;
    await page.getByRole('button', { name: 'Guardar pantallas' }).click();
    for (let i = 0; i < 50 && !posts.some(p => p.path === '/api/screens'); i++) await page.waitForTimeout(100);
    assert.equal(posts.find(p => p.path === '/api/screens').data.get('screens'), '3,0,1,2,16;3,11,12,14,13;1,16,255,255,255');
    // Bloques VAG: pide el bloque y muestra sus 4 valores con la formula.
    posts.length = 0;
    await page.getByRole('button', { name: 'Leer bloque' }).click();
    await page.waitForFunction(() => document.querySelector('#vagOut').textContent.includes('4.29 g/s'), null, { timeout: 8000 });
    assert.equal(posts.find(p => p.path === '/api/vag').data.get('block'), '2');
    assert((await page.locator('#vagLog').textContent()).includes('1089 -> 50 89'));
    // Firmware anterior con 11 datos: la pagina no debe romperse.
    { const all = data.fields; data.fields = all.slice(0, 11); await page.waitForTimeout(1200);
      assert.equal(await page.locator('#cards .value').nth(16).textContent(), '—'); data.fields = all; }
    // Diesel informado por la ECU (PID 51): la referencia del AFR cambia y se indica.
    data.fuel = 'diesel'; data.reference = 14.5;
    await page.waitForFunction(() => document.querySelector('#cards').lastElementChild.textContent.includes('14.50 (diesel, informado por la ECU)'));
    failLive = true;
    await page.waitForFunction(() => document.querySelector('#status').textContent.includes('Sin respuesta del ESP32'));
    assert((await page.locator('#cards .value').allTextContents()).every(x => x === '—'));
    // Tras un corte espera 2 s antes de reintentar (no amontona pedidos) y se recupera sola.
    failLive = false;
    const t0 = Date.now();
    await page.waitForFunction(() => document.querySelector('#status').textContent.startsWith('OBD conectado'), null, { timeout: 6000 });
    assert(Date.now() - t0 < 5000, 'la pagina tardo demasiado en recuperarse');
    // Mientras busca el ELM indica como corregir el nombre.
    data.state = 'Conectando Bluetooth';
    await page.waitForFunction(() => document.querySelector('#status').textContent.includes('nombre Bluetooth exacto'));
    assert.deepEqual(errors, []);
    console.log('Interfaz movil correcta: datos, N/D, extras, configuracion, AFR, desconexion, recuperacion y aviso de busqueda. API simulada.');
  } finally { await browser.close(); }
})().catch(error => { console.error(error); process.exit(1); });
