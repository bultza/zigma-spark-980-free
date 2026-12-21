'use strict';
const assert=require('node:assert/strict');
const fs=require('node:fs');
const path=require('node:path');
const vm=require('node:vm');

const source=fs.readFileSync(path.join(__dirname,'../../src/web/app.js'),'utf8');
const start=source.indexOf('function appName(){');
const end=source.indexOf('function syncFanPower(',start);
assert(start>=0&&end>start);
const code=source.slice(start,end);
const html=fs.readFileSync(path.join(__dirname,'../../src/web/index.html'),'utf8');
assert.match(html,/id="brand-name">Zigma</);
assert.match(html,/class="robot-wordmark">ZIGMA</);
assert.match(html,/aria-label="Zigma Free, home"/);

for(const firmware_brand of ['puron','zigma',null]){
 const name={textContent:''};
 const context={app:{status:{firmware_brand,robot:'Ciccia'}},document:{title:'',querySelectorAll:()=>[name]}};
 vm.createContext(context);
 vm.runInContext(code,context);
 assert.equal(context.appName(),'Zigma Free');
 context.renderBrand();
 assert.equal(name.textContent,'Zigma Free');
 assert.equal(context.document.title,'Zigma Free - Ciccia');
}
console.log('Brand remains Zigma Free for every firmware identity PASS');
