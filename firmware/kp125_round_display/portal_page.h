// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 12113775 Canada Inc.
//
// The settings page: separate HTML, CSS and JS so the content security policy needs no inline code.
#pragma once

static const char PAGE_HTML[] PROGMEM = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Display settings</title><link rel="stylesheet" href="/app.css"></head><body>
<h1>Display settings</h1>
<p id="msg" role="status"></p>
<form id="login">
  <label>Code shown on the display<input id="code" inputmode="numeric" autocomplete="off" maxlength="6" required></label>
  <button>Open settings</button>
</form>
<form id="settings" hidden>
  <fieldset><legend>Wi-Fi</legend>
    <label>Network name<input id="wifiSsid" maxlength="32" required></label>
    <label>Password<input id="wifiPass" type="password" maxlength="63" autocomplete="new-password"></label>
    <small>Leave blank to keep the saved one. Needed if the network name changes.</small>
    <label class="row"><input id="wifiOpen" type="checkbox">This network has no password</label>
  </fieldset>
  <fieldset><legend>Smart plugs</legend>
    <label>TP-Link account email<input id="kasaUser" type="email" maxlength="64" autocomplete="off"></label>
    <label>TP-Link password<input id="kasaPass" type="password" maxlength="64" autocomplete="new-password"></label>
    <small>Used only to read the plugs. They are never switched on or off.</small>
    <div id="plugs"></div>
    <button type="button" id="addPlug">Add plug</button>
  </fieldset>
  <fieldset><legend>Screen</legend>
    <label class="row"><input id="rotate" type="checkbox">Rotate through the pages by itself</label>
    <small>Pages to show, and seconds on each while rotating (3 to 600). A touch pauses it for a moment.</small>
    <div id="pages"></div>
    <label>Home page<select id="homePage"></select></label>
    <label>Return home after (seconds)<input id="returnSec" type="number" min="0" max="3600" required></label>
    <small>For Today, Month and 7 days when not rotating. 0 means never.</small>
    <label>Day brightness (10 to 255)<input id="dayBright" type="number" min="10" max="255" required></label>
    <label>Night brightness (0 to 255)<input id="nightBright" type="number" min="0" max="255" required></label>
    <label>Night starts at hour<input id="nightFrom" type="number" min="0" max="23" required></label>
    <label>Night ends at hour<input id="nightTo" type="number" min="0" max="23" required></label>
  </fieldset>
  <fieldset><legend>Power</legend>
    <label>Gauge maximum (watts)<input id="maxW" type="number" min="100" max="20000" required></label>
    <label>Price per kWh<input id="rate" type="number" min="0" max="10" step="any" required></label>
    <small>0 hides the cost.</small>
    <label>Currency symbol<input id="currency" maxlength="3" required></label>
    <label>Time zone<select id="tzPick"></select></label>
    <label>Time zone rule<input id="tz" maxlength="47" required></label>
    <label>Time server<input id="ntp" maxlength="47" required></label>
  </fieldset>
  <fieldset id="air"><legend>Air quality</legend>
    <label>Temperature correction (&deg;C)<input id="tempOffset" type="number" min="-20" max="20" step="0.1" required></label>
    <label>Upload address<input id="nasUrl" maxlength="95" placeholder="http://192.168.1.10:8787/ingest"></label>
    <small>Blank means no upload.</small>
    <label>Upload key<input id="nasKey" type="password" maxlength="79" autocomplete="new-password"></label>
    <small>Leave blank to keep the saved one. Needed if the address changes.</small>
    <label>Device name<input id="deviceId" maxlength="32" required></label>
    <label>Printer plug<select id="printerPlug"></select></label>
    <h3>Alert levels</h3>
    <small>The AIR page background turns from black to red between the two levels. The worst reading counts.</small>
    <div id="tint"></div>
    <small>PM2.5 number colour (&micro;g/m&sup3;): green up to, amber up to, red above.</small>
    <div class="pair"><input id="pmBand0" type="number" min="0" max="1000" step="any" required>
    <input id="pmBand1" type="number" min="0" max="1000" step="any" required></div>
  </fieldset>
  <button>Save and restart</button>
</form>
<script src="/app.js"></script></body></html>
)HTML";

static const char PAGE_CSS[] PROGMEM = R"CSS(
:root{color-scheme:light dark}
[hidden]{display:none!important}
body{font:16px system-ui,sans-serif;max-width:30rem;margin:0 auto;padding:1rem}
h1{font-size:1.4rem}
fieldset{border:1px solid #8886;border-radius:12px;margin:0 0 1rem;padding:.75rem}
legend{font-weight:600;padding:0 .4rem}
label{display:block;margin:.6rem 0 0}
input,select,button{font:inherit;box-sizing:border-box;padding:.5rem;border-radius:8px;border:1px solid #8889}
input:not([type=checkbox]),select{display:block;width:100%;margin-top:.2rem}
label.row{display:flex;gap:.5rem;align-items:center}
button{margin:.8rem .5rem 0 0;cursor:pointer}
small{display:block;opacity:.7;margin-top:.2rem}
.plug{border-top:1px solid #8884;margin-top:.8rem}
.pair{display:flex;gap:.5rem}
.page{display:flex;gap:.5rem;align-items:center;justify-content:space-between}
.page input[type=number]{width:5.5rem;margin:.3rem 0 0}
#msg{font-weight:600;position:sticky;top:0;background:Canvas;padding:.4rem 0;margin:0}
)CSS";

static const char PAGE_JS[] PROGMEM = R"JS('use strict';
const $ = id => document.getElementById(id);
const PAGES = ['Live power', 'Air quality', 'Task meter', 'Today', 'Month', '7 days', 'Clock'];
const ZONES = [['Eastern', 'EST5EDT,M3.2.0,M11.1.0'], ['Central', 'CST6CDT,M3.2.0,M11.1.0'],
  ['Mountain', 'MST7MDT,M3.2.0,M11.1.0'], ['Pacific', 'PST8PDT,M3.2.0,M11.1.0'],
  ['Atlantic', 'AST4ADT,M3.2.0,M11.1.0'], ['UTC', 'UTC0'], ['UK', 'GMT0BST,M3.5.0/1,M10.5.0'],
  ['Central Europe', 'CET-1CEST,M3.5.0,M10.5.0/3']];
const TINTS = [['PM2.5 (\u00b5g/m\u00b3)', 0], ['VOC index', 2], ['NOx index', 4], ['CO2 (ppm, with SCD41)', 6]];
const NUMBERS = ['returnSec', 'dayBright', 'nightBright', 'nightFrom', 'nightTo', 'maxW', 'rate', 'tempOffset'];
const TEXTS = ['wifiSsid', 'kasaUser', 'currency', 'tz', 'ntp', 'nasUrl', 'deviceId'];
const SECRETS = ['wifiPass', 'kasaPass', 'nasKey'];
let air = false;

const say = text => { $('msg').textContent = text; };

async function api(path, body) {
  const opt = body === undefined ? {} :
    { method: 'POST', headers: { 'Content-Type': 'application/json', 'X-Settings': '1' }, body: JSON.stringify(body) };
  let res;
  try { res = await fetch(path, opt); }
  catch (e) { throw new Error('The settings page is closed on the display.'); }
  const data = await res.json().catch(() => ({}));
  if (!res.ok) throw new Error(data.error || 'Request failed.');
  return data;
}

function el(tag, props, ...kids) {
  const e = Object.assign(document.createElement(tag), props);
  e.append(...kids);
  return e;
}

function addPlug(p) {
  if ($('plugs').children.length >= 8) return;
  const name = el('input', { className: 'pname', maxLength: 12, required: true, value: p.name });
  const ip = el('input', { className: 'pip', maxLength: 15, required: true, value: p.ip, inputMode: 'decimal' });
  const test = el('button', { type: 'button', textContent: 'Test' });
  const remove = el('button', { type: 'button', textContent: 'Remove' });
  const result = el('small', {});
  const row = el('div', { className: 'plug' }, el('label', {}, 'Name', name), el('label', {}, 'IP address', ip),
    test, remove, result);
  test.onclick = () => testPlug(ip.value, result, test);
  remove.onclick = () => { row.remove(); printerChoices(-1); };
  name.oninput = () => printerChoices(Number($('printerPlug').value));
  $('plugs').append(row);
}

function printerChoices(selected) {
  const names = [...document.querySelectorAll('.pname')].map(i => i.value);
  $('printerPlug').replaceChildren(el('option', { value: -1, textContent: 'None' }),
    ...names.map((n, i) => el('option', { value: i, textContent: n || 'Plug ' + (i + 1) })));
  $('printerPlug').value = selected < names.length ? selected : -1;
}

async function testPlug(ip, out, button) {
  button.disabled = true;
  out.textContent = 'Testing plug...';
  try {
    await api('/api/test', { ip, kasaUser: $('kasaUser').value, kasaPass: $('kasaPass').value });
    for (let i = 0; i < 60; i++) {
      await new Promise(r => setTimeout(r, 1000));
      const t = await api('/api/test');
      if (!t.done) continue;
      out.textContent = t.ok ? 'Plug answered with ' + t.w.toFixed(1) + ' W.' : 'Plug did not answer: ' + t.error;
      return;
    }
    out.textContent = 'Plug did not answer.';
  } catch (e) { out.textContent = e.message; }
  finally { button.disabled = false; }
}

async function load() {
  const c = await api('/api/config');
  air = c.air;
  TEXTS.concat(NUMBERS).forEach(id => { $(id).value = c[id]; });
  SECRETS.forEach(id => { $(id).placeholder = c.has[id] ? 'saved' : ''; });
  $('plugs').replaceChildren();
  c.plugs.forEach(addPlug);
  printerChoices(c.printerPlug);
  $('pages').replaceChildren(...PAGES.map((name, i) => {
    const box = el('input', { type: 'checkbox', id: 'page' + i, checked: !!(c.pages & (1 << i)), disabled: i === 0 });
    const secs = el('input', { type: 'number', id: 'sec' + i, min: 3, max: 600, required: true, value: c.pageSec[i] });
    secs.setAttribute('aria-label', 'Seconds on ' + name);
    return el('div', { className: 'page', hidden: i === 1 && !air }, el('label', { className: 'row' }, box, name), secs);
  }));
  $('rotate').checked = c.rotate;
  $('pmBand0').value = c.pmBand[0]; $('pmBand1').value = c.pmBand[1];
  $('tint').replaceChildren(...TINTS.map(([name, k]) => el('label', {}, name,
    el('div', { className: 'pair' }, ...[0, 1].map(j => el('input', { type: 'number', id: 'tint' + (k + j), min: 0, max: 10000, step: 'any', required: true, value: c.airTint[k + j] }))))));
  $('homePage').replaceChildren(...PAGES.map((n, i) => el('option', { value: i, textContent: n }))
    .filter((o, i) => i !== 1 || air));
  $('homePage').value = c.homePage;
  $('tzPick').replaceChildren(el('option', { value: '', textContent: 'Other' }),
    ...ZONES.map(z => el('option', { value: z[1], textContent: z[0] })));
  $('tzPick').value = ZONES.some(z => z[1] === c.tz) ? c.tz : '';
  $('air').hidden = !air;
  $('air').disabled = !air;
  $('login').hidden = true;
  $('settings').hidden = false;
}

$('tzPick').onchange = () => { if ($('tzPick').value) $('tz').value = $('tzPick').value; };
$('addPlug').onclick = () => addPlug({ name: '', ip: '' });

$('login').onsubmit = async ev => {
  ev.preventDefault();
  try { await api('/api/login', { code: $('code').value }); say(''); await load(); }
  catch (e) { say(e.message); }
};

$('settings').onsubmit = async ev => {
  ev.preventDefault();
  const body = { wifiOpen: $('wifiOpen').checked };
  TEXTS.concat(SECRETS).forEach(id => { body[id] = $(id).value; });
  NUMBERS.forEach(id => { body[id] = Number($(id).value); });
  body.plugs = [...document.querySelectorAll('.plug')].map(r =>
    ({ name: r.querySelector('.pname').value, ip: r.querySelector('.pip').value }));
  body.pages = PAGES.reduce((m, n, i) => m | ($('page' + i).checked ? 1 << i : 0), 1);
  body.homePage = Number($('homePage').value);
  body.rotate = $('rotate').checked;
  body.pageSec = PAGES.map((n, i) => Number($('sec' + i).value));
  body.printerPlug = Number($('printerPlug').value);
  if (air) {
    body.pmBand = [0, 1].map(j => Number($('pmBand' + j).value));
    body.airTint = [0, 1, 2, 3, 4, 5, 6, 7].map(j => Number($('tint' + j).value));
  }
  try {
    await api('/api/save', body);
    $('settings').hidden = true;
    say('Saved. The display is restarting.');
  } catch (e) { say(e.message); }
};

// The display's QR code carries the one-time code after '#': sign in with it and drop it from the bar
const scanned = location.hash.slice(1);
if (/^[0-9]{6}$/.test(scanned)) {
  history.replaceState(null, '', '/');
  api('/api/login', { code: scanned }).then(load).catch(e => say(e.message));
} else {
  load().catch(() => {});   // already signed in on a page reload
}
)JS";
