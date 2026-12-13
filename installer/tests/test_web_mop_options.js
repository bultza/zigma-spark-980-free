require('./i18n_test_helper').install(require('node:vm'));
const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict'),path=require('node:path');
const source=fs.readFileSync(path.join(__dirname,'../../src/web/app.js'),'utf8');
const code=source.slice(source.indexOf('function renderMoppingOptions('),source.indexOf('function sTime('));
function fixture(){
 const elements=new Map(),calls=[];
 const $=id=>{if(!elements.has(id))elements.set(id,{classList:{toggle(name,value){this[name]=value;}}});return elements.get(id);};
 const app={status:{accessory:'water_tank',y_mop:false,dnd:true,options_editable:true,options_read_at:90},connected:true,busy:false};
 let status=()=>({...app.status}),dispatch=()=>({result:'dispatched',dispatched_at:100});
 const ctx=vm.createContext({app,$,JSON,console,setTimeout:fn=>fn(),api:async(url,request)=>{if(request){calls.push(JSON.parse(request.body));return dispatch();}return status();}});
 vm.runInContext(code,ctx);ctx.renderStatus=()=>ctx.renderMoppingOptions(app.status);ctx.renderStatus();
 return {app,$,calls,render:ctx.renderStatus,send:ctx.sendMoppingOption,status:fn=>status=fn,dispatch:fn=>dispatch=fn};
}
(async()=>{
 // Options can be configured before fitting the tank, including while vacuuming.
 for(const accessory of ['water_tank','dustbin','unknown',undefined]){
  for(const key of ['y_mop','dnd']){
   const f=fixture(),value=key==='y_mop';f.app.status.accessory=accessory;f.render();
   assert.equal(f.$('mopping-options').classList.hidden,false);
   assert.equal(f.$('clean-y-mop').disabled,false);assert.equal(f.$('clean-dnd').disabled,false);
   f.status(()=>({...f.app.status,[key]:value,options_read_at:101}));
   await f.send(key,value);assert.deepEqual(f.calls,[{action:'setoption',[key]:value}]);
   assert.equal(f.app.status.accessory,accessory);
  }
 }
 for(const key of ['y_mop','dnd']){
  const f=fixture(),value=key==='y_mop';let reads=0;
  f.status(()=>{reads++;return {...f.app.status,[key]:reads===1?!value:value,options_read_at:101};});
  await f.send(key,value);assert.deepEqual(f.calls,[{action:'setoption',[key]:value}]);
  assert.match(f.$('mopping-options-result').textContent,/Robot reports/);assert.equal(f.app.busy,false);assert.equal(reads,2);
 }
 {const f=fixture();f.app.status.y_mop=null;f.render();assert.equal(f.$('clean-y-mop').indeterminate,true);assert.match(f.$('y-mop-state').textContent,/unavailable/);}
 // An accepted send is not confirmation; neither is an expired/pre-dispatch report.
 for(const matches of [false,true]){
  const f=fixture();f.status(()=>({...f.app.status,y_mop:matches,options_read_at:90}));
  await f.send('y_mop',true);assert.match(f.$('mopping-options-result').textContent,/not confirmed/);assert.equal(f.calls.length,1);
 }
 for(const failure of ['Rejected','Timed out']){
  const f=fixture();f.$('clean-y-mop').checked=true;f.dispatch(()=>{throw Error(failure);});
  await f.send('y_mop',true);assert.equal(f.$('clean-y-mop').checked,false);assert.equal(f.app.busy,false);assert.equal(f.calls.length,1);
 }
 {const f=fixture();f.app.connected=false;f.render();assert.equal(f.$('clean-dnd').disabled,true);}
 {const f=fixture();f.app.status.options_editable=false;f.render();assert.equal(f.$('clean-y-mop').disabled,true);}
 {const f=fixture();f.status(()=>({...f.app.status,accessory:'dustbin'}));await f.send('y_mop',true);assert.equal(f.$('mopping-options').classList.hidden,false);assert.equal(f.app.status.dnd,true);}
 for(const blocked of ['busy','disconnected','unavailable']){
  const f=fixture();f.app.busy=blocked==='busy';f.app.connected=blocked!=='disconnected';f.app.status.options_editable=blocked!=='unavailable';
  f.render();await f.send('dnd',false);assert.equal(f.calls.length,0);assert.equal(f.$('clean-dnd').disabled,true);
 }
 const html=fs.readFileSync(path.join(__dirname,'../../src/web/index.html'),'utf8');
 assert(html.includes('Applies only when mopping with the water tank.'));
 assert(!html.includes('id="mopping-options" class="hidden"'));
 console.log('Mopping options: visibility, unknowns, no implicit reset, feedback, failures and no retry PASS');
})().catch(error=>{console.error(error);process.exitCode=1;});
