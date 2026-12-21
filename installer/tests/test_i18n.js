'use strict';
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path'),vm=require('node:vm');
const web=path.join(__dirname,'../../src/web');
const english=JSON.parse(fs.readFileSync(path.join(web,'lang-en.json')));
const german=JSON.parse(fs.readFileSync(path.join(web,'lang-de.json')));
const spanish=JSON.parse(fs.readFileSync(path.join(web,'lang-es.json')));
const russian=JSON.parse(fs.readFileSync(path.join(web,'lang-ru.json')));
const sources=JSON.parse(fs.readFileSync(path.join(web,'lang-sources.json')));
const engine=fs.readFileSync(path.join(web,'i18n.js'),'utf8').split('function translateStatic()')[0];
const context={};vm.createContext(context);vm.runInContext(engine,context);
const lookup=expression=>vm.runInContext(expression,context);
assert.equal(lookup('t("missing.key")'),'missing.key');
vm.runInContext('zigmaI18n.english={example:"English",blank:"English"};zigmaI18n.current={example:"Deutsch",blank:""}',context);
assert.equal(lookup('t("example")'),'Deutsch');
assert.equal(lookup('t("blank")'),'');
vm.runInContext('zigmaI18n.current={}',context);
assert.equal(lookup('t("blank")'),'English');
assert.equal(lookup('t("missing.key")'),'missing.key');
vm.runInContext('zigmaI18n.current={"missing.key":"Only German"}',context);
assert.equal(lookup('t("missing.key")'),'missing.key');
vm.runInContext('zigmaI18n.english={template:"Hello {0}"};zigmaI18n.current={}',context);
assert.equal(lookup('tf("template","Ada")'),'Hello Ada');
for(const name of ['app.js','nor.js']){
 const source=fs.readFileSync(path.join(web,name),'utf8');
 for(const [,key] of source.matchAll(/\btf?\("([^"]+)"/g))assert.equal(typeof english[key],'string',`${name}: ${key}`);
}
for(const [source,key] of Object.entries(sources))assert.equal(english[key],source);
assert.deepEqual(Object.keys(spanish).sort(),Object.keys(english).sort());
assert.deepEqual(Object.keys(russian).sort(),Object.keys(english).sort());
for(const dictionary of [german,spanish,russian])for(const [key,value] of Object.entries(dictionary)){
 assert.equal(typeof english[key],'string',key);
 const markers=s=>[...new Set([...s.matchAll(/\{\d+\}/g)].map(x=>x[0]))].sort();
 assert.deepEqual(markers(value),markers(english[key]),key);
}
console.log('i18n dictionaries and fallback PASS');
