// Exercise the real command handler and water synchronization with controlled API replies.
const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict'),path=require('node:path');
const source=fs.readFileSync(path.join(__dirname,'../../src/web/app.js'),'utf8');
const send=source.slice(source.indexOf('async function sendCommand('),source.indexOf('async function refresh()'));
const sync=source.split('\n').find(line=>line.trim().startsWith('if(mopping&&'));
assert(sync);
function fixture(level=2){
 const elements=new Map(),calls=[];
 const $=id=>{
  if(!elements.has(id))elements.set(id,{value:id==='clean-water-level'?'2':'3',classList:{remove(){}},addEventListener(event,fn){this[event]=fn;}});
  return elements.get(id);
 };
 const app={status:{accessory:'water_tank',working_status:'Standby',water:{level}},busy:false};
 let reply=async()=>({result:'dispatched'}),events=async()=>{};
 const context=vm.createContext({app,$,JSON,console,api:async(url,request)=>{calls.push(JSON.parse(request.body));return reply();},sTime:()=>123,toast(){},showError(){},refresh:async()=>render(),loadEvents:()=>events()});
 function render(){context.s=app.status;context.mopping=app.status.accessory==='water_tank';vm.runInContext(sync,context);}
 context.renderStatus=render;
 vm.runInContext(send,context);
 for(const id of ['clean-water-level','accessory-recheck','primary-command']){
  const line=source.split('\n').find(line=>line.startsWith(`$('${id}').addEventListener`));assert(line);vm.runInContext(line,context);
 }
 render();
 return {app,$,calls,render,reply:fn=>reply=fn,events:fn=>events=fn};
}
(async()=>{
 // A rejection or timeout restores the last report, even when it never changes.
 for(const error of [Error('Rejected'),Object.assign(Error('Timed out'),{name:'AbortError'})]){
  const f=fixture();f.reply(async()=>{throw error;});f.$('clean-water-level').value='3';
  assert.equal(await f.$('clean-water-level').change(),false);
  assert.equal(f.$('clean-water-level').value,'2');assert.equal(f.app.busy,false);
  f.render();assert.equal(f.$('clean-water-level').value,'2');assert.equal(f.calls.length,1);
  f.reply(async()=>({result:'dispatched'}));await f.$('primary-command').click();
  assert.deepEqual(f.calls[1],{action:'clean',clean_mode:'mop',water_level:2});
  // An uncertain timeout may later be confirmed by telemetry.
  f.app.status.water.level=3;f.render();assert.equal(f.$('clean-water-level').value,'3');
 }
 // Use the newest report received while the request was in flight.
 {
  const f=fixture();f.$('clean-water-level').value='3';f.reply(async()=>{f.app.status.water.level=1;f.render();throw Error('Rejected');});
  await f.$('clean-water-level').change();assert.equal(f.$('clean-water-level').value,'1');
 }
 // Check again uses the same failure recovery and never starts cleaning.
 {
  const f=fixture();f.$('clean-water-level').value='3';f.reply(async()=>{throw Error('Rejected');});
  await f.$('accessory-recheck').click();assert.equal(f.$('clean-water-level').value,'2');
  assert.deepEqual(f.calls,[{action:'setwater',water_level:3,recheck:true}]);
 }
 // Accepted dispatch keeps the requested selection while old telemetry arrives.
 // A subsequent event-list failure must not undo an accepted command either.
 for(const eventFailure of [false,true]){
  const f=fixture();f.$('clean-water-level').value='3';
  if(eventFailure)f.events(async()=>{throw Error('Events unavailable');});
  await f.$('clean-water-level').change();f.render();
  assert.equal(f.$('clean-water-level').value,'3');assert.equal(f.calls.length,1);
  f.app.status.water.level=3;f.render();assert.equal(f.app.reportedWater,3);
 }
 // Do not invent a confirmed flow when this session has never received one.
 {
  const f=fixture(null);f.$('clean-water-level').value='1';f.reply(async()=>{throw Error('Rejected');});
  await f.$('clean-water-level').change();assert.equal(f.$('clean-water-level').value,'1');assert.equal(f.app.reportedWater,undefined);
 }
 console.log('Water selector: rejection/timeout recovery, latest feedback, recheck, next start, accepted dispatch and unknown flow PASS');
})().catch(error=>{console.error(error);process.exitCode=1;});
