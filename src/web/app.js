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
const app = { connected:false, page:'control', status:null, map:null, schedules:[], events:[], tool:'pan', selection:null, rooms:null, roomPick:[], roomLine:null, roomSplit:false,
  editingId:null, days:new Set([1,2,3,4,5]), busy:false, apiBusy:false, key:sessionStorage.getItem('zigma-key') || '',
  view:{zoom:1, panX:0, panY:0}, drag:null, lastEvents:0, activeArea:null, editingZone:null, zoneBase:null, pendingZones:null, areaQueue:[] };
try {const saved=JSON.parse(sessionStorage.getItem('zigma-area'));if(saved&&saved.rect&&!saved.rects)saved.rects=[saved.rect];if(saved&&Array.isArray(saved.rects)&&saved.rects.length&&saved.context&&Number.isFinite(saved.at))app.activeArea=saved;}catch{}
const dayNames = [t("app.sun.aed37d"),t("app.mon.0ed068"),t("app.tue.870b22"),t("app.wed.0ffcf3"),t("app.thu.daf4c7"),t("app.fri.d816c7"),t("app.sat.03a372")];
const dayFull = [t("app.sunday.e94fc5"),t("app.monday.dfcaa4"),t("app.tuesday.abfaa4"),t("app.wednesday.baa306"),t("app.thursday.d0cd70"),t("app.friday.60978e"),t("app.saturday.e7ca74")];
let robotTimezone='Europe/Madrid';
let dateFormat = new Intl.DateTimeFormat(t("app.en_gb.55bcb0"),{timeZone:'Europe/Madrid',weekday:'short',day:'numeric',month:'short',hour:'2-digit',minute:'2-digit'});
let timeFormat = new Intl.DateTimeFormat(t("app.en_gb.96f661"),{timeZone:'Europe/Madrid',hour:'2-digit',minute:'2-digit'});
const states = {charging:[t("app.at_the_dock.3f1ce0"),t("app.ready_for_the_next_clean.ff387b")],PileCharging:[t("app.at_the_dock.f9c340"),t("app.charging_for_the_next_clean.a65350")],
  cleaning:[t("app.cleaning.079d49"),t("app.cleaning_in_progress.788b92")],AutoClean:[t("app.cleaning.63066e"),t("app.cleaning_in_progress.5a4f7a")],PlanningRect:[t("app.cleaning_an_area.e98542"),t("app.selected_area_cleaning_in_progress.a8ad51")],
  paused:[t("app.paused.5d5835"),t("app.resume_when_you_are_ready.fa86c3")],Pause:[t("app.paused.5f1952"),t("app.resume_when_you_are_ready.6987e5")],returning:[t("app.returning_to_dock.0b8ea9"),t("app.looking_for_the_charging_dock.439cd0")],BackCharging:[t("app.returning_to_dock.d5aa93"),t("app.looking_for_the_charging_dock.578fbe")],
  idle:[t("app.ready.af82b3"),t("app.ready_to_start.b466c7")],Standby:[t('app.standby_label'),t("app.waiting_for_a_command.74a9fc")],unknown:[t("app.unconfirmed_state.beecd4"),t("app.waiting_for_recent_robot_data.1759b3")]};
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
 $('map-description').textContent=overlay?t("app.laser_simplified_map_alignment_preview.df1849"):t("app.laser_returns.bdc2b5");$('position-legend').textContent=t("app.robot_arrow_points_forward.bf0e8c");
 $('map-source').textContent=state==='unavailable'?(frame?'OFFLINE':t("app.no_data.28f5e0")):state==='changing'?t("app.updating.78badd"):t("app.retained.9736c6");
 $('map-empty').classList.add('hidden');
 $('laser-rotate').textContent=laserView.mode==='fixed'?t("app.fixed_frame.e69070"):t("app.robot_frame.7b21a3");
 $('laser-rotate').setAttribute('aria-pressed',String(laserView.mode==='fixed'));
 $('laser-rotate').title=t("app.switch_between_fixed_map_axes_and_robot_.b82371");
 $('laser-overlay').textContent=laserView.overlay?t("app.map_overlay_on.e3579b"):t("app.map_overlay_off.15c03b");
 $('laser-overlay').setAttribute('aria-pressed',String(laserView.overlay));
 $('map-freshness').textContent=(state==='unavailable'?(frame?t("app.offline_scan_older_than_3_s.a7bf1f"):t("app.no_scan_received_yet.7dcd3f")):state==='changing'?t("app.readings_changing.960f80"):t("app.last_scan_no_recent_changes.29e2f5"))+(laserView.mode==='fixed'&&!fixed?t("app.heading_unavailable_robot_frame.bfd99d"):fixed?t("app.fixed_map_axes.8acc44"):t("app.robot_facing_up.0999d7"))+(laserView.overlay&&!overlay?t("app.map_overlay_unavailable.77bed2"):'');
 $('map-instruction').textContent=t("app.drag_to_explore_scroll_to_zoom.a8555e");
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
  if(!response.ok) { if(response.status===401 && !$('access-dialog').open) $('access-dialog').showModal(); throw new Error(value.error || t("app.the_request_could_not_be_completed.2b13bd")); }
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
 if(page==='about'){loadSoftware().catch(showError);loadCredits().catch(showError);loadUpdate().catch(()=>{});}
 if(page==='settings') loadUpdate().catch(()=>{});
 window.scrollTo({top:0,behavior:'smooth'});
}
function showError(error) { toast(error.name==='AbortError'?t("app.the_connection_is_taking_too_long_no_com.3d5d7b"):error.message); }
function appName(){return 'Zigma Free';}
function renderBrand(){
 const name=appName();
 document.querySelectorAll('[data-app-name]').forEach(el=>{el.textContent=name;});
 document.title=`${name} - ${app.status.robot}`;
}
function syncFanPower(s){
 const level=[1,2,3].includes(s.fan_setting?.level)?s.fan_setting.level:s.fan?.level;
 if([1,2,3].includes(level)&&level!==app.reportedFan){app.reportedFan=level;$('clean-fan-power').value=String(level);}
}
function renderStatus() {
 manualPad.update();
 const s=app.status;if(!s)return;
 if(s.map_reset_pending){if(app.activeArea){app.activeArea=null;saveArea();}app.selection=null;app.areaQueue=[];app.pendingZones=null;app.mapTag=null;app.map={available:false,reset_pending:true,warning:s.map_restore?t("app.master_restoration_pending_waiting_for_n.5c95cb"):t("app.clear_request_recorded_waiting_for_a_new.85099b")};if(app.tool!=='pan')setTool('pan');}
 const area=nextAreaState(app.activeArea,s);if(area!==app.activeArea){app.activeArea=area;saveArea();drawMap();}
 if(s.timezone&&s.timezone!==robotTimezone){robotTimezone=s.timezone;dateFormat=new Intl.DateTimeFormat(t("app.en_gb.147aa4"),{timeZone:robotTimezone,weekday:'short',day:'numeric',month:'short',hour:'2-digit',minute:'2-digit'});timeFormat=new Intl.DateTimeFormat(t("app.en_gb.5f8c64"),{timeZone:robotTimezone,hour:'2-digit',minute:'2-digit'});}
 if($('settings-current-time'))$('settings-current-time').textContent=`${dateFormat.format(new Date(s.server_time*1000))} · ${robotTimezone}`;
 const feedback=s.command_feedback;
 const outcomes={running_reported:t("app.area_cleaning_reported_after_dispatch.52125e"),completion_reported:t("app.robot_reported_cleaning_completion_after.06535d"),ended_unconfirmed:t("app.area_activity_ended_completion_was_not_c.b7bbb7"),arrival_observed:t("app.fresh_position_observed_at_the_destinati.7178ad"),target_cache_observed:t("app.cached_position_is_near_the_destination_.0cfc8f"),unconfirmed_timeout:t("app.no_confirming_report_the_command_was_not.e7c103"),interrupted:t("app.robot_restarted_or_timing_changed_comple.984e0d"),error_reported:t("app.robot_reported_an_error_after_dispatch.7691b8")};
 if(feedback&&['goto','area_clean'].includes(feedback.action)&&outcomes[feedback.phase]&&(!app.pending||feedback.dispatched_at>=app.pending.at)){if(app.lastSpatialFeedback!==JSON.stringify(feedback)){app.lastSpatialFeedback=JSON.stringify(feedback);$('command-result').textContent=outcomes[feedback.phase];}if(feedback.phase!=='running_reported')app.pending=null;}
 const expected={area_clean:['PlanningRect'],clean:['AutoClean','PlanningRect','cleaning'],resume:['AutoClean','PlanningRect','cleaning'],pause:['Pause','paused','Standby','idle'],dock:['BackCharging','PileCharging','returning','charging']};
 if(app.pending&&s.command_feedback?.action===app.pending.action&&s.command_feedback?.dispatched_at>=app.pending.at&&s.command_feedback?.phase==='expected_state_reported'){$('command-result').textContent=t("app.robot_reported_the_requested_state_after.fbfb41");app.pending=null;}
 if(app.pending&&s.command_feedback?.action===app.pending.action&&s.command_feedback?.dispatched_at>=app.pending.at&&s.command_feedback?.phase==='error_reported'){$('command-result').textContent=t("app.robot_reported_an_error_after_dispatch_c.e79881");app.pending=null;}
 if(app.pending&&s.server_time-app.pending.at>30&&!(s.command_feedback?.action===app.pending.action&&s.command_feedback?.phase==='running_reported')){$('command-result').textContent=t("app.no_confirming_report_yet_the_command_was.d451f8");app.pending=null;}
 if(app.pending&&s.command_feedback?.action!==app.pending.action&&s.fresh&&s.observed_at>=app.pending.at&&expected[app.pending.action]?.includes(s.working_status)){$('command-result').textContent=tf("app.new_robot_report.d59a25", (states[s.working_status]||[s.working_status])[0]);app.pending=null;}
 const entry=states[s.working_status] || [s.working_status,t("app.state_reported_by_the_robot.2b5a7b")];
 renderBrand();
 $('robot-name').textContent=s.robot;$('breadcrumb-name').textContent=s.robot;
 $('summary-state').textContent=s.fresh?entry[0]:t("app.stale_data.89c5bb");$('robot-state-label').textContent=s.fresh?entry[0]:'';
 $('robot-state-detail').textContent=s.fresh?entry[1]:t("app.state_is_old_manual_commands_remain_avai.c87c90");
 if(Number.isInteger(s.vendor_state_code)) $('robot-state-detail').textContent=s.fresh?entry[1]:s.observed_at>0?tf("app.last_report.d06718", entry[0], dateFormat.format(new Date(s.observed_at*1000))):t("app.no_timestamped_robot_report_available.234e9b");
 if(s.telemetry_state==='cached'){ $('robot-state-label').textContent=tf("app.cached.424d7f", entry[0]); $('summary-state').textContent=t("app.cached_robot_state.b15d33"); $('robot-state-detail').textContent=s.local_link_active?t("app.robot_cache_read_successfully_local_link.67a432"):t("app.robot_cache_read_successfully_local_link.8c2e5a"); }
 if(s.telemetry_state==='missing')$('robot-state-detail').textContent=t("app.no_timestamped_robot_report_available.5ac71e");
 if(s.status_report_recent)$('robot-state-detail').textContent=tf("app.local_status_report_received_s_ago_senso.139a8e", s.status_report_age_s);
 if(s.telemetry_state==='clock_mismatch')$('robot-state-detail').textContent=t("app.robot_report_time_is_in_the_future_state.976583");
 $('battery').replaceChildren(document.createTextNode(Number.isFinite(s.battery_level)?String(s.battery_level):'—'),unit('%'));
 const wifi=s.wifi;const wifiAvailable=wifi?.available&&Number.isFinite(wifi.signal_dbm);
 $('wifi-signal').replaceChildren(document.createTextNode(wifiAvailable?String(wifi.signal_dbm):'—'),unit('dBm'));
 $('wifi-signal').title=wifiAvailable?t("app.current_wi_fi_signal_closer_to_0_is_stro.fcb647"):t("app.wi_fi_signal_unavailable.6a5c5a");
 $('battery').title=s.fresh?t("app.recent_robot_report.e7fdad"):t("app.last_reported_battery_current_value_unco.9c17e4");
 $('clean-area').title=$('clean-time').title=s.statistics_available===false?tf("app.statistics_units_unverified_raw_area_raw.22654e", s.vendor_clean_area_raw??'—', s.vendor_clean_time_raw??'—'):s.fresh?t("app.recent_robot_report.567f4f"):t("app.last_reported_statistics.23ddd3");
 $('battery-fill').style.height=`${Math.max(0,Math.min(100,s.battery_level || 0))}%`;
 $('clean-area').replaceChildren(document.createTextNode(Number.isFinite(s.clean_area_m2)?(s.clean_area_m2*(s.area_unit==='ft2'?10.7639104167:1)).toLocaleString(t("app.en_gb.65a651"),{maximumFractionDigits:1}):'—'),unit(s.area_unit==='ft2'?'ft²':'m²'));
 $('clean-time').replaceChildren(document.createTextNode(Number.isFinite(s.clean_time_s)?String(Math.floor(s.clean_time_s/60)):'—'),unit('min'));
 const demo=s.mode==='demo';$('mode-badge').textContent=demo?t("app.local_simulation.c16deb"):t("app.local_agent.b367fb");
 $('footer-note').textContent=demo?t("app.prototype_simulated_controls_and_data.0379fe"):t("app.local_control_check_the_state_after_send.d4caa0");
 $('local-note-text').textContent=demo?t("app.demo_with_simulated_data_no_robot_is_con.a484ea"):s.fresh?t("app.local_control.40755d"):t("app.last_reported_state.c8b0b6");
 $('connection-label').textContent=demo?t("app.prototype_connected.4cd33b"):t("app.agent_connected.2b6cc1");
 $('clock').textContent=timeFormat.format(new Date(s.server_time*1000));
 document.querySelector('.schedule-banner strong').textContent=tf("app.robot_local_time.30c2f1", robotTimezone);document.querySelector('.schedule-time-row strong').textContent=robotTimezone;
 const paused=['paused','Pause'].includes(s.working_status),cleaning=['cleaning','AutoClean','PlanningRect'].includes(s.working_status),docked=['charging','PileCharging'].includes(s.working_status);
 const mopping=s.accessory==='water_tank';
 renderMoppingOptions(s);
 $('accessory-badge').dataset.accessory=s.accessory||'unknown';
 $('accessory-badge').textContent=mopping?t("app.water_tank_mopping.16f610"):s.accessory==='dustbin'?t("app.dustbin_vacuuming.dc5df1"):t("app.accessory_unknown.3a1176");
 $('accessory-badge').title=mopping?tf("app.water_tank_detected.6a1b43", s.water?.name&&s.water.name!=='unknown'?tf("app.water_flow.748ff5", s.water.name):''):s.accessory==='dustbin'?t("app.dustbin_detected.42d0e4"):t("app.the_robot_has_not_reported_which_accesso.3ce1d5");
 $('clean-fan-field').classList.toggle('hidden',mopping);$('clean-water-field').classList.toggle('hidden',!mopping);
 syncFanPower(s);
 if(mopping&&[1,2,3].includes(s.water?.level)&&s.water.level!==app.reportedWater){app.reportedWater=s.water.level;$('clean-water-level').value=String(s.water.level);}
 $('primary-command-label').textContent=paused?(mopping?t("app.resume_mopping.3213a3"):t("app.resume_cleaning.844796")):mopping?t("app.start_mopping.25a25a"):s.accessory==='dustbin'?t("app.start_vacuuming.976f64"):t("app.start_cleaning.20b1bd");
 $('clean-fan-power').disabled=app.busy||!app.connected||!s.capabilities.basic_control;
 $('clean-water-level').disabled=$('accessory-recheck').disabled=app.busy||!app.connected||!s.capabilities.basic_control;
 $('primary-command').disabled=app.busy || !app.connected || !s.capabilities.basic_control;
 $('pause-command').disabled=app.busy || !app.connected || !s.capabilities.basic_control;
 $('dock-command').disabled=app.busy || !app.connected || !s.capabilities.basic_control;
 document.querySelector('[data-tool="goto"]').disabled=!gotoReady();
 document.querySelector('[data-tool="area"]').disabled=!editableMapFrame()||!app.map?.available||app.busy||Boolean(app.activeArea?.locked)||!app.connected||!s.capabilities.area_clean||!geometryIdle(s,true);
 const zoneButton=document.querySelector('[data-tool="zone"]');zoneButton.disabled=!zoneEditingReady();zoneButton.title=zoneEditingReady()?t("app.create_a_no_go_zone.a19df8"):!app.connected?t("app.connect_to_the_robot_first.139bcf"):!s.capabilities.map_edit?t("app.reload_the_page_to_load_the_zone_editor.6682e5"):!(s.fresh||(s.cache_available&&s.local_link_active))?t("app.waiting_for_recent_robot_status_and_loca.88312e"):app.activeArea?.locked?t("app.waiting_for_area_cleaning_to_finish.4210a6"):app.pendingZones?t("app.waiting_for_the_robot_to_confirm_the_pre.b53822"):t("app.zone_editing_requires_an_idle_robot_with.2d4b10");
}
// Configure both options with any accessory: Y-pattern can be prepared before
// fitting the tank, and DND is useful during vacuuming too.
function renderMoppingOptions(s){
 $('mopping-options').classList.toggle('hidden',false);
 for(const [key,id,label] of [['y_mop','clean-y-mop','y-mop-state'],['dnd','clean-dnd','dnd-state']]){
  const input=$(id),known=typeof s[key]==='boolean';
  input.checked=s[key]===true;input.indeterminate=!known;
  input.disabled=app.busy||!app.connected||!s.options_editable;
  $(label).textContent=known?tf("app.last_reported.a19540", s[key]?t("app.on.769f94"):t("app.off.8bea62")):t("app.state_unavailable.d9152d");
 }
}
async function sendMoppingOption(key,value){
 if(app.busy||!app.connected||!app.status?.options_editable||!['y_mop','dnd'].includes(key))return;
 app.busy=true;renderStatus();
 const result=$('mopping-options-result');result.textContent=t("app.sending.e654b1");
 try{
  const reply=await api('/api/commands',{method:'POST',body:JSON.stringify({action:'setoption',[key]:value})});
  result.textContent=t("app.sent_waiting_for_robot_feedback.a204fd");
  let confirmed=false;
  for(let i=0;i<5;i++){
   if(i)await new Promise(resolve=>setTimeout(resolve,1300));
   const actual=await api('/api/status');app.status=actual;renderStatus();
   if(actual[key]===value&&(reply.result==='simulated'||actual.options_read_at>=reply.dispatched_at)){confirmed=true;break;}
  }
  result.textContent=confirmed?(reply.result==='simulated'?t("app.updated_in_demo.ca6fbd"):t("app.robot_reports_the_requested_setting.32ead9")):t("app.sent_but_not_confirmed_check_the_robot_b.8d05f1");
 }catch(error){result.textContent=error.message+t("app.check_the_reported_state_before_retrying.7d8a05");}
 finally{app.busy=false;renderStatus();}
}
function sTime(){return app.status?.server_time || Math.floor(Date.now()/1000);}
function unit(text) { const el=document.createElement('small');el.textContent=text;return el; }
async function sendCommand(action,extra={}) {
 if(app.busy)return;app.busy=true;renderStatus();
 let dispatched=false;
 try { const result=await api('/api/commands',{method:'POST',body:JSON.stringify({action,...extra}),timeoutMs:['dock','goto'].includes(action)?25000:6500});
  dispatched=true;
  if(!['setfan','setwater'].includes(action))app.pending=result.result==='simulated'||['set_forbidden','room_split','room_merge'].includes(action)?null:{action,at:result.dispatched_at || sTime()};
  if(action==='area_clean'){app.areaQueue=[];app.activeArea={rects:extra.rects.map(r=>({...r})),context:extra.map_context,at:result.dispatched_at||sTime(),started:result.result==='simulated',locked:true};saveArea();setTool('pan');}
  const message=result.result==='simulated'?t("app.done_simulated_action.a2aecf"):action==='setfan'?t("app.fan_power_sent_cleaning_mode_unchanged.993dad"):action==='setwater'?(extra.recheck?t("app.water_flow_sent_the_robot_will_report_th.06aef0"):t("app.water_flow_sent_cleaning_mode_unchanged.a392e3")):action==='goto'?t("app.destination_dispatched_arrival_has_not_b.1c0c54"):['room_split','room_merge'].includes(action)?t('app.rooms_sent'):t("app.command_dispatched_waiting_for_robot_fee.e807ef");
  $('command-result').textContent=message;$('command-result').classList.remove('hidden');toast(message);
  await refresh();await loadEvents();return true;
 } catch(error) {
  // Dispatch failure (including an uncertain timeout): show the last reported flow.
  // A later telemetry update can still confirm a command that reached the robot.
  if(action==='setfan'&&!dispatched&&[1,2,3].includes(app.reportedFan))$('clean-fan-power').value=String(app.reportedFan);
  if(action==='setwater'&&!dispatched&&[1,2,3].includes(app.reportedWater))$('clean-water-level').value=String(app.reportedWater);
  $('command-result').textContent=error.message;$('command-result').classList.remove('hidden');showError(error);return false;
 } finally { app.busy=false;renderStatus(); }
}
async function refresh() {
 if(manualHolding||app.apiBusy)return;app.apiBusy=true;
 try { const previousDisplay=displayedMap();const previous=app.map;const previousPose=app.status?.navigation_pose;const status=await api('/api/status');if(manualHolding)return;const map=app.page==='control'&&(app.mapView!=='laser'||laserView.overlay)?await api('/api/map'):app.map;if(manualHolding)return;app.status=status;app.map=map;app.connected=true;if(app.mapView==='detailed')await loadDetailedMap();const nextDisplay=displayedMap();if(previousDisplay.geometry!==nextDisplay.geometry||JSON.stringify(mapContext(previousDisplay.map))!==JSON.stringify(mapContext(nextDisplay.map)))app.view={zoom:1,panX:0,panY:0};if(nextDisplay.geometry&&!editableMapFrame()&&app.tool!=='pan')setTool('pan');
  if((app.selection||app.areaQueue.length)&&JSON.stringify(app.selectionContext)!==JSON.stringify(mapContext(map))){app.selection=null;app.areaQueue=[];app.drag=null;app.selectionContext=null;renderSelection();toast(t("app.the_map_changed_draw_the_area_again.bfdf2e"));}
  updateZoneFeedback();
  if(app.tool==='rooms'&&!roomsReady())setTool('pan');
  if(app.page==='control'&&(app.tool==='rooms'||roomsWaiting()))await loadRooms().catch(()=>{});
  if(app.tool==='zone'&&app.selection&&app.zoneBase&&zoneSignature(app.zoneBase)!==zoneSignature(map?.zones||[])){setTool('pan');toast(t("app.zones_changed_on_the_robot_select_again.f84f83"));}
  $('connection-error').classList.add('hidden');renderStatus();renderSelection();renderZones();renderRooms();if(map!==previous||app.tool==='rooms'||displayedMap().geometry||app.mapView==='geometry'){drawMap();renderZones();}else if(map?.position_estimate||status.navigation_pose||previousPose){drawMap();}
 } catch(error) { app.connected=false;manualPad.release();$('connection-label').textContent=t("app.disconnected.668bef");$('connection-error').textContent=t("app.no_recent_agent_data_commands_are_not_re.881e49");$('connection-error').classList.remove('hidden');
  if(app.status) {app.status.fresh=false;renderStatus();$('connection-label').textContent=t("app.disconnected.7230a2");}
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
 if(!data.items.length){if(data.integrity_errors||data.unassociated_records){const note=document.createElement('p');note.textContent=t("app.records_are_present_but_none_can_be_asso.9e670b");host.append(note);}return;}
 const title=document.createElement('h2');title.textContent=t("app.cleaning_reports.b88c26");host.append(title);
 for(const report of [...data.items].sort((a,b)=>String(b.started).localeCompare(String(a.started)))){
  const row=document.createElement('article');row.className='activity-row cleaning-report';
  const body=document.createElement('div');body.className='report-content';const heading=document.createElement('strong'),details=document.createElement('p');
  const outcome={local_finish_reported:t("app.cleaning_finished_local_report.d090f1"),finished_reported:t("app.finish_reported_by_robot.2e2f65"),partial_reported:t("app.partial_cleaning_report.2dc646"),recorded_completion_unknown:t("app.cleaning_record_completion_unknown.0971c8"),conflicting_reports:t("app.conflicting_cleaning_records.2519d0")}[report.outcome]||t("app.cleaning_record.cbcfc4");
  heading.textContent=outcome;
  const units=app.status?.area_unit==='ft2';const stats=Number.isFinite(report.clean_area_m2)&&Number.isFinite(report.clean_time_s)?`${(report.clean_area_m2*(units?10.7639104:1)).toFixed(1)} ${units?'ft²':'m²'} · ${(report.clean_time_s/60).toFixed(0)} min`:report.source==='local_report'&&report.summary?t("app.statistics_in_saved_report.cbe854"):t("app.statistics_unavailable.e59094");
  details.textContent=`${report.started} → ${report.ended} · ${stats}${report.time_basis==='native_local_time_timezone_unknown'?t("app.robot_local_time_timezone_unknown.11795f"):''}`;
  body.append(heading,details);
  if(report.source==='local_report'&&report.summary){const summary=document.createElement('p');summary.textContent=report.summary;body.append(summary);}
  row.append(body);host.append(row);
  if(report.map_available){
   const button=document.createElement('button');button.className='secondary-button';button.textContent=t("app.view_cleaning_map.5e2190");body.append(button);
   button.addEventListener('click',async()=>{button.disabled=true;try{
    const map=await api(`/api/sessions/${report.id}/map`),canvas=document.createElement('canvas');canvas.width=map.width;canvas.height=map.height;canvas.className='cleaning-report-map';canvas.setAttribute('aria-label',t("app.historical_cleaning_map.e5ff31"));canvas.setAttribute('role','img');
    const ctx=canvas.getContext('2d'),image=ctx.createImageData(map.width,map.height),colors=[[237,243,240],[64,79,74],[220,228,224],[255,255,255]];
    map.cells.forEach((v,i)=>{image.data.set([...colors[v],255],i*4);});ctx.putImageData(image,0,0);
    ctx.strokeStyle='#087f71';ctx.lineWidth=1.5;ctx.beginPath();(map.path||[]).forEach((p,i)=>i?ctx.lineTo(p.x,p.y):ctx.moveTo(p.x,p.y));ctx.stroke();body.append(canvas);button.remove();
   }catch(error){button.disabled=false;showError(error);}});
  }
 }
 if(data.integrity_errors||data.unassociated_records){const note=document.createElement('p');note.textContent=t("app.some_records_could_not_be_associated_rel.54a21a");host.append(note);}
}
async function loadEvents() {
 if(manualHolding)return;
 const data=await api('/api/events');if(manualHolding)return;app.events=data.items;$('recent-events').replaceChildren(...data.items.slice(0,2).map(e=>eventElement(e,true)));
 $('activity-list').replaceChildren(...data.items.map(e=>eventElement(e)));app.lastEvents=Date.now();if(app.page==='activity')await loadCleaningReports();
}
function daySummary(days) {
 if(days.length===7)return t("app.every_day.8f1b75");if([1,2,3,4,5].every(d=>days.includes(d))&&days.length===5)return t("app.monday_to_friday.839609");
 return [1,2,3,4,5,6,0].filter(d=>days.includes(d)).map(d=>dayNames[d]).join(' · ');
}
async function loadSchedules() { const data=await api('/api/schedules');app.schedules=data.items;app.scheduleSongs=data.songs||[];renderSchedules(data); }
function scheduleActionLabel(job){return job.action==='random_song'?t("app.random_song.e0bf4b"):job.action==='play_song'?tf("app.play_song.b056a5", job.song):job.action==='custom_command'?tf("app.custom_command.736dfd", job.command):job.action==='dock'?t("app.return_to_dock.66ed40"):job.action==='reboot'?t("app.reboot_robot.4213d2"):job.action==='restore_master'?tf("app.restore_master.3facea", job.master_name||t("app.unavailable_copy.bd0a28")):tf("app.full_clean_fan.832c78", job.fan_power??3);}
function renderExternalCron(data){
 const list=$('external-cron-list');list.replaceChildren();
 $('external-cron-status').textContent=data.external_available?tf("app.entries_outside_read_only.9d55a0", data.external_entries.length, appName(), data.external_truncated?t("app.more_entries_are_available_in_the_raw_ta.4dfcd4"):''):(data.external_error||t("app.robot_crontab_is_unavailable.afa7ce"));
 for(const entry of data.external_entries||[]){const card=document.createElement('article');card.className='external-cron-entry';const label=document.createElement('strong'),raw=document.createElement('pre');label.textContent=entry.label||t("app.custom_command.79a5d5");raw.textContent=entry.raw;card.append(label,raw);list.append(card);}
 if(data.external_available&&!data.external_entries.length)list.textContent=t("app.no_additional_entries.9a4828");
}
function renderSchedules(data) {
 $('schedule-count').textContent=String(app.schedules.filter(j=>j.enabled).length);
 $('cron-preview').textContent=data.crontab_raw??data.cron_preview;$('cron-table-title').textContent=data.crontab_raw!==undefined?t("app.robot_crontab_raw.8b40c0"):t("app.generated_crontab_block.44ba62");renderExternalCron(data);
 $('schedule-installation').textContent=data.installed?t("app.cron_is_running_schedules_installed_on_t.f0ce70"):data.cron?.available&&!data.cron?.running?t("app.cron_is_installed_but_not_running_saving.8ac041"):app.status?.mode==='demo'?t("app.schedules_are_saved_in_this_prototype_no.b8cd04"):t("app.schedules_saved_crontab_installation_pen.1e2f92");
 const list=$('schedule-list');list.replaceChildren();
 if(!app.schedules.length) {
  const empty=document.createElement('div');empty.className='empty-schedules';empty.innerHTML=tf("app.span_span_h2_no_schedules_h2_button_clas.620b3b", icon('calendar'));empty.querySelector('button').addEventListener('click',()=>openSchedule());list.append(empty);
 }
 for(const job of app.schedules) {
  const row=document.createElement('article');row.className=`schedule-row${job.enabled?'':' off'}`;
  const hour=document.createElement('div');hour.className='schedule-hour';hour.textContent=job.time;
  const info=document.createElement('div'),title=document.createElement('h3'),days=document.createElement('p');title.textContent=job.label;days.textContent=`${daySummary(job.days)} · ${scheduleActionLabel(job)}${job.execution_method==='direct_control'?t("app.direct_cron_command.237244"):job.last_result?tf("app.last.f6a929", job.last_result.replaceAll('_',' ')):''}`;info.append(title,days);
  const next=document.createElement('div');next.className='schedule-next';const small=document.createElement('small');small.textContent=t("app.next_run.05f41e");next.append(small,document.createTextNode(job.next_run?dateFormat.format(new Date(job.next_run*1000)):t("app.disabled.55c91b")));
  const actions=document.createElement('div');actions.className='schedule-row-actions';
  const toggle=document.createElement('button');toggle.className=`switch${job.enabled?' on':''}`;toggle.role='switch';toggle.setAttribute('aria-checked',String(job.enabled));toggle.setAttribute('aria-label',`${job.enabled?t("app.desactivar.31dcfb"):t("app.activar.0131d8")} ${job.label}`);
  toggle.addEventListener('click',()=>saveSchedules(app.schedules.map(x=>x.id===job.id?{...x,enabled:!x.enabled}:x)));
  const edit=document.createElement('button');edit.className='icon-button';edit.innerHTML=icon('edit');edit.setAttribute('aria-label',tf("app.edit.1cc5a7", job.label));edit.addEventListener('click',()=>openSchedule(job));
  const remove=document.createElement('button');remove.className='icon-button';remove.innerHTML=icon('trash');remove.setAttribute('aria-label',tf("app.delete.99ef4f", job.label));remove.addEventListener('click',()=>{if(window.confirm(tf("app.delete_schedule.edcae1", job.label)))saveSchedules(app.schedules.filter(x=>x.id!==job.id));});
  actions.append(toggle,edit,remove);row.append(hour,info,next,actions);list.append(row);
 }
 const next=app.schedules.filter(j=>j.enabled&&j.next_run).sort((a,b)=>a.next_run-b.next_run)[0];
 $('next-routine-time').textContent=t("app.at_your_own_pace.a1aad6");
 // Use the server epoch with an explicit timezone, not the browser weekday.
 if(next)$('next-routine-time').textContent=new Intl.DateTimeFormat(t("app.en_gb.9c0e44"),{timeZone:robotTimezone,weekday:'long',hour:'2-digit',minute:'2-digit'}).format(new Date(next.next_run*1000));
 $('next-routine-detail').textContent=next?next.label:t("app.no_schedules_yet.fbbd55");
}
function schedulePayload(job){const {id,label,time,days,enabled,action,confirm_action,master_uid,master_revision,master_name,fan_power,song,command}=job;return {id,label,time,days,enabled,action:action||'clean',confirm_action:Boolean(confirm_action),master_uid,master_revision,master_name,...((action||'clean')==='clean'&&fan_power!==undefined?{fan_power}:{}),...(action==='play_song'?{song}:{}),...(action==='custom_command'?{command}:{})};}
async function saveSchedules(items) {
 if(app.busy)return false;app.busy=true;
 const clean=items.map(schedulePayload);
 try { const data=await api('/api/schedules',{method:'PUT',body:JSON.stringify({items:clean})});app.schedules=data.items;renderSchedules(data);await loadEvents();toast(data.installed?t("app.schedules_installed_in_crontab.e6bde8"):t("app.schedules_saved_check_cron_status.1c920d"));return true;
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
 $('schedule-action-note').textContent=action==='random_song'?t("app.plays_a_random_mp3_using_play_random_son.3feb2e"):action==='play_song'?t("app.plays_the_selected_file_from_the_songs_f.7e23b3"):action==='custom_command'?t("app.runs_your_shell_command_as_root_on_the_r.9deb97"):action==='dock'?t("app.stops_cleaning_and_returns_to_the_base_a.da6cb3"):action==='reboot'?t("app.reboots_both_controllers_directly_at_the.3d0500"):restore?t("app.restores_this_protected_copy_without_sta.fa916d"):t("app.sends_zigmactl_clean_directly_at_the_sel.12e28e");
}
$('schedule-action').addEventListener('change',()=>{$('schedule-action-confirm').checked=false;updateScheduleAction();});
async function openSchedule(job=null) {
 let copies=[];try{copies=(await api('/api/map-library')).items.filter(copy=>!copy.deleted&&copy.verified!==false);}catch(error){/* Full clean and reboot remain available if the library is unavailable. */}
 const select=$('schedule-master');select.replaceChildren();for(const copy of copies){const option=document.createElement('option');option.value=copy.uid;option.textContent=tf("app.map.4b478a", copy.name, copy.id);option.dataset.revision=copy.revision;select.append(option);}
 if(!copies.length||job?.master_uid&&!copies.some(copy=>copy.uid===job.master_uid)){const option=document.createElement('option');option.value=job?.master_uid||'';option.textContent=job?.master_uid?t("app.saved_copy_unavailable_choose_another.3ff5fd"):t("app.no_verified_master_copies.dd9e31");option.dataset.revision=job?.master_revision||'';select.prepend(option);}
 if(job?.master_uid)select.value=job.master_uid;
 $('schedule-song').value=job?.song||'';$('schedule-command').value=job?.command||'';const songs=$('schedule-song-list');songs.replaceChildren();for(const name of [...(app.scheduleSongs||[])].sort()){const option=document.createElement('option');option.value=name;songs.append(option);}
 $('schedule-fan-power').value=String(job?.fan_power??3);$('schedule-action').value=job?.action||'clean';$('schedule-action-confirm').checked=Boolean(job?.confirm_action);updateScheduleAction();
 app.editingId=job?.id??null;app.days=new Set(job?.days || [1,2,3,4,5]);$('schedule-dialog-title').textContent=job?t("app.edit_schedule.01950b"):t("app.new_schedule.936006");$('schedule-label').value=job?.label || '';$('schedule-time').value=job?.time || '09:30';$('schedule-error').classList.add('hidden');renderDays();$('schedule-dialog').showModal();
}
$('schedule-form').addEventListener('submit',async event=>{event.preventDefault();const label=$('schedule-label').value.trim();if(!app.days.size||!label){$('schedule-error').textContent=t("app.choose_at_least_one_day_and_enter_a_name.2bb638");$('schedule-error').classList.remove('hidden');return;}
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
 app.detailBusy=true;app.detailError=t("app.reading_saved_occupancy.ad29fb");
 try {
  let id=app.map?.map_id,referenceId=null,standalone=false;const frameBefore=app.map?.map_id;
  if(!id||!/^\d+$/.test(String(id))){const catalog=await api('/api/maps');if(catalog.reset_pending)throw new Error(t("app.map_change_pending.d7bc29"));id=catalog.native_active_id;const slot=savedReferenceSlot(catalog);if(!id&&slot!==null){id=slot;referenceId=catalog.native_reference_id;}if(!id&&catalog.items?.length===1&&(catalog.read_only||catalog.items[0].read_only)){id=catalog.items[0].id;standalone=true;}}
  if(!id||!/^\d+$/.test(String(id)))throw new Error(t("app.no_saved_active_map_is_available.86a692"));
  id=String(id);const preview=await api(`/api/maps/${encodeURIComponent(id)}/preview`);
  if(preview.id!==id||(referenceId&&preview.native_reference_id!==referenceId))throw new Error(t("app.saved_map_identity_changed.d382e1"));
  if(app.mapView!=='detailed'||app.map?.reset_pending||app.status?.map_reset_pending||(standalone?app.map?.map_id!==frameBefore:referenceId?(app.map?.map_id!==frameBefore||app.status?.native_map_reference?.id!==referenceId):(app.map?.map_id&&String(app.map.map_id)!==id)))return;
  if(app.detailMap?.revision!==preview.revision||app.detailMap?.map_id!==id||app.detailMap?.reference_id!==referenceId||app.detailMap?.bound_frame!==(standalone?frameBefore:undefined)){const pixels=savedPreviewPixels(preview),raster=document.createElement('canvas');raster.width=preview.preview_width;raster.height=preview.preview_height;raster.getContext('2d').putImageData(new ImageData(pixels,raster.width,raster.height),0,0);app.detailMap={available:true,map_id:id,reference_id:referenceId,standalone_saved_preview:standalone,bound_frame:standalone?frameBefore:undefined,revision:preview.revision,width:raster.width,height:raster.height,raster,grid_origin:preview.grid_origin,preview_step:preview.preview_step,resolution_m:preview.resolution_m};}
  app.detailError='';
 }catch(error){app.detailMap=null;app.detailError=error.name==='AbortError'?t("app.saved_map_read_timed_out.ad75f8"):error.message;}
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
 if(!pose||!Array.isArray(pose.map_origin)||pose.map_origin.length!==2||![pose.x,pose.y,...pose.map_origin].every(Number.isFinite))return t("app.robot_position_unavailable.061c80");
 const degrees=((pose.heading*180/Math.PI+90)%360+360)%360;
 const heading=Number.isFinite(pose.heading)?tf("app.heading.c433a2", (Math.round(degrees*10)/10%360).toFixed(1)):t("app.heading_unavailable.fb3a32");
 const quality=pose.quality||'cached';
 return tf('app.pose_position',(pose.x-pose.map_origin[0]).toFixed(1),(pose.y-pose.map_origin[1]).toFixed(1),heading,['reported','estimated','recorded','cached'].includes(quality)?t('app.pose_quality_'+quality):quality);
}
function renderRobotPose(){
 $('robot-coordinates').textContent=robotPoseText(selectedRobotPosition(app.map,app.status));
}
function drawMap() {
 renderRobotPose();
 if(app.hoverScreen)showMapCoordinates(app.hoverScreen);else $('map-coordinates').textContent='X: —  Y: —';
 const canvas=$('map'),bounds=canvas.getBoundingClientRect();if(!bounds.width||!bounds.height)return;const ratio=Math.min(devicePixelRatio || 1,2);canvas.width=Math.round(bounds.width*ratio);canvas.height=Math.round(bounds.height*ratio);const ctx=canvas.getContext('2d');ctx.scale(ratio,ratio);ctx.clearRect(0,0,bounds.width,bounds.height);
 document.querySelector('.map-panel').classList.toggle('detailed-view',app.mapView==='detailed');document.querySelector('.map-panel').classList.toggle('laser-view',app.mapView==='laser');$('laser-rotate').classList.toggle('hidden',app.mapView!=='laser');$('laser-overlay').classList.toggle('hidden',app.mapView!=='laser');document.querySelector('.map-panel h2').textContent=app.mapView==='laser'?t("app.live_lidar.4374b8"):t("app.your_map.4870e2");if(app.mapView==='laser'){drawLaser(ctx,bounds);return;}
 const display=displayedMap();let map=display.map;const geometryOnly=display.geometry;document.querySelector('.map-panel').classList.toggle('detailed-view',Boolean(display.detailed));$('map-empty').classList.toggle('hidden',Boolean(map?.available));if(!map?.available){$('map-empty').textContent=app.map?.reset_pending?app.map.warning:app.mapView==='detailed'?(app.detailError||t("app.saved_occupancy_is_not_available_yet.3ba446")):app.mapView==='geometry'?t("app.usable_path_data_is_not_available_yet.7fd9e6"):t("app.the_map_is_not_available_yet.ba6505");$('map-description').textContent=app.map?.reset_pending?t("app.waiting_for_a_new_robot_map.94873b"):t("app.map_unavailable.91fbb0");$('position-legend').textContent=t("app.position_unavailable.c08ff5");$('map-source').textContent=t("app.unavailable.cc1f15");$('map-freshness').textContent=app.map?.reset_pending?t("app.old_map_hidden_during_map_change.9257c3"):'';return;}
 let g=geometry();if(display.detailed){ctx.imageSmoothingEnabled=false;ctx.drawImage(map.raster,g.left,g.top,map.width*g.scale,map.height*g.scale);$('map-description').textContent=editableMapFrame()?t("app.detailed_occupancy_editing_in_the_curren.7cf61f"):t("app.detailed_occupancy_saved_map_read_only.6cb753");$('map-source').textContent=t("app.saved_grid.3952cf");$('map-freshness').textContent=t("app.saved_occupancy_overlays_unavailable_for.857ead");$('position-legend').textContent=t("app.position_unavailable.743b81");const overlay=detailedOverlayGeometry(map,app.map,app.status,g);if(!overlay)return;g=overlay;map=app.map;ctx.save();const frame=geometry();ctx.beginPath();ctx.rect(frame.left,frame.top,display.map.width*frame.scale,display.map.height*frame.scale);ctx.clip();}
 if(!geometryOnly){
 if(app.gridCache?.cells!==map.cells){const raster=document.createElement('canvas');raster.width=map.width;raster.height=map.height;const paint=raster.getContext('2d'),palette=['#fafaf5','#b8c3af','#d9bd8b',null];for(let y=0;y<map.height;y++)for(let x=0;x<map.width;x++){const color=palette[map.cells[y*map.width+x]];if(color){paint.fillStyle=color;paint.fillRect(x,y,1,1);}}app.gridCache={cells:map.cells,raster};}
 ctx.imageSmoothingEnabled=false;ctx.drawImage(app.gridCache.raster,g.left,g.top,map.width*g.scale,map.height*g.scale);
 } else if(!display.detailed){ctx.strokeStyle="#b8c3af";ctx.setLineDash([4,4]);ctx.strokeRect(g.left,g.top,map.width*g.scale,map.height*g.scale);ctx.setLineDash([]);}
 if(map.path?.length){ctx.beginPath();map.path.forEach((p,i)=>{const q=toScreen(p,g);i?ctx.lineTo(q.x,q.y):ctx.moveTo(q.x,q.y);});ctx.strokeStyle='#b4a181';ctx.lineWidth=1.7;ctx.setLineDash([3,4]);ctx.stroke();ctx.setLineDash([]);}
 for(const zone of visibleMapZones(map))drawZone(ctx,zone,g);
 if(app.tool==='rooms'&&!geometryOnly&&!display.detailed&&roomsAligned())drawRooms(ctx,g);
 if(editableMapFrame()&&app.activeArea?.locked&&JSON.stringify(app.activeArea.context)===JSON.stringify(mapContext(map)))app.activeArea.rects.forEach((r,i)=>drawRect(ctx,r,g,'#398bdf',true,app.activeArea.rects.length>1?i+1:null));
 if(editableMapFrame()&&app.tool==='area')app.areaQueue.forEach((r,i)=>drawRect(ctx,r,g,'#398bdf',true,i+1));
 if(editableMapFrame()&&app.selection){if(app.tool==='wall')drawZone(ctx,wallZone(app.selection),g);else drawRect(ctx,app.selection,g,app.tool==='area'?'#398bdf':'#e89435',false,app.tool==='area'&&app.areaQueue.length?app.areaQueue.length+1:null);}
 if(map.dock){const p=toScreen(map.dock,g);ctx.fillStyle='#819572';ctx.beginPath();ctx.roundRect(p.x-6,p.y-4,12,9,2);ctx.fill();ctx.strokeStyle='#f7f8f2';ctx.lineWidth=1.5;ctx.beginPath();ctx.moveTo(p.x-3,p.y);ctx.lineTo(p.x+3,p.y);ctx.stroke();}
 const marker=selectedRobotPosition(map,geometryOnly&&!display.detailed?{...app.status,navigation_pose:null}:app.status);const nav=marker?.source==='navigation_memory'?marker:null;const estimate=marker?.quality==='estimated';
 if(marker){const p=toScreen(marker,g);ctx.fillStyle=nav?'#487b98':marker&&marker.quality!=='recorded'?'#436b53':'#b4a181';ctx.shadowBlur=10;ctx.shadowColor='#456a4433';ctx.beginPath();ctx.arc(p.x,p.y,6,0,Math.PI*2);ctx.fill();ctx.shadowBlur=0;ctx.strokeStyle='#fff';ctx.lineWidth=2;ctx.stroke();ctx.beginPath();ctx.arc(p.x,p.y,10,0,Math.PI*2);ctx.strokeStyle='#456a4425';ctx.lineWidth=2;ctx.stroke();}
 if(nav){const p=toScreen(nav,g);ctx.strokeStyle='#487b98';ctx.lineWidth=2.5;ctx.beginPath();ctx.moveTo(p.x,p.y);ctx.lineTo(p.x+18*Math.cos(nav.heading),p.y+18*Math.sin(nav.heading));ctx.stroke();}
 document.querySelector('.legend-robot').style.background=nav?'#487b98':marker&&marker.quality!=='recorded'?'#436b53':'#b4a181';
 $('position-legend').textContent=nav?t("app.navigation_position_cached.d93b02"):marker?.quality==='reported'?t("app.reported_position.bbaf69"):estimate?t("app.position_estimate_updating.2d1684"):marker?t("app.last_recorded_point_not_live.832ece"):t("app.position_unavailable.036e44");
 $('map-description').textContent=map.source==='synthetic'?t("app.an_example_home_without_private_data.03fef1"):t("app.map_received_from_the_agent.dad0f3");$('map-source').textContent=map.source==='synthetic'?t("app.simulated.40f7a2"):t("app.local_map.8c0e3c");$('map-freshness').textContent=map.source==='synthetic'?t("app.simulated_data.509c08"):(nav?t("app.navigation_pose_and_heading_from_cache_p.c92a76"):(map.warning || t("app.last_received_path_freshness_unknown.c2732b")));
 if(geometryOnly&&!display.detailed){$('map-description').textContent=app.status?.working_status==='Relocation'?t("app.relocating_path_view.873d25"):app.mapView==='geometry'?t("app.path_read_only.692a72"):t("app.current_map_unavailable_showing_path.816abe");$('map-source').textContent=map.source==='local_core_geometry'?t("app.received_path.20d7a4"):t("app.cached_path.b886a5");$('map-freshness').textContent=map.frame==='native_geometry_bounds'?t("app.native_zone_geometry_units_and_measureme.74f5c8"):t("app.path_and_available_zones_measurement_tim.97521c");}
 if(display.detailed){ctx.restore();$('map-description').textContent=editableMapFrame()?t("app.detailed_occupancy_editing_in_the_curren.112542"):t("app.detailed_occupancy_saved_map_read_only.e4dc0c");$('map-source').textContent=t("app.saved_grid_overlays.557702");$('map-freshness').textContent=t("app.saved_occupancy_cached_overlays_alignmen.4054c8");}

}
function drawZone(ctx,zone,g){if(zone.kind==='virtual_wall'&&zone.points?.length===2){const a=toScreen(zone.points[0],g),b=toScreen(zone.points[1],g);ctx.beginPath();ctx.moveTo(a.x,a.y);ctx.lineTo(b.x,b.y);ctx.strokeStyle='#ba6d5d';ctx.lineWidth=2.5;ctx.stroke();return;}if(!Array.isArray(zone.points)){drawRect(ctx,zone,g,'#c47e6c',true);return;}if(zone.points.length!==4)return;const color=zone.can_clean?'#c79a51':'#ba6d5d';ctx.beginPath();zone.points.forEach((p,i)=>{const q=toScreen(p,g);i?ctx.lineTo(q.x,q.y):ctx.moveTo(q.x,q.y);});ctx.closePath();ctx.fillStyle=`${color}33`;ctx.strokeStyle=color;ctx.lineWidth=1.6;ctx.fill();ctx.stroke();}
function drawRect(ctx,r,g,color,saved,label=null) {const a=toScreen({x:r.x,y:r.y},g);ctx.fillStyle=`${color}1c`;ctx.fillRect(a.x,a.y,r.width*g.scale,r.height*g.scale);ctx.strokeStyle=color;ctx.lineWidth=1.4;ctx.setLineDash(saved?[]:[5,3]);ctx.strokeRect(a.x,a.y,r.width*g.scale,r.height*g.scale);ctx.setLineDash([]);if(label!==null){ctx.fillStyle=color;ctx.font='600 11px system-ui,sans-serif';ctx.textBaseline='top';ctx.fillText(String(label),a.x+3,a.y+3);}}
function gotoReady() {
 const s=app.status;return Boolean(app.connected&&!app.busy&&!app.activeArea?.locked&&!app.pendingZones&&editableMapFrame()&&app.map?.available&&!app.map.reset_pending&&!s?.map_reset_pending&&s?.capabilities.goto&&(s.fresh||(s.cache_available&&s.local_link_active))&&s.error==='NoError'&&['Standby','Hibernating','Pause','CleanDone','PileCharging','DirCharging','idle','charging','paused'].includes(s.working_status));
}
function setTool(tool) {
 if(tool==='wall'&&(!zoneEditingReady()||!app.status?.capabilities.virtual_walls))return;
 if(tool==='goto'&&!gotoReady())return;
 if(tool==='rooms'&&!roomsReady())return;
 if(tool!=='pan'&&!editableMapFrame())return;
 if(tool==='area'&&(app.busy||app.activeArea?.locked))return;
 // Keep the entire area draft, including its map context, on tool reselection.
 if(tool==='area'&&app.tool==='area')return;
 if((tool==='zone'||tool==='wall')&&!zoneEditingReady())return;
 app.editingZone=null;app.zoneBase=(tool==='zone'||tool==='wall')?structuredClone(app.map.zones||[]):null;if(tool==='zone')$('zone-restriction').value='all';
 if(tool!=='area'||app.tool!=='area')app.areaQueue=[];
 clearRooms();app.tool=tool;app.selection=null;app.drag=null;canvas.style.cursor='';renderSelection();renderRooms();if(tool==='rooms')loadRooms().then(()=>{renderRooms();drawMap();}).catch(showError);document.querySelectorAll('.map-tool').forEach(el=>el.classList.toggle('selected',el.dataset.tool===tool));document.querySelector('.map-stage').classList.toggle('drawing',tool!=='pan');$('map-instruction').textContent=tool==='pan'?t("app.drag_to_explore_scroll_to_zoom.a22dfc"):tool==='area'?t("app.draw_the_rectangle_you_want_to_clean.f81d73"):tool==='goto'?t("app.click_a_point_to_send_the_robot_there.91b584"):tool==='rooms'?t('app.rooms_instruction'):tool==='wall'?t("app.drag_between_the_two_wall_endpoints.04f52c"):t("app.draw_a_no_go_zone.4420d7");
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
 app.areaQueue.forEach((r,index)=>{const chip=document.createElement('span');chip.className='zone-chip area-chip';const label=document.createElement('span');label.textContent=tf("app.area.28865a", index+1);label.title=tf("app.map_cells.8fada3", r.width, r.height);const remove=document.createElement('button');remove.textContent='×';remove.setAttribute('aria-label',tf("app.remove_area.5f9d64", index+1));remove.disabled=app.busy;remove.addEventListener('click',()=>{app.areaQueue.splice(index,1);if(!app.areaQueue.length&&!app.selection)app.selectionContext=null;renderSelection();drawMap();});chip.append(label,remove);list.append(chip);});
}
function renderSelection() {
 const unclassified=app.status?.capabilities.zone_restriction_classes===false;if(unclassified)$('zone-restriction').value='all';$('zone-restriction-field').classList.toggle('hidden',app.tool!=='zone'||unclassified);
 const wall=app.tool==='wall';for(const key of ['width','height']){$(`rect-${key}`).min=wall?'-2048':'2';$(`rect-${key}`).parentElement.firstChild.textContent=wall?(key==='width'?t("app.end_x_offset.331568"):t("app.end_y_offset.2ff60a")):(key==='width'?t("app.width.5618f4"):t("app.height.f0b949"));}
 renderAreaList();
 const area=app.tool==='area',queued=area?app.areaQueue.length:0,limit=area?areaLimit():1;
 $('selection-panel').classList.toggle('hidden',!app.selection&&!queued);$('add-area').classList.add('hidden');if(!app.selection&&!queued)return;const r=app.selection;
 $('selection-coordinates').classList.toggle('hidden',!r);
 const rects=areaRects(),total=rects.length;
 if(r)$('map-instruction').textContent=wall?t("app.drag_the_line_to_move_it_drag_elsewhere_.dc8516"):tf("app.drag_inside_the_rectangle_to_move_it_dra.b7b79f", area?t("app.blue.075764"):t("app.orange.58b9fc"));else $('map-instruction').textContent=queued<limit?tf("app.draw_area_of_up_to_or_clean_the_you_have.ce398a", queued+1, limit, queued===1?t("app.area.97af33"):t("app.areas.e4eae8")):tf("app.maximum_of_areas_reached.1f8655", limit);
 $('selection-title').textContent=wall?(app.editingZone===null?t("app.new_virtual_wall.b5496f"):tf("app.edit_wall.e6dfb3", app.editingZone+1)):app.tool==='zone'?(app.editingZone===null?t("app.new_no_go_zone.bc0a0f"):tf("app.edit_zone.badd82", app.editingZone+1)):limit>1?(r?tf("app.area_of_up_to.48b185", queued+1, limit):tf("app.selected.f7aebc", queued, queued===1?t("app.area.b72085"):t("app.areas.d78163"))):t("app.selected_area.24b401");$('selection-size').textContent=r?tf("app.map_cells.5691db", r.width, r.height):'';
 if(r)for(const key of ['x','y','width','height'])$(`rect-${key}`).value=String(Math.round(r[key]));
 $('add-area').classList.toggle('hidden',!area||limit<2||!r);$('add-area').disabled=app.busy||!r||r.width<2||r.height<2||queued+1>=limit;
 $('apply-selection').textContent=wall?t("app.save_wall.0383b0"):app.tool==='zone'?t("app.save_zone.53b62e"):total>1?tf("app.clean_areas.bf8056", total):t("app.clean_this_area.92ad11");$('apply-selection').disabled=app.busy||!app.connected||((app.tool==='zone'||wall)&&!zoneEditingReady())||(r&&(wall?Math.hypot(r.width,r.height)<1:r.width<2||r.height<2))||(area&&(total<1||total>limit||app.activeArea?.locked||!app.status?.capabilities.area_clean||!geometryIdle(app.status,true)));
}
function zoneEditingReady() {const s=app.status;return Boolean(!app.map?.zones_read_only&&editableMapFrame()&&app.connected&&!app.busy&&!app.pendingZones&&!app.activeArea?.locked&&s?.capabilities.map_edit&&(s.mode==='demo'||app.map?.zones_available)&&(s.fresh||(s.cache_available&&s.local_link_active))&&s.error==='NoError'&&geometryIdle(s));}
function zoneSignature(zones) {return JSON.stringify((zones||[]).map(z=>{const points=z.points||rectangleZone(z,{}).points,xy=points.map(p=>[snapGridCell(p.x),snapGridCell(p.y)]),variants=[];for(const order of [xy,[...xy].reverse()])for(let i=0;i<order.length;i++)variants.push(JSON.stringify([...order.slice(i),...order.slice(0,i)]));return {polygon:variants.sort()[0],can_clean:z.can_clean,can_mop:z.can_mop};}));}
function rectangleZone(rect,flags) {return {points:[{x:rect.x,y:rect.y},{x:rect.x,y:rect.y+rect.height},{x:rect.x+rect.width,y:rect.y+rect.height},{x:rect.x+rect.width,y:rect.y}],...flags};}
function snapGridCell(value) {return Number.isFinite(value)&&Math.abs(value-Math.round(value))<=0.00001?Math.round(value):value;}
function wallZone(r) {return {kind:'virtual_wall',points:[{x:r.x,y:r.y},{x:r.x+r.width,y:r.y+r.height}],can_clean:null,can_mop:null};}
function wallSelection(a,b,map) {const clamp=(v,max)=>Math.max(0,Math.min(max-1,Math.round(v)));const x=clamp(a.x,map.width),y=clamp(a.y,map.height);return {x,y,width:clamp(b.x,map.width)-x,height:clamp(b.y,map.height)-y,wall:true};}
function zoneRectangle(z) {if(z.kind==='virtual_wall'&&z.points?.length===2){const [a,b]=z.points;return {x:a.x,y:a.y,width:b.x-a.x,height:b.y-a.y,wall:true};}const p=z.points?.map(v=>({x:snapGridCell(v.x),y:snapGridCell(v.y)}));if(!p)return {x:z.x,y:z.y,width:z.width,height:z.height};if(p.length!==4||p.some(v=>!Number.isInteger(v.x)||!Number.isInteger(v.y))||new Set(p.map(v=>v.x)).size!==2||new Set(p.map(v=>v.y)).size!==2||new Set(p.map(v=>`${v.x},${v.y}`)).size!==4)return null;const x=Math.min(...p.map(v=>v.x)),y=Math.min(...p.map(v=>v.y));return {x,y,width:Math.max(...p.map(v=>v.x))-x,height:Math.max(...p.map(v=>v.y))-y};}
function editZone(index) {if(!zoneEditingReady())return;const z=app.map.zones[index];if(z.read_only)return;const r=zoneRectangle(z);if(!r){toast(t("app.this_polygon_can_be_preserved_or_deleted.ff8b24"));return;}setTool(z.kind==='virtual_wall'?'wall':'zone');app.editingZone=index;app.selection=r;app.selectionContext=mapContext(app.map);$('zone-restriction').value=z.can_clean?'mop':z.can_mop?'vacuum':'all';renderSelection();drawMap();}
async function changeZone(operation,index=null) {
 if(!zoneEditingReady()||(index!==null&&app.map.zones[index]?.read_only))return false;
 const classified=app.status?.capabilities.zone_restriction_classes!==false;const flags={can_clean:classified&&$('zone-restriction').value==='mop',can_mop:classified&&$('zone-restriction').value==='vacuum'};
 const base=operation==='delete'?structuredClone(app.map.zones||[]):app.zoneBase,context=operation==='delete'?mapContext(app.map):app.selectionContext,rect=app.selection?{...app.selection}:null;
 if(!base)return false;const target=structuredClone(base);if(operation==='delete')target.splice(index,1);else {const z=app.tool==='wall'?wallZone(rect):rectangleZone(rect,flags);if(operation==='add')target.push(z);else target[index]=z;}
 if(app.status?.capabilities.virtual_walls)target.sort((a,b)=>Number(b.kind==='virtual_wall')-Number(a.kind==='virtual_wall'));
 const ok=await sendCommand('set_forbidden',{operation,index,rect,flags,...(app.tool==='wall'&&rect?{kind:'virtual_wall',line:wallZone(rect).points}:{}),base_zones:base,map_context:context});
 if(ok){app.pendingZones={target,base,context,at:Date.now()};setTool('pan');$('command-result').textContent=t("app.zone_update_sent_waiting_for_the_robot_m.1d565a");renderStatus();renderZones();updateZoneFeedback();}return ok;
}
function updateZoneFeedback() {const p=app.pendingZones;if(!p||!app.map?.available)return;const sameMap=JSON.stringify(p.context)===JSON.stringify(mapContext(app.map));if(sameMap&&zoneSignature(p.target)===zoneSignature(app.map.zones)){$('command-result').textContent=t("app.zones_confirmed_in_the_robot_map.7254c9");toast(t("app.zones_confirmed_by_the_robot.eee70c"));app.pendingZones=null;}else if(!sameMap||zoneSignature(p.base)!==zoneSignature(app.map.zones)||Date.now()-p.at>30000){$('command-result').textContent=t("app.zone_update_not_confirmed_exactly_review.57a971");toast(t("app.review_the_zones_returned_by_the_robot.dd8219"));app.pendingZones=null;}}
function renderZones() {
 document.querySelector('[data-tool=wall]').classList.toggle('hidden',!app.status?.capabilities.virtual_walls);
 const zones=app.map?.zones || [];const list=$('zone-list');list.classList.toggle('hidden',!zones.length);list.replaceChildren();
 zones.forEach((zone,index)=>{const chip=document.createElement('span');chip.className='zone-chip';const edit=document.createElement('button');edit.textContent=`${zone.kind==='virtual_wall'?t("app.wall.a53e1b"):t('app.zone_label')} ${index+1}`;edit.setAttribute('aria-label',tf("app.edit.15af7f", zone.kind==='virtual_wall'?t("app.wall.d1269e"):t("app.zone.3a7306"), index+1));edit.disabled=zone.read_only||!zoneEditingReady();edit.addEventListener('click',()=>editZone(index));chip.append(edit);const remove=document.createElement('button');remove.textContent='×';remove.setAttribute('aria-label',tf("app.remove.93dd20", zone.kind==='virtual_wall'?t("app.wall.a2bbd7"):t("app.zone.73f92f"), index+1));remove.title=tf("app.delete.e00282", zone.kind==='virtual_wall'?t("app.wall.d3e5f6"):t("app.zone.522d2c"), index+1);remove.disabled=zone.read_only||!zoneEditingReady();remove.addEventListener('click',()=>changeZone('delete',index));chip.append(remove);chip.title=zone.read_only?(zone.kind==='virtual_wall'?t("app.virtual_wall_read_only.b910a7"):t("app.forbidden_polygon_restriction_classes_un.6dc3be")):zone.kind==='virtual_wall'?t("app.virtual_wall_to_delete.e7b84b"):zone.can_clean?t("app.no_mopping.835538"):zone.can_mop?t("app.no_vacuuming.a89c91"):t("app.no_cleaning_or_mopping.3a98bc");list.append(chip);});
}
const roomPalette=['#6f9fd8','#e0a458','#7bb37b','#c97b9b','#8d82c9','#5fb3b0','#d1805f','#a3a35a'];
function roomColor(id){return roomPalette[Math.abs(Number(id))%roomPalette.length];}
function roomContextKey(c){return JSON.stringify([String(c?.map_id??''),c?.width,c?.height,c?.map_origin]);}
function roomsReady(){const d=displayedMap();return Boolean(app.status?.capabilities?.rooms&&app.connected&&(app.mapView||'map')==='map'&&!d.geometry&&!d.detailed&&app.map?.available&&!app.map.reset_pending);}
function roomsAligned(){return Boolean(app.rooms?.available&&Array.isArray(app.rooms.rooms)&&roomContextKey(app.rooms.map_context)===roomContextKey(mapContext(app.map)));}
function roomsWaiting(){return app.rooms?.operation?.phase==='waiting';}
function roomsEditable(){return Boolean(roomsAligned()&&app.rooms.editable&&app.connected&&!app.busy&&!app.activeArea?.locked&&!app.pendingZones);}
function roomAtPoint(p,rooms){if(!p)return null;for(const r of rooms||[]){const pts=r.points||[];let inside=false;for(let i=0,j=pts.length-1;i<pts.length;j=i++){const a=pts[i],b=pts[j];if((a.y>p.y)!==(b.y>p.y)&&p.x<(b.x-a.x)*(p.y-a.y)/(b.y-a.y)+a.x)inside=!inside;}if(inside)return r.room_id;}return null;}
function roomCentroid(points){let area=0,x=0,y=0;for(let i=0,j=points.length-1;i<points.length;j=i++){const p=points[j],q=points[i],c=p.x*q.y-q.x*p.y;area+=c;x+=(p.x+q.x)*c;y+=(p.y+q.y)*c;}if(Math.abs(area)<1e-9)return {x:points.reduce((sum,p)=>sum+p.x,0)/points.length,y:points.reduce((sum,p)=>sum+p.y,0)/points.length};return {x:x/(3*area),y:y/(3*area)};}
function toggleRoom(id){if(id===null||app.roomSplit)return;const i=app.roomPick.indexOf(id);if(i>=0)app.roomPick.splice(i,1);else app.roomPick.push(id);app.roomLine=null;renderRooms();drawMap();}
function clearRooms(){app.roomPick=[];app.roomLine=null;app.roomSplit=false;}
function drawRooms(ctx,g){
 for(const room of app.rooms.rooms){const pts=room.points;if(!pts?.length)continue;const picked=app.roomPick.indexOf(room.room_id),color=roomColor(room.room_id);
  ctx.beginPath();pts.forEach((p,i)=>{const q=toScreen(p,g);i?ctx.lineTo(q.x,q.y):ctx.moveTo(q.x,q.y);});ctx.closePath();ctx.fillStyle=color+(picked>=0?'66':'26');ctx.fill();ctx.strokeStyle=color;ctx.lineWidth=picked>=0?2.4:1.2;ctx.stroke();
  const c=toScreen(roomCentroid(pts),g),label=picked>=0&&app.roomPick.length>1?`${picked+1} · ${tf('app.rooms_label',room.room_id)}`:tf('app.rooms_label',room.room_id);
  ctx.font='600 11px system-ui,sans-serif';ctx.textAlign='center';ctx.textBaseline='middle';ctx.lineWidth=3;ctx.strokeStyle='#ffffffd9';ctx.strokeText(label,c.x,c.y);ctx.fillStyle='#253b32';ctx.fillText(label,c.x,c.y);ctx.textAlign='start';}
 if(app.roomLine){const a=toScreen(app.roomLine.a,g),b=toScreen(app.roomLine.b,g);ctx.beginPath();ctx.moveTo(a.x,a.y);ctx.lineTo(b.x,b.y);ctx.strokeStyle='#c0392b';ctx.lineWidth=2.5;ctx.setLineDash([6,4]);ctx.stroke();ctx.setLineDash([]);for(const p of [a,b]){ctx.beginPath();ctx.arc(p.x,p.y,4,0,Math.PI*2);ctx.fillStyle='#c0392b';ctx.fill();}}
}
function roomOutcomeText(op){
 if(op.phase==='applied')return t('app.rooms_applied');
 if(op.phase==='unconfirmed')return t('app.rooms_unconfirmed');
 if(op.phase==='unsaved')return t('app.rooms_unsaved');
 if(op.phase==='unchanged')return op.action==='room_split'?t('app.rooms_split_unchanged'):t('app.rooms_merge_unchanged');
 return null;
}
function roomsStatusText(){
 const r=app.rooms;if(!r)return t('app.rooms_loading');
 if(!r.available)return {unsupported:t('app.rooms_unsupported'),map_unavailable:t('app.rooms_map_unavailable'),rooms_unavailable:t('app.rooms_none'),rooms_malformed:t('app.rooms_malformed')}[r.reason]||t('app.rooms_none');
 if(!roomsAligned())return t('app.rooms_other_map');
 const op=r.operation,recent=op&&Number.isFinite(op.resolved_at)&&sTime()-op.resolved_at<60;
 if(op?.phase==='waiting')return t('app.rooms_waiting');
 if(recent){const outcome=roomOutcomeText(op);if(outcome)return outcome;}
 if(app.roomSplit)return app.roomLine?t('app.rooms_split_ready'):tf('app.rooms_split_draw',app.roomPick[0]);
 if(!r.editable)return t('app.rooms_not_idle');
 return tf('app.rooms_count',r.rooms.length);
}
function renderRooms(){
 document.querySelector('[data-tool=rooms]').classList.toggle('hidden',!app.status?.capabilities?.rooms);
 const show=app.tool==='rooms';$('rooms-panel').classList.toggle('hidden',!show);if(!show)return;
 const aligned=roomsAligned(),ids=new Set(aligned?app.rooms.rooms.map(r=>r.room_id):[]);app.roomPick=app.roomPick.filter(id=>ids.has(id));if(app.roomSplit&&app.roomPick.length!==1){app.roomSplit=false;app.roomLine=null;}
 $('rooms-status').textContent=roomsStatusText();
 const list=$('room-list');list.replaceChildren();
 if(aligned)for(const room of [...app.rooms.rooms].sort((a,b)=>a.room_id-b.room_id)){const chip=document.createElement('button');chip.type='button';chip.className='room-chip'+(app.roomPick.includes(room.room_id)?' selected':'');const swatch=document.createElement('i');swatch.style.background=roomColor(room.room_id);chip.append(swatch,tf('app.rooms_label',room.room_id));chip.setAttribute('aria-pressed',String(app.roomPick.includes(room.room_id)));chip.disabled=app.roomSplit;chip.addEventListener('click',()=>toggleRoom(room.room_id));list.append(chip);}
 const editable=roomsEditable(),n=app.roomPick.length,waiting=roomsWaiting();
 $('room-clean').textContent=n>1?tf('app.rooms_clean_n',n):t('app.rooms_clean');$('room-clean').disabled=!editable||n<1||app.roomSplit;
 $('room-merge').disabled=!editable||waiting||n!==2||app.roomSplit;
 $('room-split').textContent=app.roomSplit?t('app.rooms_split_apply'):t('html.rooms_split');$('room-split').disabled=!editable||waiting||n!==1||(app.roomSplit&&!app.roomLine);
 $('room-cancel').disabled=!n&&!app.roomSplit;
}
async function loadRooms(){
 const before=app.rooms?.operation;app.rooms=await api('/api/rooms');
 const after=app.rooms?.operation;if(before?.phase==='waiting'&&after&&after.phase!=='waiting'&&after.dispatched_at===before.dispatched_at){const outcome=roomOutcomeText(after);if(outcome)toast(outcome);}
}
async function sendRooms(action,extra){const ok=await sendCommand(action,{...extra,map_context:app.rooms.map_context});if(ok){clearRooms();await loadRooms().catch(()=>{});renderRooms();drawMap();}}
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
 if(app.tool==='rooms'){canvas.setPointerCapture(event.pointerId);app.drag=app.roomSplit?{mode:'roomline',a:{x:Math.max(0,Math.min(app.map.width,p.x)),y:Math.max(0,Math.min(app.map.height,p.y))}}:{mode:'roompick',pointerId:event.pointerId,point:p,screen:{x:event.clientX,y:event.clientY},pan:{x:app.view.panX,y:app.view.panY}};return;}
 if(app.tool==='goto'){if(!gotoReady())return;canvas.setPointerCapture(event.pointerId);app.drag={mode:'goto',pointerId:event.pointerId,screen:{x:event.clientX,y:event.clientY},context:mapContext(app.map)};return;}
 if((app.tool==='zone'||app.tool==='wall')&&!insideSelection(p,app.selection)&&zoneEditingReady()){const index=zoneAtPoint(p,app.map);if(index!==null)editZone(index);}
 const mode=app.tool==='pan'?'pan':insideSelection(p,app.selection)?'move':'draw';
 if(mode==='draw'){app.selectionContext=mapContext(app.map);if(app.tool==='zone'||app.tool==='wall')app.zoneBase=structuredClone(app.map.zones||[]);}
 canvas.setPointerCapture(event.pointerId);app.drag={mode,rect:app.selection?{...app.selection}:null,point:p,screen:{x:event.clientX,y:event.clientY},pan:{x:app.view.panX,y:app.view.panY}};
});
canvas.addEventListener('pointermove',event=>{
 app.hoverScreen={clientX:event.clientX,clientY:event.clientY};showMapCoordinates(event);
 const p=app.tool==='pan'?toGrid(event):toEditGrid(event);canvas.style.cursor=app.tool!=='pan'&&insideSelection(p,app.selection)?'move':'';if(!app.drag||!p)return;
 if(app.drag.mode==='roomline'){const clamp=(v,max)=>Math.max(0,Math.min(max,v));app.roomLine={a:app.drag.a,b:{x:clamp(p.x,app.map.width),y:clamp(p.y,app.map.height)}};renderRooms();drawMap();return;}
 if(app.drag.mode==='roompick'){if(app.drag.moved||Math.hypot(event.clientX-app.drag.screen.x,event.clientY-app.drag.screen.y)>6){app.drag.moved=true;app.view.panX=app.drag.pan.x+event.clientX-app.drag.screen.x;app.view.panY=app.drag.pan.y+event.clientY-app.drag.screen.y;drawMap();}return;}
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
canvas.addEventListener('pointerup',event=>{
 const d=app.drag;if(d?.mode==='roomline'&&app.roomLine&&Math.hypot(app.roomLine.b.x-app.roomLine.a.x,app.roomLine.b.y-app.roomLine.a.y)<2){app.roomLine=null;renderRooms();drawMap();}
 if(d?.mode!=='roompick'||d.moved||d.pointerId!==event.pointerId||!roomsAligned())return;toggleRoom(roomAtPoint(toEditGrid(event),app.rooms.rooms));
});
for(const type of ['pointercancel','lostpointercapture'])canvas.addEventListener(type,()=>app.drag=null);
canvas.addEventListener('pointerup',()=>app.drag=null);
canvas.addEventListener('pointerleave',()=>{app.hoverScreen=null;$('map-coordinates').textContent='X: —  Y: —';if(!app.drag)canvas.style.cursor='';});
canvas.addEventListener('wheel',event=>{event.preventDefault();app.view.zoom=Math.max(.65,Math.min(4,app.view.zoom*(event.deltaY<0?1.12:.9)));drawMap();},{passive:false});
canvas.addEventListener('keydown',event=>{if(event.key==='Escape'){app.selection=null;if(app.tool==='rooms')clearRooms();renderSelection();renderRooms();drawMap();}if(event.key==='+'||event.key==='='){app.view.zoom=Math.min(4,app.view.zoom*1.2);drawMap();}if(event.key==='-'){app.view.zoom=Math.max(.65,app.view.zoom/1.2);drawMap();}});
new ResizeObserver(drawMap).observe(canvas);
for(const key of ['x','y','width','height'])$(`rect-${key}`).addEventListener('input',()=>{if(!app.selection)return;const value=Number($(`rect-${key}`).value);if(!Number.isFinite(value))return;app.selection[key]=value;drawMap();});
$('apply-selection').addEventListener('click',async()=>{if(app.tool==='zone'||app.tool==='wall'){if(!app.selection)return;const ok=await changeZone(app.editingZone===null?'add':'update',app.editingZone);if(ok){app.selection=null;renderSelection();drawMap();}return;}
 const rects=areaRects().map(r=>({x:Math.round(r.x),y:Math.round(r.y),width:Math.round(r.width),height:Math.round(r.height)}));if(!rects.length)return;
 const ok=await sendCommand('area_clean',rects.length===1?{rect:rects[0],rects,map_context:app.selectionContext}:{rects,map_context:app.selectionContext});if(ok){app.selection=null;app.areaQueue=[];renderSelection();drawMap();}});
$('add-area').addEventListener('click',addArea);
$('room-cancel').addEventListener('click',()=>{clearRooms();renderRooms();drawMap();});
$('room-clean').addEventListener('click',()=>{if(app.roomPick.length)sendRooms('room_clean',{rooms:app.roomPick.map(room_id=>({room_id,times:1}))});});
$('room-merge').addEventListener('click',()=>{if(app.roomPick.length===2)sendRooms('room_merge',{room_ids:[...app.roomPick]});});
$('room-split').addEventListener('click',()=>{if(app.roomPick.length!==1)return;if(!app.roomSplit){app.roomSplit=true;app.roomLine=null;renderRooms();drawMap();return;}if(app.roomLine)sendRooms('room_split',{room_id:app.roomPick[0],line:[app.roomLine.a,app.roomLine.b]});});
$('cancel-selection').addEventListener('click',()=>{app.selection=null;app.areaQueue=[];renderSelection();drawMap();});
$('map-view').addEventListener('change',()=>{$('map-coordinates').textContent='X: —  Y: —';app.mapView=$('map-view').value;laserSchedule();app.detailMap=null;app.detailError='';app.view={zoom:1,panX:0,panY:0};setTool('pan');renderStatus();renderZones();drawMap();if(app.mapView==='detailed')loadDetailedMap();});
$('reset-map').addEventListener('click',()=>{app.view={zoom:1,panX:0,panY:0};drawMap();});
$('zoom-in').addEventListener('click',()=>{app.view.zoom=Math.min(4,app.view.zoom*1.2);drawMap();});$('zoom-out').addEventListener('click',()=>{app.view.zoom=Math.max(.65,app.view.zoom/1.2);drawMap();});
$('clean-fan-power').addEventListener('change',()=>sendCommand('setfan',{fan_power:Number($('clean-fan-power').value)}));
for(const option of ['y-mop','dnd']){
 const button=$(option+'-info'),tooltip=$(option+'-tooltip'),row=button.parentElement;
 const hide=()=>{tooltip.hidden=true;};
 const show=()=>{document.querySelectorAll('.option-tooltip').forEach(item=>{item.hidden=true;});tooltip.hidden=false;};
 button.addEventListener('pointerenter',event=>{if(event.pointerType==='mouse')show();});
 button.addEventListener('focus',show);
 button.addEventListener('click',show);
 row.addEventListener('pointerleave',()=>{if(document.activeElement!==button)hide();});
 button.addEventListener('blur',hide);
 document.addEventListener('pointerdown',event=>{if(!row.contains(event.target))hide();});
 document.addEventListener('keydown',event=>{if(event.key==='Escape')hide();});
}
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
$('copy-cron').addEventListener('click',async()=>{try{await navigator.clipboard.writeText($('cron-preview').textContent);toast(t("app.crontab_copied.0dde62"));}catch{toast(t("app.select_the_crontab_text_to_copy_it.598b8a"));}});
$('access-button').addEventListener('click',()=>$('access-dialog').showModal());$('close-access').addEventListener('click',()=>$('access-dialog').close());
$('clear-access').addEventListener('click',()=>{app.key='';laserSchedule();sessionStorage.removeItem('zigma-key');$('access-key').value='';$('access-dialog').close();refresh();});
$('access-form').addEventListener('submit',async event=>{event.preventDefault();app.key=$('access-key').value.trim();try{await api('/api/status');sessionStorage.setItem('zigma-key',app.key);laserSchedule();$('access-error').classList.add('hidden');$('access-dialog').close();await refresh();await loadSchedules();await loadEvents();}catch(error){$('access-error').textContent=error.message;$('access-error').classList.remove('hidden');}});
async function poll() {const started=Date.now();if(!document.hidden&&!manualHolding&&!app.busy){await refresh();if(!manualHolding&&!app.busy&&Date.now()-app.lastEvents>7000)await loadEvents().catch(()=>{});}setTimeout(poll,Math.max(250,2500-(Date.now()-started)));}
document.addEventListener('visibilitychange',()=>{laserSchedule();if(!document.hidden){refresh();loadUpdate().catch(()=>{});}});
$('laser-overlay').addEventListener('click',()=>{laserView.overlay=!laserView.overlay;drawMap();if(laserView.overlay)refresh();});
$('laser-rotate').addEventListener('click',()=>{laserView.mode=laserView.mode==='fixed'?'robot':'fixed';drawMap();});
(async()=>{await refresh();await loadSchedules().catch(()=>{});await loadEvents().catch(()=>{});await loadUpdate().catch(()=>{});setTimeout(poll,2500);})();

const updateState={data:null,polling:false,timer:null};
function updateCheckedText(value,success=false){
 const format=new Intl.DateTimeFormat(t("app.en_gb.55bcb0"),{timeZone:robotTimezone,weekday:'short',day:'numeric',month:'short',hour:'2-digit',minute:'2-digit'});
 const at=format.format(new Date(value*1000));
 const now=new Date(),today=new Intl.DateTimeFormat(t("app.en.8f379b"),{timeZone:robotTimezone,year:'numeric',month:'2-digit',day:'2-digit'}).format(now);
 const day=new Intl.DateTimeFormat(t("app.en.8f379b"),{timeZone:robotTimezone,year:'numeric',month:'2-digit',day:'2-digit'}).format(new Date(value*1000));
 const time=new Intl.DateTimeFormat(t("app.en_gb.96f661"),{timeZone:robotTimezone,hour:'2-digit',minute:'2-digit'}).format(new Date(value*1000));
 if(today===day)return tf(success?'app.update_last_success_today':'app.update_last_checked_today',time);
 return tf(success?'app.update_last_success':'app.update_last_checked',at);
}
function updateReleaseLink(data){
 if(!data?.latest_version)return null;
 if(typeof data.release_url==='string'&&data.release_url.startsWith('https://github.com/bultza/zigma-spark-980-free/releases/'))return data.release_url;
 return 'https://github.com/bultza/zigma-spark-980-free/releases/latest';
}
function renderUpdate(data){
 const previous=updateState.data;
 updateState.data=data;const row=document.querySelector('.brand-version-row'),version=document.querySelector('.brand-version');
 const arrowLinks=document.querySelectorAll('.brand-update,.installer-update-link'),installerUpdate=document.querySelector('.installer-update');
 const checkbox=$('settings-update-check'),now=$('update-check-now'),result=$('update-check-result');
 if(!data)return;
 if(version)version.textContent=typeof data.installed_version==='string'?data.installed_version:'';
 if(row)row.classList.toggle('hidden',!data.installed_version);
 const notice=data.notice===true&&data.update_available===true,link=notice?updateReleaseLink(data):null;
 if(arrowLinks.length)arrowLinks.forEach(el=>{el.classList.toggle('hidden',!notice);if(link){el.href=link;el.title=t('app.update_release_title');el.setAttribute('aria-label',t('app.update_release_aria'));}});
 if(installerUpdate)installerUpdate.classList.toggle('hidden',!notice);
 if(checkbox&&(!previous||previous.enabled!==data.enabled))checkbox.checked=data.enabled!==false;
 if(now){now.disabled=data.checking===true||data.available===false;now.textContent=data.checking===true?t('app.update_checking'):t('app.update_check_now');}
 if(result){
  result.replaceChildren();
  const add=(text,linkUrl)=>{if(result.childNodes.length)result.append(document.createTextNode(' · '));if(linkUrl){const a=document.createElement('a');a.className='update-result-link';a.href=linkUrl;a.target='_blank';a.rel='noopener noreferrer';a.textContent=text;result.append(a);}else result.append(document.createTextNode(text));};
  if(data.checking===true)add(t('app.update_checking'));
  else{
   if(data.last_success>0&&Number.isFinite(data.last_success))add(updateCheckedText(data.last_success,true));
   else if(data.last_checked>0&&Number.isFinite(data.last_checked))add(updateCheckedText(data.last_checked));
   if(data.error==='unavailable')add(t('app.update_transport_unavailable'));
   else if(data.error)add(t('app.update_error'));
   if(data.notice===true&&data.update_available===true&&data.latest_version)add(tf('app.update_version_available',data.latest_version),updateReleaseLink(data));
   else if(data.enabled===false)add(t('app.update_checks_off'));
   else if(!data.error&&data.last_checked>0&&data.latest_version)add(t('app.update_up_to_date'));
   else if(!data.error&&data.last_checked<=0)add(t('app.update_not_checked'));
  }
 }
}
async function loadUpdate(){
 const data=await api('/api/update');renderUpdate(data);
 if(data.checking===true&&!updateState.polling){
  updateState.polling=true;clearTimeout(updateState.timer);
  const started=Date.now();
  const poll=async()=>{
   try{const next=await api('/api/update');renderUpdate(next);if(next.checking===true&&Date.now()-started<45000){updateState.timer=setTimeout(poll,1500);return;}}catch{}
   updateState.polling=false;
  };
  updateState.timer=setTimeout(poll,1200);
 }
 return data;
}
// Refresh the local cached state only; GitHub checks remain controlled by the agent.
setInterval(()=>{if(!document.hidden&&!updateState.polling)loadUpdate().catch(()=>{});},60000);
$('update-check-form').addEventListener('submit',async e=>{
 e.preventDefault();await saveSettingsGroup('update-check-form','update-check-result',[['update_check',String($('settings-update-check').checked)]]);await loadUpdate().catch(()=>{});
});
$('update-check-now').addEventListener('click',async()=>{
 $('update-check-now').disabled=true;
 try{renderUpdate(await api('/api/update/check',{method:'POST',body:'{}'}));await loadUpdate();}
 catch(error){$('update-check-result').textContent=error.message;}
});

function renderTimezones(){
 const select=$('settings-timezone'),selected=select.value||app.settings?.timezone;select.replaceChildren();
 const zones=[...new Set([app.settings.timezone,...(app.settings.timezones||[])])].sort();let group=null,region='';
 for(const zone of zones){const next=zone.includes('/')?zone.split('/')[0]:t("app.other.47f222");if(next!==region){group=document.createElement('optgroup');group.label=next;select.append(group);region=next;}const option=document.createElement('option');option.value=zone;option.textContent=zone.replaceAll('_',' ');group.append(option);}
 select.value=selected;
}
function renderOptionValues(s){
 for(const [key,id] of [['over_ridge','settings-over-ridge'],['continue_clean','settings-continue-clean']]){const input=$(id);input.disabled=!s.options_editable||typeof s[key]!=='boolean';input.checked=s[key]===true;}
 $('settings-volume').disabled=!s.options_editable||!Number.isFinite(s.volume);$('audio-save').disabled=$('settings-volume').disabled;
 if(Number.isFinite(s.volume))$('settings-volume').value=s.volume;$('volume-value').textContent=Number.isFinite(s.volume)?`${s.volume}%`:t("app.unavailable.e9b46b");
 $('options-status').textContent=typeof s.over_ridge==='boolean'&&typeof s.continue_clean==='boolean'?'':t("app.waiting_for_robot_settings.209148");
}
function renderNtp(s){$('ntp-status').textContent=`${s.ntp_enabled?t("app.automatic_time.2f8246"):t("app.automatic_sync_not_confirmed.ebc4ef")} · ${{requested:t("app.sync_requested.5e75a6"),running:t("app.syncing.a9e7b3"),success:t("app.synced.45c0d4"),failed:t("app.sync_failed.df18d9"),idle:t("app.ready.b26143")}[s.ntp_sync_status]||t("app.ready.9fb908")}`;$('ntp-sync').disabled=!s.editable||['requested','running'].includes(s.ntp_sync_status);}
function renderExperiments(s){
 $('experimental-auto-wakeup').checked=s.experimental_auto_wakeup===true;
 $('experimental-manual-control').checked=s.experimental_manual_control===true;
 for(const id of ['experimental-auto-wakeup','experimental-manual-control','experimental-save'])$(id).disabled=s.experimental_editable!==true;
 if(!s.experimental_editable)$('experimental-result').textContent=t("app.experimental_configuration_is_invalid_or.a9c518");
}
async function loadSettings(){
 const s=await api('/api/settings');app.settings=s;$('settings-name').value=s.robot_name;$('settings-timezone').replaceChildren();renderTimezones();$('settings-timezone').value=s.timezone;$('settings-ntp-server').value=s.ntp_server||'';$('settings-area-unit').value=s.area_unit||'m2';
 $('proxy-host').value=s.https_proxy_host||'';$('proxy-warning-ack').checked=false;
 $('settings-mode').textContent=s.simulated?t("app.simulated.f4207b"):t("app.local.93c147");$('settings-current-time').textContent=`${s.local_datetime.replace('T',' ')} · ${s.timezone}`;
 $('general-save').disabled=!s.editable||!s.options_editable||typeof s.over_ridge!=='boolean'||typeof s.continue_clean!=='boolean';
 $('ssh-submit').disabled=!s.ssh_available;renderExperiments(s);renderOptionValues(s);renderNtp(s);await Promise.all([loadVoices(),loadTelegram()]);
}
async function saveSetting(action,value,button){
 button.disabled=true;const result=$('settings-result');result.classList.add('hidden');
 try{
  const s=await api('/api/settings',{method:'PUT',body:JSON.stringify({action,value})});app.settings=s;
  const option=['volume','continue_clean','over_ridge'].includes(action);
  result.textContent=s.simulated?t("app.saved_in_demo.36074a"):option?t("app.sent_waiting_for_the_robot_to_confirm.dd0bcf"):action==='ntp_sync'?t("app.sync_requested.e23274"):t("app.saved.c61873");result.classList.remove('hidden');
  await refresh();renderNtp(s);
  if(option&&!s.simulated){let confirmed=false;for(let i=0;i<5;i++){await new Promise(resolve=>setTimeout(resolve,1300));const actual=await api('/api/settings');if(String(actual[action])===String(value)){confirmed=true;app.settings=actual;renderOptionValues(actual);break;}}result.textContent=confirmed?t("app.robot_setting_confirmed.dc7690"):t("app.sent_but_not_confirmed_refresh_before_re.d44532");}
  if(action==='ntp_sync'&&!s.simulated){for(let i=0;i<15;i++){await new Promise(resolve=>setTimeout(resolve,2000));const actual=await api('/api/settings');renderNtp(actual);if(['success','failed'].includes(actual.ntp_sync_status)){result.textContent=actual.ntp_sync_status==='success'?t("app.clock_synchronized.f28eec"):t("app.synchronization_failed.2eea3c");break;}}}
 }catch(error){result.textContent=error.message;result.classList.remove('hidden');}finally{button.disabled=false;}
}
// Submit changed fields only; preserve existing names accepted by the installer.
// Checkboxes remain drafts until Save.
async function saveSettingsGroup(formId,resultId,values,afterSave){
 const form=$(formId),result=$(resultId),controls=[...form.querySelectorAll('input,select,button')],disabled=controls.map(c=>c.disabled);
 const completed=[];controls.forEach(c=>c.disabled=true);result.textContent=t("app.saving.b8ff06");
 try{
  let latest=app.settings;
  const changed=values.filter(([action,value])=>String(app.settings?.[action==='name'?'robot_name':action])!==String(value));
  for(const [action,value] of changed){latest=await api('/api/settings',{method:'PUT',body:JSON.stringify({action,value})});completed.push(action);}
  if(afterSave)await afterSave();
  app.settings=latest;await refresh();
  const options=changed.filter(([key])=>['volume','over_ridge','continue_clean'].includes(key));
  let confirmed=latest.simulated||!options.length;
  for(let i=0;!confirmed&&i<5;i++){await new Promise(resolve=>setTimeout(resolve,1300));const actual=await api('/api/settings');confirmed=options.every(([key,value])=>String(actual[key])===value);}
  result.textContent=confirmed?t("app.saved.129a80"):t("app.saved_robot_options_await_confirmation.55d952");
 }catch(error){result.textContent=(completed.length?t("app.some_settings_were_saved.f8d707"):'')+error.message+t("app.check_before_retrying.17c028");}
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
   else {const data=await new Promise((resolve,reject)=>{const r=new FileReader();r.onload=()=>resolve(String(r.result).split(',')[1]);r.onerror=()=>reject(new Error(t("app.could_not_read.016758")+change.file.name));r.readAsDataURL(change.file);});await api('/api/voices',{method:'PUT',body:JSON.stringify({name,data})});}
   pendingVoices.delete(name);
  }
 });
 audioSaving=false;await loadVoices().catch(showError);
});
$('ntp-sync').addEventListener('click',e=>saveSetting('ntp_sync','',e.currentTarget));
let voiceObjectURL=null;
async function loadVoices(){app.voices=await api('/api/voices');renderVoices();}
function renderVoices(){
 const list=$('voices-list');list.replaceChildren();if(!app.voices?.available){list.textContent=t("app.voice_files_unavailable.47a441");return;}
 const query=$('voice-search').value.toLowerCase();
 for(const item of [...app.voices.items].sort((a,b)=>a.name.localeCompare(b.name))){if(!item.name.toLowerCase().includes(query))continue;
  const row=document.createElement('div');row.className='voice-row';row.setAttribute('role','listitem');const title=document.createElement('strong');title.textContent=item.name;row.append(title);const actions=document.createElement('div');actions.className='voice-actions';
  const add=(text,fn)=>{const b=document.createElement('button');b.type='button';b.className='quiet-button';b.textContent=text;b.addEventListener('click',async()=>{b.disabled=true;try{await fn();}catch(error){showError(error);}finally{b.disabled=false;}});actions.append(b);return b;};
  add(t("app.play.46bd57"),async()=>{const r=await fetch(`/api/voices/${encodeURIComponent(item.name)}`,{headers:{Authorization:`Bearer ${app.key}`}});if(!r.ok)throw new Error(t("app.voice_could_not_be_loaded.294aef"));if(voiceObjectURL)URL.revokeObjectURL(voiceObjectURL);voiceObjectURL=URL.createObjectURL(await r.blob());const player=$('voice-player');player.src=voiceObjectURL;player.classList.remove('hidden');await player.play();});
  const upload=document.createElement('input');upload.type='file';upload.accept='.mp3,audio/mpeg';upload.hidden=true;row.append(upload);
  add(t("app.replace.46d5de"),()=>upload.click());
  upload.addEventListener('change',()=>{const file=upload.files[0];if(!file)return;if(file.size>app.voices.max_bytes){showError(new Error(t("app.maximum_mp3_size_512_kb.d21f3b")));return;}pendingVoices.set(item.name,{file});renderVoices();});
  const restore=add(t("app.restore_original.53ce3e"),()=>{pendingVoices.set(item.name,{restore:true});renderVoices();});restore.disabled=!item.original_available;
  const pending=pendingVoices.get(item.name);
  if(pending){const note=document.createElement('small');note.className='voice-pending';note.textContent=pending.restore?t("app.restore_original_on_save.169817"):tf("app.on_save.5b9271", pending.file.name);row.append(note);add(t("app.undo.7e304a"),()=>{pendingVoices.delete(item.name);renderVoices();});}
  if(audioSaving)actions.querySelectorAll('button').forEach(b=>b.disabled=true);
  row.append(actions);list.append(row);
 }
}
$('voice-search').addEventListener('input',renderVoices);
$('ssh-form').addEventListener('submit',async e=>{e.preventDefault();const file=$('ssh-public-key').files[0];if(!file)return;if(file.size>8192){$('ssh-result').textContent=t("app.choose_a_public_key_file_up_to_8_kb.3633c4");return;}e.submitter.disabled=true;try{const result=await api('/api/ssh-keys',{method:'POST',body:JSON.stringify({public_key:await file.text()})});$('ssh-result').textContent=result.added?t("app.public_key_added_existing_keys_kept.73dcc9"):t("app.this_key_is_already_installed.ecf098");$('ssh-form').reset();}catch(error){$('ssh-result').textContent=error.message;}finally{e.submitter.disabled=false;}});

$('password-form').addEventListener('submit',async event=>{event.preventDefault();const next=$('password-new').value;if(next!==$('password-repeat').value){toast(t("app.new_passwords_do_not_match.872123"));return;}const button=event.submitter;button.disabled=true;try{await api('/api/access-key',{method:'PUT',body:JSON.stringify({current_key:$('password-current').value,new_key:next})});app.key=next;sessionStorage.setItem('zigma-key',next);$('password-form').reset();toast(t("app.access_password_changed_other_tabs_must_.d6e526"));await loadEvents();}catch(error){showError(error);}finally{button.disabled=false;}});
$('proxy-host-form').addEventListener('submit',async event=>{
 event.preventDefault();const value=$('proxy-host').value.trim(),result=$('proxy-host-result');
 if(value&&!$('proxy-warning-ack').checked){result.textContent=t('app.proxy_domain_ack_required');return;}
 const button=event.submitter;button.disabled=true;result.textContent='';
 try{const settings=await api('/api/settings',{method:'PUT',body:JSON.stringify({action:'https_proxy_host',value})});app.settings=settings;$('proxy-host').value=settings.https_proxy_host||'';$('proxy-warning-ack').checked=false;result.textContent=value?t('app.proxy_domain_saved'):t('app.proxy_domain_disabled');}
 catch(error){result.textContent=error.message;}finally{button.disabled=false;}
});

// Saved maps and master copies never replace the live control canvas.
const savedPreviewCache=new Map();
let savedCatalogGeneration=0,savedMapMutation=false;
function savedPreviewPixels(preview) {
 const w=preview.preview_width,h=preview.preview_height,hex=preview.pixels;
 if(preview.orientation!=='row0_top_v2'||preview.encoding!=='occupancy-u8-hex'||!Number.isInteger(w)||!Number.isInteger(h)||w<1||h<1||w>400||h>400||typeof hex!=='string'||hex.length!==w*h*2||!/^[0-9a-f]+$/.test(hex))throw new Error(t("app.invalid_or_outdated_saved_map_preview_re.d56fb2"));
 const rgba=new Uint8ClampedArray(w*h*4);
 for(let i=0;i<w*h;i++){const value=parseInt(hex.slice(i*2,i*2+2),16),offset=i*4;const colour=value===0?[235,238,233]:[value,value,value];rgba.set([...colour,255],offset);}
 return rgba;
}
async function showSavedPreview(item,card,generation) {
 const button=card.querySelector('.saved-preview-button'),canvas=card.querySelector('canvas'),note=card.querySelector('.saved-preview-note');
 button.disabled=true;note.textContent=t("app.reading_saved_map.7e58eb");
 try {
  const key=previewKey(item);let preview=savedPreviewCache.get(key);
  if(!preview){preview=await api(item.uid?`/api/map-library/${item.uid}/preview`:`/api/maps/${item.id}/preview`);if(preview.id!==item.id||preview.revision!==item.revision||(item.uid&&preview.uid!==item.uid))throw new Error(t("app.the_saved_map_changed_refresh_the_catalo.30c6f0"));savedPreviewPixels(preview);savedPreviewCache.set(key,preview);}
  if(generation!==savedCatalogGeneration)return;
  canvas.width=preview.preview_width;canvas.height=preview.preview_height;canvas.getContext('2d').putImageData(new ImageData(savedPreviewPixels(preview),canvas.width,canvas.height),0,0);canvas.classList.remove('hidden');
  button.textContent=t("app.preview_loaded.fa67ce");note.textContent=item.uid?t("app.protected_copy_unchanged_by_cleaning.e2265e"):t("app.saved_floor_geometry.b882d9");
 }catch(error){if(generation===savedCatalogGeneration){note.textContent=error.message;button.textContent=t("app.load_preview.fbaa32");button.disabled=false;}}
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
 try{const result=await work();status.textContent=typeof result==='string'?result:result?.message||'';const catalog=await loadSavedMaps();if(result?.deletionId&&catalog?.deletion?.id===result.deletionId&&catalog.deletion.phase==='deleted_observed')status.textContent=tf('app.map_deletion_confirmed',result.deletionId);}catch(error){status.textContent=error.message;}finally{savedMapMutation=false;button.disabled=false;}
}
function mapCard(item,generation){
 const card=document.createElement('article');card.className='saved-map-card';
 card.innerHTML=t("app.div_class_saved_map_heading_h2_h2_span_c.5129a7");
 card.querySelector('h2').textContent=item.name||tf("app.map.2479cc", item.id);card.querySelector('canvas').setAttribute('aria-label',tf("app.saved_floor_geometry_for.29ebb6", item.name||t("app.map.cfceeb")+item.id));
 const at=item.uid?item.created_at:item.saved_at;card.querySelector('.saved-map-details').textContent=tf("app.map_cells.8e8aad", item.uid?t("app.copied.d315ad"):t("app.saved.f333fb"), dateFormat.format(new Date(at*1000)), item.id, item.width, item.height);
 card.querySelector('.saved-preview-button').addEventListener('click',()=>showSavedPreview(item,card,generation));return card;
}
function mapButton(parent,label,primary=false){const button=document.createElement('button');button.type='button';button.className=primary?'primary-button small':'quiet-button';button.textContent=label;parent.append(button);return button;}
function mapNameForm(card,item,save){
 const form=document.createElement('form');form.className='saved-map-name';form.innerHTML=tf("app.label_class_field_name_in_input_maxlengt.35f933", appName());
 const input=form.querySelector('input');input.value=item.name||'';input.placeholder=tf("app.map.197496", item.id);input.setAttribute('aria-label',tf("app.name_for.7f2a28", item.uid?t("app.master_copy.077c5e"):t("app.map.defd33"), item.name||item.id));
 form.addEventListener('submit',event=>{event.preventDefault();mapMutation(form.querySelector('button'),()=>save(input.value.trim()));});card.querySelector('.saved-map-actions').append(form);return input;
}
function renderRobotMap(item,catalog,list,generation){
 const card=mapCard(item,generation),actions=card.querySelector('.saved-map-actions'),badge=card.querySelector('.tiny-badge');
 if(item.id===(catalog.native_active_id||catalog.last_observed_active_id)){badge.classList.remove('hidden');badge.textContent=catalog.native_active_id?t("app.active_robot_cache.efa01f"):t("app.last_observed_active.c21e11");}
 if(item.native_reference_id){const note=document.createElement('p');note.textContent=tf("app.file_slot_native_reference.b8bdf7", item.id, item.native_reference_id, catalog.reference_file_slot===item.id?t("app.matches_the_cached_reference_alignment_u.58245c"):catalog.reference_ambiguous?t("app.reference_shared_by_several_files.50bdc1"):'');actions.append(note);}
 if(catalog.read_only){const note=document.createElement('p');const reference=catalog.native_map_reference;note.textContent=t("app.saved_map_read_only_position_and_traject.327149");
  if(reference&&/^[1-9][0-9]*$/.test(reference.id))note.textContent+=tf("app.robot_map_reference.6d3e14", reference.id, savedReferenceSlot(catalog)===item.id?t("app.cached_reference_matches_alignment_uncon.738462"):t("app.cached_not_matched_to_this_saved_file.72238b"));actions.append(note);list.append(card);if(catalog.items.length===1)showSavedPreview(item,card,generation);return;}
 const input=mapNameForm(card,item,async name=>{await api('/api/maps/name',{method:'PUT',body:JSON.stringify({id:item.id,revision:item.revision,previous_name:item.name,name})});return tf("app.name_saved_in.cb94e8", appName());});
 const save=mapButton(actions,t("app.save_master_copy.93e528"),true);save.disabled=!catalog.library_available;
 save.addEventListener('click',()=>mapMutation(save,async()=>{item.saveUid ||= newCopyId();await api('/api/map-library/save',{method:'POST',body:JSON.stringify({id:item.id,revision:item.revision,uid:item.saveUid,name:input.value.trim()||item.name||tf("app.map.10e663", item.id)})});return t("app.master_copy_saved_separately_on_the_robo.455552");}));
 if(item.id===catalog.native_active_id){
  const clear=mapButton(actions,t("app.clear_current_map_start_fresh.cfa914"));clear.classList.add('destructive-map-button');clear.disabled=!savedMapClearReady(item,catalog,app.status);
  clear.addEventListener('click',async()=>{if(!await confirmMapAction(t("app.clear_the_current_robot_map.d11902"),tf("app.will_be_discarded_from_navigation_choose.19fb79", item.name||t("app.map.31656e")+item.id),t("app.clear_map.baa631"),'CLEAR',true))return;
   const backup=$('map-action-backup').checked;
   mapMutation(clear,async()=>{item.clearUid ||= newCopyId();await api('/api/maps/clear',{method:'POST',body:JSON.stringify({id:item.id,revision:item.revision,active_id:catalog.native_active_id,uid:item.clearUid,name:tf("app.before_clear.7c467d", item.name||t("app.map.10040e")+item.id).slice(0,48),confirm:true,backup,confirmation_text:'CLEAR'})});app.mapTag=null;app.map={available:false,reset_pending:true,warning:t("app.clear_request_sent_waiting_for_a_new_map.ddd7ba")};app.activeArea=null;app.selection=null;app.pendingZones=null;saveArea();setTool('pan');renderZones();drawMap();return tf("app.clear_request_dispatched_the_old_map_is_.b73585", backup?t("app.backup_kept.2181be"):t("app.no_new_backup_saved.e299eb"));});
  });
 }
 if(item.id!==catalog.native_active_id){
 const remove=mapButton(actions,t("app.delete_from_robot.dc90b4"));remove.disabled=!savedMapDeleteReady(item,catalog,app.status);remove.title=item.id===catalog.native_active_id?t("app.the_active_map_cannot_be_deleted.92e2bf"):t("app.requires_an_idle_robot_and_confirmed_map.9461d1");
 remove.addEventListener('click',async()=>{if(!await confirmMapAction(t("app.delete_this_robot_map.76cff9"),tf("app.will_be_removed_from_the_robot_catalog_c.7c2071", item.name||t("app.map.8a8b77")+item.id),t("app.delete_map.45a0fb"),'',true))return;
  const backup=$('map-action-backup').checked;
  mapMutation(remove,async()=>{item.deleteUid ||= newCopyId();await api('/api/maps/delete',{method:'POST',body:JSON.stringify({id:item.id,revision:item.revision,active_id:catalog.native_active_id,uid:item.deleteUid,name:tf("app.backup.f5198a", item.name||t("app.map.1a25d8")+item.id).slice(0,48),confirm:true,backup})});return {deletionId:item.id,message:tf("app.deletion_dispatched_refresh_to_confirm_r.4d6091", backup?t("app.backup_kept_in_the_master_library.eebf12"):t("app.no_new_backup_saved.cd93b7"))};});
 });
 }
 list.append(card);if(catalog.items.length===1||savedPreviewCache.has(previewKey(item)))showSavedPreview(item,card,generation);
}
function renderMasterMap(item,list,generation,catalog){
 const card=mapCard(item,generation),actions=card.querySelector('.saved-map-actions'),badge=card.querySelector('.tiny-badge');badge.classList.remove('hidden');badge.textContent=item.verified===false?t("app.verify_copy.867ebb"):item.deleted?t("app.trash.79bcf8"):item.kind==='reset_backup'?t("app.before_clear.88c40c"):item.kind==='deletion_backup'?t("app.deletion_backup.a9fab8"):t("app.master_copy.7aed34");
 if(!item.deleted){
  const activate=mapButton(actions,t("app.restore_master_to_robot.480f7f"),true);
  activate.disabled=item.verified===false||!catalog?.restore_available||!app.status||( !app.status.fresh&&!(app.status.cache_available&&app.status.local_link_active))||app.status.error!=='NoError';
  activate.title=t("app.requires_an_idle_robot_the_master_remain.a4fee4");
  activate.addEventListener('click',async()=>{
   if(!await confirmMapAction(t("app.restore_this_master_to_the_robot.bc461e"),tf("app.map_will_become_the_robot_s_working_map_.5b53d0", item.name, item.id),t("app.restore_master.0c9a59"),'RESTORE'))return;
   mapMutation(activate,async()=>{
    const result=await api('/api/map-library/activate',{method:'POST',body:JSON.stringify({uid:item.uid,version:item.version,active_id:catalog.restore_context.id,operation_uid:newCopyId(),active_backup_uid:newCopyId(),target_backup_uid:newCopyId(),confirm:true,confirmation_text:'RESTORE'})});
    if(result.accepted){app.mapTag=null;app.map={available:false,reset_pending:true,warning:t("app.master_restore_sent_waiting_for_native_c.d178a4")};app.activeArea=null;app.selection=null;app.pendingZones=null;saveArea();setTool('pan');renderZones();drawMap();}
    return t("app.restoration_dispatched_no_cleaning_start.46923c");
   });
  });
  mapNameForm(card,item,async name=>{await api('/api/map-library/rename',{method:'POST',body:JSON.stringify({uid:item.uid,version:item.version,name})});return t("app.master_copy_renamed.49aa22");});
  const remove=mapButton(actions,t("app.move_to_trash.5df9a4"));remove.addEventListener('click',async()=>{if(!await confirmMapAction(t("app.move_this_copy_to_trash.6e4c6f"),tf("app.will_leave_the_master_library_you_can_re.cd40dc", item.name),t("app.move_to_trash.a23d4a")))return;
   mapMutation(remove,async()=>{await api('/api/map-library/trash',{method:'POST',body:JSON.stringify({uid:item.uid,version:item.version,confirm:true})});return t("app.master_copy_moved_to_trash.254f67");});
  });
 }else{
  const restore=mapButton(actions,t("app.recover_copy.f56cd5"),true);restore.addEventListener('click',()=>mapMutation(restore,async()=>{await api('/api/map-library/restore',{method:'POST',body:JSON.stringify({uid:item.uid,version:item.version})});return t("app.copy_recovered_to_the_master_library_the.4634be");}));
  const purge=mapButton(actions,t("app.delete_permanently.7e126e"));purge.addEventListener('click',async()=>{if(!await confirmMapAction(t("app.permanently_delete_this_copy.0304b2"),tf("app.will_be_permanently_removed_to_free_stor.d142f9", item.name),t("app.delete_permanently.c8c77e")))return;
   mapMutation(purge,async()=>{await api('/api/map-library/purge',{method:'POST',body:JSON.stringify({uid:item.uid,version:item.version,confirm:true})});return t("app.trashed_copy_permanently_deleted.0701c9");});
  });
 }
 list.append(card);if(savedPreviewCache.has(previewKey(item)))showSavedPreview(item,card,generation);
}
function renderClearAllMaps(catalog,list){
 if(!catalog.clear_all_available)return;
 if(catalog.clear_all){const note=document.createElement('p');note.textContent=catalog.clear_all.phase==='catalog_empty_observed'?t("app.the_native_catalog_is_now_empty_and_its_.129ad4"):catalog.clear_all.phase==='not_sent'?t("app.the_previous_clear_all_request_was_not_s.f13386"):t("app.clear_all_was_requested_completion_is_no.362f62");list.append(note);}
 const action=mapButton(list,t("app.clear_all_robot_maps.5b8b85"));action.classList.add('destructive-map-button');
 action.addEventListener('click',async()=>{
  if(!await confirmMapAction(t("app.clear_all_robot_maps.b0cffd"),t("app.this_removes_the_native_map_catalog_and_.56e78f"),t("app.clear_all_maps.6cba45"),'CLEAR ALL',true))return;
  const backup=$('map-action-backup').checked;
  await mapMutation(action,async()=>{await api('/api/maps/clear-all',{method:'POST',body:JSON.stringify({active_id:catalog.native_reference_id,operation_uid:newCopyId(),confirm:true,confirmation_text:'CLEAR ALL',backup})});app.mapTag=null;app.map={available:false,warning:t("app.clear_all_dispatched_completion_not_conf.4487ec")};drawMap();return t("app.clear_all_request_dispatched_completion_.75aae5");});
 });
}
async function loadSavedMaps() {
 const generation=++savedCatalogGeneration,status=$('saved-maps-status'),list=$('saved-maps-list'),masters=$('master-maps-list'),trash=$('master-trash-list'),libraryStatus=$('master-maps-status');
 let robotResult;
 status.textContent=t("app.reading_robot_maps.cb3eac");libraryStatus.textContent=t("app.reading_master_copies.473cbd");$('refresh-saved-maps').disabled=true;list.replaceChildren();masters.replaceChildren();trash.replaceChildren();
 try{
  const [robotResponse,libraryResult]=await Promise.allSettled([api('/api/maps'),api('/api/map-library')]);robotResult=robotResponse;if(generation!==savedCatalogGeneration)return;
  const all=[];
  if(robotResult.status==='fulfilled'){const catalog=robotResult.value;all.push(...catalog.items);status.textContent=catalog.restoration?(catalog.restoration.phase==='native_restored'?t('app.map_import_confirmed'):catalog.restoration.phase==='new_map_observed'?t('app.master_restored'):catalog.restoration.phase==='superseded'?t('app.old_restoration_superseded'):catalog.restoration.phase==='restore_failed'?t('app.native_restore_failed'):t('app.master_restoration_pending')) :catalog.reset_pending?t('app.clear_request_recorded'):(tf(catalog.items.length===1?'app.saved_robot_map_one':'app.saved_robot_map_many',catalog.items.length)+(catalog.unreadable_count?tf(catalog.unreadable_count===1?'app.unreadable_one':'app.unreadable_many',catalog.unreadable_count):''));if(catalog.deletion?.phase==='deleted_observed')status.textContent+=' · '+tf('app.map_deletion_confirmed',catalog.deletion.id);renderClearAllMaps(catalog,list);for(const item of catalog.items)renderRobotMap(item,catalog,list,generation);}
  else status.textContent=robotResult.reason.message;
  if(libraryResult.status==='fulfilled'){const library=libraryResult.value;all.push(...library.items);const kept=library.items.filter(item=>!item.deleted),removed=library.items.filter(item=>item.deleted);kept.sort((a,b)=>b.created_at-a.created_at);
   libraryStatus.textContent=tf("app.protected_cop_kb_of_mb_up_to_copies_incl.c1f41a", kept.length, kept.length===1?t("app.y.bd13e2"):t("app.ies.9168f1"), Math.ceil(library.used_bytes/1024), library.quota_bytes/1024/1024, library.max_copies, library.unreadable_count?t("app.some_copies_could_not_be_verified.9700c6"):'', library.orphan_count?t("app.an_incomplete_copy_needs_inspection.728520"):'');
   for(const item of kept)renderMasterMap(item,masters,generation,robotResult.status==='fulfilled'?robotResult.value:null);for(const item of removed)renderMasterMap(item,trash,generation,null);
   if(!kept.length)masters.textContent=t("app.when_the_map_looks_right_choose_save_mas.9ac5ce");
   if(!removed.length)trash.textContent=t("app.trash_is_empty.5f5469");$('master-trash-count').textContent=String(removed.length);
  }else libraryStatus.textContent=libraryResult.reason.message;
  const keys=new Set(all.map(previewKey));for(const key of savedPreviewCache.keys())if(!keys.has(key))savedPreviewCache.delete(key);
 }finally{if(generation===savedCatalogGeneration)$('refresh-saved-maps').disabled=false;}
 return robotResult.status==='fulfilled'?robotResult.value:null;
}
$('refresh-saved-maps').addEventListener('click',()=>loadSavedMaps().catch(showError));

function renderTelegram(s, fields=false) {
 if(fields){for(const key of ['finished','errors','map','activity','battery','system','commands','docking'])$(`telegram-${key}`).checked=!!s[key];$('telegram-token').value='';}
 $('telegram-token').placeholder=s.token_configured?t("app.saved_token_leave_blank_to_keep.dd6139"):t("app.paste_token_from_botfather.eed567");
 $('telegram-receiver').textContent=s.commands?tf("app.commands.80f1e1", s.receiver):'';
 $('telegram-chat').textContent=s.linked?tf('app.telegram_chat',s.chat):t("app.no_chat_linked.434ffd");
 $('telegram-result').textContent=s.available?(s.status==='Ready'?t('app.telegram_ready'):s.status):t('app.telegram_transport_unavailable');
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

async function loadCredits(){
 const status=$('credits-status');status.textContent='';
 for(const id of ['credits-code','credits-firmware','credits-issues'])$(id).replaceChildren();
 try{
  const response=await fetch('/credits.json',{cache:'no-store'});
  if(!response.ok)throw new Error(t('app.credits_load_failed'));
  const data=await response.json();
  if(data.version!==1||!['code','firmware','issues'].every(key=>Array.isArray(data[key])))throw new Error(t('app.credits_invalid'));
  for(const [key,id] of [['code','credits-code'],['firmware','credits-firmware'],['issues','credits-issues']]){
   const names=data[key],links=[];
   for(const name of names){
    if(typeof name!=='string'||!/^[A-Za-z0-9](?:[A-Za-z0-9-]{0,37}[A-Za-z0-9])?$/.test(name))throw new Error(t('app.credits_invalid'));
    const link=document.createElement('a');link.href=`https://github.com/${name}`;link.target='_blank';link.rel='noopener noreferrer';link.textContent=`@${name}`;links.push(link);
   }
   $(id).replaceChildren(...links.flatMap((link,index)=>index?[document.createTextNode(', '),link]:[link]));
  }
 }catch(error){status.textContent=error.message;throw error;}
}

async function loadSoftware(){
 const status=$('software-status');status.textContent=t("app.checking_installed_software.f5d4de");for(const id of ['installer-version','app-server-version','app-afw-version'])$(id).textContent=t("app.loading.dbac60");
 try{const data=await api('/api/about');$('installer-version').textContent=data.installer_version||t("app.not_recorded.3925b5");$('app-server-version').textContent=data.app_server_version||t("app.not_recorded.3925b5");$('app-afw-version').textContent=data.app_afw_version||t("app.not_recorded.3925b5");const rows=[];
  for(const item of [...(data.items||[])].sort((a,b)=>a.name.localeCompare(b.name,t("app.en.8f379b"),{sensitivity:'base',numeric:true}))){const row=document.createElement('tr'),name=document.createElement('td');
   const label=document.createElement('strong');label.textContent=item.name;const path=document.createElement('code');path.textContent=item.path;name.append(label,path);row.append(name);
   const date=item.compiled_at?new Date(item.compiled_at).toLocaleString(t("app.en_gb.147cd1"),{timeZone:robotTimezone}):item.prepared_at?t("app.packaged.84fdbd")+new Date(item.prepared_at).toLocaleString(t("app.en_gb.991a21"),{timeZone:robotTimezone}):t("app.not_recorded_legacy_build.1ba268");
   for(const [heading,value] of [[t('html.version'),item.version||t("app.unknown.dbd273")],[t("app.build_date.89493f"),date],[t('html.status'),({verified:t('app.software_verified'),modified:t('app.software_modified'),missing:t('app.software_missing')})[item.status]||item.status]]){const cell=document.createElement('td');cell.dataset.label=heading;cell.textContent=value;row.append(cell);}rows.push(row);
  }$('software-list').replaceChildren(...rows);status.textContent=data.available?t("app.installed_files_checked_against_the_rele.46f6b0")+robotTimezone+'.':t("app.no_release_manifest_installed.bd10d1");
 }catch(error){$('installer-version').textContent=t("app.unavailable.b765c9");$('app-server-version').textContent=t("app.unavailable.b765c9");$('app-afw-version').textContent=t("app.unavailable.b765c9");status.textContent=t("app.software_versions_could_not_be_checked.ef6110");throw error;}
}


// Authenticated download: access key is never placed in a URL.
let norController=null,norUrls=[];
$('nor-cancel').addEventListener('click',()=>norController?.abort());
$('nor-start').addEventListener('click',async()=>{
  norUrls.forEach(url=>URL.revokeObjectURL(url));norUrls=[];$('nor-files').replaceChildren();
  norController=new AbortController();const timer=setTimeout(()=>norController.abort(),600000);
  $('nor-start').disabled=true;$('nor-cancel').hidden=false;$('nor-status').textContent=t("app.opening_nor_read_only_keep_the_robot_idl.8e235d");
  try{
    const response=await fetch('/api/backup/nor',{headers:{Authorization:`Bearer ${app.key}`},signal:norController.signal});
    if(!response.ok){const error=await response.json();throw new Error(error.error||t("app.backup_unavailable.027e92"));}
    if(!response.body)throw new Error(t("app.streaming_downloads_are_not_supported_by.6074fc"));
    const result=await readNorBackup(response.body.getReader(),(phase,done,total)=>{$('nor-status').textContent=`${phase}: ${Math.floor(done/1048576)} / ${total/1048576} MiB`;});
    const name='zigma-nor-'+new Date().toISOString().replace(/[:.]/g,'-');
    for(const [suffix,body,type] of [['.bin',result.data,'application/octet-stream'],['.json',JSON.stringify(result.manifest,null,2),'application/json']]){
      const url=URL.createObjectURL(new Blob([body],{type}));norUrls.push(url);const a=document.createElement('a');a.href=url;a.download=name+suffix;a.textContent=suffix==='.bin'?t("app.save_verified_nor_32_mib.60a179"):t("app.save_verification_manifest.cb4a1d");a.className='primary-button fit';$('nor-files').append(a,document.createTextNode(' '));
    }
    $('nor-status').textContent=t("app.verified_both_complete_reads_match_save_.f1a424")+result.manifest.first_sha256;
  }catch(error){norController.abort();$('nor-status').textContent=error.name==='AbortError'?t("app.backup_cancelled_or_timed_out_nothing_wa.06ab5d"):error.message;}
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
  if(active&&!manual)release(t("app.manual_control_disabled.3fa63a"));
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
   note(t("app.release_requested_waiting_for_controller.9b3eeb"));
   const deadline=performance.now()+5000;
   while(result.state!=='ended'&&performance.now()<deadline){await new Promise(resolve=>setTimeout(resolve,150));result=await request('status',{session:s.session});}
   note(result.state==='ended'?(result.exit_code===0?(s.failure?t("app.stopped.91eec9")+s.failure+t("app.controller_session_ended.f26abd"):t("app.controller_session_ended.8f4518")):tf("app.manual_control_ended_with_code.3bd958", result.exit_code, result.detail||'')):t("app.controller_exit_not_yet_confirmed.bf60c4"));
  }catch(e){note(t("app.controller_exit_unconfirmed.3b997f")+e.message);}
  finally{if(active===s){active=null;manualHolding=false;update();laserSchedule();}}
 }
 function release(reason){const s=active;if(!s)return;if(s.pressed&&typeof reason==='string'&&!s.failure)s.failure=reason;s.pressed=false;clearTimeout(s.timer);s.button?.classList.remove('pressed');finish(s);}
 async function renew(s){
  if(!s.pressed||active!==s)return;
  try{
   const result=await request('renew',{session:s.session,sequence:++s.sequence});
   if(!s.pressed||active!==s)return;
   if(result.state!=='awaiting_renewal')throw new Error(t("app.manual_session_ended.ea9aca"));
   note(t("app.direction_requested_release_to_stop.b5085a"));
   s.timer=setTimeout(()=>renew(s),100);
  }catch(e){s.failure=e.message;release();}
 }
 async function press(button){
  if(app.status?.experimental?.manual_control!==true||active||waking||!available('Standby')||app.page!=='control'||document.hidden)return;
  const s={pressed:true,button,session:null,sequence:0,timer:null,finishing:false};active=s;manualHolding=true;update();laserSchedule();button.classList.add('pressed');note(t("app.preparing_manual_session.e05480"));
  try{
   const result=await request('start',{direction:button.dataset.drive});s.session=result.session;
   if(!s.pressed||document.hidden||app.page!=='control'){s.pressed=false;await finish(s);return;}
   await renew(s);
  }catch(e){note(e.message);s.pressed=false;button.classList.remove('pressed');if(s.session)await finish(s);else if(active===s){active=null;manualHolding=false;update();laserSchedule();}}
 }
 for(const button of document.querySelectorAll('[data-drive]')){
  button.addEventListener('pointerdown',e=>{if(e.button!==0)return;e.preventDefault();if(active)return;button.setPointerCapture(e.pointerId);press(button);});
  button.addEventListener('pointerup',()=>release());
  for(const event of ['pointercancel','lostpointercapture'])button.addEventListener(event,()=>release(t("app.button_interaction_cancelled.1e0312")+event+').'));
  button.addEventListener('keydown',e=>{if(e.key===' '||e.key==='Enter'){e.preventDefault();if(!e.repeat)press(button);}});
  button.addEventListener('keyup',e=>{if(e.key===' '||e.key==='Enter'){e.preventDefault();release();}});
  button.addEventListener('blur',()=>release(t("app.button_lost_focus.887007")));
  button.addEventListener('contextmenu',e=>e.preventDefault());
 }
 $('manual-wake').addEventListener('click',async()=>{
  if(app.status?.experimental?.auto_wakeup!==true||active||waking||!available('Hibernating'))return;
  waking=true;manualHolding=true;app.busy=true;update();laserSchedule();note(t("app.waking_the_robot.787620"));
  try{await api('/api/manual/wake',{method:'POST',body:'{}',timeoutMs:25000});note(t("app.wake_confirmed_waiting_for_standby_statu.be02fe"));}
  catch(e){note(e.message);}
  finally{waking=false;manualHolding=false;app.busy=false;update();laserSchedule();await refresh();}
 });
 $('manual-stop').addEventListener('click',release);
 $('manual-controls').addEventListener('toggle',()=>{if(!$('manual-controls').open)release(t("app.manual_controls_collapsed.5baac4"));});
 window.addEventListener('blur',()=>release(t("app.window_lost_focus.569231")));window.addEventListener('pagehide',()=>release(t("app.page_closed.98f8eb")));
 document.addEventListener('visibilitychange',()=>{if(document.hidden)release(t("app.page_hidden.eb3a53"));});
 update();
 return {release,update};
})();
