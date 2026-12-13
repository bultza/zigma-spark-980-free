require('./i18n_test_helper').install(require('node:vm'));
const fs=require('fs'),vm=require('vm'),assert=require('assert'),path=require('path');
const source=fs.readFileSync(path.join(__dirname,'../../src/web/app.js'),'utf8');
let click,confirmed=true,backup=true,calls=[];
const c={mapButton:()=>({classList:{add(){}},addEventListener:(event,fn)=>click=fn}),confirmMapAction:async(...args)=>{assert.equal(args[3],'CLEAR ALL');return confirmed;},$:id=>{assert.equal(id,'map-action-backup');return {checked:backup};},mapMutation:async(button,fn)=>fn(),api:async(url,req)=>calls.push([url,JSON.parse(req.body)]),newCopyId:()=> '0123456789abcdef0123456789abcdef',app:{},drawMap(){}};
vm.createContext(c);vm.runInContext(source.slice(source.indexOf('function renderClearAllMaps('),source.indexOf('async function loadSavedMaps(')),c);
(async()=>{
 c.renderClearAllMaps({clear_all_available:false},{});assert(!click);
 c.renderClearAllMaps({clear_all_available:true,native_reference_id:'12'},{});await click();assert.equal(calls[0][0],'/api/maps/clear-all');assert.equal(calls[0][1].active_id,'12');assert.equal(calls[0][1].backup,true);assert.equal(calls[0][1].confirmation_text,'CLEAR ALL');assert(!calls[0][1].id);
 backup=false;await click();assert.equal(calls[1][1].backup,false);
 confirmed=false;await click();assert.equal(calls.length,2);
 console.log('Issue15 Clear all UI: separate scope, logical reference, backup choice and cancellation PASS');
})().catch(e=>{console.error(e);process.exitCode=1;});
