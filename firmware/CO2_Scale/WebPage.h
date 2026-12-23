#pragma once

#include <Arduino.h>

const char WEB_PAGE[] PROGMEM = R"rawliteral(
<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>CO2 Scale</title>
<style>
:root{color-scheme:dark;--bg:#0e1517;--panel:#172124;--line:#2d3b3f;--text:#eef5f3;--muted:#a8b8b4;--green:#65d69e;--red:#ff8d85;--accent:#7db7ff}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--text);font:16px/1.45 system-ui,-apple-system,sans-serif}main{max-width:1050px;margin:auto;padding:24px}header{display:flex;justify-content:space-between;align-items:center;gap:16px;margin-bottom:20px}h1{font-size:1.65rem;margin:0}h2{font-size:1.05rem;margin:0 0 16px}p{margin:8px 0}.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(290px,1fr));gap:16px}.card{background:var(--panel);border:1px solid var(--line);border-radius:14px;padding:20px}.hero{grid-column:1/-1;display:grid;grid-template-columns:1fr 1fr;gap:16px;text-align:center}.value{font-size:clamp(2.6rem,8vw,4.5rem);font-weight:750;line-height:1.1}.label,.muted{color:var(--muted)}.state{display:inline-block;border-radius:999px;padding:4px 10px;background:#344247;font-size:.85rem}.state.valid{background:#164f39;color:var(--green)}.state.sensor_error{background:#572b2b;color:var(--red)}label{display:block;margin:12px 0 5px;color:var(--muted)}input[type=number]{width:100%;padding:11px;border:1px solid var(--line);border-radius:8px;background:#0d1517;color:var(--text);font-size:1rem}button{width:100%;margin-top:16px;padding:11px 14px;border:0;border-radius:8px;background:var(--accent);color:#07111c;font-weight:700;font-size:.95rem;cursor:pointer}button.secondary{background:#33464c;color:var(--text)}button.danger{background:#d6a35f;color:#1b1106}button:disabled{opacity:.55;cursor:wait}.check{display:flex;gap:9px;align-items:flex-start;color:var(--text);margin-top:14px}.check input{margin-top:5px}#message{min-height:24px;margin:16px 0 0;white-space:pre-wrap}#message.ok{color:var(--green)}#message.error{color:var(--red)}dl{display:grid;grid-template-columns:1fr auto;gap:7px;margin:0}dt{color:var(--muted)}dd{margin:0;text-align:right;font-variant-numeric:tabular-nums}.note{font-size:.9rem;color:var(--muted)}@media(max-width:600px){main{padding:14px}.hero{grid-template-columns:1fr}header{align-items:flex-start;flex-direction:column}}
</style>
</head>
<body>
<main>
<header><div><h1>CO2 Scale</h1><div class="muted">Local measurement and configuration</div></div><div><span id="state" class="state">Connecting</span><div id="connection" class="muted">Waiting for data</div></div></header>
<section class="grid">
<div class="card hero">
<div><div class="label">CO2 Fill Level</div><div id="percent" class="value">—</div><div id="remaining" class="muted">—</div></div>
<div><div class="label">Current Weight</div><div id="weight" class="value">—</div><div class="muted">Live debug reading, updated once per second</div></div>
</div>
<div class="card">
<h2>Fill References</h2>
<p class="note">Set the gross weights that represent an empty (0%) and full (100%) bottle, including accessories in their operating position.</p>
<label for="empty_g">Empty bottle gross weight (g)</label><input id="empty_g" type="number" min="0" max="20000" step="0.1">
<label for="full_g">Full bottle gross weight (g)</label><input id="full_g" type="number" min="0" max="20000" step="0.1">
<label class="check"><input id="estimated" type="checkbox">References are estimated</label>
<button id="save_refs">Save 0% and 100% References</button>
</div>
<div class="card">
<h2>Confirm New Full Bottle</h2>
<p>Measure the installed bottle and derive the empty reference using the nominal CO2 content of <strong>2000 g</strong>.</p>
<p class="note">This changes only the bottle references. It does not tare or recalibrate the load cell.</p>
<label class="check"><input id="confirm_full" type="checkbox">I confirm that a new, full bottle is installed and stable.</label>
<button id="save_full" class="danger">Confirm Full Bottle</button>
</div>
<div class="card">
<h2>Scale Calibration</h2>
<p class="note"><strong>Tare:</strong> Remove the bottle and all test weights. Keep the complete platform assembled, empty and stable.</p>
<button id="tare" class="secondary">Tare Empty Platform</button>
<label for="reference_g">Known reference mass currently on platform (g)</label><input id="reference_g" type="number" min="0.1" step="0.1" value="597">
<button id="calibrate" class="secondary">Calibrate with Reference Mass</button>
</div>
<div class="card">
<h2>Debug</h2>
<dl>
<dt>Measurement state</dt><dd id="debug_state">—</dd>
<dt>Raw HX711 value</dt><dd id="raw">—</dd>
<dt>Gross weight</dt><dd id="debug_gross">—</dd>
<dt>Last stable sample</dt><dd id="age">—</dd>
<dt>Zero point</dt><dd id="zero">—</dd>
<dt>Counts per gram</dt><dd id="factor">—</dd>
<dt>Wi-Fi RSSI</dt><dd id="rssi">—</dd>
<dt>IP address</dt><dd id="ip">—</dd>
<dt>Uptime</dt><dd id="uptime">—</dd>
</dl>
</div>
</section>
<p id="message" role="status"></p>
</main>
<script>
const byId=id=>document.getElementById(id);
let refreshTimer,refreshId=0,editVersion=0;
let refsDirty=false;
for(const id of ['empty_g','full_g','estimated']){
  byId(id).addEventListener('input',()=>{refsDirty=true;++editVersion;});
}
function text(id,value){byId(id).textContent=value;}
function grams(value){return typeof value==='number'?value.toFixed(1)+' g':'—';}
function setIdle(id,value){const field=byId(id);if(document.activeElement!==field)field.value=value;}
async function refresh(){
  const id=++refreshId;
  clearTimeout(refreshTimer);
  const controller=new AbortController();
  const timeout=setTimeout(()=>controller.abort(),5000);
  try{
    const response=await fetch('/api/status',{cache:'no-store',signal:controller.signal});
    if(!response.ok)throw new Error('HTTP '+response.status);
    const d=await response.json();
    if(id!==refreshId)return;
    text('percent',typeof d.percent==='number'?d.percent+'%':'—');
    text('remaining',typeof d.remaining_g==='number'?'Remaining CO2: '+grams(d.remaining_g):'Fill level unavailable');
    text('weight',grams(d.gross_g));
    text('state',d.state);byId('state').className='state '+d.state;
    text('connection',d.wifi_connected?'Wi-Fi connected':'Wi-Fi disconnected');
    text('debug_state',d.state);
    text('raw',d.raw===null?'—':d.raw);
    text('debug_gross',grams(d.gross_g));
    text('age',d.age_ms===null?'—':d.age_ms+' ms ago');
    text('zero',d.zero_raw===null?'Not configured':d.zero_raw);
    text('factor',d.counts_per_g===null?'Not calibrated':Number(d.counts_per_g).toFixed(6));
    text('rssi',d.rssi_dbm===null?'—':d.rssi_dbm+' dBm');
    text('ip',d.ip||'—');
    text('uptime',Math.floor(d.uptime_ms/1000)+' s');
    if(!refsDirty){
      setIdle('empty_g',d.empty_g===null?'':d.empty_g);
      setIdle('full_g',d.full_g===null?'':d.full_g);
      if(document.activeElement!==byId('estimated'))byId('estimated').checked=d.estimated_references===true;
    }
  }catch(error){
    if(id!==refreshId)return;
    text('connection','Device unreachable');
    text('state','Offline');byId('state').className='state sensor_error';
    text('debug_state','Offline');
    text('remaining','Fill level unavailable');
    for(const field of ['percent','weight','raw','debug_gross','age','rssi','uptime'])text(field,'—');
  }finally{
    clearTimeout(timeout);
    if(id===refreshId)refreshTimer=setTimeout(refresh,1000);
  }
}
function message(value,ok){const element=byId('message');element.textContent=value;element.className=ok?'ok':'error';}
async function post(path,data,button){
  const submittedVersion=editVersion;
  button.disabled=true;message('Saving…',true);
  try{
    const response=await fetch(path,{method:'POST',body:new URLSearchParams(data)});
    const result=await response.json();
    if(!response.ok||!result.ok)throw new Error(result.message||'Request failed');
    const replacesRefs=path==='/api/references'||path==='/api/bottle/full';
    if(replacesRefs&&editVersion===submittedVersion)refsDirty=false;
    message(result.message,true);await refresh();
    return true;
  }catch(error){message(error.message,false);return false;}
  finally{button.disabled=false;}
}
byId('save_refs').addEventListener('click',event=>post('/api/references',{empty_g:byId('empty_g').value,full_g:byId('full_g').value,estimated:byId('estimated').checked?'1':'0'},event.target));
byId('save_full').addEventListener('click',async event=>{
  if(!byId('confirm_full').checked){message('Please confirm the new, full bottle first.',false);return;}
  if(refsDirty&&!confirm('Replace unsaved reference edits with the new bottle measurement?'))return;
  if(confirm('Confirm that the new bottle is full and all accessories are in their operating position.')){
    if(await post('/api/bottle/full',{confirm:'yes'},event.target))byId('confirm_full').checked=false;
  }
});
byId('tare').addEventListener('click',event=>{
  if(confirm('Is the complete platform empty, unloaded and stable?'))post('/api/tare',{},event.target);
});
byId('calibrate').addEventListener('click',event=>{
  const mass=byId('reference_g').value;
  if(confirm('Is the stated reference mass of '+mass+' g resting stably on the platform?'))post('/api/calibrate',{grams:mass},event.target);
});
refresh();
</script>
</body>
</html>
)rawliteral";
