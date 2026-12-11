'use strict';
let manualHolding=false;
const $ = id => document.getElementById(id);
const icons = {
 wifi:'<path d="M2 8a16 16 0 0 1 20 0M5 12a11 11 0 0 1 14 0M8 16a6 6 0 0 1 8 0"/><circle cx="12" cy="20" r=".5"/>',
 settings:'<path d="M12 3v3m0 12v3M3 12h3m12 0h3M5.6 5.6l2.1 2.1m8.6 8.6 2.1 2.1m0-12.8-2.1 2.1m-8.6 8.6-2.1 2.1"/><circle cx="12" cy="12" r="5"/>',
 robot:'<circle cx="12" cy="13" r="9"/><circle cx="12" cy="9" r="3"/><path d="M8 17h8"/>',
 home:'<path d="m3 10 9-7 9 7v10H3Z"/><path d="M9 20v-7h6v7"/>',
 calendar:'<rect x="3" y="5" width="18" height="16" rx="2"/><path d="M7 3v4m10-4v4M3 11h18m-14 4h2m4 0h2m-8 3h2"/>',
 activity:'<path d="M3 12h4l3-8 4 16 3-8h4"/>', battery:'<rect x="2" y="7" width="17" height="10" rx="2"/><path d="M22 10v4M6 10v4m4-4v4"/>',
 area:'<path d="M9 3H3v6m12-6h6v6M3 15v6h6m12-6v6h-6M8 8h8v8H8Z"/>',
 clock:'<circle cx="12" cy="12" r="9"/><path d="M12 6v6l4 2"/>',
 key:'<circle cx="8" cy="9" r="5"/><path d="m12 13 8 8m-4-4 3-3m-1 5 3-3"/>',
 shield:'<path d="M12 3 4 6v6c0 5 8 9 8 9s8-4 8-9V6Z"/><path d="m8 12 3 3 5-6"/>',
 play:'<path d="m8 4 12 8-12 8Z"/>',pause:'<path d="M8 4v16m8-16v16"/>',
 dock:'<path d="m5 11 7-6 7 6v9H5Z"/><path d="M12 9v7m-3-3 3 3 3-3"/>',
 plus:'<path d="M12 4v16M4 12h16"/>',ban:'<rect x="4" y="4" width="16" height="16" rx="3"/><path d="m5 19 14-14"/>',
 hand:'<path d="M8 13V6a2 2 0 0 1 4 0v6-8a2 2 0 0 1 4 0v8-6a2 2 0 0 1 4 0v9c0 4-3 7-7 7-3 0-4-1-6-3l-4-5a2 2 0 0 1 3-2l2 2"/>',
 expand:'<path d="M8 3H3v5m13-5h5v5M3 16v5h5m13-5v5h-5"/>',
 bolt:'<path d="m13 2-8 12h6l-1 8 9-13h-6Z"/>',
 info:'<circle cx="12" cy="12" r="9"/><path d="M12 11v6m0-10v.1"/>',
 edit:'<path d="m4 16 12-12 4 4L8 20H4Zm10-10 4 4"/>',
 trash:'<path d="M3 6h18M9 6V3h6v3M6 6l1 15h10l1-15M10 10v7m4-7v7"/>',
 check:'<path d="m5 12 4 4L19 6"/>'
};
const icon = name => `<svg viewBox="0 0 24 24" aria-hidden="true">${icons[name] || icons.info}</svg>`;
document.querySelectorAll('[data-icon]').forEach(el => el.innerHTML = icon(el.dataset.icon));
const app = { connected:false, page:'control', status:null, map:null, schedules:[], events:[], tool:'pan', selection:null,
  editingId:null, days:new Set([1,2,3,4,5]), busy:false, apiBusy:false, key:sessionStorage.getItem('zigma-key') || '',
  view:{zoom:1, panX:0, panY:0}, drag:null, lastEvents:0, activeArea:null, editingZone:null, zoneBase:null, pendingZones:null, areaQueue:[] };
try {const saved=JSON.parse(sessionStorage.getItem('zigma-area'));if(saved&&saved.rect&&!saved.rects)saved.rects=[saved.rect];if(saved&&Array.isArray(saved.rects)&&saved.rects.length&&saved.context&&Number.isFinite(saved.at))app.activeArea=saved;}catch{}
const dayNames = ['So','Mo','Di','Mi','Do','Fr','Sa'];
const dayFull = ['Sonntag','Montag','Dienstag','Mittwoch','Donnerstag','Freitag','Samstag'];
let robotTimezone='Europe/Madrid';
let dateFormat = new Intl.DateTimeFormat('de-DE',{timeZone:'Europe/Madrid',weekday:'short',day:'numeric',month:'short',hour:'2-digit',minute:'2-digit'});
let timeFormat = new Intl.DateTimeFormat('de-DE',{timeZone:'Europe/Madrid',hour:'2-digit',minute:'2-digit'});
const states = {charging:['Auf der Station','Bereit für die nächste Reinigung'],PileCharging:['Auf der Station','Lädt für die nächste Reinigung'],
  cleaning:['Reinigt','Reinigung läuft'],AutoClean:['Reinigt','Reinigung läuft'],PlanningRect:['Reinigt einen Bereich','Reinigung des ausgewählten Bereichs läuft'],
  paused:['Pausiert','Fortsetzen, wenn bereit'],Pause:['Pausiert','Fortsetzen, wenn bereit'],returning:['Fährt zur Station','Sucht die Ladestation'],BackCharging:['Fährt zur Station','Sucht die Ladestation'],
  idle:['Bereit','Bereit zum Start'],Standby:['Standby','Wartet auf einen Befehl'],unknown:['Unbestätigter Zustand','Wartet auf aktuelle Roboter-Daten']};
function toast(message) { $('toast').textContent=message; $('toast').classList.remove('hidden'); clearTimeout(toast.timer); toast.timer=setTimeout(()=>$('toast').classList.add('hidden'),4200); }
const laserView={frame:null,received:0,error:'',timer:null,busy:false,generation:0,mode:'fixed',overlay:true,disconnected:false};
function laserVisible(){return !manualHolding&&app.page==='control'&&app.mapView==='laser'&&!document.hidden&&Boolean(app.key);}
function laserState(frame,elapsed=0){
 if(!frame?.available||!Array.isArray(frame.ranges_mm)||frame.ranges_mm.length!==360||!frame.ranges_mm.every(v=>Number.isInteger(v)&&v>=0&&v<=100000)||!Number.isFinite(frame.read_age_ms)||frame.read_age_ms<0||elapsed<0||frame.read_age_ms+elapsed>3000)return 'unavailable';
 return Number.isFinite(frame.change_age_ms)&&frame.change_age_ms>=0&&frame.change_age_ms+elapsed<=3000?'changing':'cached';
}
// Fixed axes follow the house map. Robot axes rotate the entire scene so
// the same physical forward vector points up; no sensor calibration changes.
function laserHeading(heading){return heading;}
function laserViewRotation(heading,mode){return mode==='fixed'?0:-heading-Math.PI/2;}
function laserProjection(index,heading,mode){
 const a=index*Math.PI/180+(mode==='fixed'&&Number.isFinite(heading)?heading:-Math.PI/2);
 return {x:Math.cos(a),y:Math.sin(a)};
}
function laserArrowRotation(heading,mode){return mode==='fixed'?heading+Math.PI/2:0;}
function laserOverlayReady(map,pose,status){
 return Boolean(map?.available&&pose&&status?.working_status!=='Relocation'&&!status?.map_reset_pending&&!map.reset_pending&&
  String(map.map_id)===String(pose.map_id)&&map.map_id!=null&&map.width===pose.width&&map.height===pose.height&&
  Array.isArray(map.map_origin)&&Array.isArray(pose.map_origin)&&map.map_origin.length===2&&pose.map_origin.length===2&&map.map_origin.every((v,i)=>Number.isFinite(v)&&v===pose.map_origin[i])&&
  Number.isFinite(pose.x)&&Number.isFinite(pose.y)&&Number.isFinite(pose.heading)&&Number.isFinite(pose.resolution_m)&&pose.resolution_m>=.001&&pose.resolution_m<=1&&
  Array.isArray(map.cells)&&map.cells.length===map.width*map.height);
}
function drawLaserOverlay(ctx,map,pose,mode,cx,cy,scale){
 if(laserView.mapCells!==map.cells){
  const raster=document.createElement('canvas');raster.width=map.width;raster.height=map.height;
  const paint=raster.getContext('2d'),palette=['#fafaf5','#78916b','#bc995f',null];
  map.cells.forEach((v,i)=>{if(palette[v]){paint.fillStyle=palette[v];paint.fillRect(i%map.width,Math.floor(i/map.width),1,1);}});
  laserView.mapCells=map.cells;laserView.mapRaster=raster;
 }
 ctx.save();ctx.translate(cx,cy);ctx.rotate(laserViewRotation(pose.heading,mode));ctx.globalAlpha=.38;ctx.imageSmoothingEnabled=false;
 const cellScale=pose.resolution_m*scale;
 ctx.drawImage(laserView.mapRaster,-pose.x*cellScale,-pose.y*cellScale,map.width*cellScale,map.height*cellScale);
 if(map.dock){ctx.globalAlpha=.8;ctx.fillStyle='#477950';ctx.fillRect((map.dock.x-pose.x)*cellScale-5,(map.dock.y-pose.y)*cellScale-4,10,8);}
 ctx.restore();
}
function laserAccept(frame,now){
 if(laserState(frame)==='unavailable'){laserView.disconnected=true;return;}
 laserView.frame=frame;laserView.received=now;laserView.disconnected=false;laserView.error='';
}
function laserSchedule(){
 clearTimeout(laserView.timer);clearInterval(laserView.watchdog);laserView.generation++;laserView.error='';if(!app.key)laserView.frame=null;
 if(laserVisible()){laserView.watchdog=setInterval(()=>{drawMap();},500);laserPoll();}
}
async function laserPoll(){
 if(!laserVisible())return;
 if(laserView.busy){laserView.timer=setTimeout(laserPoll,200);return;}
 const generation=laserView.generation,started=performance.now();laserView.busy=true;
 try{const frame=await api('/api/laser');if(generation!==laserView.generation||!laserVisible())return;laserAccept(frame,performance.now());}
 catch(error){if(generation===laserView.generation){laserView.disconnected=true;laserView.error=error.message;}}
 finally{laserView.busy=false;if(generation===laserView.generation&&laserVisible()){drawMap();laserView.timer=setTimeout(laserPoll,laserView.error?2000:Math.max(100,1000-(performance.now()-started)));}}
}
function drawLaser(ctx,bounds){
 const frame=laserView.frame,elapsed=performance.now()-laserView.received;
 const state=laserState(frame,elapsed);
 const pose=frame?.navigation_pose,heading=pose?.heading;
 const fixed=laserView.mode==='fixed'&&Number.isFinite(heading);
 const overlay=laserView.overlay&&laserOverlayReady(app.map,pose,app.status);
 $('map-description').textContent=overlay?'Laser + vereinfachte Karte · Ausrichtungsvorschau':'Laser-Messwerte';$('position-legend').textContent='Roboter · Pfeil zeigt nach vorn';
 $('map-source').textContent=state==='unavailable'?(frame?'OFFLINE':'KEINE DATEN'):state==='changing'?'AKTUALISIERT':'BEHALTEN';
 $('map-empty').classList.add('hidden');
 $('laser-rotate').textContent=laserView.mode==='fixed'?'Fester Rahmen':'Roboterrahmen';
 $('laser-rotate').setAttribute('aria-pressed',String(laserView.mode==='fixed'));
 $('laser-rotate').title='Zwischen festen Kartenachsen und Roboter-Ausrichtung wechseln';
 $('laser-overlay').textContent=laserView.overlay?'Kartenüberlagerung: an':'Kartenüberlagerung: aus';
 $('laser-overlay').setAttribute('aria-pressed',String(laserView.overlay));
 $('map-freshness').textContent=(state==='unavailable'?(frame?'Offline · Scan älter als 3 s':'Noch kein Scan empfangen'):state==='changing'?'Messwerte ändern sich':'Letzter Scan · keine aktuellen Änderungen')+(laserView.mode==='fixed'&&!fixed?' · Ausrichtung unbekannt: Roboterrahmen':fixed?' · feste Kartenachsen':' · Roboter nach oben ausgerichtet')+(laserView.overlay&&!overlay?' · Kartenüberlagerung nicht verfügbar':'');
 $('map-instruction').textContent='Ziehen zum Erkunden · Scrollen zum Zoomen';
 const scale=Math.min(bounds.width,bounds.height)/10*app.view.zoom,cx=bounds.width/2+app.view.panX,cy=bounds.height/2+app.view.panY;
 if(overlay)drawLaserOverlay(ctx,app.map,pose,fixed?'fixed':'robot',cx,cy,scale);
 ctx.strokeStyle='#b8c3af66';ctx.lineWidth=1;ctx.font='11px sans-serif';ctx.fillStyle='#536351';
 for(let r=1;r<=10;r++){ctx.beginPath();ctx.arc(cx,cy,r*scale,0,Math.PI*2);ctx.stroke();ctx.fillText(r+' m',cx+4,cy-r*scale-3);}
 if(frame){ctx.fillStyle=state==='changing'?'#127c81':'#888888';frame.ranges_mm.forEach((mm,i)=>{if(!mm)return;const p=laserProjection(i,heading,fixed?'fixed':'robot');ctx.beginPath();ctx.arc(cx+mm/1000*p.x*scale,cy+mm/1000*p.y*scale,2.2,0,Math.PI*2);ctx.fill();});}
 ctx.save();ctx.translate(cx,cy);ctx.rotate(laserArrowRotation(heading,fixed?'fixed':'robot'));
 ctx.fillStyle=state==='changing'?'#df8e25':'#888888';ctx.beginPath();ctx.moveTo(0,-10);ctx.lineTo(5.5,5.5);ctx.lineTo(0,3);ctx.lineTo(-5.5,5.5);ctx.closePath();ctx.fill();ctx.restore();
}

async function api(url, options={}) {
  const headers={'Content-Type':'application/json','X-Zigma-Request':'1',...options.headers};
  if(app.key) headers.Authorization=`Bearer ${app.key}`;
  if(url==='/api/map'&&app.mapTag)headers['If-None-Match']=app.mapTag;
  const controller=new AbortController();const timer=setTimeout(()=>controller.abort(),options.timeoutMs||6500);
  let response;try { response=await fetch(url,{...options,headers,signal:controller.signal}); } finally { clearTimeout(timer); }
  if(response.status===304&&url==='/api/map'&&app.map)return app.map;
  const value=await response.json();
  if(response.ok&&url==='/api/map')app.mapTag=response.headers.get('ETag');
  if(!response.ok) { if(response.status===401 && !$('access-dialog').open) $('access-dialog').showModal(); throw new Error(value.error || 'Die Anfrage konnte nicht abgeschlossen werden'); }
  return value;
}
function changePage(page) {
 if(page!=='control')manualPad.release();
 app.page=page;laserSchedule();document.querySelectorAll('.page').forEach(el=>el.classList.toggle('hidden',el.id!==`page-${page}`));
 document.querySelectorAll('.nav-item').forEach(el=>{const active=el.dataset.page===page;el.classList.toggle('active',active);el.setAttribute('aria-current',active?'page':'false');});
 if(page==='control') requestAnimationFrame(drawMap);
 if(page==='maps') loadSavedMaps().catch(showError);
 if(page==='schedules') loadSchedules().catch(showError);
 if(page==='activity') loadEvents().catch(showError);
 if(page==='settings') loadSettings().catch(showError);
 if(page==='about') loadSoftware().catch(showError);
 window.scrollTo({top:0,behavior:'smooth'});
}
function showError(error) { toast(error.name==='AbortError'?'Die Verbindung dauert zu lange. Es wurde kein Befehl wiederholt.':error.message); }
function appName(){return app.status?.firmware_brand==='puron'?'PURON-FREE':'Zigma Free';}
function renderBrand(){
 const puron=app.status?.firmware_brand==='puron',name=appName();
 $('brand-name').textContent=puron?'PURON':'Zigma';
 document.querySelector('.brand').setAttribute('aria-label',`${name}, home`);
 document.querySelectorAll('[data-app-name]').forEach(el=>{el.textContent=name;});
 document.querySelectorAll('.robot-wordmark').forEach(el=>{el.textContent=puron?'PURON':'ZIGMA';});
 document.title=`${name} - ${app.status.robot}`;
}
function renderStatus() {
 manualPad.update();
 const s=app.status;if(!s)return;
 if(s.map_reset_pending){if(app.activeArea){app.activeArea=null;saveArea();}app.selection=null;app.areaQueue=[];app.pendingZones=null;app.mapTag=null;app.map={available:false,reset_pending:true,warning:s.map_restore?'Master-Wiederherstellung ausstehend. Warte auf native Bestätigung und eine neue Karte.':'Löschauftrag erfasst. Warte auf eine neue Roboter-Karte.'};if(app.tool!=='pan')setTool('pan');}
 const area=nextAreaState(app.activeArea,s);if(area!==app.activeArea){app.activeArea=area;saveArea();drawMap();}
 if(s.timezone&&s.timezone!==robotTimezone){robotTimezone=s.timezone;dateFormat=new Intl.DateTimeFormat('de-DE',{timeZone:robotTimezone,weekday:'short',day:'numeric',month:'short',hour:'2-digit',minute:'2-digit'});timeFormat=new Intl.DateTimeFormat('de-DE',{timeZone:robotTimezone,hour:'2-digit',minute:'2-digit'});}
 if($('settings-current-time'))$('settings-current-time').textContent=`${dateFormat.format(new Date(s.server_time*1000))} · ${robotTimezone}`;
 const feedback=s.command_feedback;
 const outcomes={running_reported:'Bereichsreinigung nach dem Senden gemeldet.',completion_reported:'Roboter meldete Abschluss, nachdem die Bereichsreinigung begonnen hatte.',ended_unconfirmed:'Bereichsaktivität beendet; Abschluss nicht bestätigt.',arrival_observed:'Aktuelle Position am Ziel beobachtet.',target_cache_observed:'Zwischengespeicherte Position nahe dem Ziel. Physische Ankunft nicht bestätigt.',unconfirmed_timeout:'Keine bestätigende Meldung. Der Befehl wurde nicht wiederholt.',interrupted:'Roboter neu gestartet oder Zeitablauf geändert. Abschluss unbestätigt.',error_reported:'Roboter meldete nach dem Senden einen Fehler.'};
 if(feedback&&['goto','area_clean'].includes(feedback.action)&&outcomes[feedback.phase]&&(!app.pending||feedback.dispatched_at>=app.pending.at)){if(app.lastSpatialFeedback!==JSON.stringify(feedback)){app.lastSpatialFeedback=JSON.stringify(feedback);$('command-result').textContent=outcomes[feedback.phase];}if(feedback.phase!=='running_reported')app.pending=null;}
 const expected={area_clean:['PlanningRect'],clean:['AutoClean','PlanningRect','cleaning'],resume:['AutoClean','PlanningRect','cleaning'],pause:['Pause','paused','Standby','idle'],dock:['BackCharging','PileCharging','returning','charging']};
 if(app.pending&&s.command_feedback?.action===app.pending.action&&s.command_feedback?.dispatched_at>=app.pending.at&&s.command_feedback?.phase==='expected_state_reported'){$('command-result').textContent='Roboter meldete nach dem Senden den gewünschten Zustand.';app.pending=null;}
 if(app.pending&&s.command_feedback?.action===app.pending.action&&s.command_feedback?.dispatched_at>=app.pending.at&&s.command_feedback?.phase==='error_reported'){$('command-result').textContent='Roboter meldete nach dem Senden einen Fehler. Status prüfen.';app.pending=null;}
 if(app.pending&&s.server_time-app.pending.at>30&&!(s.command_feedback?.action===app.pending.action&&s.command_feedback?.phase==='running_reported')){$('command-result').textContent='Noch keine bestätigende Meldung. Der Befehl wurde nicht wiederholt.';app.pending=null;}
 if(app.pending&&s.command_feedback?.action!==app.pending.action&&s.fresh&&s.observed_at>=app.pending.at&&expected[app.pending.action]?.includes(s.working_status)){$('command-result').textContent=`Neue Roboter-Meldung: ${(states[s.working_status]||[s.working_status])[0]}`;app.pending=null;}
 const entry=states[s.working_status] || [s.working_status,'Vom Roboter gemeldeter Zustand'];
 renderBrand();
 $('robot-name').textContent=s.robot;$('breadcrumb-name').textContent=s.robot;
 $('summary-state').textContent=s.fresh?entry[0]:'Veraltete Daten';$('robot-state-label').textContent=s.fresh?entry[0]:'';
 $('robot-state-detail').textContent=s.fresh?entry[1]:'Zustand ist veraltet. Manuelle Befehle bleiben bei bestehender Verbindung verfügbar.';
 if(Number.isInteger(s.vendor_state_code)) $('robot-state-detail').textContent=s.fresh?entry[1]:s.observed_at>0?`Letzte Meldung: ${entry[0]} · ${dateFormat.format(new Date(s.observed_at*1000))}`:'Keine zeitgestempelte Roboter-Meldung verfügbar';
 if(s.telemetry_state==='cached'){ $('robot-state-label').textContent=`${entry[0]} · zwischengespeichert`; $('summary-state').textContent='Zwischengespeicherter Roboterzustand'; $('robot-state-detail').textContent=s.local_link_active?'Roboter-Cache erfolgreich gelesen · lokale Verbindung aktiv':'Roboter-Cache erfolgreich gelesen · lokale Verbindungsaktivität unbestätigt'; }
 if(s.telemetry_state==='missing')$('robot-state-detail').textContent='Keine zeitgestempelte Roboter-Meldung verfügbar';
 if(s.status_report_recent)$('robot-state-detail').textContent=`Lokale Statusmeldung vor ${s.status_report_age_s}s empfangen · Messzeitpunkt unbekannt`;
 if(s.telemetry_state==='clock_mismatch')$('robot-state-detail').textContent='Zeitstempel der Roboter-Meldung liegt in der Zukunft; Zustand unbestätigt';
 $('battery').replaceChildren(document.createTextNode(Number.isFinite(s.battery_level)?String(s.battery_level):'—'),unit('%'));
 const wifi=s.wifi;const wifiAvailable=wifi?.available&&Number.isFinite(wifi.signal_dbm);
 $('wifi-signal').replaceChildren(document.createTextNode(wifiAvailable?String(wifi.signal_dbm):'—'),unit('dBm'));
 $('wifi-signal').title=wifiAvailable?'Aktuelles WLAN-Signal · näher an 0 ist stärker':'WLAN-Signal nicht verfügbar';
 $('battery').title=s.fresh?'Aktuelle Roboter-Meldung':'Zuletzt gemeldeter Akkustand; aktueller Wert unbestätigt';
 $('clean-area').title=$('clean-time').title=s.statistics_available===false?`Statistik-Einheiten ungeprüft · Rohfläche: ${s.vendor_clean_area_raw??'—'} · Rohzeit: ${s.vendor_clean_time_raw??'—'}`:s.fresh?'Aktuelle Roboter-Meldung':'Zuletzt gemeldete Statistik';
 $('battery-fill').style.height=`${Math.max(0,Math.min(100,s.battery_level || 0))}%`;
 $('clean-area').replaceChildren(document.createTextNode(Number.isFinite(s.clean_area_m2)?(s.clean_area_m2*(s.area_unit==='ft2'?10.7639104167:1)).toLocaleString('de-DE',{maximumFractionDigits:1}):'—'),unit(s.area_unit==='ft2'?'ft²':'m²'));
 $('clean-time').replaceChildren(document.createTextNode(Number.isFinite(s.clean_time_s)?String(Math.floor(s.clean_time_s/60)):'—'),unit('min'));
 const demo=s.mode==='demo';$('mode-badge').textContent=demo?'LOKALE SIMULATION':'LOKALER AGENT';
 $('footer-note').textContent=demo?'Prototyp · simulierte Steuerung und Daten':'Lokale Steuerung · Zustand nach dem Senden prüfen';
 $('local-note-text').textContent=demo?'Demo mit simulierten Daten. Kein Roboter verbunden.':s.fresh?'Lokale Steuerung.':'Zuletzt gemeldeter Zustand.';
 $('connection-label').textContent=demo?'Prototyp verbunden':'Agent verbunden';
 $('clock').textContent=timeFormat.format(new Date(s.server_time*1000));
 document.querySelector('.schedule-banner strong').textContent=`Roboter-Ortszeit · ${robotTimezone}`;document.querySelector('.schedule-time-row strong').textContent=robotTimezone;
 const paused=['paused','Pause'].includes(s.working_status),cleaning=['cleaning','AutoClean','PlanningRect'].includes(s.working_status),docked=['charging','PileCharging'].includes(s.working_status);
 const mopping=s.accessory==='water_tank';
 renderMoppingOptions(s);
 $('accessory-badge').dataset.accessory=s.accessory||'unknown';
 $('accessory-badge').textContent=mopping?'Wassertank · Wischen':s.accessory==='dustbin'?'Staubbehälter · Saugen':'Zubehör unbekannt';
 $('accessory-badge').title=mopping?`Wassertank erkannt${s.water?.name&&s.water.name!=='unknown'?` · Wasserfluss ${s.water.name}`:''}`:s.accessory==='dustbin'?'Staubbehälter erkannt':'Der Roboter hat noch kein Zubehör gemeldet';
 $('clean-fan-field').classList.toggle('hidden',mopping);$('clean-water-field').classList.toggle('hidden',!mopping);
 if(mopping&&[1,2,3].includes(s.water?.level)&&s.water.level!==app.reportedWater){app.reportedWater=s.water.level;$('clean-water-level').value=String(s.water.level);}
 $('primary-command-label').textContent=paused?(mopping?'Wischen fortsetzen':'Reinigung fortsetzen'):mopping?'Wischen starten':s.accessory==='dustbin'?'Saugen starten':'Reinigung starten';
 $('clean-fan-power').disabled=app.busy||!app.connected||!s.capabilities.basic_control;
 $('clean-water-level').disabled=$('accessory-recheck').disabled=app.busy||!app.connected||!s.capabilities.basic_control;
 $('primary-command').disabled=app.busy || !app.connected || !s.capabilities.basic_control;
 $('pause-command').disabled=app.busy || !app.connected || !s.capabilities.basic_control;
 $('dock-command').disabled=app.busy || !app.connected || !s.capabilities.basic_control;
 document.querySelector('[data-tool="goto"]').disabled=!gotoReady();
 document.querySelector('[data-tool="area"]').disabled=!editableMapFrame()||!app.map?.available||app.busy||Boolean(app.activeArea?.locked)||!app.connected||!s.capabilities.area_clean||!geometryIdle(s,true);
 const zoneButton=document.querySelector('[data-tool="zone"]');zoneButton.disabled=!zoneEditingReady();zoneButton.title=zoneEditingReady()?'Sperrzone erstellen':!app.connected?'Zuerst mit dem Roboter verbinden':!s.capabilities.map_edit?'Seite neu laden, um den Zonen-Editor zu laden':!(s.fresh||(s.cache_available&&s.local_link_active))?'Warte auf aktuellen Roboterstatus und lokale Kommunikation':app.activeArea?.locked?'Warte auf das Ende der Bereichsreinigung':app.pendingZones?'Warte auf Bestätigung der vorherigen Zonen-Änderung':'Zonenbearbeitung erfordert einen freien Roboter ohne Fehler';
}
// Only reported water-tank detection exposes these controls. Hiding them does
// not change the robot's stored options, including DND outside a mopping run.
function renderMoppingOptions(s){
 const mopping=s.accessory==='water_tank';
 $('mopping-options').classList.toggle('hidden',!mopping);
 for(const [key,id,label] of [['y_mop','clean-y-mop','y-mop-state'],['dnd','clean-dnd','dnd-state']]){
  const input=$(id),known=typeof s[key]==='boolean';
  input.checked=s[key]===true;input.indeterminate=!known;
  input.disabled=!mopping||app.busy||!app.connected||!s.options_editable;
  $(label).textContent=known?`Zuletzt gemeldet: ${s[key]?'an':'aus'}`:'Status nicht verfügbar';
 }
}
async function sendMoppingOption(key,value){
 if(app.busy||!app.connected||app.status?.accessory!=='water_tank'||!['y_mop','dnd'].includes(key))return;
 app.busy=true;renderStatus();
 const result=$('mopping-options-result');result.textContent='Sende…';
 try{
  const reply=await api('/api/commands',{method:'POST',body:JSON.stringify({action:'setoption',[key]:value})});
  result.textContent='Gesendet. Warte auf Roboter-Rückmeldung.';
  let confirmed=false;
  for(let i=0;i<5;i++){
   if(i)await new Promise(resolve=>setTimeout(resolve,1300));
   const actual=await api('/api/status');app.status=actual;renderStatus();
   if(actual[key]===value&&(reply.result==='simulated'||actual.options_read_at>=reply.dispatched_at)){confirmed=true;break;}
  }
  result.textContent=confirmed?(reply.result==='simulated'?'In der Demo aktualisiert.':'Roboter meldet die gewünschte Einstellung.'):'Gesendet, aber nicht bestätigt. Roboter vor erneutem Versuch prüfen.';
 }catch(error){result.textContent=error.message+' Gemeldeten Zustand vor erneutem Versuch prüfen.';}
 finally{app.busy=false;renderStatus();}
}
function sTime(){return app.status?.server_time || Math.floor(Date.now()/1000);}
function unit(text) { const el=document.createElement('small');el.textContent=text;return el; }
async function sendCommand(action,extra={}) {
 if(app.busy)return;app.busy=true;renderStatus();
 let dispatched=false;
 try { const result=await api('/api/commands',{method:'POST',body:JSON.stringify({action,...extra}),timeoutMs:['dock','goto'].includes(action)?25000:6500});
  dispatched=true;
  if(!['setfan','setwater'].includes(action))app.pending=result.result==='simulated'||['set_forbidden'].includes(action)?null:{action,at:result.dispatched_at || sTime()};
  if(action==='area_clean'){app.areaQueue=[];app.activeArea={rects:extra.rects.map(r=>({...r})),context:extra.map_context,at:result.dispatched_at||sTime(),started:result.result==='simulated',locked:true};saveArea();setTool('pan');}
  const message=result.result==='simulated'?'Erledigt · simulierte Aktion':action==='setfan'?'Saugleistung gesendet. Reinigungsmodus unverändert.':action==='setwater'?(extra.recheck?'Wasserfluss gesendet. Der Roboter meldet das montierte Zubehör in Kürze.':'Wasserfluss gesendet. Reinigungsmodus unverändert.'):action==='goto'?'Ziel gesendet. Ankunft nicht bestätigt.':'Befehl gesendet. Warte auf Roboter-Rückmeldung.';
  $('command-result').textContent=message;$('command-result').classList.remove('hidden');toast(message);
  await refresh();await loadEvents();return true;
 } catch(error) {
  // Dispatch failure (including an uncertain timeout): show the last reported flow.
  // A later telemetry update can still confirm a command that reached the robot.
  if(action==='setwater'&&!dispatched&&[1,2,3].includes(app.reportedWater))$('clean-water-level').value=String(app.reportedWater);
  $('command-result').textContent=error.message;$('command-result').classList.remove('hidden');showError(error);return false;
 } finally { app.busy=false;renderStatus(); }
}
async function refresh() {
 if(manualHolding||app.apiBusy)return;app.apiBusy=true;
 try { const previousDisplay=displayedMap();const previous=app.map;const previousPose=app.status?.navigation_pose;const status=await api('/api/status');if(manualHolding)return;const map=app.page==='control'&&(app.mapView!=='laser'||laserView.overlay)?await api('/api/map'):app.map;if(manualHolding)return;app.status=status;app.map=map;app.connected=true;if(app.mapView==='detailed')await loadDetailedMap();const nextDisplay=displayedMap();if(previousDisplay.geometry!==nextDisplay.geometry||JSON.stringify(mapContext(previousDisplay.map))!==JSON.stringify(mapContext(nextDisplay.map)))app.view={zoom:1,panX:0,panY:0};if(displayedMap().geometry&&app.tool!=='pan')setTool('pan');
  if((app.selection||app.areaQueue.length)&&JSON.stringify(app.selectionContext)!==JSON.stringify(mapContext(map))){app.selection=null;app.areaQueue=[];app.drag=null;app.selectionContext=null;renderSelection();toast('Die Karte hat sich geändert. Bereich neu zeichnen.');}
  updateZoneFeedback();
  if(app.tool==='zone'&&app.selection&&app.zoneBase&&zoneSignature(app.zoneBase)!==zoneSignature(map?.zones||[])){setTool('pan');toast('Zonen am Roboter geändert. Neu auswählen.');}
  $('connection-error').classList.add('hidden');renderStatus();renderSelection();renderZones();if(map!==previous||displayedMap().geometry||app.mapView==='geometry'){drawMap();renderZones();}else if(map?.position_estimate||status.navigation_pose||previousPose){drawMap();}
 } catch(error) { app.connected=false;manualPad.release();$('connection-label').textContent='Getrennt';$('connection-error').textContent='Keine aktuellen Agent-Daten. Befehle werden nicht automatisch wiederholt.';$('connection-error').classList.remove('hidden');
  if(app.status) {app.status.fresh=false;renderStatus();$('connection-label').textContent='Getrennt';}
  ['primary-command','pause-command','dock-command','apply-selection'].forEach(id=>$(id).disabled=true);
  if(error.name!=='AbortError' && !error.message.includes('clave')) console.info('Agent unavailable');
 } finally {app.apiBusy=false;}
}
function eventElement(event,compact=false) {
 const row=document.createElement('div');row.className=compact?'recent-event':'activity-row';
 const badge=document.createElement('span');badge.className='event-icon';badge.innerHTML=icon(event.kind==='schedule'?'calendar':event.kind==='map'?'area':event.kind==='error'?'info':'check');
 const content=document.createElement('div'),text=document.createElement('strong'),time=document.createElement('time');text.textContent=event.message;time.dateTime=new Date(event.timestamp*1000).toISOString();time.textContent=dateFormat.format(new Date(event.timestamp*1000));content.append(text,time);row.append(badge,content);return row;
}
async function loadCleaningReports() {
 const host=$('cleaning-reports');if(!host)return;
 const data=await api('/api/sessions'),signature=JSON.stringify([data,app.status?.area_unit]);if(host.dataset.catalog===signature)return;host.dataset.catalog=signature;host.replaceChildren();
 if(!data.available)return;
 if(!data.items.length){if(data.integrity_errors||data.unassociated_records){const note=document.createElement('p');note.textContent='Einträge vorhanden, aber keiner kann zuverlässig einem Reinigungsbericht zugeordnet werden.';host.append(note);}return;}
 const title=document.createElement('h2');title.textContent='Reinigungsberichte';host.append(title);
 for(const report of [...data.items].sort((a,b)=>String(b.started).localeCompare(String(a.started)))){
  const row=document.createElement('article');row.className='activity-row cleaning-report';
  const body=document.createElement('div');body.className='report-content';const heading=document.createElement('strong'),details=document.createElement('p');
  const outcome={local_finish_reported:'Reinigung beendet · lokaler Bericht',finished_reported:'Abschluss vom Roboter gemeldet',partial_reported:'Teilweiser Reinigungsbericht',recorded_completion_unknown:'Reinigungseintrag · Abschluss unbekannt',conflicting_reports:'Widersprüchliche Reinigungseinträge'}[report.outcome]||'Reinigungseintrag';
  heading.textContent=outcome;
  const units=app.status?.area_unit==='ft2';const stats=Number.isFinite(report.clean_area_m2)&&Number.isFinite(report.clean_time_s)?`${(report.clean_area_m2*(units?10.7639104:1)).toFixed(1)} ${units?'ft²':'m²'} · ${(report.clean_time_s/60).toFixed(0)} min`:report.source==='local_report'&&report.summary?'Statistik im gespeicherten Bericht':'Statistik nicht verfügbar';
  details.textContent=`${report.started} → ${report.ended} · ${stats}${report.time_basis==='native_local_time_timezone_unknown'?' · Roboter-Ortszeit; Zeitzone unbekannt':''}`;
  body.append(heading,details);
  if(report.source==='local_report'&&report.summary){const summary=document.createElement('p');summary.textContent=report.summary;body.append(summary);}
  row.append(body);host.append(row);
  if(report.map_available){
   const button=document.createElement('button');button.className='secondary-button';button.textContent='Reinigungskarte anzeigen';body.append(button);
   button.addEventListener('click',async()=>{button.disabled=true;try{
    const map=await api(`/api/sessions/${report.id}/map`),canvas=document.createElement('canvas');canvas.width=map.width;canvas.height=map.height;canvas.className='cleaning-report-map';canvas.setAttribute('aria-label','Historische Reinigungskarte');canvas.setAttribute('role','img');
    const ctx=canvas.getContext('2d'),image=ctx.createImageData(map.width,map.height),colors=[[237,243,240],[64,79,74],[220,228,224],[255,255,255]];
    map.cells.forEach((v,i)=>{image.data.set([...colors[v],255],i*4);});ctx.putImageData(image,0,0);
    ctx.strokeStyle='#087f71';ctx.lineWidth=1.5;ctx.beginPath();(map.path||[]).forEach((p,i)=>i?ctx.lineTo(p.x,p.y):ctx.moveTo(p.x,p.y));ctx.stroke();body.append(canvas);button.remove();
   }catch(error){button.disabled=false;showError(error);}});
  }
 }
 if(data.integrity_errors||data.unassociated_records){const note=document.createElement('p');note.textContent='Einige Einträge konnten nicht zuverlässig zugeordnet werden; sie erscheinen nicht als abgeschlossene Berichte.';host.append(note);}
}
async function loadEvents() {
 if(manualHolding)return;
 const data=await api('/api/events');if(manualHolding)return;app.events=data.items;$('recent-events').replaceChildren(...data.items.slice(0,2).map(e=>eventElement(e,true)));
 $('activity-list').replaceChildren(...data.items.map(e=>eventElement(e)));app.lastEvents=Date.now();if(app.page==='activity')await loadCleaningReports();
}
function daySummary(days) {
 if(days.length===7)return 'Täglich';if([1,2,3,4,5].every(d=>days.includes(d))&&days.length===5)return 'Montag bis Freitag';
 return [1,2,3,4,5,6,0].filter(d=>days.includes(d)).map(d=>dayNames[d]).join(' · ');
}
async function loadSchedules() { const data=await api('/api/schedules');app.schedules=data.items;app.scheduleSongs=data.songs||[];renderSchedules(data); }
function scheduleActionLabel(job){return job.action==='random_song'?'Zufälliger Song':job.action==='play_song'?`Song abspielen · ${job.song}`:job.action==='custom_command'?`Eigener Befehl · ${job.command}`:job.action==='dock'?'Zur Station zurück':job.action==='reboot'?'Roboter neu starten':job.action==='restore_master'?`Master wiederherstellen · ${job.master_name||'Nicht verfügbare Kopie'}`:`Komplettreinigung · Stufe ${job.fan_power??3}`;}
function renderExternalCron(data){
 const list=$('external-cron-list');list.replaceChildren();
 $('external-cron-status').textContent=data.external_available?`${data.external_entries.length} Einträge außerhalb ${appName()} · Schreibgeschützt${data.external_truncated?' · Weitere Einträge sind in der Roh-Tabelle verfügbar':''}`:(data.external_error||'Roboter-Crontab nicht verfügbar.');
 for(const entry of data.external_entries||[]){const card=document.createElement('article');card.className='external-cron-entry';const label=document.createElement('strong'),raw=document.createElement('pre');label.textContent=entry.label||'Eigener Befehl';raw.textContent=entry.raw;card.append(label,raw);list.append(card);}
 if(data.external_available&&!data.external_entries.length)list.textContent='Keine weiteren Einträge.';
}
function renderSchedules(data) {
 $('schedule-count').textContent=String(app.schedules.filter(j=>j.enabled).length);
 $('cron-preview').textContent=data.crontab_raw??data.cron_preview;$('cron-table-title').textContent=data.crontab_raw!==undefined?'Roboter-Crontab (roh)':'Generierter Crontab-Block';renderExternalCron(data);
 $('schedule-installation').textContent=data.installed?'Cron läuft · Zeitpläne auf dem Roboter installiert.':data.cron?.available&&!data.cron?.running?'Cron ist installiert, läuft aber nicht. Beim Speichern von Zeitplänen wird versucht, ihn zu starten.':app.status?.mode==='demo'?'Zeitpläne sind in diesem Prototyp gespeichert. Noch keine Roboter-Crontab installiert.':'Zeitpläne gespeichert; Crontab-Installation ausstehend.';
 const list=$('schedule-list');list.replaceChildren();
 if(!app.schedules.length) {
  const empty=document.createElement('div');empty.className='empty-schedules';empty.innerHTML=`<span>${icon('calendar')}</span><h2>Keine Zeitpläne</h2><button class="primary-button fit">Zeitplan erstellen</button>`;empty.querySelector('button').addEventListener('click',()=>openSchedule());list.append(empty);
 }
 for(const job of app.schedules) {
  const row=document.createElement('article');row.className=`schedule-row${job.enabled?'':' off'}`;
  const hour=document.createElement('div');hour.className='schedule-hour';hour.textContent=job.time;
  const info=document.createElement('div'),title=document.createElement('h3'),days=document.createElement('p');title.textContent=job.label;days.textContent=`${daySummary(job.days)} · ${scheduleActionLabel(job)}${job.execution_method==='direct_control'?' · Direkter Cron-Befehl':job.last_result?` · Zuletzt: ${job.last_result.replaceAll('_',' ')}`:''}`;info.append(title,days);
  const next=document.createElement('div');next.className='schedule-next';const small=document.createElement('small');small.textContent='NÄCHSTER LAUF';next.append(small,document.createTextNode(job.next_run?dateFormat.format(new Date(job.next_run*1000)):'Deaktiviert'));
  const actions=document.createElement('div');actions.className='schedule-row-actions';
  const toggle=document.createElement('button');toggle.className=`switch${job.enabled?' on':''}`;toggle.role='switch';toggle.setAttribute('aria-checked',String(job.enabled));toggle.setAttribute('aria-label',`${job.enabled?'Deaktivieren':'Aktivieren'} ${job.label}`);
  toggle.addEventListener('click',()=>saveSchedules(app.schedules.map(x=>x.id===job.id?{...x,enabled:!x.enabled}:x)));
  const edit=document.createElement('button');edit.className='icon-button';edit.innerHTML=icon('edit');edit.setAttribute('aria-label',`Bearbeiten: ${job.label}`);edit.addEventListener('click',()=>openSchedule(job));
  const remove=document.createElement('button');remove.className='icon-button';remove.innerHTML=icon('trash');remove.setAttribute('aria-label',`Löschen: ${job.label}`);remove.addEventListener('click',()=>{if(window.confirm(`Zeitplan „${job.label}“ löschen?`))saveSchedules(app.schedules.filter(x=>x.id!==job.id));});
  actions.append(toggle,edit,remove);row.append(hour,info,next,actions);list.append(row);
 }
 const next=app.schedules.filter(j=>j.enabled&&j.next_run).sort((a,b)=>a.next_run-b.next_run)[0];
 $('next-routine-time').textContent='Nach deinem Rhythmus';
 // Use the server epoch with an explicit timezone, not the browser weekday.
 if(next)$('next-routine-time').textContent=new Intl.DateTimeFormat('de-DE',{timeZone:robotTimezone,weekday:'long',hour:'2-digit',minute:'2-digit'}).format(new Date(next.next_run*1000));
 $('next-routine-detail').textContent=next?next.label:'Noch keine Zeitpläne.';
}
function schedulePayload(job){const {id,label,time,days,enabled,action,confirm_action,master_uid,master_revision,master_name,fan_power,song,command}=job;return {id,label,time,days,enabled,action:action||'clean',confirm_action:Boolean(confirm_action),master_uid,master_revision,master_name,...((action||'clean')==='clean'&&fan_power!==undefined?{fan_power}:{}),...(action==='play_song'?{song}:{}),...(action==='custom_command'?{command}:{})};}
async function saveSchedules(items) {
 if(app.busy)return false;app.busy=true;
 const clean=items.map(schedulePayload);
 try { const data=await api('/api/schedules',{method:'PUT',body:JSON.stringify({items:clean})});app.schedules=data.items;renderSchedules(data);await loadEvents();toast(data.installed?'Zeitpläne in Crontab installiert':'Zeitpläne gespeichert; Cron-Status prüfen');return true;
 } catch(error) {showError(error);await loadSchedules().catch(()=>{});return false;}finally{app.busy=false;}
}
function renderDays() { const picker=$('day-picker');picker.replaceChildren();for(const day of [1,2,3,4,5,6,0]) {const b=document.createElement('button');b.type='button';b.textContent=dayNames[day];b.className=app.days.has(day)?'selected':'';b.setAttribute('aria-label',dayFull[day]);b.setAttribute('aria-pressed',String(app.days.has(day)));b.addEventListener('click',()=>{app.days.has(day)?app.days.delete(day):app.days.add(day);renderDays();});picker.append(b);} }
function updateScheduleAction(){
 const action=$('schedule-action').value,restore=action==='restore_master',special=action==='reboot'||restore;
 $('schedule-song-field').classList.toggle('hidden',action!=='play_song');$('schedule-song').required=action==='play_song';
 $('schedule-command-field').classList.toggle('hidden',action!=='custom_command');$('schedule-command').required=action==='custom_command';
 $('schedule-fan-field').classList.toggle('hidden',action!=='clean');
 $('schedule-master-field').classList.toggle('hidden',!restore);$('schedule-master').required=restore;
 $('schedule-confirm-field').classList.toggle('hidden',!special);$('schedule-action-confirm').required=special;
 $('schedule-action-note').textContent=action==='random_song'?'Spielt zur gewählten Zeit eine zufällige MP3 mit play_random_song.sh ab.':action==='play_song'?'Spielt die gewählte Datei aus dem Songs-Ordner mit audio_player ab.':action==='custom_command'?'Führt deinen Shell-Befehl zur gewählten Zeit als root auf dem Roboter aus. Absolute Pfade verwenden.':action==='dock'?'Stoppt die Reinigung und kehrt zur gewählten Zeit zur Station zurück. Erfordert einen aktuellen, fehlerfreien Status.':action==='reboot'?'Startet beide Controller zur gewählten Zeit direkt neu, auch während der Reinigung. Die Weboberfläche trennt sich und startet neu.':restore?'Stellt diese geschützte Kopie wieder her, ohne eine Reinigung zu starten. Arbeitskarten werden vorher gesichert. Gelöschte oder nicht verfügbare Master werden übersprungen.':'Sendet zur gewählten Zeit direkt zigmactl clean, ohne auf einen aktuellen Statusbericht zu warten.';
}
$('schedule-action').addEventListener('change',()=>{$('schedule-action-confirm').checked=false;updateScheduleAction();});
async function openSchedule(job=null) {
 let copies=[];try{copies=(await api('/api/map-library')).items.filter(copy=>!copy.deleted&&copy.verified!==false);}catch(error){/* Full clean and reboot remain available if the library is unavailable. */}
 const select=$('schedule-master');select.replaceChildren();for(const copy of copies){const option=document.createElement('option');option.value=copy.uid;option.textContent=`${copy.name} · Karte ${copy.id}`;option.dataset.revision=copy.revision;select.append(option);}
 if(!copies.length||job?.master_uid&&!copies.some(copy=>copy.uid===job.master_uid)){const option=document.createElement('option');option.value=job?.master_uid||'';option.textContent=job?.master_uid?'Gespeicherte Kopie nicht verfügbar — andere wählen':'Keine geprüften Master-Kopien';option.dataset.revision=job?.master_revision||'';select.prepend(option);}
 if(job?.master_uid)select.value=job.master_uid;
 $('schedule-song').value=job?.song||'';$('schedule-command').value=job?.command||'';const songs=$('schedule-song-list');songs.replaceChildren();for(const name of [...(app.scheduleSongs||[])].sort()){const option=document.createElement('option');option.value=name;songs.append(option);}
 $('schedule-fan-power').value=String(job?.fan_power??3);$('schedule-action').value=job?.action||'clean';$('schedule-action-confirm').checked=Boolean(job?.confirm_action);updateScheduleAction();
 app.editingId=job?.id??null;app.days=new Set(job?.days || [1,2,3,4,5]);$('schedule-dialog-title').textContent=job?'Zeitplan bearbeiten':'Neuer Zeitplan';$('schedule-label').value=job?.label || '';$('schedule-time').value=job?.time || '09:30';$('schedule-error').classList.add('hidden');renderDays();$('schedule-dialog').showModal();
}
$('schedule-form').addEventListener('submit',async event=>{event.preventDefault();const label=$('schedule-label').value.trim();if(!app.days.size||!label){$('schedule-error').textContent='Mindestens einen Tag wählen und einen Namen eingeben.';$('schedule-error').classList.remove('hidden');return;}
 const old=app.schedules.find(x=>x.id===app.editingId);const item={id:app.editingId,label,time:$('schedule-time').value,days:[...app.days].sort(),enabled:old?.enabled??true,action:$('schedule-action').value,song:$('schedule-song').value.trim(),command:$('schedule-command').value,...($('schedule-action').value==='clean'?{fan_power:Number($('schedule-fan-power').value)}:{}),confirm_action:$('schedule-action-confirm').checked,master_uid:$('schedule-master').value,master_revision:$('schedule-master').selectedOptions[0]?.dataset.revision||''};
 const items=app.editingId?app.schedules.map(x=>x.id===app.editingId?item:x):[...app.schedules,item];
 const button=event.submitter;button.disabled=true;try{if(await saveSchedules(items))$('schedule-dialog').close();}finally{button.disabled=false;}
});
function mapDisplay(map,status,mode='map',now=Date.now()/1000) {if(map?.reset_pending||status?.map_reset_pending)return {map:null,geometry:false};const g=status?.map_geometry;const age=now-g?.cache_read_at;const valid=g?.available&&age>=0&&age<=15&&Number.isInteger(g.width)&&Number.isInteger(g.height)&&g.width>0&&g.height>0;const raster=map?.available&&Array.isArray(map.cells)&&map.cells.length===map.width*map.height;const relocating=status?.working_status==='Relocation';const changed=valid&&/^\d+$/.test(String(g.map_id??''))&&/^\d+$/.test(String(map?.map_id??''))&&String(g.map_id)!==String(map.map_id);if(relocating||changed)return {map:valid?g:null,geometry:true};if(mode==='geometry')return {map:valid?g:raster?map:null,geometry:true};return raster?{map,geometry:false}:{map:valid?g:null,geometry:true};}
function savedReferenceSlot(catalog) {const ref=catalog?.native_reference_id,slot=catalog?.reference_file_slot;if(catalog?.reference_ambiguous||!/^([1-9][0-9]*)$/.test(ref||'')||!(/^(0|[1-9][0-9]*)$/.test(slot??'')))return null;const matches=(catalog.items||[]).filter(item=>item.native_reference_id===ref);return matches.length===1&&matches[0].id===slot?slot:null;}
function detailedDisplay(detail,map,status) {const blocked=map?.reset_pending||status?.map_reset_pending;const referenceMatch=detail?.reference_id&&detail.reference_id===status?.native_map_reference?.id;const mismatch=detail?.standalone_saved_preview?detail.bound_frame!==map?.map_id:map?.map_id&&detail?.map_id!==String(map.map_id)&&!referenceMatch;return {map:!blocked&&!mismatch?detail:null,geometry:true,detailed:true};}
function detailedOverlayGeometry(detail,map,status,g) {if(!detail?.available||detail.standalone_saved_preview||!map?.available||status?.working_status==='Relocation'||status?.map_reset_pending||map.reset_pending||String(map.map_id)!==detail.map_id||!Array.isArray(detail.grid_origin)||detail.grid_origin.length!==2||!Array.isArray(map.map_origin)||map.map_origin.length!==2||![...detail.grid_origin,...map.map_origin].every(Number.isFinite)||!Number.isInteger(detail.preview_step)||detail.preview_step<1||!Number.isFinite(detail.resolution_m)||Math.abs(detail.resolution_m-.05)>1e-7)return null;const scale=g.scale/detail.preview_step;return {...g,scale,left:g.left+(detail.grid_origin[0]-map.map_origin[0])*scale,top:g.top+(detail.grid_origin[1]-map.map_origin[1])*scale};}
function editableMapFrame() {const d=displayedMap();return !d.geometry||Boolean(d.detailed&&detailedOverlayGeometry(d.map,app.map,app.status,{scale:1,left:0,top:0}));}
function geometryIdle(status,area=false) {return ['charging','PileCharging','DirCharging','Standby','idle','CleanDone','Hibernating',...(area?['Pause','paused']:[])].includes(status?.working_status);}
function toEditGrid(event) {const d=displayedMap(),g=d.detailed?detailedOverlayGeometry(d.map,app.map,app.status,geometry()):geometry();return g?{x:(event.clientX-g.rect.left-g.left)/g.scale,y:(event.clientY-g.rect.top-g.top)/g.scale}:null;}
function displayedMap() {if(app.mapView==='laser')return {geometry:true,map:{available:true,width:10,height:10,zones:[]}};return app.mapView==='detailed'?detailedDisplay(app.detailMap,app.map,app.status):mapDisplay(app.map,app.status,app.mapView);}
async function loadDetailedMap() {
 if(app.detailBusy||app.mapView!=='detailed'||app.page!=='control'||document.hidden)return;
 if(app.map?.reset_pending||app.status?.map_reset_pending){app.detailMap=null;return;}
 app.detailBusy=true;app.detailError='Gespeicherte Belegung wird gelesen…';
 try {
  let id=app.map?.map_id,referenceId=null,standalone=false;const frameBefore=app.map?.map_id;
  if(!id||!/^\d+$/.test(String(id))){const catalog=await api('/api/maps');if(catalog.reset_pending)throw new Error('Kartenwechsel ausstehend');id=catalog.native_active_id;const slot=savedReferenceSlot(catalog);if(!id&&slot!==null){id=slot;referenceId=catalog.native_reference_id;}if(!id&&catalog.items?.length===1&&(catalog.read_only||catalog.items[0].read_only)){id=catalog.items[0].id;standalone=true;}}
  if(!id||!/^\d+$/.test(String(id)))throw new Error('Keine gespeicherte aktive Karte verfügbar');
  id=String(id);const preview=await api(`/api/maps/${encodeURIComponent(id)}/preview`);
  if(preview.id!==id||(referenceId&&preview.native_reference_id!==referenceId))throw new Error('Identität der gespeicherten Karte geändert');
  if(app.mapView!=='detailed'||app.map?.reset_pending||app.status?.map_reset_pending||(standalone?app.map?.map_id!==frameBefore:referenceId?(app.map?.map_id!==frameBefore||app.status?.native_map_reference?.id!==referenceId):(app.map?.map_id&&String(app.map.map_id)!==id)))return;
  if(app.detailMap?.revision!==preview.revision||app.detailMap?.map_id!==id||app.detailMap?.reference_id!==referenceId||app.detailMap?.bound_frame!==(standalone?frameBefore:undefined)){const pixels=savedPreviewPixels(preview),raster=document.createElement('canvas');raster.width=preview.preview_width;raster.height=preview.preview_height;raster.getContext('2d').putImageData(new ImageData(pixels,raster.width,raster.height),0,0);app.detailMap={available:true,map_id:id,reference_id:referenceId,standalone_saved_preview:standalone,bound_frame:standalone?frameBefore:undefined,revision:preview.revision,width:raster.width,height:raster.height,raster,grid_origin:preview.grid_origin,preview_step:preview.preview_step,resolution_m:preview.resolution_m};}
  app.detailError='';
 }catch(error){app.detailMap=null;app.detailError=error.name==='AbortError'?'Zeitüberschreitung beim Lesen der gespeicherten Karte':error.message;}
 finally{app.detailBusy=false;if(app.mapView==='detailed')drawMap();}
}
function geometry() {const map=displayedMap().map;if(!map?.available)return null;const canvas=$('map'),rect=canvas.getBoundingClientRect(),pad=24;const scale=Math.min((rect.width-pad*2)/map.width,(rect.height-pad*2)/map.height)*app.view.zoom;return {scale,left:rect.width/2-map.width*scale/2+app.view.panX,top:rect.height/2-map.height*scale/2+app.view.panY,rect};}
function toScreen(point,g) {return {x:g.left+point.x*g.scale,y:g.top+point.y*g.scale};}
function toGrid(event) {const g=geometry();return g?{x:(event.clientX-g.rect.left-g.left)/g.scale,y:(event.clientY-g.rect.top-g.top)/g.scale}:null;}
function navigationPose(map,status,now=Date.now()/1000) {const p=status?.navigation_pose;if(!p||p.kind!=='navigation_pose_cache'||p.frame!=='map_grid'||p.map_id!==map?.map_id||p.width!==map.width||p.height!==map.height||!Array.isArray(p.map_origin)||!Array.isArray(map.map_origin)||p.map_origin.length!==2||map.map_origin.length!==2||p.map_origin.some((v,i)=>!Number.isFinite(v)||v!==map.map_origin[i])||![p.x,p.y,p.heading,p.cache_read_at,now].every(Number.isFinite)||p.x<0||p.y<0||p.x>=map.width||p.y>=map.height||now-p.cache_read_at<0||now-p.cache_read_at>15)return null;return p;}
function selectedRobotPosition(map,status,now=Date.now()/1000){
 if(map?.reset_pending||status?.map_reset_pending||status?.working_status==='Relocation')return null;
 const nav=navigationPose(map,status,now);
 if(nav&&Number.isFinite(nav.resolution_m)&&nav.resolution_m>=0.001&&nav.resolution_m<=1&&Math.abs(nav.heading)<=Math.PI)return {...nav,source:'navigation_memory',quality:'cached'};
 if(!map?.available||!map.map_id||!Number.isInteger(map.width)||!Number.isInteger(map.height)||map.width<=0||map.height<=0||map.width>2048||map.height>2048||!Array.isArray(map.map_origin)||map.map_origin.length!==2||!map.map_origin.every(Number.isFinite))return null;
 const valid=p=>p&&[p.x,p.y].every(Number.isFinite)&&p.x>=0&&p.y>=0&&p.x<map.width&&p.y<map.height;
 let p=null,quality='',source='map_path';
 if(valid(map.position)){p=map.position;quality='reported';source='map_position';}
 else if(valid(map.position_estimate)&&map.position_estimate.kind==='recent_path_estimate'&&Number.isFinite(map.position_estimate.received_at)&&map.position_estimate.received_at>0&&now>=map.position_estimate.received_at&&now-map.position_estimate.received_at<=6){p=map.position_estimate;quality='estimated';}
 else if(valid(map.path_endpoint)&&map.path_endpoint.kind==='recorded_path_endpoint'){p=map.path_endpoint;quality='recorded';}
 return p?{x:p.x,y:p.y,heading:null,map_id:map.map_id,width:map.width,height:map.height,map_origin:map.map_origin,source,quality}:null;
}
function robotPoseText(pose){
 if(!pose||!Array.isArray(pose.map_origin)||pose.map_origin.length!==2||![pose.x,pose.y,...pose.map_origin].every(Number.isFinite))return 'Roboter · Position nicht verfügbar';
 const degrees=((pose.heading*180/Math.PI+90)%360+360)%360;
 const heading=Number.isFinite(pose.heading)?`Ausrichtung: ${(Math.round(degrees*10)/10%360).toFixed(1)}°`:'Ausrichtung nicht verfügbar';
 return `Roboter X: ${(pose.x-pose.map_origin[0]).toFixed(1)}  Y: ${(pose.y-pose.map_origin[1]).toFixed(1)} · ${heading} · ${{reported:'gemeldet',estimated:'geschätzt',recorded:'aufgezeichnet',cached:'zwischengespeichert'}[pose.quality]||'zwischengespeichert'}`;
}
function renderRobotPose(){
 $('robot-coordinates').textContent=robotPoseText(selectedRobotPosition(app.map,app.status));
}
function drawMap() {
 renderRobotPose();
 if(app.hoverScreen)showMapCoordinates(app.hoverScreen);else $('map-coordinates').textContent='X: —  Y: —';
 const canvas=$('map'),bounds=canvas.getBoundingClientRect();if(!bounds.width||!bounds.height)return;const ratio=Math.min(devicePixelRatio || 1,2);canvas.width=Math.round(bounds.width*ratio);canvas.height=Math.round(bounds.height*ratio);const ctx=canvas.getContext('2d');ctx.scale(ratio,ratio);ctx.clearRect(0,0,bounds.width,bounds.height);
 document.querySelector('.map-panel').classList.toggle('detailed-view',app.mapView==='detailed');document.querySelector('.map-panel').classList.toggle('laser-view',app.mapView==='laser');$('laser-rotate').classList.toggle('hidden',app.mapView!=='laser');$('laser-overlay').classList.toggle('hidden',app.mapView!=='laser');document.querySelector('.map-panel h2').textContent=app.mapView==='laser'?'Live-LIDAR':'Deine Karte';if(app.mapView==='laser'){drawLaser(ctx,bounds);return;}
 const display=displayedMap();let map=display.map;const geometryOnly=display.geometry;document.querySelector('.map-panel').classList.toggle('detailed-view',Boolean(display.detailed));$('map-empty').classList.toggle('hidden',Boolean(map?.available));if(!map?.available){$('map-empty').textContent=app.map?.reset_pending?app.map.warning:app.mapView==='detailed'?(app.detailError||'Gespeicherte Belegung noch nicht verfügbar.'):app.mapView==='geometry'?'Nutzbare Pfaddaten noch nicht verfügbar.':'Die Karte ist noch nicht verfügbar.';$('map-description').textContent=app.map?.reset_pending?'Warte auf eine neue Roboter-Karte':'Karte nicht verfügbar';$('position-legend').textContent='Position nicht verfügbar';$('map-source').textContent='NICHT VERFÜGBAR';$('map-freshness').textContent=app.map?.reset_pending?'Alte Karte während des Kartenwechsels ausgeblendet':'';return;}
 let g=geometry();if(display.detailed){ctx.imageSmoothingEnabled=false;ctx.drawImage(map.raster,g.left,g.top,map.width*g.scale,map.height*g.scale);$('map-description').textContent=editableMapFrame()?'Detaillierte Belegung · Bearbeitung im aktuellen Kartenraster':'Detaillierte Belegung · gespeicherte Karte · schreibgeschützt';$('map-source').textContent='GESPEICHERTES RASTER';$('map-freshness').textContent='Gespeicherte Belegung · Überlagerungen für dieses Raster nicht verfügbar';$('position-legend').textContent='Position nicht verfügbar';const overlay=detailedOverlayGeometry(map,app.map,app.status,g);if(!overlay)return;g=overlay;map=app.map;ctx.save();const frame=geometry();ctx.beginPath();ctx.rect(frame.left,frame.top,display.map.width*frame.scale,display.map.height*frame.scale);ctx.clip();}
 if(!geometryOnly){
 if(app.gridCache?.cells!==map.cells){const raster=document.createElement('canvas');raster.width=map.width;raster.height=map.height;const paint=raster.getContext('2d'),palette=['#fafaf5','#b8c3af','#d9bd8b',null];for(let y=0;y<map.height;y++)for(let x=0;x<map.width;x++){const color=palette[map.cells[y*map.width+x]];if(color){paint.fillStyle=color;paint.fillRect(x,y,1,1);}}app.gridCache={cells:map.cells,raster};}
 ctx.imageSmoothingEnabled=false;ctx.drawImage(app.gridCache.raster,g.left,g.top,map.width*g.scale,map.height*g.scale);
 } else if(!display.detailed){ctx.strokeStyle="#b8c3af";ctx.setLineDash([4,4]);ctx.strokeRect(g.left,g.top,map.width*g.scale,map.height*g.scale);ctx.setLineDash([]);}
 if(map.path?.length){ctx.beginPath();map.path.forEach((p,i)=>{const q=toScreen(p,g);i?ctx.lineTo(q.x,q.y):ctx.moveTo(q.x,q.y);});ctx.strokeStyle='#b4a181';ctx.lineWidth=1.7;ctx.setLineDash([3,4]);ctx.stroke();ctx.setLineDash([]);}
 for(const zone of visibleMapZones(map))drawZone(ctx,zone,g);
 if(editableMapFrame()&&app.activeArea?.locked&&JSON.stringify(app.activeArea.context)===JSON.stringify(mapContext(map)))app.activeArea.rects.forEach((r,i)=>drawRect(ctx,r,g,'#398bdf',true,app.activeArea.rects.length>1?i+1:null));
 if(editableMapFrame()&&app.tool==='area')app.areaQueue.forEach((r,i)=>drawRect(ctx,r,g,'#398bdf',true,i+1));
 if(editableMapFrame()&&app.selection){if(app.tool==='wall')drawZone(ctx,wallZone(app.selection),g);else drawRect(ctx,app.selection,g,app.tool==='area'?'#398bdf':'#e89435',false,app.tool==='area'&&app.areaQueue.length?app.areaQueue.length+1:null);}
 if(map.dock){const p=toScreen(map.dock,g);ctx.fillStyle='#819572';ctx.beginPath();ctx.roundRect(p.x-6,p.y-4,12,9,2);ctx.fill();ctx.strokeStyle='#f7f8f2';ctx.lineWidth=1.5;ctx.beginPath();ctx.moveTo(p.x-3,p.y);ctx.lineTo(p.x+3,p.y);ctx.stroke();}
 const marker=selectedRobotPosition(map,geometryOnly&&!display.detailed?{...app.status,navigation_pose:null}:app.status);const nav=marker?.source==='navigation_memory'?marker:null;const estimate=marker?.quality==='estimated';
 if(marker){const p=toScreen(marker,g);ctx.fillStyle=nav?'#487b98':marker&&marker.quality!=='recorded'?'#436b53':'#b4a181';ctx.shadowBlur=10;ctx.shadowColor='#456a4433';ctx.beginPath();ctx.arc(p.x,p.y,6,0,Math.PI*2);ctx.fill();ctx.shadowBlur=0;ctx.strokeStyle='#fff';ctx.lineWidth=2;ctx.stroke();ctx.beginPath();ctx.arc(p.x,p.y,10,0,Math.PI*2);ctx.strokeStyle='#456a4425';ctx.lineWidth=2;ctx.stroke();}
 if(nav){const p=toScreen(nav,g);ctx.strokeStyle='#487b98';ctx.lineWidth=2.5;ctx.beginPath();ctx.moveTo(p.x,p.y);ctx.lineTo(p.x+18*Math.cos(nav.heading),p.y+18*Math.sin(nav.heading));ctx.stroke();}
 document.querySelector('.legend-robot').style.background=nav?'#487b98':marker&&marker.quality!=='recorded'?'#436b53':'#b4a181';
 $('position-legend').textContent=nav?'Navigationsposition · zwischengespeichert':marker?.quality==='reported'?'Gemeldete Position':estimate?'Positionsschätzung · wird aktualisiert':marker?'Zuletzt aufgezeichneter Punkt · nicht live':'Position nicht verfügbar';
 $('map-description').textContent=map.source==='synthetic'?'Beispielwohnung ohne private Daten':'Karte vom Agenten empfangen';$('map-source').textContent=map.source==='synthetic'?'SIMULIERT':'LOKALE KARTE';$('map-freshness').textContent=map.source==='synthetic'?'Simulierte Daten':(nav?'Navigationspose und Ausrichtung aus Cache · Messzeitpunkt unbekannt':(map.warning || 'Zuletzt empfangener Pfad · Aktualität unbekannt'));
 if(geometryOnly&&!display.detailed){$('map-description').textContent=app.status?.working_status==='Relocation'?'Relokalisierung · Pfadansicht':app.mapView==='geometry'?'Pfad · schreibgeschützt':'Aktuelle Karte nicht verfügbar · Pfad wird angezeigt';$('map-source').textContent=map.source==='local_core_geometry'?'EMPFANGENER PFAD':'GESPEICHERTER PFAD';$('map-freshness').textContent=map.frame==='native_geometry_bounds'?'Native Zonengeometrie · Einheiten und Messzeitpunkt unbekannt · Rahmen ist Ansichtsbereich':'Pfad und verfügbare Zonen · Messzeitpunkt unbekannt · Rahmen ist Kartenbereich';}
 if(display.detailed){ctx.restore();$('map-description').textContent=editableMapFrame()?'Detaillierte Belegung · Bearbeitung im aktuellen Kartenraster':'Detaillierte Belegung · gespeicherte Karte · schreibgeschützt';$('map-source').textContent='GESPEICHERTES RASTER + ÜBERLAGERUNGEN';$('map-freshness').textContent='Gespeicherte Belegung · zwischengespeicherte Überlagerungen · Ausrichtungsvorschau';}

}
function drawZone(ctx,zone,g){if(zone.kind==='virtual_wall'&&zone.points?.length===2){const a=toScreen(zone.points[0],g),b=toScreen(zone.points[1],g);ctx.beginPath();ctx.moveTo(a.x,a.y);ctx.lineTo(b.x,b.y);ctx.strokeStyle='#ba6d5d';ctx.lineWidth=2.5;ctx.stroke();return;}if(!Array.isArray(zone.points)){drawRect(ctx,zone,g,'#c47e6c',true);return;}if(zone.points.length!==4)return;const color=zone.can_clean?'#c79a51':'#ba6d5d';ctx.beginPath();zone.points.forEach((p,i)=>{const q=toScreen(p,g);i?ctx.lineTo(q.x,q.y):ctx.moveTo(q.x,q.y);});ctx.closePath();ctx.fillStyle=`${color}33`;ctx.strokeStyle=color;ctx.lineWidth=1.6;ctx.fill();ctx.stroke();}
function drawRect(ctx,r,g,color,saved,label=null) {const a=toScreen({x:r.x,y:r.y},g);ctx.fillStyle=`${color}1c`;ctx.fillRect(a.x,a.y,r.width*g.scale,r.height*g.scale);ctx.strokeStyle=color;ctx.lineWidth=1.4;ctx.setLineDash(saved?[]:[5,3]);ctx.strokeRect(a.x,a.y,r.width*g.scale,r.height*g.scale);ctx.setLineDash([]);if(label!==null){ctx.fillStyle=color;ctx.font='600 11px system-ui,sans-serif';ctx.textBaseline='top';ctx.fillText(String(label),a.x+3,a.y+3);}}
function gotoReady() {
 const s=app.status;return Boolean(app.connected&&!app.busy&&!app.activeArea?.locked&&!app.pendingZones&&editableMapFrame()&&app.map?.available&&!app.map.reset_pending&&!s?.map_reset_pending&&s?.capabilities.goto&&(s.fresh||(s.cache_available&&s.local_link_active))&&s.error==='NoError'&&['Standby','Hibernating','Pause','CleanDone','PileCharging','DirCharging','idle','charging','paused'].includes(s.working_status));
}
function setTool(tool) {
 if(tool==='wall'&&(!zoneEditingReady()||!app.status?.capabilities.virtual_walls))return;
 if(tool==='goto'&&!gotoReady())return;
 if(tool!=='pan'&&!editableMapFrame())return;
 if(tool==='area'&&(app.busy||app.activeArea?.locked))return;
 // Keep the entire area draft, including its map context, on tool reselection.
 if(tool==='area'&&app.tool==='area')return;
 if((tool==='zone'||tool==='wall')&&!zoneEditingReady())return;
 app.editingZone=null;app.zoneBase=(tool==='zone'||tool==='wall')?structuredClone(app.map.zones||[]):null;if(tool==='zone')$('zone-restriction').value='all';
 if(tool!=='area'||app.tool!=='area')app.areaQueue=[];
 app.tool=tool;app.selection=null;app.drag=null;canvas.style.cursor='';renderSelection();document.querySelectorAll('.map-tool').forEach(el=>el.classList.toggle('selected',el.dataset.tool===tool));document.querySelector('.map-stage').classList.toggle('drawing',tool!=='pan');$('map-instruction').textContent=tool==='pan'?'Ziehen zum Erkunden · Scrollen zum Zoomen':tool==='area'?'Rechteck zum Reinigen aufziehen':tool==='goto'?'Punkt anklicken, um den Roboter dorthin zu senden':tool==='wall'?'Zwischen den beiden Wandenden ziehen':'Sperrzone aufziehen';
 app.selectionContext=null;drawMap();
}
function saveArea() {try {sessionStorage.setItem('zigma-area',JSON.stringify(app.activeArea));}catch{}}
function nextAreaState(area,s) {if(!area?.locked)return area;const f=s.command_feedback;if(!f||!Number.isFinite(f.dispatched_at)||f.dispatched_at<area.at)return area;const phase=f.phase;const terminal=['completion_reported','ended_unconfirmed','unconfirmed_timeout','interrupted','error_reported'];if(f.action!=='area_clean'){if(f.dispatched_at>area.at&&(terminal.includes(phase)||phase==='expected_state_reported'))return {...area,locked:false,phase:'superseded_unconfirmed'};return area;}if(phase==='running_reported')return area.started?area:{...area,started:true,phase};if(['completion_reported','ended_unconfirmed','unconfirmed_timeout','interrupted','error_reported'].includes(phase))return {...area,locked:false,phase};return area;}
function mapContext(map) {return {map_id:map?.map_id,width:map?.width,height:map?.height,map_origin:map?.map_origin?.slice()};}
function areaLimit() {return Math.max(1,Math.min(5,Number(app.status?.capabilities.area_clean_max)||1));}
function areaRects() {return [...app.areaQueue,...(app.tool==='area'&&app.selection?[app.selection]:[])];}
function addArea() {
 const r=app.selection;if(app.tool!=='area'||!r||r.width<2||r.height<2||app.areaQueue.length+1>=areaLimit())return;
 app.areaQueue.push({x:Math.round(r.x),y:Math.round(r.y),width:Math.round(r.width),height:Math.round(r.height)});app.selection=null;renderSelection();drawMap();
}
function renderAreaList() {
 const list=$('area-list');if(!list)return;const show=app.tool==='area'&&app.areaQueue.length>0;list.classList.toggle('hidden',!show);list.replaceChildren();if(!show)return;
 app.areaQueue.forEach((r,index)=>{const chip=document.createElement('span');chip.className='zone-chip area-chip';const label=document.createElement('span');label.textContent=`Bereich ${index+1}`;label.title=`${r.width} × ${r.height} Kartenzellen`;const remove=document.createElement('button');remove.textContent='×';remove.setAttribute('aria-label',`Bereich ${index+1} entfernen`);remove.disabled=app.busy;remove.addEventListener('click',()=>{app.areaQueue.splice(index,1);if(!app.areaQueue.length&&!app.selection)app.selectionContext=null;renderSelection();drawMap();});chip.append(label,remove);list.append(chip);});
}
function renderSelection() {
 const unclassified=app.status?.capabilities.zone_restriction_classes===false;if(unclassified)$('zone-restriction').value='all';$('zone-restriction-field').classList.toggle('hidden',app.tool!=='zone'||unclassified);
 const wall=app.tool==='wall';for(const key of ['width','height']){$(`rect-${key}`).min=wall?'-2048':'2';$(`rect-${key}`).parentElement.firstChild.textContent=wall?(key==='width'?'Ende-X-Versatz':'Ende-Y-Versatz'):(key==='width'?'Breite':'Höhe');}
 renderAreaList();
 const area=app.tool==='area',queued=area?app.areaQueue.length:0,limit=area?areaLimit():1;
 $('selection-panel').classList.toggle('hidden',!app.selection&&!queued);$('add-area').classList.add('hidden');if(!app.selection&&!queued)return;const r=app.selection;
 $('selection-coordinates').classList.toggle('hidden',!r);
 const rects=areaRects(),total=rects.length;
 if(r)$('map-instruction').textContent=wall?'Linie zum Verschieben ziehen · Andernorts ziehen, um neu zu zeichnen':`Im ${area?'blauen':'orangen'} Rechteck ziehen zum Verschieben · Außerhalb ziehen, um neu zu zeichnen`;else $('map-instruction').textContent=queued<limit?`Bereich ${queued+1} von bis zu ${limit} zeichnen oder ${queued===1?'den gewählten Bereich':'die gewählten Bereiche'} reinigen`:`Maximum von ${limit} Bereichen erreicht`;
 $('selection-title').textContent=wall?(app.editingZone===null?'Neue virtuelle Wand':`Wand bearbeiten ${app.editingZone+1}`):app.tool==='zone'?(app.editingZone===null?'Neue Sperrzone':`Zone bearbeiten ${app.editingZone+1}`):limit>1?(r?`Bereich ${queued+1} von bis zu ${limit}`:`${queued} ${queued===1?'Bereich':'Bereiche'} ausgewählt`):'Ausgewählter Bereich';$('selection-size').textContent=r?`${r.width} × ${r.height} Kartenzellen`:'';
 if(r)for(const key of ['x','y','width','height'])$(`rect-${key}`).value=String(Math.round(r[key]));
 $('add-area').classList.toggle('hidden',!area||limit<2||!r);$('add-area').disabled=app.busy||!r||r.width<2||r.height<2||queued+1>=limit;
 $('apply-selection').textContent=wall?'Wand speichern':app.tool==='zone'?'Zone speichern':total>1?`${total} Bereiche reinigen`:'Diesen Bereich reinigen';$('apply-selection').disabled=app.busy||!app.connected||((app.tool==='zone'||wall)&&!zoneEditingReady())||(r&&(wall?Math.hypot(r.width,r.height)<1:r.width<2||r.height<2))||(area&&(total<1||total>limit||app.activeArea?.locked||!app.status?.capabilities.area_clean||!geometryIdle(app.status,true)));
}
function zoneEditingReady() {const s=app.status;return Boolean(!app.map?.zones_read_only&&editableMapFrame()&&app.connected&&!app.busy&&!app.pendingZones&&!app.activeArea?.locked&&s?.capabilities.map_edit&&(s.mode==='demo'||app.map?.zones_available)&&(s.fresh||(s.cache_available&&s.local_link_active))&&s.error==='NoError'&&geometryIdle(s));}
function zoneSignature(zones) {return JSON.stringify((zones||[]).map(z=>{const points=z.points||rectangleZone(z,{}).points,xy=points.map(p=>[snapGridCell(p.x),snapGridCell(p.y)]),variants=[];for(const order of [xy,[...xy].reverse()])for(let i=0;i<order.length;i++)variants.push(JSON.stringify([...order.slice(i),...order.slice(0,i)]));return {polygon:variants.sort()[0],can_clean:z.can_clean,can_mop:z.can_mop};}));}
function rectangleZone(rect,flags) {return {points:[{x:rect.x,y:rect.y},{x:rect.x,y:rect.y+rect.height},{x:rect.x+rect.width,y:rect.y+rect.height},{x:rect.x+rect.width,y:rect.y}],...flags};}
function snapGridCell(value) {return Number.isFinite(value)&&Math.abs(value-Math.round(value))<=0.00001?Math.round(value):value;}
function wallZone(r) {return {kind:'virtual_wall',points:[{x:r.x,y:r.y},{x:r.x+r.width,y:r.y+r.height}],can_clean:null,can_mop:null};}
function wallSelection(a,b,map) {const clamp=(v,max)=>Math.max(0,Math.min(max-1,Math.round(v)));const x=clamp(a.x,map.width),y=clamp(a.y,map.height);return {x,y,width:clamp(b.x,map.width)-x,height:clamp(b.y,map.height)-y,wall:true};}
function zoneRectangle(z) {if(z.kind==='virtual_wall'&&z.points?.length===2){const [a,b]=z.points;return {x:a.x,y:a.y,width:b.x-a.x,height:b.y-a.y,wall:true};}const p=z.points?.map(v=>({x:snapGridCell(v.x),y:snapGridCell(v.y)}));if(!p)return {x:z.x,y:z.y,width:z.width,height:z.height};if(p.length!==4||p.some(v=>!Number.isInteger(v.x)||!Number.isInteger(v.y))||new Set(p.map(v=>v.x)).size!==2||new Set(p.map(v=>v.y)).size!==2||new Set(p.map(v=>`${v.x},${v.y}`)).size!==4)return null;const x=Math.min(...p.map(v=>v.x)),y=Math.min(...p.map(v=>v.y));return {x,y,width:Math.max(...p.map(v=>v.x))-x,height:Math.max(...p.map(v=>v.y))-y};}
function editZone(index) {if(!zoneEditingReady())return;const z=app.map.zones[index];if(z.read_only)return;const r=zoneRectangle(z);if(!r){toast('Dieses Polygon kann beibehalten oder gelöscht werden; Rechteckbearbeitung nicht verfügbar.');return;}setTool(z.kind==='virtual_wall'?'wall':'zone');app.editingZone=index;app.selection=r;app.selectionContext=mapContext(app.map);$('zone-restriction').value=z.can_clean?'mop':z.can_mop?'vacuum':'all';renderSelection();drawMap();}
async function changeZone(operation,index=null) {
 if(!zoneEditingReady()||(index!==null&&app.map.zones[index]?.read_only))return false;
 const classified=app.status?.capabilities.zone_restriction_classes!==false;const flags={can_clean:classified&&$('zone-restriction').value==='mop',can_mop:classified&&$('zone-restriction').value==='vacuum'};
 const base=operation==='delete'?structuredClone(app.map.zones||[]):app.zoneBase,context=operation==='delete'?mapContext(app.map):app.selectionContext,rect=app.selection?{...app.selection}:null;
 if(!base)return false;const target=structuredClone(base);if(operation==='delete')target.splice(index,1);else {const z=app.tool==='wall'?wallZone(rect):rectangleZone(rect,flags);if(operation==='add')target.push(z);else target[index]=z;}
 if(app.status?.capabilities.virtual_walls)target.sort((a,b)=>Number(b.kind==='virtual_wall')-Number(a.kind==='virtual_wall'));
 const ok=await sendCommand('set_forbidden',{operation,index,rect,flags,...(app.tool==='wall'&&rect?{kind:'virtual_wall',line:wallZone(rect).points}:{}),base_zones:base,map_context:context});
 if(ok){app.pendingZones={target,base,context,at:Date.now()};setTool('pan');$('command-result').textContent='Zonen-Änderung gesendet. Warte auf die Roboter-Karte.';renderStatus();renderZones();updateZoneFeedback();}return ok;
}
function updateZoneFeedback() {const p=app.pendingZones;if(!p||!app.map?.available)return;const sameMap=JSON.stringify(p.context)===JSON.stringify(mapContext(app.map));if(sameMap&&zoneSignature(p.target)===zoneSignature(app.map.zones)){$('command-result').textContent='Zonen in der Roboter-Karte bestätigt.';toast('Zonen vom Roboter bestätigt');app.pendingZones=null;}else if(!sameMap||zoneSignature(p.base)!==zoneSignature(app.map.zones)||Date.now()-p.at>30000){$('command-result').textContent='Zonen-Änderung nicht exakt bestätigt. Roboter-Karte vor erneutem Versuch prüfen.';toast('Vom Roboter zurückgegebene Zonen prüfen');app.pendingZones=null;}}
function renderZones() {
 document.querySelector('[data-tool=wall]').classList.toggle('hidden',!app.status?.capabilities.virtual_walls);
 const zones=app.map?.zones || [];const list=$('zone-list');list.classList.toggle('hidden',!zones.length);list.replaceChildren();
 zones.forEach((zone,index)=>{const chip=document.createElement('span');chip.className='zone-chip';const edit=document.createElement('button');edit.textContent=`${zone.kind==='virtual_wall'?'Wand':'Zone'} ${index+1}`;edit.setAttribute('aria-label',`Bearbeiten: ${zone.kind==='virtual_wall'?'Wand':'Zone'} ${index+1}`);edit.disabled=zone.read_only||!zoneEditingReady();edit.addEventListener('click',()=>editZone(index));chip.append(edit);const remove=document.createElement('button');remove.textContent='×';remove.setAttribute('aria-label',`Entfernen: ${zone.kind==='virtual_wall'?'Wand':'Zone'} ${index+1}`);remove.title=`Löschen: ${zone.kind==='virtual_wall'?'Wand':'Zone'} ${index+1}`;remove.disabled=zone.read_only||!zoneEditingReady();remove.addEventListener('click',()=>changeZone('delete',index));chip.append(remove);chip.title=zone.read_only?(zone.kind==='virtual_wall'?'Virtuelle Wand · schreibgeschützt':'Sperr-Polygon · Einschränkungsklassen unbekannt · schreibgeschützt'):zone.kind==='virtual_wall'?'Virtuelle Wand · × zum Löschen':zone.can_clean?'Kein Wischen':zone.can_mop?'Kein Saugen':'Keine Reinigung oder Wischen';list.append(chip);});
}
function visibleMapZones(map) {return (map.zones||[]).filter((zone,index)=>!((app.tool==='zone'||app.tool==='wall')&&app.selection&&app.editingZone===index));}
function zoneAtPoint(point,map) {for(let index=(map.zones||[]).length-1;index>=0;index--){const rect=zoneRectangle(map.zones[index]);if(rect&&insideSelection(point,rect))return index;}return null;}
function insideSelection(point,rect) {if(point&&rect?.wall){const dx=point.x-rect.x,dy=point.y-rect.y,len=rect.width**2+rect.height**2,t=len?Math.max(0,Math.min(1,(dx*rect.width+dy*rect.height)/len)):0;return Math.hypot(dx-t*rect.width,dy-t*rect.height)<=2;}return Boolean(point&&rect&&point.x>=rect.x&&point.x<=rect.x+rect.width&&point.y>=rect.y&&point.y<=rect.y+rect.height);}
function movedSelection(rect,from,to,map) {if(rect.wall)return {...rect,x:Math.max(-Math.min(0,rect.width),Math.min(map.width-1-Math.max(0,rect.width),Math.round(rect.x+to.x-from.x))),y:Math.max(-Math.min(0,rect.height),Math.min(map.height-1-Math.max(0,rect.height),Math.round(rect.y+to.y-from.y)))};return {...rect,x:Math.max(0,Math.min(Math.max(0,map.width-rect.width),Math.round(rect.x+to.x-from.x))),y:Math.max(0,Math.min(Math.max(0,map.height-rect.height),Math.round(rect.y+to.y-from.y)))};}
function gotoCoordinates(point,map,view) {
 if(!point||![point.x,point.y].every(Number.isFinite)||!map?.available||(view==='detailed'||view==='laser')||!Array.isArray(map.map_origin)||map.map_origin.length!==2||!map.map_origin.every(Number.isInteger))return null;
 const x=Math.round(point.x),y=Math.round(point.y);
 if(x<0||y<0||x>=map.width||y>=map.height)return null;
 return {x:x-map.map_origin[0],y:y-map.map_origin[1]};
}
function detailedCursorCoordinates(point,detail){
 if(!point||!detail?.available||!Array.isArray(detail.grid_origin)||detail.grid_origin.length!==2||!detail.grid_origin.every(Number.isFinite)||!Number.isInteger(detail.preview_step)||detail.preview_step<1||![point.x,point.y].every(Number.isFinite)||point.x<0||point.y<0||point.x>=detail.width||point.y>=detail.height)return null;
 return {x:Math.round(point.x*detail.preview_step-detail.grid_origin[0]),y:Math.round(point.y*detail.preview_step-detail.grid_origin[1])};
}
function showMapCoordinates(event) {
 const d=displayedMap(),blocked=app.status?.map_reset_pending||app.map?.reset_pending;
 const p=blocked?null:d.detailed?detailedCursorCoordinates(toGrid(event),d.map):d.geometry?null:gotoCoordinates(toGrid(event),app.map,app.mapView);
 $('map-coordinates').textContent=p?`X: ${p.x}  Y: ${p.y}`:'X: —  Y: —';
}
const canvas=$('map');canvas.addEventListener('pointerdown',event=>{
 app.hoverScreen={clientX:event.clientX,clientY:event.clientY};showMapCoordinates(event);
 if(event.button!==0)return;
 const p=app.tool==='pan'?toGrid(event):toEditGrid(event);if(!p||app.busy)return;
 if(app.tool==='goto'){if(!gotoReady())return;canvas.setPointerCapture(event.pointerId);app.drag={mode:'goto',pointerId:event.pointerId,screen:{x:event.clientX,y:event.clientY},context:mapContext(app.map)};return;}
 if((app.tool==='zone'||app.tool==='wall')&&!insideSelection(p,app.selection)&&zoneEditingReady()){const index=zoneAtPoint(p,app.map);if(index!==null)editZone(index);}
 const mode=app.tool==='pan'?'pan':insideSelection(p,app.selection)?'move':'draw';
 if(mode==='draw'){app.selectionContext=mapContext(app.map);if(app.tool==='zone'||app.tool==='wall')app.zoneBase=structuredClone(app.map.zones||[]);}
 canvas.setPointerCapture(event.pointerId);app.drag={mode,rect:app.selection?{...app.selection}:null,point:p,screen:{x:event.clientX,y:event.clientY},pan:{x:app.view.panX,y:app.view.panY}};
});
canvas.addEventListener('pointermove',event=>{
 app.hoverScreen={clientX:event.clientX,clientY:event.clientY};showMapCoordinates(event);
 const p=app.tool==='pan'?toGrid(event):toEditGrid(event);canvas.style.cursor=app.tool!=='pan'&&insideSelection(p,app.selection)?'move':'';if(!app.drag||!p)return;
 if(app.drag.mode==='goto'){if(Math.hypot(event.clientX-app.drag.screen.x,event.clientY-app.drag.screen.y)>6)app.drag.cancelled=true;return;}
 if(app.drag.mode==='pan'){app.view.panX=app.drag.pan.x+event.clientX-app.drag.screen.x;app.view.panY=app.drag.pan.y+event.clientY-app.drag.screen.y;}
 else if(app.drag.mode==='move'){app.selection=movedSelection(app.drag.rect,app.drag.point,p,app.map);canvas.style.cursor='move';renderSelection();}
 else if(app.tool==='wall'){app.selection=wallSelection(app.drag.point,p,app.map);renderSelection();}
 else {const a=app.drag.point,w=app.map.width,h=app.map.height;const x=Math.max(0,Math.min(w,Math.min(a.x,p.x))),y=Math.max(0,Math.min(h,Math.min(a.y,p.y)));app.selection={x:Math.round(x),y:Math.round(y),width:Math.round(Math.max(0,Math.min(w,Math.max(a.x,p.x))-x)),height:Math.round(Math.max(0,Math.min(h,Math.max(a.y,p.y))-y))};renderSelection();}drawMap();
});
canvas.addEventListener('pointerup',event=>{
 const d=app.drag;if(d?.mode!=='goto')return;app.drag=null;
 if(d.pointerId!==event.pointerId||d.cancelled||Math.hypot(event.clientX-d.screen.x,event.clientY-d.screen.y)>6||!gotoReady()||JSON.stringify(d.context)!==JSON.stringify(mapContext(app.map)))return;
 const point=gotoCoordinates(toEditGrid(event),app.map,'map');if(!point)return;
 setTool('pan');sendCommand('goto',{...point,map_context:d.context});
});
for(const type of ['pointercancel','lostpointercapture'])canvas.addEventListener(type,()=>app.drag=null);
canvas.addEventListener('pointerup',()=>app.drag=null);
canvas.addEventListener('pointerleave',()=>{app.hoverScreen=null;$('map-coordinates').textContent='X: —  Y: —';if(!app.drag)canvas.style.cursor='';});
canvas.addEventListener('wheel',event=>{event.preventDefault();app.view.zoom=Math.max(.65,Math.min(4,app.view.zoom*(event.deltaY<0?1.12:.9)));drawMap();},{passive:false});
canvas.addEventListener('keydown',event=>{if(event.key==='Escape'){app.selection=null;renderSelection();drawMap();}if(event.key==='+'||event.key==='='){app.view.zoom=Math.min(4,app.view.zoom*1.2);drawMap();}if(event.key==='-'){app.view.zoom=Math.max(.65,app.view.zoom/1.2);drawMap();}});
new ResizeObserver(drawMap).observe(canvas);
for(const key of ['x','y','width','height'])$(`rect-${key}`).addEventListener('input',()=>{if(!app.selection)return;const value=Number($(`rect-${key}`).value);if(!Number.isFinite(value))return;app.selection[key]=value;drawMap();});
$('apply-selection').addEventListener('click',async()=>{if(app.tool==='zone'||app.tool==='wall'){if(!app.selection)return;const ok=await changeZone(app.editingZone===null?'add':'update',app.editingZone);if(ok){app.selection=null;renderSelection();drawMap();}return;}
 const rects=areaRects().map(r=>({x:Math.round(r.x),y:Math.round(r.y),width:Math.round(r.width),height:Math.round(r.height)}));if(!rects.length)return;
 const ok=await sendCommand('area_clean',rects.length===1?{rect:rects[0],rects,map_context:app.selectionContext}:{rects,map_context:app.selectionContext});if(ok){app.selection=null;app.areaQueue=[];renderSelection();drawMap();}});
$('add-area').addEventListener('click',addArea);
$('cancel-selection').addEventListener('click',()=>{app.selection=null;app.areaQueue=[];renderSelection();drawMap();});
$('map-view').addEventListener('change',()=>{$('map-coordinates').textContent='X: —  Y: —';app.mapView=$('map-view').value;laserSchedule();app.detailMap=null;app.detailError='';app.view={zoom:1,panX:0,panY:0};setTool('pan');renderStatus();renderZones();drawMap();if(app.mapView==='detailed')loadDetailedMap();});
$('reset-map').addEventListener('click',()=>{app.view={zoom:1,panX:0,panY:0};drawMap();});
$('zoom-in').addEventListener('click',()=>{app.view.zoom=Math.min(4,app.view.zoom*1.2);drawMap();});$('zoom-out').addEventListener('click',()=>{app.view.zoom=Math.max(.65,app.view.zoom/1.2);drawMap();});
$('clean-fan-power').addEventListener('change',()=>sendCommand('setfan',{fan_power:Number($('clean-fan-power').value)}));
$('clean-y-mop').addEventListener('change',()=>sendMoppingOption('y_mop',$('clean-y-mop').checked));
$('clean-dnd').addEventListener('change',()=>sendMoppingOption('dnd',$('clean-dnd').checked));
$('clean-water-level').addEventListener('change',()=>sendCommand('setwater',{water_level:Number($('clean-water-level').value)}));
$('accessory-recheck').addEventListener('click',()=>sendCommand('setwater',{water_level:Number($('clean-water-level').value),recheck:true}));
$('primary-command').addEventListener('click',()=>sendCommand(['paused','Pause'].includes(app.status?.working_status)?'resume':'clean',app.status?.accessory==='water_tank'?{clean_mode:'mop',water_level:Number($('clean-water-level').value)}:{fan_power:Number($('clean-fan-power').value)}));
$('pause-command').addEventListener('click',()=>sendCommand('pause'));$('dock-command').addEventListener('click',()=>sendCommand('dock'));
$('go-schedules').addEventListener('click',()=>changePage('schedules'));$('go-activity').addEventListener('click',()=>changePage('activity'));
document.querySelectorAll('[data-page]').forEach(el=>el.addEventListener('click',()=>changePage(el.dataset.page)));
document.querySelectorAll('[data-tool]').forEach(el=>el.addEventListener('click',()=>setTool(el.dataset.tool)));
$('add-schedule').addEventListener('click',()=>openSchedule());for(const id of ['close-schedule','cancel-schedule'])$(id).addEventListener('click',()=>$('schedule-dialog').close());
$('weekdays-preset').addEventListener('click',()=>{app.days=new Set([1,2,3,4,5]);renderDays();});$('everyday-preset').addEventListener('click',()=>{app.days=new Set([0,1,2,3,4,5,6]);renderDays();});
$('copy-cron').addEventListener('click',async()=>{try{await navigator.clipboard.writeText($('cron-preview').textContent);toast('Crontab kopiert');}catch{toast('Crontab-Text zum Kopieren markieren.');}});
$('access-button').addEventListener('click',()=>$('access-dialog').showModal());$('close-access').addEventListener('click',()=>$('access-dialog').close());
$('clear-access').addEventListener('click',()=>{app.key='';laserSchedule();sessionStorage.removeItem('zigma-key');$('access-key').value='';$('access-dialog').close();refresh();});
$('access-form').addEventListener('submit',async event=>{event.preventDefault();app.key=$('access-key').value.trim();try{await api('/api/status');sessionStorage.setItem('zigma-key',app.key);laserSchedule();$('access-error').classList.add('hidden');$('access-dialog').close();await refresh();await loadSchedules();await loadEvents();}catch(error){$('access-error').textContent=error.message;$('access-error').classList.remove('hidden');}});
async function poll() {const started=Date.now();if(!document.hidden&&!manualHolding&&!app.busy){await refresh();if(!manualHolding&&!app.busy&&Date.now()-app.lastEvents>7000)await loadEvents().catch(()=>{});}setTimeout(poll,Math.max(250,2500-(Date.now()-started)));}
document.addEventListener('visibilitychange',()=>{laserSchedule();if(!document.hidden)refresh();});
$('laser-overlay').addEventListener('click',()=>{laserView.overlay=!laserView.overlay;drawMap();if(laserView.overlay)refresh();});
$('laser-rotate').addEventListener('click',()=>{laserView.mode=laserView.mode==='fixed'?'robot':'fixed';drawMap();});
(async()=>{await refresh();await loadSchedules().catch(()=>{});await loadEvents().catch(()=>{});setTimeout(poll,2500);})();

function renderTimezones(){
 const select=$('settings-timezone'),selected=select.value||app.settings?.timezone;select.replaceChildren();
 const zones=[...new Set([app.settings.timezone,...(app.settings.timezones||[])])].sort();let group=null,region='';
 for(const zone of zones){const next=zone.includes('/')?zone.split('/')[0]:'Weitere';if(next!==region){group=document.createElement('optgroup');group.label=next;select.append(group);region=next;}const option=document.createElement('option');option.value=zone;option.textContent=zone.replaceAll('_',' ');group.append(option);}
 select.value=selected;
}
function renderOptionValues(s){
 for(const [key,id] of [['over_ridge','settings-over-ridge'],['continue_clean','settings-continue-clean']]){const input=$(id);input.disabled=!s.options_editable||typeof s[key]!=='boolean';input.checked=s[key]===true;}
 $('settings-volume').disabled=!s.options_editable||!Number.isFinite(s.volume);$('audio-save').disabled=$('settings-volume').disabled;
 if(Number.isFinite(s.volume))$('settings-volume').value=s.volume;$('volume-value').textContent=Number.isFinite(s.volume)?`${s.volume}%`:'Nicht verfügbar';
 $('options-status').textContent=typeof s.over_ridge==='boolean'&&typeof s.continue_clean==='boolean'?'':'Warte auf Roboter-Einstellungen.';
}
function renderNtp(s){$('ntp-status').textContent=`${s.ntp_enabled?'Automatische Zeit':'Automatische Synchronisierung nicht bestätigt'} · ${{requested:'Synchronisierung angefordert…',running:'Synchronisiere…',success:'Synchronisiert',failed:'Synchronisierung fehlgeschlagen',idle:'Bereit'}[s.ntp_sync_status]||'Bereit'}`;$('ntp-sync').disabled=!s.editable||['requested','running'].includes(s.ntp_sync_status);}
function renderExperiments(s){
 $('experimental-auto-wakeup').checked=s.experimental_auto_wakeup===true;
 $('experimental-manual-control').checked=s.experimental_manual_control===true;
 for(const id of ['experimental-auto-wakeup','experimental-manual-control','experimental-save'])$(id).disabled=s.experimental_editable!==true;
 if(!s.experimental_editable)$('experimental-result').textContent='Experimentelle Konfiguration ungültig oder nicht verfügbar.';
}
async function loadSettings(){
 const s=await api('/api/settings');app.settings=s;$('settings-name').value=s.robot_name;$('settings-timezone').replaceChildren();renderTimezones();$('settings-timezone').value=s.timezone;$('settings-ntp-server').value=s.ntp_server||'';$('settings-area-unit').value=s.area_unit||'m2';
 $('settings-mode').textContent=s.simulated?'SIMULIERT':'LOKAL';$('settings-current-time').textContent=`${s.local_datetime.replace('T',' ')} · ${s.timezone}`;
 $('general-save').disabled=!s.editable||!s.options_editable||typeof s.over_ridge!=='boolean'||typeof s.continue_clean!=='boolean';
 $('ssh-submit').disabled=!s.ssh_available;renderExperiments(s);renderOptionValues(s);renderNtp(s);await Promise.all([loadVoices(),loadTelegram()]);
}
async function saveSetting(action,value,button){
 button.disabled=true;const result=$('settings-result');result.classList.add('hidden');
 try{
  const s=await api('/api/settings',{method:'PUT',body:JSON.stringify({action,value})});app.settings=s;
  const option=['volume','continue_clean','over_ridge'].includes(action);
  result.textContent=s.simulated?'In der Demo gespeichert.':option?'Gesendet. Warte auf Roboter-Bestätigung.':action==='ntp_sync'?'Synchronisierung angefordert.':'Gespeichert.';result.classList.remove('hidden');
  await refresh();renderNtp(s);
  if(option&&!s.simulated){let confirmed=false;for(let i=0;i<5;i++){await new Promise(resolve=>setTimeout(resolve,1300));const actual=await api('/api/settings');if(String(actual[action])===String(value)){confirmed=true;app.settings=actual;renderOptionValues(actual);break;}}result.textContent=confirmed?'Roboter-Einstellung bestätigt.':'Gesendet, aber nicht bestätigt. Vor erneutem Versuch aktualisieren.';}
  if(action==='ntp_sync'&&!s.simulated){for(let i=0;i<15;i++){await new Promise(resolve=>setTimeout(resolve,2000));const actual=await api('/api/settings');renderNtp(actual);if(['success','failed'].includes(actual.ntp_sync_status)){result.textContent=actual.ntp_sync_status==='success'?'Uhr synchronisiert.':'Synchronisierung fehlgeschlagen.';break;}}}
 }catch(error){result.textContent=error.message;result.classList.remove('hidden');}finally{button.disabled=false;}
}
// Submit changed fields only; preserve existing names accepted by the installer.
// Checkboxes remain drafts until Save.
async function saveSettingsGroup(formId,resultId,values,afterSave){
 const form=$(formId),result=$(resultId),controls=[...form.querySelectorAll('input,select,button')],disabled=controls.map(c=>c.disabled);
 const completed=[];controls.forEach(c=>c.disabled=true);result.textContent='Speichere…';
 try{
  let latest=app.settings;
  const changed=values.filter(([action,value])=>String(app.settings?.[action==='name'?'robot_name':action])!==String(value));
  for(const [action,value] of changed){latest=await api('/api/settings',{method:'PUT',body:JSON.stringify({action,value})});completed.push(action);}
  if(afterSave)await afterSave();
  app.settings=latest;await refresh();
  const options=changed.filter(([key])=>['volume','over_ridge','continue_clean'].includes(key));
  let confirmed=latest.simulated||!options.length;
  for(let i=0;!confirmed&&i<5;i++){await new Promise(resolve=>setTimeout(resolve,1300));const actual=await api('/api/settings');confirmed=options.every(([key,value])=>String(actual[key])===value);}
  result.textContent=confirmed?'Gespeichert.':'Gespeichert; Roboter-Optionen warten auf Bestätigung.';
 }catch(error){result.textContent=(completed.length?'Einige Einstellungen wurden gespeichert. ':'')+error.message+' Vor erneutem Versuch prüfen.';}
 finally{controls.forEach((c,i)=>c.disabled=disabled[i]);}
}
$('general-form').addEventListener('submit',e=>{
 e.preventDefault();
 const values=[['name',$('settings-name').value.trim()],['timezone',$('settings-timezone').value],['ntp_server',$('settings-ntp-server').value.trim()],['area_unit',$('settings-area-unit').value],['over_ridge',String($('settings-over-ridge').checked)],['continue_clean',String($('settings-continue-clean').checked)]];
 saveSettingsGroup('general-form','general-result',values);
});
$('experimental-form').addEventListener('submit',e=>{
 e.preventDefault();
 saveSettingsGroup('experimental-form','experimental-result',[
  ['experimental_auto_wakeup',String($('experimental-auto-wakeup').checked)],
  ['experimental_manual_control',String($('experimental-manual-control').checked)]
 ]);
});
$('settings-volume').addEventListener('input',()=>{$('volume-value').textContent=`${$('settings-volume').value}%`;});
const pendingVoices=new Map();let audioSaving=false;
$('audio-form').addEventListener('submit',async e=>{
 e.preventDefault();if(audioSaving)return;audioSaving=true;
 const pending=[...pendingVoices.entries()];
 await saveSettingsGroup('audio-form','audio-result',[['volume',$('settings-volume').value]],async()=>{
  for(const [name,change] of pending){
   if(change.restore)await api('/api/voices/restore',{method:'POST',body:JSON.stringify({name})});
   else {const data=await new Promise((resolve,reject)=>{const r=new FileReader();r.onload=()=>resolve(String(r.result).split(',')[1]);r.onerror=()=>reject(new Error('Datei konnte nicht gelesen werden: '+change.file.name));r.readAsDataURL(change.file);});await api('/api/voices',{method:'PUT',body:JSON.stringify({name,data})});}
   pendingVoices.delete(name);
  }
 });
 audioSaving=false;await loadVoices().catch(showError);
});
$('ntp-sync').addEventListener('click',e=>saveSetting('ntp_sync','',e.currentTarget));
let voiceObjectURL=null;
async function loadVoices(){app.voices=await api('/api/voices');renderVoices();}
function renderVoices(){
 const list=$('voices-list');list.replaceChildren();if(!app.voices?.available){list.textContent='Sprachdateien nicht verfügbar.';return;}
 const query=$('voice-search').value.toLowerCase();
 for(const item of [...app.voices.items].sort((a,b)=>a.name.localeCompare(b.name))){if(!item.name.toLowerCase().includes(query))continue;
  const row=document.createElement('div');row.className='voice-row';row.setAttribute('role','listitem');const title=document.createElement('strong');title.textContent=item.name;row.append(title);const actions=document.createElement('div');actions.className='voice-actions';
  const add=(text,fn)=>{const b=document.createElement('button');b.type='button';b.className='quiet-button';b.textContent=text;b.addEventListener('click',async()=>{b.disabled=true;try{await fn();}catch(error){showError(error);}finally{b.disabled=false;}});actions.append(b);return b;};
  add('Abspielen',async()=>{const r=await fetch(`/api/voices/${encodeURIComponent(item.name)}`,{headers:{Authorization:`Bearer ${app.key}`}});if(!r.ok)throw new Error('Sprachdatei konnte nicht geladen werden.');if(voiceObjectURL)URL.revokeObjectURL(voiceObjectURL);voiceObjectURL=URL.createObjectURL(await r.blob());const player=$('voice-player');player.src=voiceObjectURL;player.classList.remove('hidden');await player.play();});
  const upload=document.createElement('input');upload.type='file';upload.accept='.mp3,audio/mpeg';upload.hidden=true;row.append(upload);
  add('Ersetzen',()=>upload.click());
  upload.addEventListener('change',()=>{const file=upload.files[0];if(!file)return;if(file.size>app.voices.max_bytes){showError(new Error('Maximale MP3-Größe: 512 KB.'));return;}pendingVoices.set(item.name,{file});renderVoices();});
  const restore=add('Original wiederherstellen',()=>{pendingVoices.set(item.name,{restore:true});renderVoices();});restore.disabled=!item.original_available;
  const pending=pendingVoices.get(item.name);
  if(pending){const note=document.createElement('small');note.className='voice-pending';note.textContent=pending.restore?'Original beim Speichern wiederherstellen':`Beim Speichern: ${pending.file.name}`;row.append(note);add('Rückgängig',()=>{pendingVoices.delete(item.name);renderVoices();});}
  if(audioSaving)actions.querySelectorAll('button').forEach(b=>b.disabled=true);
  row.append(actions);list.append(row);
 }
}
$('voice-search').addEventListener('input',renderVoices);
$('ssh-form').addEventListener('submit',async e=>{e.preventDefault();const file=$('ssh-public-key').files[0];if(!file)return;if(file.size>8192){$('ssh-result').textContent='Öffentliche Schlüsseldatei bis 8 KB wählen.';return;}e.submitter.disabled=true;try{const result=await api('/api/ssh-keys',{method:'POST',body:JSON.stringify({public_key:await file.text()})});$('ssh-result').textContent=result.added?'Öffentlicher Schlüssel hinzugefügt. Bestehende Schlüssel bleiben erhalten.':'Dieser Schlüssel ist bereits installiert.';$('ssh-form').reset();}catch(error){$('ssh-result').textContent=error.message;}finally{e.submitter.disabled=false;}});

$('password-form').addEventListener('submit',async event=>{event.preventDefault();const next=$('password-new').value;if(next!==$('password-repeat').value){toast('Neue Passwörter stimmen nicht überein');return;}const button=event.submitter;button.disabled=true;try{await api('/api/access-key',{method:'PUT',body:JSON.stringify({current_key:$('password-current').value,new_key:next})});app.key=next;sessionStorage.setItem('zigma-key',next);$('password-form').reset();toast('Zugangspasswort geändert. Andere Tabs müssen sich neu anmelden.');await loadEvents();}catch(error){showError(error);}finally{button.disabled=false;}});

// Saved maps and master copies never replace the live control canvas.
const savedPreviewCache=new Map();
let savedCatalogGeneration=0,savedMapMutation=false;
function savedPreviewPixels(preview) {
 const w=preview.preview_width,h=preview.preview_height,hex=preview.pixels;
 if(preview.orientation!=='row0_top_v2'||preview.encoding!=='occupancy-u8-hex'||!Number.isInteger(w)||!Number.isInteger(h)||w<1||h<1||w>400||h>400||typeof hex!=='string'||hex.length!==w*h*2||!/^[0-9a-f]+$/.test(hex))throw new Error('Ungültige oder veraltete Kartenvorschau. Seite neu laden.');
 const rgba=new Uint8ClampedArray(w*h*4);
 for(let i=0;i<w*h;i++){const value=parseInt(hex.slice(i*2,i*2+2),16),offset=i*4;const colour=value===0?[235,238,233]:[value,value,value];rgba.set([...colour,255],offset);}
 return rgba;
}
async function showSavedPreview(item,card,generation) {
 const button=card.querySelector('.saved-preview-button'),canvas=card.querySelector('canvas'),note=card.querySelector('.saved-preview-note');
 button.disabled=true;note.textContent='Gespeicherte Karte wird gelesen…';
 try {
  const key=previewKey(item);let preview=savedPreviewCache.get(key);
  if(!preview){preview=await api(item.uid?`/api/map-library/${item.uid}/preview`:`/api/maps/${item.id}/preview`);if(preview.id!==item.id||preview.revision!==item.revision||(item.uid&&preview.uid!==item.uid))throw new Error('Die gespeicherte Karte hat sich geändert. Katalog aktualisieren.');savedPreviewPixels(preview);savedPreviewCache.set(key,preview);}
  if(generation!==savedCatalogGeneration)return;
  canvas.width=preview.preview_width;canvas.height=preview.preview_height;canvas.getContext('2d').putImageData(new ImageData(savedPreviewPixels(preview),canvas.width,canvas.height),0,0);canvas.classList.remove('hidden');
  button.textContent='Vorschau geladen';note.textContent=item.uid?'Geschützte Kopie · wird beim Reinigen nicht verändert':'Gespeicherte Grundrissgeometrie';
 }catch(error){if(generation===savedCatalogGeneration){note.textContent=error.message;button.textContent='Vorschau laden';button.disabled=false;}}
}
function previewKey(item){return `${item.uid?'master:'+item.uid:'robot:'+item.id}:${item.revision}:row0_top_v2`;}
function newCopyId(){const bytes=new Uint8Array(16);crypto.getRandomValues(bytes);return Array.from(bytes,n=>n.toString(16).padStart(2,'0')).join('');}
function savedMapClearReady(item,catalog,status){return Boolean(catalog.clear_available&&item.id===catalog.native_active_id&&savedMapDeleteReady({...item,id:'other'},catalog,status));}
function savedMapDeleteReady(item,catalog,status){return Boolean(catalog.delete_available&&catalog.native_active_id&&item.id!==catalog.native_active_id&&status&&(status.fresh||(status.cache_available&&status.local_link_active))&&status.error==='NoError'&&['PileCharging','DirCharging','Standby','Hibernating','charging','idle'].includes(status.working_status));}
function confirmMapAction(title,detail,label,requiredText='',offerBackup=false){
 return new Promise(resolve=>{const dialog=$('map-action-dialog');$('map-action-title').textContent=title;$('map-action-detail').textContent=detail;$('map-action-confirm').textContent=label;$('map-action-backup-field').classList.toggle('hidden',!offerBackup);$('map-action-backup').checked=true;const typed=$('map-action-typed');typed.value='';typed.required=Boolean(requiredText);typed.pattern=requiredText;$('map-action-word').textContent=requiredText;$('map-action-typed-field').classList.toggle('hidden',!requiredText);dialog.returnValue='cancel';dialog.addEventListener('close',()=>resolve(dialog.returnValue==='confirm'),{once:true});dialog.showModal();});
}
async function mapMutation(button,work){
 if(savedMapMutation)return;savedMapMutation=true;button.disabled=true;const status=$('saved-maps-action-status');status.textContent='';
 try{status.textContent=await work();await loadSavedMaps();}catch(error){status.textContent=error.message;}finally{savedMapMutation=false;button.disabled=false;}
}
function mapCard(item,generation){
 const card=document.createElement('article');card.className='saved-map-card';
 card.innerHTML='<div class="saved-map-heading"><h2></h2><span class="tiny-badge hidden"></span></div><div class="saved-map-preview"><canvas class="hidden" role="img"></canvas><button class="quiet-button saved-preview-button">Vorschau laden</button><p class="saved-preview-note">Vorschau wird bei Bedarf geladen</p></div><p class="saved-map-details"></p><div class="saved-map-actions"></div>';
 card.querySelector('h2').textContent=item.name||`Karte ${item.id}`;card.querySelector('canvas').setAttribute('aria-label',`Gespeicherte Grundrissgeometrie für ${item.name||'Karte '+item.id}`);
 const at=item.uid?item.created_at:item.saved_at;card.querySelector('.saved-map-details').textContent=`${item.uid?'Kopiert':'Gespeichert'} ${dateFormat.format(new Date(at*1000))} · Karte ${item.id} · ${item.width} × ${item.height} Zellen`;
 card.querySelector('.saved-preview-button').addEventListener('click',()=>showSavedPreview(item,card,generation));return card;
}
function mapButton(parent,label,primary=false){const button=document.createElement('button');button.type='button';button.className=primary?'primary-button small':'quiet-button';button.textContent=label;parent.append(button);return button;}
function mapNameForm(card,item,save){
 const form=document.createElement('form');form.className='saved-map-name';form.innerHTML=`<label class="field">Name in ${appName()}<input maxlength="48" required autocomplete="off"></label><button type="submit" class="quiet-button">Namen speichern</button><p class="saved-name-result" role="status"></p>`;
 const input=form.querySelector('input');input.value=item.name||'';input.placeholder=`Karte ${item.id}`;input.setAttribute('aria-label',`Name für ${item.uid?'Master-Kopie':'Karte'} ${item.name||item.id}`);
 form.addEventListener('submit',event=>{event.preventDefault();mapMutation(form.querySelector('button'),()=>save(input.value.trim()));});card.querySelector('.saved-map-actions').append(form);return input;
}
function renderRobotMap(item,catalog,list,generation){
 const card=mapCard(item,generation),actions=card.querySelector('.saved-map-actions'),badge=card.querySelector('.tiny-badge');
 if(item.id===(catalog.native_active_id||catalog.last_observed_active_id)){badge.classList.remove('hidden');badge.textContent=catalog.native_active_id?'AKTIV · ROBOTER-CACHE':'ZULETZT AKTIV BEOBACHTET';}
 if(item.native_reference_id){const note=document.createElement('p');note.textContent=`Dateislot ${item.id} · Native Referenz ${item.native_reference_id}${catalog.reference_file_slot===item.id?' · Entspricht der zwischengespeicherten Referenz; Ausrichtung unbestätigt':catalog.reference_ambiguous?' · Referenz von mehreren Dateien geteilt':''}`;actions.append(note);}
 if(catalog.read_only){const note=document.createElement('p');const reference=catalog.native_map_reference;note.textContent='Gespeicherte Karte · schreibgeschützt · Position und Verlauf nicht verfügbar';
  if(reference&&/^[1-9][0-9]*$/.test(reference.id))note.textContent+=` · Roboter-Kartenreferenz ${reference.id} ${savedReferenceSlot(catalog)===item.id?'(zwischengespeicherte Referenz passt; Ausrichtung unbestätigt)':'(zwischengespeichert; nicht dieser Datei zugeordnet)'}`;actions.append(note);list.append(card);if(catalog.items.length===1)showSavedPreview(item,card,generation);return;}
 const input=mapNameForm(card,item,async name=>{await api('/api/maps/name',{method:'PUT',body:JSON.stringify({id:item.id,revision:item.revision,previous_name:item.name,name})});return `Name gespeichert in ${appName()}.`;});
 const save=mapButton(actions,'Master-Kopie speichern',true);save.disabled=!catalog.library_available;
 save.addEventListener('click',()=>mapMutation(save,async()=>{item.saveUid ||= newCopyId();await api('/api/map-library/save',{method:'POST',body:JSON.stringify({id:item.id,revision:item.revision,uid:item.saveUid,name:input.value.trim()||item.name||`Karte ${item.id}`})});return 'Master-Kopie separat auf dem Roboter gespeichert. Reinigung überschreibt sie nicht.';}));
 if(item.id===catalog.native_active_id){
  const clear=mapButton(actions,'Aktuelle Karte löschen · neu beginnen');clear.classList.add('destructive-map-button');clear.disabled=!savedMapClearReady(item,catalog,app.status);
  clear.addEventListener('click',async()=>{if(!await confirmMapAction('Aktuelle Roboter-Karte löschen?',`${item.name||'Karte '+item.id} wird aus der Navigation entfernt. Wähle, ob vorher eine geschützte Sicherung gespeichert wird; bestehende Master-Kopien bleiben erhalten. Plane die nächste Komplettreinigung zum Neukartieren ein und prüfe danach die Sperrzonen. Es startet keine Reinigung automatisch.`,'Karte löschen','CLEAR',true))return;
   const backup=$('map-action-backup').checked;
   mapMutation(clear,async()=>{item.clearUid ||= newCopyId();await api('/api/maps/clear',{method:'POST',body:JSON.stringify({id:item.id,revision:item.revision,active_id:catalog.native_active_id,uid:item.clearUid,name:`Vor Löschung · ${item.name||'Karte '+item.id}`.slice(0,48),confirm:true,backup,confirmation_text:'CLEAR'})});app.mapTag=null;app.map={available:false,reset_pending:true,warning:'Löschauftrag gesendet. Warte auf eine neue Karte.'};app.activeArea=null;app.selection=null;app.pendingZones=null;saveArea();setTool('pan');renderZones();drawMap();return `Löschauftrag gesendet. ${backup?'Sicherung behalten.':'Keine neue Sicherung gespeichert.'} Die alte Karte bleibt ausgeblendet, bis eine neue Roboter-Karte vorliegt; starte bei Bedarf selbst eine Komplettreinigung.`;});
  });
 }
 if(item.id!==catalog.native_active_id){
 const remove=mapButton(actions,'Vom Roboter löschen');remove.disabled=!savedMapDeleteReady(item,catalog,app.status);remove.title=item.id===catalog.native_active_id?'Die aktive Karte kann nicht gelöscht werden':'Erfordert einen freien Roboter und bestätigte Kartenidentität';
 remove.addEventListener('click',async()=>{if(!await confirmMapAction('Diese Roboter-Karte löschen?',`${item.name||'Karte '+item.id} wird aus dem Roboter-Katalog entfernt. Wähle, ob vorher eine geschützte Sicherung gespeichert wird. Bestehende geschützte Kopien bleiben erhalten.`,'Karte löschen','',true))return;
  const backup=$('map-action-backup').checked;
  mapMutation(remove,async()=>{item.deleteUid ||= newCopyId();await api('/api/maps/delete',{method:'POST',body:JSON.stringify({id:item.id,revision:item.revision,active_id:catalog.native_active_id,uid:item.deleteUid,name:`Sicherung · ${item.name||'Karte '+item.id}`.slice(0,48),confirm:true,backup})});return `Löschauftrag gesendet. ${backup?'Sicherung in der Master-Bibliothek behalten.':'Keine neue Sicherung gespeichert.'} Zum Bestätigen aktualisieren; Auftrag nicht automatisch wiederholen.`;});
 });
 }
 list.append(card);if(catalog.items.length===1||savedPreviewCache.has(previewKey(item)))showSavedPreview(item,card,generation);
}
function renderMasterMap(item,list,generation,catalog){
 const card=mapCard(item,generation),actions=card.querySelector('.saved-map-actions'),badge=card.querySelector('.tiny-badge');badge.classList.remove('hidden');badge.textContent=item.verified===false?'KOPIE PRÜFEN':item.deleted?'PAPIERKORB':item.kind==='reset_backup'?'VOR LÖSCHUNG':item.kind==='deletion_backup'?'LÖSCH-SICHERUNG':'MASTER-KOPIE';
 if(!item.deleted){
  const activate=mapButton(actions,'Master auf Roboter wiederherstellen',true);
  activate.disabled=item.verified===false||!catalog?.restore_available||!app.status||( !app.status.fresh&&!(app.status.cache_available&&app.status.local_link_active))||app.status.error!=='NoError';
  activate.title='Erfordert einen freien Roboter. Der Master bleibt geschützt; Arbeitskarten werden vor dem Ersetzen gesichert.';
  activate.addEventListener('click',async()=>{
   if(!await confirmMapAction('Diesen Master auf dem Roboter wiederherstellen?',`${item.name} (Karte ${item.id}) wird zur Arbeitskarte des Roboters, einschließlich der in dieser Kopie gespeicherten Einschränkungen. Arbeitskarten, die ersetzt werden, werden vorher gesichert. Diese Kopie nur im ursprünglichen Grundriss verwenden. Der Roboter startet keine Reinigung. Zum Fortfahren RESTORE eingeben.`,'Master wiederherstellen','RESTORE'))return;
   mapMutation(activate,async()=>{
    const result=await api('/api/map-library/activate',{method:'POST',body:JSON.stringify({uid:item.uid,version:item.version,active_id:catalog.restore_context.id,operation_uid:newCopyId(),active_backup_uid:newCopyId(),target_backup_uid:newCopyId(),confirm:true,confirmation_text:'RESTORE'})});
    if(result.accepted){app.mapTag=null;app.map={available:false,reset_pending:true,warning:'Master-Wiederherstellung gesendet. Warte auf native Bestätigung und eine neue Karte.'};app.activeArea=null;app.selection=null;app.pendingZones=null;saveArea();setTool('pan');renderZones();drawMap();}
    return 'Wiederherstellung gesendet. Keine Reinigung gestartet. Karten aktualisieren, um die native Bestätigung zu prüfen; Auftrag nicht automatisch wiederholen.';
   });
  });
  mapNameForm(card,item,async name=>{await api('/api/map-library/rename',{method:'POST',body:JSON.stringify({uid:item.uid,version:item.version,name})});return 'Master-Kopie umbenannt.';});
  const remove=mapButton(actions,'In den Papierkorb');remove.addEventListener('click',async()=>{if(!await confirmMapAction('Diese Kopie in den Papierkorb verschieben?',`${item.name} verlässt die Master-Bibliothek. Du kannst sie aus dem Papierkorb wiederherstellen. Die Roboter-Karte ist nicht betroffen.`,'In den Papierkorb'))return;
   mapMutation(remove,async()=>{await api('/api/map-library/trash',{method:'POST',body:JSON.stringify({uid:item.uid,version:item.version,confirm:true})});return 'Master-Kopie in den Papierkorb verschoben.';});
  });
 }else{
  const restore=mapButton(actions,'Kopie wiederherstellen',true);restore.addEventListener('click',()=>mapMutation(restore,async()=>{await api('/api/map-library/restore',{method:'POST',body:JSON.stringify({uid:item.uid,version:item.version})});return 'Kopie in die Master-Bibliothek wiederhergestellt. Die aktive Roboter-Karte wurde nicht geändert.';}));
  const purge=mapButton(actions,'Endgültig löschen');purge.addEventListener('click',async()=>{if(!await confirmMapAction('Diese Kopie endgültig löschen?',`${item.name} wird endgültig entfernt, um Speicher freizugeben. Dies kann nicht rückgängig gemacht werden. Andere Master-Kopien und die Roboter-Karte sind nicht betroffen.`,'Endgültig löschen'))return;
   mapMutation(purge,async()=>{await api('/api/map-library/purge',{method:'POST',body:JSON.stringify({uid:item.uid,version:item.version,confirm:true})});return 'Papierkorb-Kopie endgültig gelöscht.';});
  });
 }
 list.append(card);if(savedPreviewCache.has(previewKey(item)))showSavedPreview(item,card,generation);
}
function renderClearAllMaps(catalog,list){
 if(!catalog.clear_all_available)return;
 if(catalog.clear_all){const note=document.createElement('p');note.textContent=catalog.clear_all.phase==='catalog_empty_observed'?'Der native Katalog ist jetzt leer und seine Referenz null.':catalog.clear_all.phase==='not_sent'?'Der vorherige „Alle löschen“-Auftrag wurde nicht gesendet.':'„Alle löschen“ wurde angefordert; Abschluss nicht bestätigt. Zum Prüfen des Katalogs aktualisieren.';list.append(note);}
 const action=mapButton(list,'Alle Roboter-Karten löschen');action.classList.add('destructive-map-button');
 action.addEventListener('click',async()=>{
  if(!await confirmMapAction('ALLE Roboter-Karten löschen?','Dies entfernt den nativen Kartenkatalog und setzt die Navigation zurück. Bestehende Master-Kopien bleiben erhalten. Du kannst vorher eine geschützte Kopie jeder Karte speichern. Es startet keine Reinigung automatisch.','Alle Karten löschen','CLEAR ALL',true))return;
  const backup=$('map-action-backup').checked;
  await mapMutation(action,async()=>{await api('/api/maps/clear-all',{method:'POST',body:JSON.stringify({active_id:catalog.native_reference_id,operation_uid:newCopyId(),confirm:true,confirmation_text:'CLEAR ALL',backup})});app.mapTag=null;app.map={available:false,warning:'„Alle löschen“ gesendet; Abschluss nicht bestätigt.'};drawMap();return '„Alle löschen“-Auftrag gesendet. Abschluss nicht bestätigt; vor weiteren Kartenaktionen aktualisieren.';});
 });
}
async function loadSavedMaps() {
 const generation=++savedCatalogGeneration,status=$('saved-maps-status'),list=$('saved-maps-list'),masters=$('master-maps-list'),trash=$('master-trash-list'),libraryStatus=$('master-maps-status');
 status.textContent='Roboter-Karten werden gelesen…';libraryStatus.textContent='Master-Kopien werden gelesen…';$('refresh-saved-maps').disabled=true;list.replaceChildren();masters.replaceChildren();trash.replaceChildren();
 try{
  const [robotResult,libraryResult]=await Promise.allSettled([api('/api/maps'),api('/api/map-library')]);if(generation!==savedCatalogGeneration)return;
  const all=[];
  if(robotResult.status==='fulfilled'){const catalog=robotResult.value;all.push(...catalog.items);status.textContent=catalog.restoration?(catalog.restoration.phase==='native_restored'?'Nativer Kartenimport bestätigt. Aktive Rasterausrichtung nicht gesichert. Keine Reinigung gestartet.':catalog.restoration.phase==='new_map_observed'?'Master wiederhergestellt: nativer Erfolg und neue Karte bestätigt. Keine Reinigung gestartet.':catalog.restoration.phase==='superseded'?'Alte Wiederherstellung durch aktuelle Roboter-Karte ersetzt. Erfolg der Wiederherstellung nicht bestätigt.':catalog.restoration.phase==='restore_failed'?'Native Wiederherstellung fehlgeschlagen. Alte Geometrie bleibt ausgeblendet; Roboter vor erneutem Versuch prüfen.':'Master-Wiederherstellung ausstehend. Alte Geometrie ist ausgeblendet. Zum Prüfen aktualisieren.') :catalog.reset_pending?'Löschauftrag erfasst. Warte auf eine neue Roboter-Karte; alte Geometrie ist ausgeblendet.':`${catalog.items.length} gespeicherte Roboter-Karte${catalog.items.length===1?'':'n'}${catalog.unreadable_count?` · ${catalog.unreadable_count} nicht lesbare Datei${catalog.unreadable_count===1?'':'en'}`:''}`;renderClearAllMaps(catalog,list);for(const item of catalog.items)renderRobotMap(item,catalog,list,generation);}
  else status.textContent=robotResult.reason.message;
  if(libraryResult.status==='fulfilled'){const library=libraryResult.value;all.push(...library.items);const kept=library.items.filter(item=>!item.deleted),removed=library.items.filter(item=>item.deleted);kept.sort((a,b)=>b.created_at-a.created_at);
   libraryStatus.textContent=`${kept.length} geschützte Kopie${kept.length===1?'':'n'} · ${Math.ceil(library.used_bytes/1024)} KB von ${library.quota_bytes/1024/1024} MB · Bis zu ${library.max_copies} Kopien inklusive Papierkorb${library.unreadable_count?' · Einige Kopien konnten nicht geprüft werden':''}${library.orphan_count?' · Eine unvollständige Kopie muss geprüft werden':''}`;
   for(const item of kept)renderMasterMap(item,masters,generation,robotResult.status==='fulfilled'?robotResult.value:null);for(const item of removed)renderMasterMap(item,trash,generation,null);
   if(!kept.length)masters.textContent='Wenn die Karte stimmt, oben „Master-Kopie speichern“ wählen. Mehrere Versionen oder Etagen sind möglich.';
   if(!removed.length)trash.textContent='Papierkorb ist leer.';$('master-trash-count').textContent=String(removed.length);
  }else libraryStatus.textContent=libraryResult.reason.message;
  const keys=new Set(all.map(previewKey));for(const key of savedPreviewCache.keys())if(!keys.has(key))savedPreviewCache.delete(key);
 }finally{if(generation===savedCatalogGeneration)$('refresh-saved-maps').disabled=false;}
}
$('refresh-saved-maps').addEventListener('click',()=>loadSavedMaps().catch(showError));

function renderTelegram(s, fields=false) {
 if(fields){for(const key of ['finished','errors','map','activity','battery','system','commands','docking'])$(`telegram-${key}`).checked=!!s[key];$('telegram-token').value='';}
 $('telegram-token').placeholder=s.token_configured?'Gespeicherter Token · leer lassen zum Behalten':'Token aus BotFather einfügen';
 $('telegram-receiver').textContent=s.commands?`Befehle: ${s.receiver}`:'';
 $('telegram-chat').textContent=s.linked?`Chat: ${s.chat}`:'Kein Chat verknüpft';
 $('telegram-result').textContent=s.available?(s.status==='Ready'?'Bereit':s.status):'Telegram-Transport nicht verfügbar';
 $('telegram-save').disabled=!s.available;
 $('telegram-link').disabled=!s.available||!s.token_configured||s.busy;
 $('telegram-test').disabled=!s.available||!s.linked||s.busy||s.pending>0||!!s.pairing_code;
 $('telegram-pairing').classList.toggle('hidden',!s.pairing_code);
 $('telegram-command').value=s.pairing_code?`/link ${s.pairing_code}`:'';
}
async function loadTelegram(){renderTelegram(await api('/api/telegram'),true);}
$('telegram-form').addEventListener('submit',async e=>{
 e.preventDefault();$('telegram-save').disabled=true;
 const values={token:$('telegram-token').value.trim()};for(const key of ['finished','errors','map','activity','battery','system','commands','docking'])values[key]=$(`telegram-${key}`).checked;
 try {renderTelegram(await api('/api/telegram',{method:'PUT',body:JSON.stringify(values)}),true);}catch(error){$('telegram-result').textContent=error.message;}finally{$('telegram-save').disabled=false;}
});
for(const action of ['link','test'])$(`telegram-${action}`).addEventListener('click',async()=>{
 $(`telegram-${action}`).disabled=true;
 try{renderTelegram(await api(`/api/telegram/${action}`,{method:'POST',body:'{}'}));}catch(error){$('telegram-result').textContent=error.message;}
});
$('telegram-command').addEventListener('click',e=>e.target.select());
let telegramPolling=false;
setInterval(async()=>{
 if(app.page!=='settings'||document.hidden||!app.connected||telegramPolling)return;
 telegramPolling=true;try{renderTelegram(await api('/api/telegram'));}catch{}finally{telegramPolling=false;}
},3000);

$('telegram-select-commands').addEventListener('click',()=>{const field=$('telegram-botfather');field.focus();field.select();});

async function loadSoftware(){
 const status=$('software-status');status.textContent='Installierte Software wird geprüft…';$('installer-version').textContent='Lädt…';
 try{const data=await api('/api/about');$('installer-version').textContent=data.installer_version||'Nicht erfasst';const rows=[];
  for(const item of [...(data.items||[])].sort((a,b)=>a.name.localeCompare(b.name,'de',{sensitivity:'base',numeric:true}))){const row=document.createElement('tr'),name=document.createElement('td');
   const label=document.createElement('strong');label.textContent=item.name;const path=document.createElement('code');path.textContent=item.path;name.append(label,path);row.append(name);
   const date=item.compiled_at?new Date(item.compiled_at).toLocaleString('de-DE',{timeZone:robotTimezone}):item.prepared_at?'Paketiert '+new Date(item.prepared_at).toLocaleString('de-DE',{timeZone:robotTimezone}):'Nicht erfasst (Alt-Build)';
   for(const [heading,value] of [['Version',item.version||'Unbekannt'],['Build-Datum',date],['Status',item.status]]){const cell=document.createElement('td');cell.dataset.label=heading;cell.textContent=value;row.append(cell);}rows.push(row);
  }$('software-list').replaceChildren(...rows);status.textContent=data.available?'Installierte Dateien gegen das Release-Manifest geprüft. Datumsangaben in '+robotTimezone+'.':'Kein Release-Manifest installiert.';
 }catch(error){$('installer-version').textContent='Nicht verfügbar';status.textContent='Softwareversionen konnten nicht geprüft werden.';throw error;}
}


// Authenticated download: access key is never placed in a URL.
let norController=null,norUrls=[];
$('nor-cancel').addEventListener('click',()=>norController?.abort());
$('nor-start').addEventListener('click',async()=>{
  norUrls.forEach(url=>URL.revokeObjectURL(url));norUrls=[];$('nor-files').replaceChildren();
  norController=new AbortController();const timer=setTimeout(()=>norController.abort(),600000);
  $('nor-start').disabled=true;$('nor-cancel').hidden=false;$('nor-status').textContent='NOR wird schreibgeschützt geöffnet. Roboter ruhig halten…';
  try{
    const response=await fetch('/api/backup/nor',{headers:{Authorization:`Bearer ${app.key}`},signal:norController.signal});
    if(!response.ok){const error=await response.json();throw new Error(error.error||'Sicherung nicht verfügbar.');}
    if(!response.body)throw new Error('Streaming-Downloads werden von diesem Browser nicht unterstützt.');
    const result=await readNorBackup(response.body.getReader(),(phase,done,total)=>{$('nor-status').textContent=`${phase}: ${Math.floor(done/1048576)} / ${total/1048576} MiB`;});
    const name='zigma-nor-'+new Date().toISOString().replace(/[:.]/g,'-');
    for(const [suffix,body,type] of [['.bin',result.data,'application/octet-stream'],['.json',JSON.stringify(result.manifest,null,2),'application/json']]){
      const url=URL.createObjectURL(new Blob([body],{type}));norUrls.push(url);const a=document.createElement('a');a.href=url;a.download=name+suffix;a.textContent=suffix==='.bin'?'Geprüftes NOR speichern (32 MiB)':'Prüfmanifest speichern';a.className='primary-button fit';$('nor-files').append(a,document.createTextNode(' '));
    }
    $('nor-status').textContent='Geprüft: Beide vollständigen Lesevorgänge stimmen überein. Sicherung und Manifest unten speichern. SHA256: '+result.manifest.first_sha256;
  }catch(error){norController.abort();$('nor-status').textContent=error.name==='AbortError'?'Sicherung abgebrochen oder Zeitüberschreitung. Nichts gespeichert.':error.message;}
  finally{clearTimeout(timer);norController=null;$('nor-start').disabled=false;$('nor-cancel').hidden=true;}
});

// Hold-to-drive: one outstanding renewal, no background or retry loop.
const manualPad=(()=>{
 let active=null,waking=false;
 const available=work=>{const s=app.status;return app.connected&&!app.busy&&s?.mode==='commands'&&s.working_status===work&&s.error==='NoError'&&s.cache_available&&s.local_link_active;};
 function update(){
  const flags=app.status?.experimental,enabled=true,manual=enabled&&flags?.manual_control===true,auto=enabled&&flags?.auto_wakeup===true;
  $('manual-controls').classList.toggle('hidden',!manual);
  $('manual-wake').classList.toggle('hidden',!auto);
  if(active&&!manual)release('Manuelle Steuerung deaktiviert.');
  for(const button of document.querySelectorAll('[data-drive]'))button.disabled=!manual||waking||(active?active.button!==button||!active.pressed:!available('Standby'));
  $('manual-stop').disabled=!active;
  $('manual-wake').disabled=!auto||Boolean(active)||waking||!available('Hibernating');
 }
 const note=text=>{$('manual-status').textContent=text;};
 const request=(action,body,keepalive=false)=>api('/api/manual/'+action,{method:'POST',body:JSON.stringify(body),keepalive});
 async function finish(s){
  if(s.finishing||!s.session)return;
  s.finishing=true;
  try{
   let result=await request('stop',{session:s.session},true);
   note('Stopp angefordert; warte auf Controller-Ende.');
   const deadline=performance.now()+5000;
   while(result.state!=='ended'&&performance.now()<deadline){await new Promise(resolve=>setTimeout(resolve,150));result=await request('status',{session:s.session});}
   note(result.state==='ended'?(result.exit_code===0?(s.failure?'Gestoppt: '+s.failure+' Controller-Sitzung beendet.':'Controller-Sitzung beendet.'):`Manuelle Steuerung mit Code ${result.exit_code} beendet. ${result.detail||''}`):'Controller-Ende noch nicht bestätigt.');
  }catch(e){note('Controller-Ende unbestätigt: '+e.message);}
  finally{if(active===s){active=null;manualHolding=false;update();laserSchedule();}}
 }
 function release(reason){const s=active;if(!s)return;if(s.pressed&&typeof reason==='string'&&!s.failure)s.failure=reason;s.pressed=false;clearTimeout(s.timer);s.button?.classList.remove('pressed');finish(s);}
 async function renew(s){
  if(!s.pressed||active!==s)return;
  try{
   const result=await request('renew',{session:s.session,sequence:++s.sequence});
   if(!s.pressed||active!==s)return;
   if(result.state!=='awaiting_renewal')throw new Error('Manuelle Sitzung beendet');
   note('Richtung angefordert · zum Stoppen loslassen');
   s.timer=setTimeout(()=>renew(s),100);
  }catch(e){s.failure=e.message;release();}
 }
 async function press(button){
  if(app.status?.experimental?.manual_control!==true||active||waking||!available('Standby')||app.page!=='control'||document.hidden)return;
  const s={pressed:true,button,session:null,sequence:0,timer:null,finishing:false};active=s;manualHolding=true;update();laserSchedule();button.classList.add('pressed');note('Manuelle Sitzung wird vorbereitet…');
  try{
   const result=await request('start',{direction:button.dataset.drive});s.session=result.session;
   if(!s.pressed||document.hidden||app.page!=='control'){s.pressed=false;await finish(s);return;}
   await renew(s);
  }catch(e){note(e.message);s.pressed=false;button.classList.remove('pressed');if(s.session)await finish(s);else if(active===s){active=null;manualHolding=false;update();laserSchedule();}}
 }
 for(const button of document.querySelectorAll('[data-drive]')){
  button.addEventListener('pointerdown',e=>{if(e.button!==0)return;e.preventDefault();if(active)return;button.setPointerCapture(e.pointerId);press(button);});
  button.addEventListener('pointerup',()=>release());
  for(const event of ['pointercancel','lostpointercapture'])button.addEventListener(event,()=>release('Button-Interaktion abgebrochen ('+event+').'));
  button.addEventListener('keydown',e=>{if(e.key===' '||e.key==='Enter'){e.preventDefault();if(!e.repeat)press(button);}});
  button.addEventListener('keyup',e=>{if(e.key===' '||e.key==='Enter'){e.preventDefault();release();}});
  button.addEventListener('blur',()=>release('Button hat Fokus verloren.'));
  button.addEventListener('contextmenu',e=>e.preventDefault());
 }
 $('manual-wake').addEventListener('click',async()=>{
  if(app.status?.experimental?.auto_wakeup!==true||active||waking||!available('Hibernating'))return;
  waking=true;manualHolding=true;app.busy=true;update();laserSchedule();note('Roboter wird aufgeweckt…');
  try{await api('/api/manual/wake',{method:'POST',body:'{}',timeoutMs:25000});note('Aufwecken bestätigt. Warte auf Standby-Status.');}
  catch(e){note(e.message);}
  finally{waking=false;manualHolding=false;app.busy=false;update();laserSchedule();await refresh();}
 });
 $('manual-stop').addEventListener('click',release);
 $('manual-controls').addEventListener('toggle',()=>{if(!$('manual-controls').open)release('Manuelle Steuerung eingeklappt.');});
 window.addEventListener('blur',()=>release('Fenster hat Fokus verloren.'));window.addEventListener('pagehide',()=>release('Seite geschlossen.'));
 document.addEventListener('visibilitychange',()=>{if(document.hidden)release('Seite ausgeblendet.');});
 update();
 return {release,update};
})();
