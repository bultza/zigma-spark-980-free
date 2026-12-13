require('./i18n_test_helper').install(require('node:vm'));
const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict'),path=require('node:path');
const source=fs.readFileSync(path.join(__dirname,'../../src/web/app.js'),'utf8').split('const manualPad=')[1];
function element(){return {handlers:{},classList:{add(){},remove(){},toggle(name,value){this[name]=value;}},addEventListener(e,f){this.handlers[e]=f;},setPointerCapture(){}};}
const buttons=['forward','left','right','backward'].map(direction=>Object.assign(element(),{dataset:{drive:direction}}));
const stop=element(),wake=element(),panel=element(),note={},win=element(),doc=element(),calls=[],timers=new Map();let id=0,now=0,pendingStart=null,delayStart=false,failRenew=false;
doc.hidden=false;doc.querySelectorAll=()=>buttons;
const context={manualHolding:false,laserSchedule(){},document:doc,window:win,app:{connected:true,page:'control',status:{experimental:{auto_wakeup:true,manual_control:true},mode:'commands',working_status:'Standby',error:'NoError',cache_available:true,local_link_active:true}},refresh:async()=>{},$:id=>id==='manual-stop'?stop:id==='manual-wake'?wake:id==='manual-controls'?panel:note,performance:{now:()=>now},setTimeout:(f,ms)=>{timers.set(++id,{f,ms});return id;},clearTimeout:id=>timers.delete(id),api:async(url,options)=>{const action=url.split('/').pop(),body=JSON.parse(options.body);calls.push({action,body});if(action==='start'){if(delayStart)return new Promise(resolve=>pendingStart=resolve);return {session:'session'};}if(action==='renew'){if(failRenew)throw Error('expired');return {state:'awaiting_renewal'};}return {state:'ended',exit_code:0};}};
vm.runInNewContext('const manualPad='+source,context);
const flush=async()=>{for(let i=0;i<12;i++)await Promise.resolve();};
const down=()=>buttons[0].handlers.pointerdown({button:0,pointerId:1,preventDefault(){}});
(async()=>{
 delayStart=true;down();buttons[0].handlers.pointerup();pendingStart({session:'late'});await flush();assert.deepEqual(calls.map(x=>x.action),['start','stop']);assert.equal(timers.size,0);
 calls.length=0;delayStart=false;down();await flush();
 for(let i=0;i<120;i++){assert.equal(timers.size,1);const [key,timer]=timers.entries().next().value;timers.delete(key);now+=timer.ms;timer.f();await flush();}
 assert(now>=12000);const renewals=calls.filter(x=>x.action==='renew');assert.equal(renewals.length,121);renewals.forEach((c,i)=>assert.equal(c.body.sequence,i+1));
 buttons[0].handlers.pointerup();await flush();assert.equal(timers.size,0);assert.equal(calls.at(-1).action,'stop');
 for(const event of ['pointercancel','lostpointercapture','blur']){down();await flush();buttons[0].handlers[event]();await flush();assert.equal(calls.at(-1).action,'stop');assert.equal(timers.size,0);}
 down();await flush();panel.open=false;panel.handlers.toggle();await flush();assert.equal(calls.at(-1).action,'stop');assert.equal(timers.size,0);
 down();await flush();win.handlers.pagehide();await flush();assert.equal(calls.at(-1).action,'stop');
 down();await flush();doc.hidden=true;doc.handlers.visibilitychange();await flush();doc.hidden=false;assert.equal(calls.at(-1).action,'stop');
 failRenew=true;down();await flush();assert.equal(calls.at(-1).action,'stop');assert.equal(timers.size,0);assert.match(note.textContent,/expired/);assert.equal(context.manualHolding,false);
 failRenew=false;
 for(const work of ['Hibernating','Pause','CleanDone','DirectionControl','AutoClean','BackCharging','PileCharging']){
  context.app.status.working_status=work;const count=calls.length;down();await flush();assert.equal(calls.length,count);vm.runInNewContext('manualPad.update()',context);assert(buttons.every(b=>b.disabled));assert.equal(wake.disabled,work!=='Hibernating');
 }
 context.app.status.working_status='Hibernating';await wake.handlers.click();assert.equal(calls.at(-1).action,'wake');assert.equal(context.app.busy,false);
 context.app.status.working_status='Standby';vm.runInNewContext('manualPad.update()',context);assert(buttons.every(b=>!b.disabled));assert(wake.disabled);

 for(const auto of [false,true])for(const manual of [false,true]){
  context.app.status.experimental={auto_wakeup:auto,manual_control:manual};vm.runInNewContext('manualPad.update()',context);
  assert.equal(wake.classList.hidden,!auto);assert.equal(panel.classList.hidden,!manual);
  if(!manual){const count=calls.length;down();await flush();assert.equal(calls.length,count);}
  context.app.status.working_status='Hibernating';const count=calls.length;await wake.handlers.click();assert.equal(calls.length,count+(auto?1:0));context.app.status.working_status='Standby';
 }
 const full=fs.readFileSync(path.join(__dirname,'../../src/web/app.js'),'utf8');
 let resolveRead,backgroundCalls=0;
 const background={manualHolding:true,app:{apiBusy:false,map:null,status:null},displayedMap:()=>({}),api:()=>{backgroundCalls++;return new Promise(resolve=>{resolveRead=resolve;});}};
 vm.createContext(background);
 vm.runInContext(full.slice(full.indexOf('async function refresh()'),full.indexOf('function eventElement(')),background);
 vm.runInContext(full.slice(full.indexOf('async function loadEvents()'),full.indexOf('function daySummary(')),background);
 await background.refresh();await background.loadEvents();assert.equal(backgroundCalls,0);
 for(const action of ['refresh','loadEvents']){
  background.manualHolding=false;const running=background[action]();await flush();background.manualHolding=true;resolveRead({items:[]});await running;
  assert.equal(background.app.apiBusy,false);
 }
 assert.equal(backgroundCalls,2); // No map request or rendering after a hold begins.
 console.log('manual web UI PASS: long hold, release before start, cancellation, page exit, failed renewal');
})().catch(e=>{console.error(e);process.exitCode=1;});
