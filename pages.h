// esp-webui-core — the shared page head, scripts, pages and cards.
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Layout and wording rules: DESIGN.md. Change shared parts here, never in a project.
#pragma once
#include "webui_config.h"
#define WEBUI_STR2(x) #x
#define WEBUI_STR(x) WEBUI_STR2(x)          // a number setting as text in a page

// A card title (the look every card uses).
#define WEBUI_H2 "<h2 style=\"color:#2c3e50;border-color:#ecf0f1\">"

// Icon links (icons.cpp answers them; with no icon at all browsers show their own).
#if WEBUI_HOMESCREEN
#define WEBUI_ICON_LINKS \
  "<link rel='icon' type='image/png' sizes='32x32' href='/tab-32.png'>" \
  "<link rel='icon' type='image/png' sizes='48x48' href='/tab-48.png'>" \
  "<meta name='apple-mobile-web-app-capable' content='yes'><meta name='mobile-web-app-capable' content='yes'>" \
  "<meta name='apple-mobile-web-app-title' content='" WEBUI_SHORT_NAME "'>" \
  "<link rel='manifest' href='/manifest.json'><link rel='apple-touch-icon' href='/icon-180.png?v=ICONVER0'>" \
  "<link rel='icon' type='image/png' sizes='192x192' href='/icon-192.png?v=ICONVER0'>"
#else
#define WEBUI_ICON_LINKS \
  "<link rel='icon' type='image/png' sizes='32x32' href='/tab-32.png'>" \
  "<link rel='icon' type='image/png' sizes='48x48' href='/tab-48.png'>"
#endif

// Shared <head>. The tab title becomes "<page> - <device name>" before anything shows
// (by IP address, nav.js fills the name in from /api/status).
#define PAGE_HEAD(title) \
  "<!DOCTYPE html><html><head><meta charset='UTF-8'>" \
  "<meta name='viewport' content='width=device-width, initial-scale=1.0'>" \
  "<meta name='theme-color' content='#111827'>" WEBUI_ICON_LINKS WEBUI_HEAD_EXTRA \
  "<title>" title "</title><script>if(!/^[0-9.]+$/.test(location.hostname))" \
  "document.title=document.title.split(' - ')[0]+' - '+location.hostname.replace(/\\.local$/,'');</script>" \
  "<link rel='stylesheet' href='/touch.css?v=" FW_VERSION "'><link rel='stylesheet' href='/theme.css'>" \
  "<script src='/webui.js?v=" FW_VERSION "'></script><script src='/nav.js?v=" FW_VERSION "' defer onerror=\"wuiNavRetry(this)\"></script>" \
  /* the tab bar comes from /nav.js: if that load fails (device busy), try again */ \
  "<script>function wuiNavRetry(e,n){n=(n||0)+1;if(n>4)return;setTimeout(function(){var s=document.createElement('script');" \
  "s.src=e.src.split('&')[0]+'&r='+n;s.onerror=function(){wuiNavRetry(s,n)};document.head.appendChild(s)},700*n)}</script></head>"

// ---- cards for a project's Settings page ----------------------------------------
// Each needs a <div id="msg" class="status"></div> at the top of the page. Their
// script is in /webui.js (the wui object), so pages only place them.

#define WEBUI_CARD_ACCENT \
  "<div class='card'>" WEBUI_H2 "Accent colour</h2>" \
  "<div class='status-item'><span>Colour</span>" \
  "<input type='color' id='wuiAccent' style='width:72px;height:44px;border:0;background:none;padding:0' oninput='wui.pickAccent()'></div>" \
  "<div class='form-group'><label for='wuiAccentHex'>Hex code</label>" \
  "<input type='text' id='wuiAccentHex' maxlength='7' autocapitalize='none' autocomplete='off' oninput='wui.typeAccent()'>" \
  "<p class='hint'>Buttons and highlights. Default is " WEBUI_ACCENT ".</p></div>" \
  "<div class='btn-row' style='margin-top:10px'>" \
  "<button class='touch-button' onclick='wui.saveAccent()'>Save colour</button>" \
  "<button class='touch-button secondary' onclick='wui.resetAccent()'>Default</button></div></div>"

#define WEBUI_CARD_THIS_DEVICE \
  "<div class='card'>" WEBUI_H2 "This device</h2>" \
  "<div class='status-item'><span>Signed in as</span><span>Admin</span></div>" \
  "<button class='touch-button secondary' onclick='navSignOut()'>Sign out</button></div>"

#define WEBUI_CARD_SIGNED_IN \
  "<div class='card'>" WEBUI_H2 "Signed-in devices</h2>" \
  "<div class='status-item'><span>Devices signed in</span><span id='wuiSess'>…</span></div>" \
  "<button class='touch-button danger' onclick='wui.signOutAll()'>Sign out all devices</button>" \
  "<p class='hint'>Includes this one, and closes their open pages. Sign-ins otherwise last 30 days from last use.</p></div>"

#define WEBUI_CARD_ADMIN_PASSWORD \
  "<div class='card'>" WEBUI_H2 "Change admin password</h2>" \
  "<div class='form-group'><label for='wuiCur'>Current admin password</label>" \
  "<input type='password' id='wuiCur' maxlength='64' autocomplete='current-password'></div>" \
  "<div class='form-group'><label for='wuiNw'>New admin password (at least 8 characters)</label>" \
  "<input type='password' id='wuiNw' maxlength='64' autocomplete='new-password'></div>" \
  "<div class='form-group'><label for='wuiNw2'>Type it again</label>" \
  "<input type='password' id='wuiNw2' maxlength='64' autocomplete='new-password'></div>" \
  "<button class='touch-button' onclick='wui.setAdmin()'>Change admin password</button></div>"

// Home-screen icon: upload a picture (kept on the device), or go back to the built-in one.
#define WEBUI_CARD_ICON \
  "<div class='card' id='wuiIconCard'>" WEBUI_H2 "Home-screen icon</h2>" \
  "<div class='row' id='wuiIconShapes' style='gap:14px;align-items:center;flex-wrap:wrap'>" \
  "<img src='/icon-192.png' alt='' style='width:64px;height:64px;border-radius:22%;flex:none'>" \
  "<img src='/icon-192.png' alt='' style='width:64px;height:64px;border-radius:34%;flex:none'>" \
  "<img src='/icon-192.png' alt='' style='width:64px;height:64px;border-radius:50%;flex:none'></div>" \
  "<p class='hint' id='wuiIconHint'>Shown when a phone adds this page to its home screen. Phones cut it to their own shape (as above), so keep what matters in the middle.</p>" \
  "<div id='wuiIconUp'><div class='form-group' style='margin-top:10px'>" \
  "<input type='file' id='wuiIconFile' accept='image/*' onchange='wui.pickIcon()'>" \
  "<p class='hint'>Any square-ish picture; it's cropped to a square. Fill the whole square with a background (transparent parts get the colour below) and keep the subject inside the middle 80%.</p></div>" \
  "<div class='status-item'><span>Background</span>" \
  "<input type='color' id='wuiIconBg' value='#ffffff' style='width:72px;height:44px;border:0;background:none;padding:0' oninput='wui.drawIcon()'></div>" \
  "<div class='btn-row' style='margin-top:10px'>" \
  "<button class='touch-button' id='wuiIconSave' onclick='wui.saveIcon()' disabled>Save icon</button>" \
  "<button class='touch-button secondary' onclick='wui.defaultIcon()'>Default icon</button></div></div></div>"

// what: the project's own settings, e.g. ", the mixer settings" ("" for none)
#define WEBUI_CARD_DEVICE(what) \
  "<div class='card' id='device'>" WEBUI_H2 "Device</h2>" \
  "<p class='hint'>Factory reset erases every setting: Wi-Fi, device name, passwords, sign-ins" what ". " \
  "The firmware stays. " WEBUI_HOTSPOT_AFTER_RESET "</p>" \
  "<button class='touch-button secondary' onclick='wui.restart()'>Restart</button>" \
  "<button class='touch-button danger' style='margin-top:10px' onclick=\"wui.factoryReset('" APP_HOTSPOT_PREFIX "')\">Factory reset…</button></div>"

// The forgotten-password note.
#define WEBUI_RECOVERY_INFO "<div class='info'><p id='wuiRecov'>" WEBUI_RECOVERY_TEXT "</p></div>"

// Running time: on the Ethernet card when there is one (it has room), else on the Wi-Fi card.
#define WEBUI_UPTIME_TILE "      <div class=\"status-item\" data-tile=\"uptime\"></div>\n"

#if WEBUI_ETH
#define WEBUI_WIFI_UPTIME_TILE ""
#define WEBUI_HOTSPOT_AFTER_RESET "Without Ethernet the device restarts with its open setup hotspot."
#define WEBUI_FORGET_HINT "Without Ethernet, the device will start its setup hotspot."
#define WEBUI_ETH_CARD \
  "  <div class=\"card\">\n" \
  "    <h2 style=\"color:#2c3e50;border-color:#ecf0f1\">Ethernet</h2>\n" \
  "    <div class=\"tiles\">\n" \
  "      <div class=\"status-item\" data-tile=\"eLink\"></div>\n" \
  "      <div class=\"status-item\" data-tile=\"eAddr\"></div>\n" \
  "      <div class=\"status-item\" data-tile=\"eMac\"></div>\n" \
  WEBUI_UPTIME_TILE \
  "    </div>\n" \
  "    <p class=\"hint\">Ethernet comes first. Wi-Fi is only used while the cable is unplugged or gets no address.</p>\n" \
  "  </div>\n" \
  ""
#else
#define WEBUI_WIFI_UPTIME_TILE WEBUI_UPTIME_TILE
#define WEBUI_HOTSPOT_AFTER_RESET "The device restarts with its open setup hotspot."
#define WEBUI_FORGET_HINT "The device will start its setup hotspot."
#define WEBUI_ETH_CARD ""
#endif

#define WEBUI_RECOVERY_NOTE "Keep it safe. " WEBUI_RECOVERY_TEXT

// ---- shared pages --------------------------------------------------------------

const char WEBUI_NETWORK_PAGE[] PROGMEM = PAGE_HEAD("Network - " APP_NAME) R"rawliteral(
<body><div class="container">
  <div id="msg" class="status"></div>

  )rawliteral" WEBUI_ETH_CARD R"rawliteral(
  <div class="card">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Wi-Fi</h2>
    <div class="tiles">
      <div class="status-item" data-tile="mode"></div>
      <div class="status-item" data-tile="saved"></div>
      <div class="status-item" data-tile="saved2"></div>
      <div class="status-item" data-tile="rssi"></div>
      <div class="status-item" data-tile="ap"></div>
      <div class="status-item" data-tile="addr"></div>
      )rawliteral" WEBUI_WIFI_UPTIME_TILE R"rawliteral(
    </div>
    <p class="hint">Tap a tile to keep it under the tabs on every page (this browser only). Tap it again, or tap it there, to unpin.</p>
  </div>

  <div class="card-cols">
  <div class="card">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Main network</h2>
    <button class="touch-button secondary" id="scanBtn" onclick="scan()">Scan for networks</button>
    <ul class="net-list" id="nets"></ul>
    <div class="form-group">
      <label for="ssid">Network name (SSID)</label>
      <input type="text" id="ssid" autocapitalize="none" autocorrect="off" maxlength="32">
    </div>
    <div class="form-group">
      <label for="pass">Password</label>
      <div class="row">
        <input type="password" id="pass" maxlength="63">
        <button class="touch-button secondary" style="min-height:52px;padding:10px 16px"
                onclick="togglePw()" id="pwBtn">Show</button>
      </div>
      <p class="hint">Leave blank to keep the saved password for the same network.</p>
    </div>
    <button class="touch-button" onclick="join()">Save &amp; connect</button>
  </div>

  <div class="card">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Backup network</h2>
    <p class="hint">Used when the main network can't be joined. The device goes back to the main one once it's in range again. Pick it from the scan list after tapping the name field.</p>
    <div class="form-group">
      <label for="ssid2">Network name (SSID)</label>
      <input type="text" id="ssid2" autocapitalize="none" autocorrect="off" maxlength="32">
    </div>
    <div class="form-group">
      <label for="pass2">Password</label>
      <input type="password" id="pass2" maxlength="63">
      <p class="hint">Leave blank to keep the saved password for the same network.</p>
    </div>
    <div class="btn-row">
      <button class="touch-button" onclick="saveBackup()">Save backup</button>
      <button class="touch-button danger" onclick="forgetBackup()">Forget backup</button>
    </div>
  </div>
  </div>

  <div class="card" id="ipCard">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">IP address</h2>
    <div class="status warn-box" id="ipWarn" style="display:none"></div>
    <div class="form-group">
      <label for="ipFor">For</label>
      <select id="ipFor"></select>
    </div>
    <div class="form-group">
      <label for="ipMode">Address</label>
      <select id="ipMode"><option value="auto">Automatic (from the router)</option><option value="fixed">Fixed</option></select>
    </div>
    <div id="ipFields" class="ip-fields" style="display:none">
      <div class="form-group"><label for="ipA">Address</label><input type="text" id="ipA" inputmode="decimal" autocomplete="off" placeholder="192.168.1.50"></div>
      <div class="form-group"><label for="ipG">Gateway</label><input type="text" id="ipG" inputmode="decimal" autocomplete="off" placeholder="Optional"></div>
      <div class="form-group"><label for="ipM">Subnet mask</label><input type="text" id="ipM" inputmode="decimal" autocomplete="off" placeholder="255.255.255.0"></div>
      <div class="form-group"><label for="ipD">DNS server</label><input type="text" id="ipD" inputmode="decimal" autocomplete="off" placeholder="Optional"></div>
    </div>
    <p class="hint" id="ipHint">Use an address outside the range the router hands out (a reservation on the router is better, if you can make one). The device checks nothing else is using it before saving, and goes back to an automatic address if the gateway doesn't answer. Without a gateway it isn't checked, and the device has no internet: it can't set its clock or download anything.</p>
    <button class="touch-button" id="ipSave" data-dirty="own" onclick="saveIp()" disabled>Save address</button>
  </div>

  <div class="card-cols">
  <div class="card">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Device name</h2>
    <div class="form-group">
      <label for="host">Name on the network</label>
      <div class="row"><input type="text" id="host" autocapitalize="none" maxlength="32"><span>.local</span></div>
      <p class="hint" id="hostHint">Letters, numbers and dashes.</p>
    </div>
    <button class="touch-button" id="hostBtn" onclick="saveHost()">Save name</button>
  </div>

  <div class="card">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Forget the main network</h2>
    <p class="hint">)rawliteral" WEBUI_FORGET_HINT R"rawliteral( With a backup network saved, the backup becomes the main network instead.</p>
    <button class="touch-button danger" onclick="forget()">Forget main network</button>
  </div>
  </div>
</div>
<script>
const $=id=>document.getElementById(id);
let joining=null, last=null, filled=false;
function esc(t){const d=document.createElement('div');d.textContent=t;return d.innerHTML;}

function togglePw(){const p=$('pass');p.type=p.type=='password'?'text':'password';$('pwBtn').textContent=p.type=='password'?'Show':'Hide';}
async function post(url,data){
  const r=await fetch(url,{method:'POST',body:new URLSearchParams(data)});
  return {ok:r.ok,text:await r.text()};
}
async function load(){
  try{
    const s=await (await fetch('/api/status')).json(); last=s;
    if(!filled){ filled=true; $('host').value=s.host; if(s.ssid)$('ssid').value=s.ssid; if(s.backup)$('ssid2').value=s.backup; }   // once: never over what's being typed
    // a name the project sets (e.g. from another setting): shown, not edited here
    if(s.hostFixed){ $('host').value=s.host; $('host').disabled=true; $('hostBtn').style.display='none'; $('hostHint').textContent=s.hostFixed; }
    if(typeof wuiTiles!='undefined') wuiTiles.fill('/api/status',s);
    if(joining && s.linked && s.ssid==joining && s.mode=='hotspot'){
      const m=$('msg');m.className='status success';m.style.display='block';
      m.innerHTML='Joined "'+esc(s.ssid)+'". '+
        (s.closesIn>0?'This hotspot closes in '+s.closesIn+' s and your phone will return to your normal Wi-Fi. ':'')+
        'Then open <a href="http://'+s.host+'.local/">'+s.host+'.local</a> '+
        '(or <a href="http://'+s.ip+'/">'+s.ip+'</a> once you\'re back on "'+esc(s.ssid)+'").';
    } else if(joining && s.mode=='connected'){ joining=null; }
    pwHints();
  }catch(e){}
}
// "Unchanged" while the name is the saved network's and a password is saved for it: a blank
// field then keeps it. Another name: empty, since blank means an open network there.
function pwHints(){
  if(!last) return;
  $('pass').placeholder=last.passSet&&$('ssid').value.trim()==last.ssid?'Unchanged':'';
  $('pass2').placeholder=last.backupPassSet&&$('ssid2').value.trim()==last.backup?'Unchanged':'';
}
$('ssid').addEventListener('input',pwHints); $('ssid2').addEventListener('input',pwHints);
async function scan(){
  $('scanBtn').disabled=true;$('scanBtn').textContent='Scanning…';$('nets').innerHTML='';
  for(let i=0;i<20;i++){
    const r=await (await fetch('/api/scan')).json();
    if(r.error){ msg(r.error,false); break; }
    if(i==19) msg('The scan took too long. Try again.',false);
    if(r.networks){
      r.networks.sort((a,b)=>b.rssi-a.rssi);
      $('nets').innerHTML=r.networks.map(n=>
        `<li data-ssid="${esc(n.ssid)}"><span>${esc(n.ssid)}${n.open?'':' 🔒'}${n.aps>1?` <small>(${n.aps} access points, best on ch ${n.ch})</small>`:` <small>(ch ${n.ch})</small>`}</span><span class="rssi">${sigHtml(n.rssi)}</span></li>`).join('')
        ||'<li>No networks found</li>';
      document.querySelectorAll('#nets li[data-ssid]').forEach(li=>li.onclick=()=>{
        const f=pickInto, p=f=='ssid2'?'pass2':'pass';
        $(f).value=li.dataset.ssid;$(p).value='';pwHints();$(p).focus();});
      break;
    }
    await new Promise(r=>setTimeout(r,700));
  }
  $('scanBtn').disabled=false;$('scanBtn').textContent='Scan for networks';
}
async function join(){
  const ssid=$('ssid').value.trim();
  if(!ssid){msg('Enter or pick a network name first.',false);return;}
  const r=await post('/api/wifi',{ssid,pass:$('pass').value});
  if(r.ok&&last&&last.mode=='ethernet'){msg('Saved. The device uses "'+ssid+'" whenever Ethernet is down.',true);}
  else if(r.ok){joining=ssid;msg('Saved. Joining "'+ssid+'"… the address will appear here once it connects.',true);}
  else msg(r.text,false);
}
// The scan list fills the main network's fields, or the backup's after its name field was tapped.
let pickInto='ssid';
$('ssid').addEventListener('focus',()=>pickInto='ssid');
$('ssid2').addEventListener('focus',()=>pickInto='ssid2');
async function saveBackup(){
  const ssid=$('ssid2').value.trim();
  if(!ssid){msg('Enter or pick the backup network\'s name first.',false);return;}
  const r=await post('/api/wifi',{ssid,pass:$('pass2').value,backup:'1'});
  msg(r.ok?'Backup network "'+ssid+'" saved.':r.text,r.ok);
  if(r.ok) $('pass2').value='';
}
async function forgetBackup(){
  if(!confirm('Forget the backup network?'))return;
  const r=await post('/api/forget',{backup:'1'});
  msg(r.ok?'Backup network forgotten.':r.text,r.ok);
  if(r.ok) $('ssid2').value='';
}
async function saveHost(){
  const name=$('host').value.trim().toLowerCase();
  const r=await post('/api/hostname',{name});
  if(!r.ok){msg(r.text,false);return;}
  // If this page was opened by its .local name, follow the device to its new
  // name. Sign-ins belong to an address, so the new name asks for sign-in again.
  if(location.hostname.endsWith('.local') && location.hostname!==name+'.local'){
    msg('Saved. Moving to http://'+name+'.local … you\'ll need to sign in again there.',true);
    setTimeout(()=>{location.href='http://'+name+'.local/';},2500);
  } else {
    msg('Saved. The device is now '+name+'.local',true);
    load();
  }
}
async function forget(){
  const b=last&&last.backup;
  if(!confirm(b?'Forget the main network? The backup ('+b+') becomes the main network.':'Forget the main network and start the setup hotspot?'))return;
  const r=await post('/api/forget',{});
  msg(!r.ok?r.text:b?'Forgotten. '+b+' is now the main network.':'Forgotten. Connect to the )rawliteral" APP_HOTSPOT_PREFIX R"rawliteral(… hotspot to set it up again.',r.ok);
}
// ---- IP address: one connection at a time (main network, backup, Ethernet) ----
let ipCfg=null, ipBase='';
const ipVals=()=>[$('ipFor').value,$('ipMode').value,$('ipA').value.trim(),$('ipG').value.trim(),$('ipM').value.trim(),$('ipD').value.trim()].join('|');
function ipDirty(){ $('ipSave').disabled=ipVals()==ipBase; }
function ipShowFields(){ $('ipFields').style.display=$('ipMode').value=='fixed'?'':'none'; }
function ipPick(){   // fill the fields for the chosen connection (its saved address, or what it has now)
  const k=$('ipFor').value, c=ipCfg[k]||{}, f=c.fixed||{}, cur=ipCfg.cur.via==k?ipCfg.cur:{};
  $('ipMode').value=f.ip?'fixed':'auto';
  $('ipA').value=f.ip||cur.ip||''; $('ipG').value=f.ip?(f.gw||''):(cur.gw&&cur.gw!='0.0.0.0'?cur.gw:''); $('ipM').value=f.mask||cur.mask||'255.255.255.0';
  $('ipD').value=f.ip?(f.dns||''):(cur.dns&&cur.dns!=cur.gw&&cur.dns!='0.0.0.0'?cur.dns:'');
  ipShowFields(); ipBase=ipVals(); ipDirty();
}
async function ipLoad(first){
  try{
    const c=await (await fetch('/api/ip')).json();
    const w=$('ipWarn'); w.textContent=c.warn; w.style.display=c.warn?'':'none';
    if(!first) return;   // fill once
    ipCfg=c;
    const o=[];
    if(c.main.ssid) o.push(['main','Wi-Fi: '+c.main.ssid]);
    if(c.backup) o.push(['backup','Wi-Fi backup: '+c.backup.ssid]);
    if(c.eth) o.push(['eth','Ethernet']);
    if(!o.length){ $('ipCard').style.display='none'; return; }
    $('ipFor').innerHTML=o.map(x=>'<option value="'+x[0]+'">'+esc(x[1])+'</option>').join('');
    $('ipFor').value=o.some(x=>x[0]==c.cur.via)?c.cur.via:o[0][0];
    ipPick();
  }catch(e){}
}
$('ipFor').addEventListener('change',ipPick);
$('ipMode').addEventListener('change',()=>{ ipShowFields(); ipDirty(); });
['ipA','ipG','ipM','ipD'].forEach(id=>$(id).addEventListener('input',ipDirty));
const ipOk=v=>/^(25[0-5]|2[0-4]\d|1?\d?\d)(\.(25[0-5]|2[0-4]\d|1?\d?\d)){3}$/.test(v);
async function saveIp(){
  const k=$('ipFor').value, fixed=$('ipMode').value=='fixed', a=$('ipA').value.trim();
  const d={ip:fixed?a:'',gw:$('ipG').value.trim(),mask:$('ipM').value.trim(),dns:$('ipD').value.trim()};
  if(k=='eth') d.eth='1'; else d.ssid=ipCfg[k].ssid;
  if(fixed){
    for(const [v,n] of [[d.ip,'address'],[d.gw,'gateway'],[d.mask,'subnet mask']]) if(!ipOk(v)&&(v||n!='gateway')){ msg('Enter the '+n+' as four numbers, like 192.168.1.50.',false); return; }
    if(d.dns&&!ipOk(d.dns)){ msg('Enter the DNS server as four numbers, or leave it blank.',false); return; }
  }
  $('ipSave').disabled=true; $('ipSave').textContent='Checking…';
  const r=await post('/api/ip',d);
  $('ipSave').textContent='Save address';
  if(!r.ok){ msg(r.text,false); ipDirty(); return; }
  ipCfg[k].fixed=fixed?{ip:d.ip,gw:d.gw,mask:d.mask,dns:d.dns}:{ip:''};
  ipBase=ipVals(); ipDirty();
  const moving=ipCfg.cur.via==k && (fixed?d.ip:'')!=location.hostname && /^[0-9.]+$/.test(location.hostname);
  if(moving&&fixed){ msg('Saved. Moving to http://'+d.ip+'/ …',true); setTimeout(()=>{location.href='http://'+d.ip+'/';},4000); }
  else if(ipCfg.cur.via==k) msg(fixed?'Saved. The device is now at '+d.ip+'.':'Saved. The device gets its address from the router again. Find it at http://'+(last?last.host:'')+'.local/',true);
  else msg('Saved. It\'s used the next time the device connects that way.',true);
}
// One request after another (DESIGN.md, Memory): status, then the address settings.
(async()=>{ await load(); await ipLoad(true); wuiEvery(load,2000); wuiEvery(()=>ipLoad(false),5000); })();
</script></body></html>)rawliteral";

const char WEBUI_FIRMWARE_PAGE[] PROGMEM = PAGE_HEAD("Update - " APP_NAME) R"rawliteral(
<body><div class="container">
  <div id="msg" class="status"></div>

  <div class="card">
    <div class="tiles">
      <div class="status-item" data-tile="ver"></div>
      <div class="status-item" data-tile="uptime"></div>
      <div class="status-item" data-tile="built"></div>
      <div class="status-item" data-tile="chip"></div>
      <div class="status-item" data-tile="state"></div>
      <div class="status-item" data-tile="heap"></div>
    </div>
  </div>

  <div class="cards">
  <div class="card">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Restarts</h2>
    <div id="rsList"></div>
    <p class="hint">Since this firmware was installed (the last 5), newest first. Crashes and hangs are marked and kept through updates, with the version they happened on.</p>
  </div>

  <div class="card" id="logCard" style="display:none">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Device log</h2>
    <div id="logBox" style="font-family:monospace;font-size:12px;max-height:320px;overflow:auto;line-height:1.5;word-break:break-word"></div>
    <div class="btn-row"><button class="touch-button secondary" onclick="loadLog()">Refresh</button></div>
    <p class="hint">The device's last notes since it started (Wi-Fi, updates, sign-in, memory), newest at the bottom.</p>
  </div>
  <div class="card">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Install an update</h2>
    <div class="form-group">
      <label>Firmware file (.bin)</label>
      <input type="file" id="file" accept=".bin,application/octet-stream" style="display:none"
             onchange="$('fileName').textContent=this.files[0]?this.files[0].name:'No file chosen'">
      <button class="touch-button secondary" style="display:flex;width:fit-content;margin:0 auto" onclick="$('file').click()">
        <svg width="22" height="22" viewBox="0 0 24 24" fill="white" style="margin-right:8px">
          <path d="M14 2H6a2 2 0 0 0-2 2v16a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2V8l-6-6m4 18H6V4h7v5h5v11Z"/></svg>Choose file</button>
      <p class="file-name" id="fileName">No file chosen</p>
      <p class="hint">Use the <b>-ota.bin</b> file. The -usb.bin file is for USB flashing only.</p>
    </div>
    <div class="progress" id="progWrap" style="display:none"><div class="bar" id="bar"></div></div>
    <p class="hint" id="progText"></p>
    <button class="touch-button" id="upBtn" onclick="upload()">Upload &amp; install</button>
  </div>

  <div class="card" id="slotCard" style="display:none">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Previous version</h2>
    <div class="status-item"><span>Stored version</span><span id="otherVer">…</span></div>
    <button class="touch-button secondary" id="rbBtn" onclick="rollback()">Switch back</button>
    <p class="hint" id="rbHint">Restarts into the previous firmware. Your settings are kept.</p>
  </div>
)rawliteral" WEBUI_UPDATE_CARDS R"rawliteral(  <div class="card" id="backup">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Backup &amp; restore</h2>
    <p class="hint">)rawliteral" WEBUI_BACKUP_WHAT R"rawliteral( Keep it somewhere safe; restoring it brings it back, on this device or a replacement.</p>
    <label class="row" style="justify-content:space-between;cursor:pointer;margin:10px 0">
      <span>Include Wi-Fi, device name and passwords</span>
      <input type="checkbox" id="bkSecrets" style="width:28px;height:28px;flex:none">
    </label>
    <p class="hint">Passwords are stored scrambled (never readable), but the Wi-Fi password is in plain text: treat that file like a password.</p>
    <div class="btn-row" style="margin-top:10px">
      <button class="touch-button" onclick="downloadBackup()">Download</button>
      <button class="touch-button secondary" onclick="$('rsFile').click()">Restore…</button>
    </div>
    <input type="file" id="rsFile" accept=".json,application/json" style="display:none" onchange="restoreFile(this.files[0]);this.value=''">
    <p class="ed-note" id="rsNote"></p>
  </div>
  </div>
</div>
<script src="/restore.js?v=)rawliteral" FW_VERSION R"rawliteral("></script>
<script>
const $=id=>document.getElementById(id);
let info=null, busy=false;
async function loadLog(){        // the device log card (when the project keeps one)
  try{ const l=await (await fetch('/api/fw/log',{cache:'no-store'})).json();
    const box=$('logBox');
    box.innerHTML=l.map(e=>'<div><span class="hint">'+upFor(e[0])+'</span> '+String(e[1]).replace(/[<&]/g,c=>c=='<'?'&lt;':'&amp;')+'</div>').join('')||'<span class="hint">Nothing yet.</span>';
    box.scrollTop=box.scrollHeight;
  }catch(e){}
}
async function load(){
  try{
    const f=await (await fetch('/api/fw',{cache:'no-store'})).json();
    render(f);
    return f;
  }catch(e){return null;}
}
function render(f){
    info=f;
    wuiTiles.fill('/api/fw',f);
    const kb=b=>Math.round(b/1024)+' KB';
    const when=t=>new Date(t*1000).toLocaleString([],{weekday:'short',month:'short',day:'numeric',hour:'numeric',minute:'2-digit'});
    if(f.log&&$('logCard').style.display=='none'){ $('logCard').style.display=''; loadLog(); }
    const dl=f.coredump?'<p class="hint" style="margin:-4px 0 8px"><a href="/api/fw/coredump">Download the full report of the last crash</a> ('+kb(f.coredump)+')</p>':'';
    if(f.restarts) $('rsList').innerHTML=f.restarts.map(r=>'<div class="status-item"><span>'+
      (r.bad?'<span class="badge warn">'+r.why+'</span>':r.why)+(r.ver?' <span class="hint">on '+fwv(r.ver)+'</span>':'')+'</span><span>'+(r.at?when(r.at):'')+'</span></div>'+
      (r.up!=null?'<p class="hint" style="margin:-2px 0 8px" title="Biggest free block: '+kb(r.block)+'">Had run '+upFor(r.up)+' · lowest free memory '+kb(r.min)+(r.lowAt!=null?(r.lowAt?', during '+r.lowAt.replace(/[<&]/g,''):', between requests'):'')+'</p>':'')+(r.crash?'<p class="hint" style="margin:-4px 0 8px;font-family:monospace;font-size:12px;word-break:break-all;user-select:all" title="Crash report: copy it to whoever looks after the firmware">'+r.crash+'</p>':'')).join('')||'<p class="hint">None yet.</p>'; if(f.restarts&&dl) $('rsList').insertAdjacentHTML('beforeend',dl);
    const o=f.other;
    if(o&&o.hasImage){
      $('slotCard').style.display='block';
      const bad=o.state=='invalid'||o.state=='aborted';
      $('otherVer').innerHTML=(fwv(o.version)||'unknown')+(bad?' <span class="badge warn">not confirmed</span>':'');
      $('rbBtn').style.display=bad?'none':'';
      $('rbBtn').textContent='Switch back to '+(fwv(o.version)||'previous');
      $('rbHint').textContent=bad?'That version was never confirmed (it crashed, hung, or was switched away from within 30 s). Upload it again to use it.':
        'Restarts into the previous firmware. Your settings are kept.';
    } else $('slotCard').style.display='none';
}
function done(text,ok){
  msg(text,ok); busy=false; quietLost=false;
  $('progWrap').style.display='none'; $('progText').textContent=''; $('upBtn').removeAttribute('data-busy');
  // installed: clear the chosen file, so the button greys until another is picked;
  // failed: keep it, ready to try again
  if(ok){ $('file').value=''; $('fileName').textContent='No file chosen'; if(window.wuiClean) wuiClean($('file')); else $('upBtn').disabled=false; }
  else $('upBtn').disabled=false;
  load();
}
// Follow an update or switch-back through the restart and, for a new
// install, through the 30 s confirmation (or the automatic rollback).
// Compares firmware slots, not version names, so re-installing the same
// version (or a build with an unchanged name) is followed correctly.
function follow(prevVer,prevSlot){
  prevVer=fwv(prevVer);
  busy=true; quietLost=true;
  const t0=Date.now(); let wentDown=false, phase='restart', newVer=null;
  const tick=async()=>{
    const secs=Math.round((Date.now()-t0)/1000);
    let f=null;
    try{const r=await fetch('/api/fw',{cache:'no-store'}); if(r.ok) f=await r.json();}catch(e){}
    if(!f) wentDown=true;
    if(phase=='restart'){
      $('progText').textContent='Restarting… '+secs+' s';
      if(f && (wentDown||secs>8)){
        if(f.running.label===prevSlot){ done('Still running '+prevVer+'. The new firmware did not start and was rolled back.',false); return; }
        newVer=fwv(f.version); render(f);
        if(!f.pendingVerify){ done('Now running '+newVer+'.',true); return; }
        phase='confirm';
      }
    } else {
      $('progText').textContent='Started '+newVer+', confirming it runs properly… '+secs+' s';
      if(f) render(f);
      if(f && f.running.label===prevSlot){ done(newVer+' failed to start and was rolled back to '+prevVer+'.',false); return; }
      if(f && !f.pendingVerify){ done(newVer+' installed and confirmed.',true); return; }
    }
    if(secs>150){ done('The device hasn\'t settled after 150 s. Check its power and network, then reload this page.',false); return; }
    setTimeout(tick,1500);
  };
  setTimeout(tick,2500);
}
async function upload(){
  const f=$('file').files[0];
  if(!f){msg('Choose a .bin file first.',false);return;}
  if(/(\.merged|-usb)\.bin$/i.test(f.name)){msg('That\'s the USB image (-usb.bin). Choose the -ota.bin file.',false);return;}
  if(info && info.other && info.other.size && f.size>info.other.size){
    msg('File is too big for this board ('+Math.round(f.size/1024)+' KB; the limit is '+Math.round(info.other.size/1024)+' KB).',false);return;}
  const first=new Uint8Array(await f.slice(0,1).arrayBuffer());
  if(first[0]!==0xE9){msg('This isn\'t firmware for this board.',false);return;}
  const fd=new FormData(); fd.append('firmware',f,f.name);
  const x=new XMLHttpRequest();
  x.open('POST','/api/fw/upload');
  $('upBtn').disabled=true; $('upBtn').setAttribute('data-busy',''); $('upBtn').classList.remove('dirty'); busy=true; $('progWrap').style.display='block'; $('bar').style.width='0%';
  $('msg').style.display='none';
  x.upload.onprogress=e=>{ if(e.lengthComputable){const p=Math.round(e.loaded*100/e.total);
    $('bar').style.width=p+'%'; $('progText').textContent='Uploading… '+p+'%';}};
  x.onload=()=>{
    if(x.status==200){ $('bar').style.width='100%'; follow(info.version,info.running.label); }
    else done(x.responseText||('Upload failed ('+x.status+')'),false);
  };
  x.onerror=()=>done('Upload interrupted. Check the connection and try again.',false);
  x.send(fd);
}
async function rollback(){
  if(!confirm('Restart into the previous firmware?'))return;
  const prev=info.version, prevSlot=info.running.label;
  const r=await fetch('/api/fw/rollback',{method:'POST'});
  if(r.ok){ $('upBtn').disabled=true; $('progWrap').style.display='none'; follow(prev,prevSlot); } else msg(await r.text(),false);
}
load(); wuiEvery(()=>busy?0:load(),5000);
async function post(url,data){const r=await fetch(url,{method:'POST',body:new URLSearchParams(data)});return {ok:r.ok,text:await r.text()};}
// ---- backup / restore ----
function downloadBackup(){ location.href='/api/backup'+($('bkSecrets').checked?'?secrets=1':''); }
function restoreFile(f){ restoreBackup(f,{msg,note:t=>$('rsNote').textContent=t}); }
</script></body></html>)rawliteral";

const char WEBUI_SETUP_PAGE[] PROGMEM = PAGE_HEAD("Setup - " APP_NAME) R"rawliteral(
<body><div class="container">
  <h1>Welcome</h1>
  <div id="msg" class="status"></div>
  <div class="card">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Create the admin password</h2>
    <p class="hint">The admin manages the network, firmware and every setting. Keep this password somewhere safe.</p>
    <div class="form-group">
      <label for="pw">Admin password (at least 8 characters)</label>
      <input type="password" id="pw" maxlength="64" autocomplete="new-password">
    </div>
    <div class="form-group">
      <label for="pw2">Type it again</label>
      <input type="password" id="pw2" maxlength="64" autocomplete="new-password">
    </div>
    <button class="touch-button" id="go" onclick="create()">Create &amp; continue</button>
  </div>
  <div class="card">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Replacing a device?</h2>
    <p class="hint">Restore a backup file instead. If the backup includes the admin password, it becomes this device's password: no need to create one above. If it doesn't, fill in a new admin password above first.</p>
    <button class="touch-button secondary" onclick="$('rsFile').click()">Restore a backup…</button>
    <input type="file" id="rsFile" accept=".json,application/json" style="display:none" onchange="restore(this.files[0]);this.value=''">
    <p class="ed-note" id="rsNote"></p>
  </div>
  <div class="info"><p>)rawliteral" WEBUI_RECOVERY_NOTE R"rawliteral(</p></div>
</div>
<script>
const $=id=>document.getElementById(id);
async function create(){
  const pw=$('pw').value;
  if(pw.length<8){msg('Use at least 8 characters.',false);return;}
  if(pw!==$('pw2').value){msg('The two passwords don\'t match.',false);return;}
  $('go').disabled=true; msg('Saving…',true);
  let r;
  try{ r=await fetch('/api/setup',{method:'POST',body:new URLSearchParams({pw}),signal:AbortSignal.timeout(10000)}); }
  catch(e){ $('go').disabled=false; msg('Lost contact with the device. If it restarted with its setup hotspot, join ")rawliteral" APP_HOTSPOT_PREFIX R"rawliteral(…" and open http://192.168.4.1/',false); return; }
  if(!r.ok){$('go').disabled=false;msg(await r.text(),false);return;}
  next();
}
async function next(){
  let s=null; try{s=await (await fetch('/api/status')).json();}catch(e){}
  location.href=(s&&!s.ssid&&s.mode!='ethernet')?'/network':'/';
}
function newPw(){
  const pw=$('pw').value;
  if(pw.length<8 || pw!==$('pw2').value) return null;
  return pw;
}
async function restore(f){
  const ok=await restoreBackup(f,{msg,note:t=>$('rsNote').textContent=t,firstRun:true,setupPw:newPw});
  if(ok){ $('go').disabled=true; if(!/Wi-Fi/.test($('msg').textContent)) setTimeout(next,2500); }
}
</script>
<script src="/restore.js?v=)rawliteral" FW_VERSION R"rawliteral("></script></body></html>)rawliteral";

const char WEBUI_LOGIN_PAGE[] PROGMEM = PAGE_HEAD("Sign in - " APP_NAME) R"rawliteral(
<body><div class="container">
  )rawliteral" "<h1>" APP_NAME "</h1>" R"rawliteral(
  <div id="msg" class="status"></div>
  <div class="card">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Sign in</h2>
    <div class="form-group" id="whoG" style="display:none">
      <label for="who">Who are you?</label>
      <select id="who" onchange="hint()"></select>
    </div>
    <div class="form-group">
      <label for="pw">Password</label>
      <input type="password" id="pw" maxlength="64" autocomplete="current-password">
      <p class="hint" id="pwHint">)rawliteral" WEBUI_SIGNIN_HINT R"rawliteral(</p>
    </div>
    <button class="touch-button" id="go" onclick="login()">Sign in</button>
  </div>
  <div class="card" id="apprCard" style="display:none">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">No password?</h2>
    <p class="hint">)rawliteral" WEBUI_APPROVAL_TEXT R"rawliteral(</p>
    <button class="touch-button secondary" id="apprBtn" onclick="ask()">Ask for approval</button>
  </div>
</div>
<script>
const $=id=>document.getElementById(id);
const q=new URLSearchParams(location.search);
if()rawliteral" WEBUI_STR(WEBUI_APPROVAL) R"rawliteral() $('apprCard').style.display='';
let waiting=false;
async function ask(){
  if(waiting) return;
  const m=$('msg'); if(m) m.style.display='none';      // an earlier "not approved" goes away
  const r=await fetch('/api/login/approve',{method:'POST'});
  if(!r.ok){ msg(await r.text(),false); return; }
  const {id}=await r.json();
  waiting=true; $('apprBtn').disabled=true;
  const t0=Date.now();
  const tick=async()=>{
    const left=20-Math.round((Date.now()-t0)/1000);
    $('apprBtn').textContent=')rawliteral" WEBUI_APPROVAL_WAITING R"rawliteral( '+Math.max(left,0)+' s';
    let st='pending';
    try{ st=await (await fetch('/api/login/approve?id='+id,{cache:'no-store'})).text(); }catch(e){}
    if(st=='approved'){ location.href='/'; return; }
    if(st=='expired'||left<=0){
      waiting=false; $('apprBtn').disabled=false; $('apprBtn').textContent='Ask for approval';
      msg('Not approved in time (or another device asked after you). Try again.',false); return;
    }
    setTimeout(tick,1000);
  };
  tick();
}
const nx=q.get('next')||'/', next=/^\/(?![\/\\])/.test(nx)?nx:'/';   // only a page on this device (not //other.site)
const esc=t=>{const d=document.createElement('div');d.textContent=t;return d.innerHTML;};
function who(){ return $('whoG').style.display=='none'?'admin':$('who').value; }
function hint(){
  $('pwHint').textContent=who()=='admin'?')rawliteral" WEBUI_SIGNIN_HINT R"rawliteral(':')rawliteral" WEBUI_ACCOUNT_FORGOT R"rawliteral(';
}
async function names(){
  if()rawliteral" WEBUI_STR(WEBUI_SIGNIN_BY_PASSWORD) R"rawliteral() return;   // password alone picks the account
  try{
    const n=await (await fetch('/api/login/names')).json();
    if(!n.length) return;
    let last=''; try{ last=localStorage.getItem('signinName')||''; }catch(e){}
    $('who').innerHTML='<option value="" disabled>Pick your name</option>'+n.map(x=>`<option>${esc(x)}</option>`).join('')+'<option value="admin">)rawliteral" WEBUI_ADMIN_LABEL R"rawliteral(</option>';
    $('who').value=[...n,'admin'].includes(last)?last:'';
    $('whoG').style.display='';
    hint();
  }catch(e){}
}
async function login(){
  const name=who();
  if(!name){ msg('Pick your name first.',false); return; }
  $('go').disabled=true;
  const r=await fetch('/api/login',{method:'POST',body:new URLSearchParams({name:name=='admin'?'':name,pw:$('pw').value})});
  $('go').disabled=false;
  if(!r.ok){msg(await r.text(),false);$('pw').select();return;}
  try{ localStorage.setItem('signinName',name); }catch(e){}
  location.href=r.headers.get('X-Role')=='user'?'/':next;
}
names().then(()=>$('pw').focus());
</script></body></html>)rawliteral";

// ---- scripts --------------------------------------------------------------------

// Loaded by every page head: fetch with timeout and "lost contact" banner, Enter moves
// through a card, +/- steppers on number fields, Show on every password field,
// scroll kept on Back, the signal bar, and the shared cards' code (wui).
const char WEBUI_JS[] PROGMEM = R"rawliteral(
var quietLost=false;
/* One refresh timer for every page: each job runs, waits for its answer, then waits ms
   before the next; all stop while the tab is hidden, and run straight away when it's
   shown again. wuiEvery(fn,ms,first) -> job with .stop(); first = delay of the first run. */
var wuiJobs=[];
function wuiEvery(fn,ms,first){const j={t:null,run:false,off:false};
j.go=async()=>{j.t=null;if(j.off||document.hidden)return;j.run=true;try{await fn();}catch(e){}j.run=false;
if(!j.off&&!document.hidden)j.t=setTimeout(j.go,ms);};
j.stop=()=>{j.off=true;clearTimeout(j.t);j.t=null;};
wuiJobs.push(j);j.t=setTimeout(j.go,first==null?ms:first);return j;}
document.addEventListener('visibilitychange',()=>wuiJobs.forEach(j=>{
if(document.hidden){clearTimeout(j.t);j.t=null;}else if(!j.off&&!j.run&&!j.t)j.go();}));
/* "Lost contact" banner: only when requests keep failing for 2 s (one refused request,
   e.g. while the device is busy serving a page, or one cut off by leaving the page,
   isn't lost contact). */
var wuiLeaving=false;addEventListener('pagehide',()=>{wuiLeaving=true;});addEventListener('beforeunload',()=>{wuiLeaving=true;});
function lostContact(on){let b=document.getElementById('lostBanner');clearTimeout(lostContact.t);
if(on){if(wuiLeaving||quietLost)return;lostContact.t=setTimeout(()=>{if(wuiLeaving)return;
if(!b){b=document.createElement('div');b.id='lostBanner';b.className='status error';
b.style.cssText='position:sticky;top:0;z-index:9';
b.textContent='Lost contact with the device. Retrying\u2026';document.body.prepend(b);}
b.style.display='block';},2000);return;}
if(b)b.style.display='none';}
{const f=window.fetch;window.fetch=async(u,o={})=>{
if(!o.signal)o={...o,signal:AbortSignal.timeout(6000)};let r;
const get=!o.method||o.method=='GET';
try{r=await f(u,o);}catch(e){
  /* a read that was refused (not timed out): try once more, the device may just be busy */
  if(get&&!wuiLeaving&&e.name!='TimeoutError'&&e.name!='AbortError'){await new Promise(z=>setTimeout(z,400));
    try{r=await f(u,{...o,signal:AbortSignal.timeout(6000)});}catch(e2){lostContact(true);throw e2;}}
  else{lostContact(true);throw e;}}
/* "busy" (the device is short of memory for a moment): a read is tried again, twice */
for(let k=0;get&&r.status==503&&k<2&&!wuiLeaving;k++){await new Promise(z=>setTimeout(z,600+k*600));
  try{r=await f(u,{...o,signal:AbortSignal.timeout(6000)});}catch(e){break;}}
lostContact(false);
if(r.status==401&&!location.pathname.startsWith('/login'))
location.href='/login?next='+encodeURIComponent(location.pathname);return r;};
document.addEventListener('keydown',e=>{const t=e.target;
if(e.key!='Enter'||t.tagName!='INPUT'||t.type=='checkbox'||t.type=='file')return;
const c=t.closest('.card');if(!c)return;e.preventDefault();
const f=[...c.querySelectorAll('input')].filter(i=>i.type!='checkbox'&&i.type!='file'),n=f.indexOf(t);
if(n<f.length-1){f[n+1].focus();f[n+1].select();return;}
const b=c.querySelector('button.touch-button:not(.secondary):not(.danger)');
if(b&&!b.disabled)b.click();});}
function steppers(){document.querySelectorAll('input[type=number]:not(.stepped)').forEach(inp=>{
inp.classList.add('stepped');const w=document.createElement('div');w.className='stepper';
inp.parentNode.insertBefore(w,inp);const dn=document.createElement('button'),up=document.createElement('button');
dn.type=up.type='button';dn.textContent='\u2212';up.textContent='+';w.append(dn,inp,up);
const step=d=>{const s=parseFloat(inp.dataset.bstep||inp.step)||1,mn=inp.min===''?-1e9:+inp.min,mx=inp.max===''?1e9:+inp.max;
let v=inp.value===''?(parseFloat(inp.placeholder)||0):parseFloat(inp.value);
v=Math.min(mx,Math.max(mn,Math.round((v+d*s)/s)*s));inp.value=+v.toFixed(3);
inp.dispatchEvent(new Event('input',{bubbles:true}));};
[[dn,-1],[up,1]].forEach(([b,d])=>{let t=null,on=false,rep=false,x0=0,y0=0;const stop=()=>{on=false;clearTimeout(t);clearInterval(t);t=null;};
b.onpointerdown=e=>{if(e.pointerType=='mouse')e.preventDefault();x0=e.clientX;y0=e.clientY;on=true;rep=false;
t=setTimeout(()=>{if(!on)return;rep=true;step(d);t=setInterval(()=>step(d),80);},500);};
b.onpointermove=e=>{if(on&&Math.hypot(e.clientX-x0,e.clientY-y0)>10)stop();};
b.onpointerup=()=>{if(on&&!rep)step(d);stop();};
b.onpointerleave=b.onpointercancel=stop;});});}
document.addEventListener('DOMContentLoaded',steppers);
function pwShows(){document.querySelectorAll('input[type=password]:not(.pwx)').forEach(i=>{
i.classList.add('pwx');const n=i.nextElementSibling;if(n&&n.tagName=='BUTTON')return;
const w=document.createElement('div'),b=document.createElement('button');w.className='row';
b.type='button';b.className='touch-button secondary';b.style.cssText='min-height:52px;min-width:84px;padding:10px 16px';b.textContent='Show';
b.onclick=()=>{const h=i.type=='password';i.type=h?'text':'password';b.textContent=h?'Hide':'Show';i.focus();};
i.before(w);w.append(i,b);});}
document.addEventListener('DOMContentLoaded',()=>{pwShows();new MutationObserver(pwShows).observe(document.body,{childList:true,subtree:true});});
try{history.scrollRestoration='manual';}catch(e){}
addEventListener('pagehide',()=>{try{sessionStorage.setItem('y:'+location.pathname,scrollY);}catch(e){}});
addEventListener('load',()=>{let y=0,nav=performance.getEntriesByType('navigation')[0];
try{y=+sessionStorage.getItem('y:'+location.pathname)||0;}catch(e){}
if(!y||!nav||nav.type!=='back_forward')return;let n=0;
const f=()=>{if(document.documentElement.scrollHeight-innerHeight>=y||n++>90){scrollTo(0,y);return;}requestAnimationFrame(f);};f();});
function sigHtml(r){if(!r)return '—';
const L=r>=-55?['Excellent','#27ae60']:r>=-67?['Good','#7cb342']:r>=-75?['Weak','#f39c12']:['Poor','#e74c3c'];
const w=Math.max(5,Math.min(100,(r+90)*2));
return '<span class="sig"><span class="sigbar"><i style="width:'+w+'%;background:'+L[1]+'"></i></span>'+L[0]+' · '+r+' dBm</span>';}
// Firmware versions read the same everywhere: "v0.3.27" (a leading v added if missing).
function fwv(v){ return v&&/^\d/.test(v)?'v'+v:(v||''); }
// Seconds as "3 d 4 h", "2 h 15 min", "12 min", "45 s" (how long the device has been running).
function upFor(s){
  if(s==null) return '—';
  const d=Math.floor(s/86400), h=Math.floor(s%86400/3600), m=Math.floor(s%3600/60);
  return d?d+' d '+h+' h':h?h+' h '+m+' min':m?m+' min':s+' s';
}

// Messages: a notice floating at the bottom of the screen, so the page never jumps.
// Done (green) goes after 4 s; a problem (red) stays until tapped or the next message.
function msg(t,ok){
  let m=document.getElementById('msg');
  if(!m){ m=document.createElement('div'); m.id='msg'; document.body.appendChild(m); }
  m.textContent=t; m.className='status '+(ok?'success':'error'); m.style.display='block';
  m.title=ok?'':'Tap to close'; m.onclick=()=>{ m.style.display='none'; };
  clearTimeout(msg.t); if(ok) msg.t=setTimeout(()=>{ m.style.display='none'; },4000);
  if(window.wuiSaved) wuiSaved(ok);
}

// Unsaved changes: a card's "Save…" button is greyed out (disabled) until one of the
// card's fields differs from what was last loaded or saved; then it lights up (accent
// colour and an inner ring, class "dirty"). A card's starting values are taken when someone
// first touches it (so values the page fills in after loading count as saved); a green
// message after its Save button was pressed counts as saved (a red one doesn't).
// Buttons with data-dirty="own" are enabled by their page when there's something to
// save; they get the same lit-up look whenever they're enabled (CSS). data-dirty="off":
// not a settings save (e.g. "Save as picture", saving a snapshot), left alone.
// A part of a card marked class="save-group" is its own unit: its Save button follows
// only its own fields, and the rest of the card's button ignores them.
(function(){
  const G='.save-group,.card';
  const own=(c,el)=>el.closest(G)===c;   // belongs to this unit, not to a group inside it
  const fields=c=>[...c.querySelectorAll('input,select,textarea')].filter(e=>e.type!='button'&&own(c,e));
  const val=e=>e.type=='checkbox'||e.type=='radio'?(e.checked?'1':'0'):e.value;
  // fields, plus which buttons of a segmented choice (.seg) are on
  const segs=c=>[...c.querySelectorAll('.seg button')].filter(b=>own(c,b));
  const snap=c=>fields(c).map(val).join('\u0001')+'|'+segs(c).map(b=>b.classList.contains('on')?1:0).join('');
  let pending=null, pendingAt=0;
  // "Save…", "Upload & install", "Change … password": nothing to do until something is entered
  const saveBtns=c=>[...c.querySelectorAll('button')].filter(b=>/^(Save\b|Upload\b|Change .*password)/.test(b.textContent.trim())&&!b.dataset.dirty&&own(c,b));
  // data-busy: the button's own work is still running (an update confirming), so it stays grey
  function set(c,d){ saveBtns(c).forEach(b=>{ const on=d&&!b.hasAttribute('data-busy'); b.disabled=!on; b.classList.toggle('dirty',on); }); }
  function check(c){ if(c._wuiBase!=null) set(c,snap(c)!=c._wuiBase); }
  // at the start every such card with fields has nothing to save yet
  function init(){ document.querySelectorAll(G).forEach(c=>{ if(!c._wuiInit&&saveBtns(c).length&&(fields(c).length||segs(c).length)){ c._wuiInit=1; set(c,false); } }); }
  document.addEventListener('DOMContentLoaded',init); setTimeout(init,0);
  new MutationObserver(()=>init()).observe(document.documentElement,{childList:true,subtree:true});
  function cardOf(e){ const c=e.target.closest&&e.target.closest(G); return c&&c._wuiInit?c:null; }
  // first touch: remember the card's values before the change
  ['pointerdown','focusin','keydown'].forEach(t=>document.addEventListener(t,e=>{
    const c=cardOf(e); if(c&&c._wuiBase==null) c._wuiBase=snap(c);
  },true));
  ['input','change','click'].forEach(t=>document.addEventListener(t,e=>{ const c=cardOf(e); if(!c) return;
    // a file picked without a touch first (e.g. dropped in): before it, no file was picked
    if(c._wuiBase==null&&e.target.type=='file'){ const f=e.target; c._wuiBase=fields(c).map(x=>x===f?'':val(x)).join('\u0001')+snap(c).slice(snap(c).lastIndexOf('|')); }
    setTimeout(()=>check(c),0); }));
  document.addEventListener('click',e=>{
    const b=e.target.closest&&e.target.closest('button'); if(!b) return;
    const c=b.closest(G);
    if(c&&saveBtns(c).includes(b)){ pending=c; pendingAt=Date.now(); }
  },true);
  // a green message soon after a Save press: that card is saved
  // a page that finished saving on its own (e.g. an update that took a minute): its
  // card now has nothing to save
  window.wuiClean=el=>{ const c=el.closest&&el.closest(G); if(c&&c._wuiInit){ c._wuiBase=snap(c); check(c); } };
  window.wuiSaved=ok=>{
    if(ok&&pending&&Date.now()-pendingAt<15000){ pending._wuiBase=snap(pending); check(pending); }
    pending=null;
  };
})();

// ---- Card layout (.cards) ----
// Cards go left to right, each into the shortest column, so order reads across like a
// page and short and tall cards leave no gaps. Which column a card is in is only worked
// out when the page opens, the width changes, or cards are added or removed; a card
// that grows or shrinks (a list getting longer) only moves the cards below it in its
// own column, so nothing jumps sideways while someone is editing. One column (phones):
// normal flow, nothing positioned. Without script: CSS columns.
(function(){
  const GAP=15, MIN=400;
  const cardsOf=box=>{ const out=[]; for(const e of box.children){
      if(getComputedStyle(e).display=='contents') out.push(...[...e.children].filter(x=>x.classList.contains('card')||x.classList.contains('info')));
      else out.push(e); }
    return out.filter(e=>getComputedStyle(e).display!='none'); };
  function clear(box){ box.classList.remove('placed'); box.style.height='';
    box.querySelectorAll('.card,.info').forEach(c=>{ c.style.position=c.style.left=c.style.top=c.style.width=''; }); }
  function assign(box){
    const w=box.clientWidth, n=Math.max(1,Math.floor((w+GAP)/(MIN+GAP)));
    box._n=n;
    if(n<2){ clear(box); box._cards=null; return; }
    box.classList.add('placed');
    const cw=(w-GAP*(n-1))/n, h=new Array(n).fill(0), cards=cardsOf(box);
    cards.forEach(c=>{ c.style.position='absolute'; c.style.width=cw+'px';
      let k=0; for(let i=1;i<n;i++) if(h[i]<h[k]-1) k=i;
      c._col=k; h[k]+=c.offsetHeight+GAP; });
    box._cw=cw; box._cards=cards; stack(box);
  }
  function stack(box){
    if(!box._cards) return;
    const n=box._n, cw=box._cw, top=new Array(n).fill(0);
    box._cards.forEach(c=>{ const k=c._col; c.style.left=(k*(cw+GAP))+'px'; c.style.top=top[k]+'px'; top[k]+=c.offsetHeight+GAP; });
    box.style.height=Math.max(0,Math.max(...top)-GAP)+'px';
  }
  // a card shown or hidden since the last placing (our own style changes don't count)
  const shown=box=>{ const now=cardsOf(box), was=box._cards||[]; return now.length!=was.length||now.some((c,i)=>c!==was[i]); };
  const boxes=new Set(); let raf=0;
  const later=f=>{ cancelAnimationFrame(raf); raf=requestAnimationFrame(f); };
  const ro=new ResizeObserver(()=>later(()=>boxes.forEach(stack)));
  function watch(box){
    if(boxes.has(box)) return; boxes.add(box);
    let w=box.clientWidth;
    new ResizeObserver(()=>{ if(Math.abs(box.clientWidth-w)>1){ w=box.clientWidth; later(()=>{ assign(box); box.querySelectorAll('.card,.info').forEach(c=>ro.observe(c)); }); } }).observe(box);
    new MutationObserver(ms=>{ if(ms.some(m=>m.type=='childList'&&[...m.addedNodes,...m.removedNodes].some(x=>x.nodeType==1&&(x.matches('.card,.info')||x.querySelector&&x.querySelector('.card'))))
        ||(ms.some(m=>m.type=='attributes')&&shown(box))){
        later(()=>{ assign(box); box.querySelectorAll('.card,.info').forEach(c=>ro.observe(c)); }); } })
      .observe(box,{childList:true,subtree:true,attributes:true,attributeFilter:['style','hidden','class']});
    assign(box); box.querySelectorAll('.card,.info').forEach(c=>ro.observe(c));
  }
  function init(){ document.querySelectorAll('.cards').forEach(watch); }
  document.addEventListener('DOMContentLoaded',init);
  addEventListener('load',()=>boxes.forEach(assign));   // fonts and pictures in: place once more
})();

// ---- Info tiles you can pin ----
// A page places <div class="status-item" data-tile="key"></div> in a .tiles group and,
// after fetching the tile's source, calls wuiTiles.fill(src, data). The label, the value
// and a pin mark come from the list below. Tapping a tile pins or unpins it. Pinned tiles
// show as value-only chips under the tabs on every page, in the order of the list below
// (the pages' order; admin, this browser only); tapping a chip unpins it.
const wuiTiles=(function(){
  const D={}, cache={}, ST='/api/status', FW='/api/fw';
  const E=t=>{const d=document.createElement('div');d.textContent=t==null?'':t;return d.innerHTML;};
  const kb=b=>Math.round(b/1024)+' KB', eth=s=>s.eth||{};
  // A value is one or more lines (L); a line never breaks inside, see fit() below.
  const L=t=>'<span class="tl">'+t+'</span>';
  const srcs=d=>[].concat(d.src);
  // Keep this list in page order (tab order, then each page's tiles): the chips follow it.
  // label: on the tile; chip: the chip's tooltip (when the label alone is unclear);
  // html: the tile's value; bar: the chip's value (plain, no links) when it differs.
  const def=(k,d)=>{ D[k]=d; };
  def('eLink',{label:'Cable',chip:'Ethernet',src:ST,
    html:s=>{const e=eth(s);return e.link?'<span class="badge ok">'+e.speed+' Mbps</span><br>'+(e.full?'Full':'Half')+' duplex':e.ok?'<span class="badge warn">No link</span>':'Not available';},
    bar:s=>{const e=eth(s);return e.link?e.speed+' Mbps '+(e.full?'full':'half'):e.ok?'No link':'Not available';}});
  def('eAddr',{label:'Address',chip:'Ethernet address',src:ST,
    html:s=>{const e=eth(s);return e.ip?'<a class="addr" href="http://'+s.host+'.local/">'+s.host+'.local</a><a class="addr" href="http://'+e.ip+'/">'+e.ip+'</a>':(e.link?'Waiting for DHCP…':'—');},
    bar:s=>{const e=eth(s);return e.ip||(e.link?'Waiting for DHCP…':'—');}});
  def('eMac',{label:'MAC',chip:'Ethernet MAC',src:ST,html:s=>L(E(eth(s).mac||'—'))});
  // The connection in use: Ethernet, or Wi-Fi with its network and signal. Its address is a
  // tile of its own (addr), so each can be pinned without the other.
  const wifiUp=s=>s.mode=='connected'||(s.mode=='hotspot'&&s.linked), wName=s=>E(s.active||(s.onBackup?s.backup:s.ssid));
  def('mode',{label:'In use',chip:'Connection',src:ST,
    html:s=>
      s.mode=='ethernet'?'<span class="badge ok">Ethernet</span>':
      wifiUp(s)?'<span class="badge '+(s.onBackup?'warn':'ok')+'">Wi-Fi</span>'+L(wName(s))+(s.onBackup?L('(backup)'):''):
      s.mode=='hotspot'?'<span class="badge ap">Setup hotspot</span>':'<span class="badge warn">Connecting…</span>',
    bar:s=>wifiUp(s)?'<span class="badge '+(s.onBackup?'warn':'ok')+'">Wi-Fi</span><span class="pd">'+wName(s)+(s.onBackup?' (backup)':'')+'</span>'+
        (s.rssi?'<span class="pd">'+D.rssi.bar(s)+'</span>':''):
      D.mode.html(s)});
  def('saved',{label:'Main network',src:ST,html:s=>E(s.ssid||'none')});
  def('saved2',{label:'Backup network',src:ST,html:s=>E(s.backup||'none')});
  def('rssi',{label:'Signal',chip:'Wi-Fi signal',src:ST,html:s=>{ if(!s.linked||!s.rssi) return '—';
    const h=sigHtml(s.rssi), m=h.match(/^(.*<\/i><\/span>)([^<]*) · ([^<]*)<\/span>$/);
    return m? m[1]+L(m[2])+L(m[3])+'</span>' : h; },
    bar:s=>s.linked?'<span class="dot '+(s.rssi>=-67?'ok':s.rssi>=-75?'mid':'bad')+'"></span>'+s.rssi+' dBm':'—'});
  def('ap',{label:'Access point',src:ST,html:s=>s.bssid?L(E(s.bssid))+L('channel '+s.channel):'—'});
  def('addr',{label:'Address in use',chip:'Address in use',src:ST,
    html:s=>(!s.linked&&s.mode=='hotspot')?'<a class="addr" href="http://'+s.ip+'/">'+s.ip+'</a>':
      '<a class="addr" href="http://'+s.host+'.local/">'+s.host+'.local</a><a class="addr" href="http://'+s.ip+'/">'+s.ip+'</a>',
    bar:s=>E(s.ip)});
  def('uptime',{label:'Running for',chip:'Up',src:[ST,FW],html:s=>upFor(s.uptime)});
  def('ver',{label:'Running',chip:'Firmware',src:FW,html:f=>E(fwv(f.version))});
  def('built',{label:'Built',src:FW,html:f=>{ const b=String(f.built||''), i=b.lastIndexOf(' '); return i>0?L(E(b.slice(0,i)))+L(E(b.slice(i+1))):L(E(b)); }});
  def('chip',{label:'Board',src:FW,html:f=>L(E(f.chip))});
  def('state',{label:'State',chip:'Firmware state',src:FW,html:f=>f.pendingVerify?
    '<span class="badge warn" title="The new firmware is checking it runs properly; if it doesn\'t, the previous version comes back">Confirming…</span>':'<span class="badge ok">Confirmed</span>'});
  def('heap',{label:'Free memory',src:FW,html:f=>f.heap?L(kb(f.heap.free)+',')+L('low '+kb(f.heap.min)):'—',
    bar:f=>f.heap?kb(f.heap.free)+', low '+kb(f.heap.min):'—'});

  const PIN='<svg viewBox="0 0 24 24" width="16" height="16" fill="currentColor"><path d="M16 9V4h1a1 1 0 0 0 0-2H7a1 1 0 0 0 0 2h1v5c0 1.66-1.34 3-3 3v2h5.97v7l1 1 1-1v-7H19v-2c-1.66 0-3-1.34-3-3Z"/></svg>';
  function pins(){
    try{
      let p=JSON.parse(localStorage.getItem('pinTiles')||'null');
      if(!Array.isArray(p)){ p=localStorage.getItem('pinNet')=='1'?['mode','addr','uptime','ver']:[]; localStorage.setItem('pinTiles',JSON.stringify(p)); localStorage.removeItem('pinNet'); }
      return p;
    }catch(e){ return []; }
  }
  function setPins(p){ try{ localStorage.setItem('pinTiles',JSON.stringify(p)); }catch(e){} marks(); render(); }
  function toggle(k){ const p=pins(), i=p.indexOf(k); if(i<0) p.push(k); else p.splice(i,1); setPins(p); }
  function marks(){
    const p=pins();
    document.querySelectorAll('.status-item[data-tile].tb').forEach(t=>{
      const on=p.includes(t.dataset.tile);
      t.classList.toggle('pinned',on);
      t.title=on?'Tap to unpin from the top':'Tap to pin to the top of every page'; t.setAttribute('aria-pressed',on);
    });
  }
  function build(){
    document.querySelectorAll('.status-item[data-tile]:not(.tb)').forEach(t=>{
      const d=D[t.dataset.tile]; if(!d) return;
      t.classList.add('tb');
      t.innerHTML='<span>'+d.label+'<span class="tpin">'+PIN+'</span></span><span class="tv">…</span>';
      t.tabIndex=0; t.setAttribute('role','button');
      // anywhere on the tile pins or unpins it (links in it still open)
      t.onclick=e=>{ if(!e.target.closest('a')) toggle(t.dataset.tile); };
      t.onkeydown=e=>{ if(e.key=='Enter'||e.key==' '){ e.preventDefault(); toggle(t.dataset.tile); } };
    });
    marks();
  }
  // The newest data among a tile's sources.
  function latest(d){ let c=null; srcs(d).forEach(s=>{ if(cache[s]&&(!c||cache[s].t>c.t)) c=cache[s]; }); return c; }
  function fill(src,data){
    cache[src]={t:Date.now(),d:data};
    build();
    document.querySelectorAll('.status-item[data-tile].tb').forEach(t=>{
      const d=D[t.dataset.tile];
      if(d&&srcs(d).includes(src)){ try{ const v=t.querySelector('.tv'), h=d.html(data); if(v.innerHTML!=h){ v.innerHTML=h; fit(t); } }catch(e){} }
    });
    render();
  }
  // A line that doesn't fit its tile gets smaller, down to 80%; if it still doesn't
  // fit, the tile takes two columns. Text never breaks inside a line.
  function fit(t){
    t.classList.remove('wide');
    const lines=t.querySelectorAll('.tv .tl, .tv a.addr');
    lines.forEach(l=>l.style.fontSize='');
    const avail=t.clientWidth-24;            // the tile's padding
    let wide=false;
    lines.forEach(l=>{ const w=l.scrollWidth; if(w>avail){ const k=avail/w; if(k<0.8) wide=true; else l.style.fontSize=(Math.floor(k*100)/100)+'em'; } });
    if(wide){ t.classList.add('wide'); lines.forEach(l=>l.style.fontSize=''); }
  }
  let rt; window.addEventListener('resize',()=>{ clearTimeout(rt); rt=setTimeout(()=>document.querySelectorAll('.status-item[data-tile].tb').forEach(fit),150); });
  // ---- the pinned strip (nav.js gives it its element) ----
  let bar=null, timer=null, lost=false, fails=0;
  function render(){
    if(!bar) return;
    const order=Object.keys(D), p=pins().filter(k=>D[k]).sort((a,b)=>order.indexOf(a)-order.indexOf(b));
    bar.style.display=p.length?'':'none';
    if(!p.length) return;
    bar.innerHTML=(lost?'<span class="pchip lost"><span class="dot bad"></span>No answer</span>':'')+p.map(k=>{
      const d=D[k], c=latest(d); let v='…';
      if(c){ try{ v=(d.bar||d.html)(c.d); }catch(e){ v='—'; } }
      return '<button type="button" class="pchip" data-k="'+k+'" title="'+(d.chip||d.label)+' (tap to unpin)">'+v+'</button>';
    }).join('');
    bar.querySelectorAll('.pchip[data-k]').forEach(b=>b.onclick=()=>toggle(b.dataset.k));
  }
  async function tick(){
    const need=new Set();
    // a source the page itself filled lately (its own refresh) isn't fetched again
    pins().forEach(k=>{ const d=D[k]; if(!d) return; const c=latest(d); if(!c||Date.now()-c.t>5500) need.add(srcs(d)[0]); });
    let bad=false;
    await Promise.all([...need].map(async s=>{
      try{ const r=await fetch(s,{cache:'no-store'}); if(!r.ok) throw 0; fill(s,await r.json()); }catch(e){ bad=true; }
    }));
    fails=bad?fails+1:0;               // "No answer" only after two missed rounds in a row
    const l=fails>=2; if(l!==lost){ lost=l; render(); }
  }
  function showBar(el){
    bar=el; if(timer) timer.stop(); timer=null;
    if(!el) return;
    render();
    timer=wuiEvery(()=>pins().length?tick():0,3000,3000);   // first after 3 s: the page's own requests go first
  }
  document.addEventListener('DOMContentLoaded',build);
  return {def, fill, showBar, pins};
})();

// ---- shared cards (pages.h WEBUI_CARD_*): they talk to the page's #msg box ----
const wui={
  $:id=>document.getElementById(id),
  msg(t,ok){ msg(t,ok); },
  async post(url,data){const r=await fetch(url,{method:'POST',body:new URLSearchParams(data)});return {ok:r.ok,text:await r.text()};},
  async setAdmin(){
    const $=wui.$, next=$('wuiNw').value;
    if(next.length<8){wui.msg('Use at least 8 characters.',false);return;}
    if(next!==$('wuiNw2').value){wui.msg('The new passwords don\'t match.',false);return;}
    const r=await wui.post('/api/users/admin',{current:$('wuiCur').value,next});
    wui.msg(r.ok?'Admin password changed.':r.text,r.ok);
    if(r.ok){$('wuiCur').value='';$('wuiNw').value='';$('wuiNw2').value='';}
  },
  async signOutAll(){
    if(!confirm('Sign out every device, including this one?'))return;
    await wui.post('/api/users/signoutall',{}); location.href='/login';
  },
  async loadMe(){
    try{
      const m=await (await fetch('/api/me')).json();
      if(wui.$('wuiSess')) wui.$('wuiSess').textContent=m.sessions;
    }catch(e){}
  },
  async restart(){
    if(!confirm('Restart the device now?'))return;
    const r=await wui.post('/api/restart',{}); wui.msg(r.ok?'Restarting…':r.text,r.ok);
  },
  async factoryReset(hotspot){
    const c=prompt('This erases ALL settings, including Wi-Fi and the admin password. Type RESET to confirm.');
    if(c===null)return;
    const r=await wui.post('/api/users/factoryreset',{confirm:c.trim().toUpperCase()});
    if(!r.ok){wui.msg(r.text,false);return;}
    wui.msg('Erasing and restarting. Set it up again at its address, or join the '+hotspot+'… hotspot and open http://192.168.4.1/',true);
  },
  // ---- home-screen icon card ----
  iconImg:null,
  iconInfo:null,
  showIcon(url,note){ wui.$('wuiIconShapes').querySelectorAll('img').forEach(i=>i.src=url); wui.$('wuiIconHint').textContent=note; },
  async loadIcon(){
    try{
      const i=wui.iconInfo=await (await fetch('/api/settings/icon')).json();
      if(!i.fs) wui.$('wuiIconUp').innerHTML='<p class="hint">This device has no room for a picture of its own.</p>';
      if(!i.custom&&!i.builtIn){ wui.$('wuiIconShapes').style.display='none';
        wui.$('wuiIconHint').textContent='No icon yet: phones make one from the page. Upload a picture to give it one.'; }
    }catch(e){}
  },
  pickIcon(){
    const f=wui.$('wuiIconFile').files[0]; if(!f) return;
    const img=new Image();
    img.onload=()=>{ wui.iconImg=img; wui.$('wuiIconShapes').style.display=''; wui.drawIcon(); wui.$('wuiIconSave').disabled=false; };
    img.onerror=()=>wui.msg('That file isn\'t a picture this browser can read.',false);
    img.src=URL.createObjectURL(f);
  },
  iconTo(size){
    const c=document.createElement('canvas'); c.width=c.height=size;
    const g=c.getContext('2d'), im=wui.iconImg;
    g.fillStyle=wui.$('wuiIconBg').value; g.fillRect(0,0,size,size);
    const s=Math.min(im.width,im.height);
    g.drawImage(im,(im.width-s)/2,(im.height-s)/2,s,s,0,0,size,size);
    return c;
  },
  drawIcon(){ if(wui.iconImg) wui.showIcon(wui.iconTo(192).toDataURL(),'New icon (not saved yet), as round, squircle and rounded-square phones would cut it.'); },
  async saveIcon(){
    const fd=new FormData();
    // Android wants a large icon; JPEG keeps it small enough for the device.
    let big=null;
    for(const q of [0.92,0.85,0.75,0.6]){ big=await new Promise(res=>wui.iconTo(512).toBlob(res,'image/jpeg',q)); if(big.size<64*1024) break; }
    fd.append('icon-512',big,'icon-512.jpg');
    fd.append('icon-180',await new Promise(res=>wui.iconTo(180).toBlob(res,'image/png')),'icon-180.png');
    const r=await fetch('/api/settings/icon',{method:'POST',body:fd});
    if(!r.ok){ wui.msg(await r.text(),false); return; }
    wui.msg('Icon saved. Phones pick it up when the page is added to the home screen again.',true);
    wui.showIcon('/icon-192.png?'+Date.now(),'Saved. Phones cut it to their own shape (as above).'); wui.$('wuiIconSave').disabled=true;
  },
  async defaultIcon(){
    const r=await wui.post('/api/settings/icon/default',{});
    wui.msg(r.ok?'Back to the built-in icon.':r.text,r.ok);
    if(r.ok){ wui.showIcon('/icon-192.png?'+Date.now(),'Built-in icon.'); wui.iconImg=null; wui.loadIcon(); }
  },
  accentDefault:'#4a8fcc',
  previewAccent(){ document.documentElement.style.setProperty('--accent',wui.$('wuiAccent').value); },
  pickAccent(){ wui.$('wuiAccentHex').value=wui.$('wuiAccent').value; wui.previewAccent(); },
  typeAccent(){
    let v=wui.$('wuiAccentHex').value.trim(); if(v&&v[0]!='#') v='#'+v;
    if(/^#[0-9a-f]{6}$/i.test(v)){ wui.$('wuiAccent').value=v.toLowerCase(); wui.previewAccent(); }
  },
  async loadAccent(){ try{ const u=await (await fetch('/api/settings/ui')).json(); wui.accentDefault=u.default; wui.$('wuiAccent').value=u.accent; wui.$('wuiAccentHex').value=u.accent; wui.$('wuiAccentHex').placeholder=u.default; }catch(e){} },
  async saveAccent(){ const r=await wui.post('/api/settings/ui',{accent:wui.$('wuiAccent').value}); wui.msg(r.ok?'Accent colour saved.':r.text,r.ok); },
  resetAccent(){ wui.$('wuiAccent').value=wui.accentDefault; wui.$('wuiAccentHex').value=wui.accentDefault; wui.previewAccent(); wui.saveAccent(); },
};
/* The cards load one after another (Memory: each open request holds a send buffer),
   after the page's own data: a page that sets window.wuiPageLoad (a promise) goes first. */
document.addEventListener('DOMContentLoaded',async()=>{
  if(window.wuiPageLoad) try{ await window.wuiPageLoad; }catch(e){}
  if(wui.$('wuiSess')){ await wui.loadMe(); wuiEvery(wui.loadMe,5000); }
  if(wui.$('wuiAccent')) await wui.loadAccent();
  if(wui.$('wuiIconCard')) await wui.loadIcon();
});
)rawliteral";

const char WEBUI_NAV_JS[] PROGMEM = R"rawliteral(
// esp-webui-core tab bar. SPDX-License-Identifier: GPL-3.0-or-later
(function(){
  const TABS=)rawliteral" WEBUI_TABS R"rawliteral(;
  const here=location.pathname;
  // Browser tab: "<page> - <device name>"
  const PAGE={'/login':'Sign in','/setup':'Setup',)rawliteral" WEBUI_EXTRA_TITLES R"rawliteral(}; TABS.forEach(t=>PAGE[t[0]]=t[1]);
  const setTitle=n=>{ if(n&&PAGE[here]) document.title=PAGE[here]+' - '+n; };
  // (with a .local name, the page head already set it before the page showed)
  if(/^[0-9.]+$/.test(location.hostname)&&here!='/login'&&here!='/setup') fetch('/api/me').then(r=>r.json()).then(m=>m.role=='admin'?fetch('/api/status').then(r=>r.json()).then(s=>setTitle(s.host)):0).catch(()=>{});
  if(here=='/login'||here=='/setup') return;
  const bar=document.createElement('nav'); bar.className='tabbar'; bar.id='tabbar';
  document.body.prepend(bar);
  const esc=t=>{const d=document.createElement('div');d.textContent=t;return d.innerHTML;};
  window.navSignOut=async()=>{ try{ await fetch('/api/logout',{method:'POST'}); }catch(e){} location.href='/login'; };
  window.navPassword=()=>{ if(window.pwFromNav) pwFromNav(); else location.href='/'; };
  function draw(role,name){
    if(role=='admin'){
      bar.innerHTML='<div class="tabs">'+TABS.map(t=>`<a href="${t[0]}"${t[0]==here?' class="on"':''}>`+
        `<span class="lg">${t[1]}</span><span class="sm">${t[2]}</span></a>`).join('')+'</div>'+
        '<div class="pinline" id="pinLine" style="display:none"></div>';
      wuiTiles.showBar(document.getElementById('pinLine'));
    } else if(role=='user'){
      // Another account: one slim bar (the DMX Deck's operator bar).
      bar.innerHTML='<div class="tabs op"><span class="opname">User: <b>'+esc(name||'')+'</b></span>'+
        ()rawliteral" WEBUI_STR(WEBUI_USER_PASSWORD) R"rawliteral(?'<a href="#" onclick="navPassword();return false">Password</a>':'')+
        '<a href="#" class="on" onclick="navSignOut();return false">Sign out</a></div>';
      wuiTiles.showBar(null);
    } else { bar.innerHTML=''; bar.style.display='none'; wuiTiles.showBar(null); return; }
    bar.style.display='';
  }
  let last=null, lastName=''; try{ last=localStorage.getItem('navRole'); lastName=localStorage.getItem('navName')||''; }catch(e){}
  if(last) draw(last,lastName);
  fetch('/api/me').then(r=>r.json()).then(m=>{
    const name=m.user?m.user.name:'';
    try{ localStorage.setItem('navRole',m.role); localStorage.setItem('navName',name); }catch(e){}
    if(m.role!==last||name!==lastName) draw(m.role,name);
  }).catch(()=>{});
})();
)rawliteral";

const char WEBUI_RESTORE_JS[] PROGMEM = R"rawliteral(
// Restores a backup file by replaying it through the normal settings APIs.
// ui: {msg(text,ok), note(text), firstRun, setupPw} where setupPw() returns
// a new admin password (first run, backup without passwords) or null.
async function restoreBackup(f,ui){
  if(!f) return false;
  const msg=ui.msg, note=ui.note||(()=>{});
  const post=async(url,data)=>{const r=await fetch(url,{method:'POST',body:new URLSearchParams(data)});return {ok:r.ok,text:await r.text()};};
  let b; try{ b=JSON.parse(await f.text()); }catch(e){ msg('That file isn\'t a backup (not readable).',false); return false; }
  )rawliteral" WEBUI_RESTORE_PREP_JS R"rawliteral(
  if(b.app!==")rawliteral" APP_NAME R"rawliteral("){ msg('That file isn\'t a backup from this kind of device.',false); return false; }
  if(b.format>)rawliteral" WEBUI_BACKUP_FORMAT R"rawliteral(){ msg('That backup is from newer firmware. Update this device first, then restore.',false); return false; }
  let pw=null;
  if(ui.firstRun && !b.secrets){
    pw=ui.setupPw();
    if(pw===null){ msg('This backup has no admin password in it. Fill in a new admin password above, then press Restore again.',false); return false; }
  }
  const what='the settings'+(b.secrets?', plus Wi-Fi ('+(b.secrets.ssid||'none')+(b.secrets.ssid2?', backup '+b.secrets.ssid2:'')+'), the device name ('+b.host+') and the passwords':'');
  if(!confirm('Restore '+what+' from '+f.name+'?'+(ui.firstRun?'':' This replaces what is on the device now.'))) return false;
  try{
    if(ui.firstRun){
      note('Signing in…');
      const r=b.secrets ? await post('/api/setup/restore',{admin:b.secrets.admin})
                        : await post('/api/setup',{pw});
      if(!r.ok) throw r.text;
    }
    note('Restoring settings…');
    let r=await post('/api/settings/ui',{accent:b.accent||''}); if(!r.ok) throw r.text;
    if(b.ip){   // fixed addresses: used from the next join (nothing moves mid-restore)
      if(b.secrets) await post('/api/ip',{reset:'1'});
      for(const x of b.ip) await post('/api/ip',{ssid:x.ssid||'',eth:x.eth?'1':'0',ip:x.ip,gw:x.gw,mask:x.mask,dns:x.dns||'',check:'0',now:'0'});
    }
    await (async(b,post,note)=>{ )rawliteral" WEBUI_RESTORE_APP_JS R"rawliteral( })(b,post,note);
    if(b.secrets){
      const r=await post('/api/restore/secrets',{admin:b.secrets.admin,host:b.host,ssid:b.secrets.ssid,pass:b.secrets.pass,ssid2:b.secrets.ssid2||'',pass2:b.secrets.pass2||''});
      if(!r.ok) throw r.text;
    }
    note('');
    msg('Restored from '+f.name+'.'+(b.secrets&&b.secrets.ssid?' If the device isn\'t on Ethernet it joins "'+b.secrets.ssid+'"; find it at http://'+b.host+'.local/ (sign in with the backup\'s admin password).':''),true);
    return true;
  }catch(e){ note(''); msg('Restore stopped: '+e,false); return false; }
}
)rawliteral";
