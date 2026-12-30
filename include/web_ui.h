#pragma once
#include <Arduino.h>

// The settings page, served by the clock itself.
static const char WEB_UI[] PROGMEM = R"ASTRO(
<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="theme-color" content="#120c0a"><title>Restless Earth</title>
<style>
:root{color-scheme:dark;--bg:#120c0a;--card:#201512;--line:#4a2e24;--ink:#fbefe6;--muted:#bfa296;--accent:#ff9a4d;--gold:#ffce6e;--field:#170f0c}
*{box-sizing:border-box}[hidden]{display:none!important}
body{margin:0;background:var(--bg);color:var(--ink);font:16px/1.5 system-ui,-apple-system,"Segoe UI",sans-serif}
.wrap{max-width:620px;margin:auto;padding:0 16px}
header{display:flex;justify-content:space-between;align-items:center;gap:10px;padding:18px 16px 10px}
h1{font-size:1.3rem;margin:0;letter-spacing:-.02em}
#status{font-size:12px;color:var(--muted);border:1px solid var(--line);border-radius:99px;padding:4px 11px}
#status.on{color:#9fe0b0;border-color:#346b50}
nav{position:sticky;top:0;z-index:2;background:var(--bg);border-bottom:1px solid var(--line)}
nav .wrap{display:flex;gap:2px}
nav button{flex:1;background:none;border:0;border-bottom:3px solid transparent;border-radius:0;color:var(--muted);padding:12px 2px;font-size:14px}
nav button[aria-selected=true]{color:var(--ink);border-bottom-color:var(--accent)}
main{padding-top:16px;padding-bottom:110px}
.card{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:18px;margin-bottom:14px}
h2{font-size:12px;text-transform:uppercase;letter-spacing:.12em;color:var(--muted);margin:0 0 12px}
label{display:block;font-size:14px;font-weight:600;margin:12px 0 5px}
input,select,button{font:inherit}
input,select{width:100%;min-height:46px;padding:10px 12px;color:var(--ink);background:var(--field);border:1px solid var(--line);border-radius:10px}
input:focus-visible,select:focus-visible,button:focus-visible{outline:2px solid var(--accent);outline-offset:2px}
button{min-height:44px;padding:10px 16px;border:0;border-radius:10px;background:var(--accent);color:#2a1204;font-weight:700;cursor:pointer}
button.quiet,.result{background:#35221b;color:var(--ink)}
button.wide{width:100%;margin-top:12px}
.two{display:grid;grid-template-columns:1fr 1fr;gap:12px}
.sw{display:flex;align-items:center;justify-content:space-between;gap:14px;font-weight:400;padding:11px 0;margin:0;border-top:1px solid var(--line)}
.sw b{display:block;font-size:15px}.sw small,p,.hint{color:var(--muted);font-size:13px;margin:6px 0 0}
.sw input{width:22px;height:22px;min-height:0;flex:none;accent-color:var(--accent)}
.hero{text-align:center;padding:24px 18px}
.hero .big{font-size:3.1rem;font-weight:800;line-height:1.1;color:var(--gold)}
.hero .name{font-size:1.15rem;font-weight:700}
canvas{width:100%;height:auto;display:block;background:var(--field);border-radius:10px}
dl{display:grid;grid-template-columns:auto 1fr;gap:8px 16px;margin:0;font-size:14px}dt{color:var(--muted)}dd{margin:0;text-align:right;overflow-wrap:anywhere}
.msg{font-size:13px;color:var(--muted);margin-top:10px}.msg.bad{color:#f4a79d}
.setup{border-color:var(--gold)}
.result{display:block;width:100%;text-align:left;margin-top:6px;font-weight:500}
details summary{cursor:pointer;color:var(--muted);font-size:14px;margin-top:12px}
#savebar{position:fixed;left:0;right:0;bottom:0;background:#1a110e;border-top:1px solid var(--line);padding:12px 0 calc(12px + env(safe-area-inset-bottom))}
#savebar .wrap{display:flex;align-items:center;gap:12px}#saveMsg{flex:1;margin:0}
footer{color:var(--muted);font-size:12px;text-align:center;padding:14px}
.rule{margin-top:10px}
@media(max-width:420px){.two{grid-template-columns:1fr}}
</style></head><body>
<header class="wrap"><h1>Restless Earth</h1><span id="status">Connecting…</span></header>
<nav><div class="wrap" role="tablist"><button type="button" role="tab" data-tab="home">Home</button><button type="button" role="tab" data-tab="place">Location</button><button type="button" role="tab" data-tab="screens">Screens</button><button type="button" role="tab" data-tab="clock">Clock</button><button type="button" role="tab" data-tab="wifi">Wi-Fi</button></div></nav>
<main class="wrap">
<section data-panel="home" hidden>
<div class="card hero"><div class="name" id="site">Restless Earth</div><p id="lastLabel">Waiting for earthquake data</p><div class="big" id="lastMag">—</div><p id="lastPlace"></p></div>
<div class="card"><h2>Status</h2><dl><dt>Quakes today, worldwide</dt><dd id="dayCount">—</dd><dt>Near you, 30 days</dt><dd id="nearCount">—</dd><dt>Address</dt><dd id="address">—</dd></dl></div>
</section>
<section data-panel="place" hidden>
<div class="card"><h2>Where are you?</h2><label for="search">Street address, town or city</label><input id="search" maxlength="100" placeholder="123 Main St, Friday Harbor, WA"><button type="button" class="wide quiet" id="searchBtn">Search</button><div id="results"></div></div>
<div class="card"><h2>Your place</h2><label for="siteName">Name</label><input id="siteName" maxlength="64"><div class="two"><div><label for="lat">Latitude</label><input id="lat" inputmode="decimal"></div><div><label for="lon">Longitude</label><input id="lon" inputmode="decimal"></div></div><p>Distances and local alerts are measured from here. A town is close enough. What you search for is sent to OpenStreetMap.</p></div>
</section>
<section data-panel="screens" hidden>
<div class="card"><h2>Theme</h2><label for="theme">Look, both screens</label><select id="theme"><option value="0">Night Station</option><option value="1">Control Room</option><option value="2">Magma</option><option value="3">Ocean Floor</option><option value="4">Minimal</option><option value="5">Drum Paper</option><option value="6">Living Sky</option></select><p id="themeNote"></p></div>
<div class="card"><h2>Right screen</h2><label for="view">Shows</label><select id="view"><option value="0">My rotation</option><option value="1">Latest quake</option><option value="2">World globe</option><option value="3">Near you</option><option value="4">24-hour drum</option><option value="5">24-hour dial</option><option value="6">Strongest this week</option><option value="7">Depth</option><option value="8">Plate edges</option><option value="9">Wave replay</option><option value="10">Weather</option><option value="11">Activity</option><option value="12">Cross-section</option></select><div id="rotWrap"><label class="sw"><span><b>Latest quake</b></span><input type="checkbox" id="r1"></label><label class="sw"><span><b>World globe</b></span><input type="checkbox" id="r2"></label><label class="sw"><span><b>Near you</b></span><input type="checkbox" id="r3"></label><label class="sw"><span><b>24-hour drum</b></span><input type="checkbox" id="r4"></label><label class="sw"><span><b>24-hour dial</b></span><input type="checkbox" id="r5"></label><label class="sw"><span><b>Strongest this week</b></span><input type="checkbox" id="r6"></label><label class="sw"><span><b>Depth</b></span><input type="checkbox" id="r7"></label><label class="sw"><span><b>Plate edges</b></span><input type="checkbox" id="r8"></label><label class="sw"><span><b>Wave replay</b></span><input type="checkbox" id="r9"></label><label class="sw"><span><b>Weather</b></span><input type="checkbox" id="r10"></label><label class="sw"><span><b>Activity</b></span><input type="checkbox" id="r11"></label><label class="sw"><span><b>Cross-section</b></span><input type="checkbox" id="r12"></label><label for="rotateSeconds">Seconds each</label><input id="rotateSeconds" type="number" min="10" max="60"></div></div>
<div class="card"><h2>Left screen</h2><label for="leftMode">Shows</label><select id="leftMode"><option value="0">Details that match the right screen</option><option value="1">The theme's clock face, all the time</option></select></div>
<div class="card"><h2>Earthquakes</h2><label for="minMag">Worldwide list</label><select id="minMag"><option value="0">Magnitude 2.5 and up</option><option value="1">Magnitude 4.5 and up</option></select><label for="nearKm">Near you means within</label><select id="nearKm"><option value="300">300 km (190 mi)</option><option value="500">500 km (310 mi)</option><option value="1000">1000 km (620 mi)</option><option value="2000">2000 km (1240 mi)</option></select></div>
<div class="card"><h2>New quake alert</h2><label class="sw"><span><b>Alert me</b><small>Shows a new nearby quake, or any of magnitude 6.5 and up, for one minute. Reports arrive minutes after the shaking. This is not a warning system.</small></span><input type="checkbox" id="alertOn"></label><div class="two"><div><label for="alertMag">Nearby, at least</label><select id="alertMag"><option value="2">Magnitude 2</option><option value="3">Magnitude 3</option><option value="4">Magnitude 4</option><option value="5">Magnitude 5</option></select></div><div><label for="alertKm">Within</label><select id="alertKm"><option value="100">100 km (60 mi)</option><option value="300">300 km (190 mi)</option><option value="500">500 km (310 mi)</option><option value="1000">1000 km (620 mi)</option></select></div></div></div>
<div class="card"><h2>Look</h2><label class="sw"><span><b>Animation</b><small>Drum Paper always holds still.</small></span><input type="checkbox" id="motion"></label><label for="scheme">Colors</label><select id="scheme"><option value="0">Full color</option><option value="1">Amber</option><option value="2">Red</option></select></div>
<div class="card"><h2>Screen alignment</h2><p>Turn a picture slightly if a screen sits crooked in your housing.</p><div class="two"><div><label for="tiltLeft">Left screen</label><select id="tiltLeft"><option value="-10">10° left</option><option value="-9">9° left</option><option value="-8">8° left</option><option value="-7">7° left</option><option value="-6">6° left</option><option value="-5">5° left</option><option value="-4">4° left</option><option value="-3">3° left</option><option value="-2">2° left</option><option value="-1">1° left</option><option value="0">Straight</option><option value="1">1° right</option><option value="2">2° right</option><option value="3">3° right</option><option value="4">4° right</option><option value="5">5° right</option><option value="6">6° right</option><option value="7">7° right</option><option value="8">8° right</option><option value="9">9° right</option><option value="10">10° right</option></select></div><div><label for="tiltRight">Right screen</label><select id="tiltRight"><option value="-10">10° left</option><option value="-9">9° left</option><option value="-8">8° left</option><option value="-7">7° left</option><option value="-6">6° left</option><option value="-5">5° left</option><option value="-4">4° left</option><option value="-3">3° left</option><option value="-2">2° left</option><option value="-1">1° left</option><option value="0">Straight</option><option value="1">1° right</option><option value="2">2° right</option><option value="3">3° right</option><option value="4">4° right</option><option value="5">5° right</option><option value="6">6° right</option><option value="7">7° right</option><option value="8">8° right</option><option value="9">9° right</option><option value="10">10° right</option></select></div></div></div>
</section>
<section data-panel="clock" hidden>
<div class="card"><h2>Units</h2><label for="units">Distance</label><select id="units"><option value="0">Miles</option><option value="1">Kilometres</option></select></div>
<div class="card"><h2>Time</h2><label for="clock24">Clock</label><select id="clock24"><option value="0">12 hour</option><option value="1">24 hour</option></select></div>
<div class="card"><h2>Night mode</h2><label class="sw"><span><b>Dim at night</b><small>Both screens</small></span><input type="checkbox" id="nightOn"></label><div id="nightWrap"><div class="two"><div><label for="nightStart">From</label><input type="time" id="nightStart"></div><div><label for="nightEnd">Until</label><input type="time" id="nightEnd"></div></div><label for="nightLevel">Brightness</label><select id="nightLevel"><option value="0">Half</option><option value="1">Quarter</option><option value="2">Screens off</option></select></div></div>
</section>
<section data-panel="wifi" hidden>
<div class="card "><h2>Wi-Fi</h2><p id="wifiNow"></p><button type="button" class="wide quiet" id="scan">Scan for networks</button><div id="networks"></div><form id="wifiForm"><label for="ssid">Network name</label><input id="ssid" maxlength="32" required autocomplete="off"><label for="password">Wi-Fi password</label><input id="password" type="password" maxlength="63" autocomplete="new-password"><label class="sw"><span><b>Show password</b></span><input type="checkbox" id="showPw"></label><button class="wide">Save and connect</button></form><div class="msg" id="wifiMsg" role="status">Only 2.4 GHz networks work.</div></div>
<div class="card "><h2>Page password</h2><p>Optional. Keeps others on your Wi-Fi from changing the clock. You sign in with the name <b>quake</b>. Forgotten it? Hold the BOOT button on the board for five seconds.</p><label for="pagePw">New password</label><input id="pagePw" type="password" maxlength="32" autocomplete="new-password"><button type="button" class="wide" id="setPw">Save password</button><button type="button" class="wide quiet" id="clearPw" hidden>Remove password</button><div class="msg" id="pwMsg" role="status"></div></div>
</section>
</main>
<footer>Restless Earth <span id="version"></span> · USGS · Open-Meteo · © OpenStreetMap contributors<br>For interest only. Not an earthquake or tsunami warning system.</footer>
<div id="savebar" hidden><div class="wrap"><div class="msg" id="saveMsg" role="status"></div><button type="button" id="save">Save</button></div></div>
<script>
'use strict';
const $=id=>document.getElementById(id);
let state=null,dirty=false;
const PLAIN=['siteName','lat','lon','view','rotateSeconds','leftMode','scheme','theme','units','minMag','nearKm','alertMag','alertKm','tiltLeft','tiltRight','clock24','nightStart','nightEnd','nightLevel'];
const VIEWS=[1,2,3,4,5,6,7,8,9,10,11,12];
const CHECKS=['alertOn','motion','nightOn'];
function say(id,text,bad){$(id).textContent=text;$(id).classList.toggle('bad',!!bad)}
async function api(url,body){
  const o={cache:'no-store'};
  if(body){o.method='POST';o.headers={'Content-Type':'application/x-www-form-urlencoded','X-Quake':'1'};o.body=new URLSearchParams(body)}
  const r=await fetch(url,o);
  const d=await r.json().catch(()=>({error:r.status===401?'Reload the page to sign in':'The clock did not answer properly'}));
  if(!r.ok||d.error)throw Error(d.error||'Error '+r.status);
  return d;
}
// Your phone or computer looks the address up itself, which is quicker than asking the clock.
// The clock does it only if that fails.
async function findPlaces(q){
  const stop=new AbortController(),timer=setTimeout(()=>stop.abort(),8000);
  try{
    const r=await fetch('https://nominatim.openstreetmap.org/search?format=jsonv2&addressdetails=1&limit=5&q='+encodeURIComponent(q),{signal:stop.signal});
    if(r.ok)return await r.json();
  }catch(e){}
  finally{clearTimeout(timer)}
  return api('/api/search?q='+encodeURIComponent(q));
}
function tab(name){
  document.querySelectorAll('[data-panel]').forEach(p=>p.hidden=p.dataset.panel!==name);
  document.querySelectorAll('[data-tab]').forEach(b=>b.setAttribute('aria-selected',b.dataset.tab===name));
  $('savebar').hidden=name==='home'||name==='wifi';
}
const THEMES=['Amber instrument dial and seismograph trace.','Green control screens with bracket frame.','Molten ring and a volcano clock.','Swell rings and deep water blues.','White on black, with an analog clock.','Printed chart with serif lettering. No animation. Amber and red colors use Night Station.','Changes with the season where you live, and between day and night.'];
function showParts(){$('themeNote').textContent=THEMES[$('theme').value];$('rotWrap').hidden=$('view').value!=='0';$('nightWrap').hidden=!$('nightOn').checked}
function fill(d){
  for(const k of PLAIN)$(k).value=d[k];
  $('clock24').value=d.clock24?'1':'0';
  for(const k of CHECKS)$(k).checked=!!d[k];
  for(const i of VIEWS)$('r'+i).checked=!!(d.rotation&(1<<i));
  showParts();
}
function show(d){
  $('status').textContent=d.connected?'Connected':'Setup mode';$('status').classList.toggle('on',d.connected);
  $('site').textContent=d.siteName;
  if(d.lastTime){const t=new Date(d.lastTime*1000);
    $('lastLabel').textContent='Latest, '+t.toLocaleString([],{weekday:'short',hour:'numeric',minute:'2-digit'});
    $('lastMag').textContent='M'+d.lastMag;$('lastPlace').textContent=d.lastPlace;
  }else{$('lastLabel').textContent='Waiting for earthquake data';$('lastMag').textContent='—';$('lastPlace').textContent=''}
  $('dayCount').textContent=d.loaded?d.dayCount:'—';$('nearCount').textContent=d.loaded?d.nearCount:'—';
  $('address').textContent=d.connected?d.ip+'  ·  restlessearth.local':'192.168.4.1';
  $('wifiNow').textContent=d.connected?'Connected to '+d.network+'.':'Choose your home network and enter its password.';
  $('clearPw').hidden=!d.locked;$('version').textContent=d.version;
}
async function load(first){
  try{const d=await api('/api/state');state=d;show(d);if(first||!dirty)fill(d);
    if(first){tab(d.connected?'home':'wifi')}
  }catch(e){$('status').textContent='No answer';$('status').classList.remove('on');if(first){tab('home');setTimeout(()=>load(true),5000)}}
}
async function save(){
  const body={};
  for(const k of PLAIN)body[k]=$(k).value;
  for(const k of CHECKS)body[k]=$(k).checked?'1':'0';
  let mask=0;for(const i of VIEWS)if($('r'+i).checked)mask|=1<<i;
  body.rotation=mask;
  $('save').disabled=true;
  try{const d=await api('/api/settings',body);dirty=false;say('saveMsg',d.message);setTimeout(()=>load(false),700);setTimeout(()=>load(false),6000)}
  catch(e){say('saveMsg',e.message,true)}
  finally{$('save').disabled=false}
}
document.querySelectorAll('[data-tab]').forEach(b=>b.addEventListener('click',()=>tab(b.dataset.tab)));
for(const id of PLAIN.concat(CHECKS,VIEWS.map(i=>'r'+i)))$(id).addEventListener('change',()=>{dirty=true;say('saveMsg','Changes not saved yet');showParts()});
$('save').addEventListener('click',save);
$('searchBtn').addEventListener('click',async()=>{
  const q=$('search').value.trim(),box=$('results');box.replaceChildren();
  if(q.length<3){box.textContent='Type at least three letters.';return}
  $('searchBtn').disabled=true;box.textContent='Searching…';
  try{
    const list=await findPlaces(q);box.replaceChildren();
    if(!list.length)box.textContent='Nothing found. Try a nearby town.';
    list.forEach(p=>{const b=document.createElement('button');b.type='button';b.className='result';b.textContent=p.display_name;
      b.addEventListener('click',()=>{const a=p.address||{},town=a.city||a.town||a.village||a.hamlet||a.suburb||a.county;$('siteName').value=(town?[town,a.state||a.country].filter(Boolean).join(', '):p.display_name.split(',').slice(0,2).join(',')).slice(0,64);$('lat').value=Number(p.lat).toFixed(5);$('lon').value=Number(p.lon).toFixed(5);dirty=true;say('saveMsg','Press Save to use this place');box.replaceChildren()});
      box.appendChild(b)});
  }catch(e){box.textContent=e.message}
  finally{$('searchBtn').disabled=false}
});
$('search').addEventListener('keydown',e=>{if(e.key==='Enter'){e.preventDefault();$('searchBtn').click()}});
$('scan').addEventListener('click',async()=>{
  const box=$('networks');box.textContent='Scanning…';$('scan').disabled=true;
  try{
    const d=await api('/api/wifi/scan');box.replaceChildren();
    d.networks.sort((a,b)=>b.rssi-a.rssi).forEach(n=>{const b=document.createElement('button');b.type='button';b.className='result';b.textContent=n.ssid+(n.rssi>-60?' · strong':n.rssi>-72?' · good':' · weak');
      b.addEventListener('click',()=>{$('ssid').value=n.ssid;$('password').value='';$('password').focus()});box.appendChild(b)});
    if(!d.networks.length)box.textContent='No networks found. Type the name below.';
  }catch(e){box.textContent=e.message}
  finally{$('scan').disabled=false}
});
$('showPw').addEventListener('change',()=>$('password').type=$('showPw').checked?'text':'password');
$('wifiForm').addEventListener('submit',async e=>{e.preventDefault();
  try{const d=await api('/api/wifi',{ssid:$('ssid').value,password:$('password').value});say('wifiMsg',d.message)}catch(err){say('wifiMsg',err.message,true)}});
async function password(value){
  try{const d=await api('/api/password',{password:value});$('pagePw').value='';say('pwMsg',d.message);setTimeout(()=>load(false),800)}catch(e){say('pwMsg',e.message,true)}
}
$('setPw').addEventListener('click',()=>{if($('pagePw').value.length<6){say('pwMsg','Use at least 6 characters',true);return}password($('pagePw').value)});
$('clearPw').addEventListener('click',()=>password(''));
load(true);
setInterval(()=>load(false),30000);
</script></body></html>
)ASTRO";
