require('./i18n_test_helper').install(require('node:vm'));
const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict'),path=require('node:path');
const full=fs.readFileSync(path.join(__dirname,'../../src/web/app.js'),'utf8');
const source=full.slice(full.indexOf('async function sendCommand('),full.indexOf('async function refresh('));
const calls=[],element={classList:{remove(){}}};
const context={app:{busy:false},renderStatus(){},api:async(url,options)=>{calls.push(options);return {result:'delivered_to_local_queue',dispatched_at:1};},$:()=>element,toast(){},refresh:async()=>{},loadEvents:async()=>{},showError(e){throw e;}};
vm.createContext(context);vm.runInContext(source,context);
(async()=>{assert(await context.sendCommand('dock'));assert.equal(calls[0].timeoutMs,25000);assert(await context.sendCommand('pause'));assert.equal(calls[1].timeoutMs,6500);assert(await context.sendCommand('goto',{x:-12,y:20}));assert.equal(calls[2].timeoutMs,25000);assert.equal(context.app.pending.action,'goto');assert.equal(calls.length,3);console.log('web dock client PASS: wake-sized timeout for dock and goto, no retry');})().catch(e=>{console.error(e);process.exitCode=1;});
