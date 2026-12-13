'use strict';
const fs=require('node:fs');
const path=require('node:path');
const english=JSON.parse(fs.readFileSync(path.join(__dirname,'../../src/web/lang-en.json'),'utf8'));
const t=key=>english[key]||key;
const tf=(key,...values)=>t(key).replace(/\{(\d+)\}/g,(part,index)=>index<values.length?String(values[index]):part);
function install(vm){
 if(vm.__zigmaI18nInstalled)return;
 const create=vm.createContext,run=vm.runInNewContext;
 vm.createContext=function(context,...args){Object.assign(context,{t,tf});return create.call(this,context,...args);};
 vm.runInNewContext=function(code,context,...args){Object.assign(context,{t,tf});return run.call(this,code,context,...args);};
 vm.__zigmaI18nInstalled=true;
}
module.exports={install,t,tf};
