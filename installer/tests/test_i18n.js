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
 for(const [,quote,key] of source.matchAll(/\btf?\((['"])([^'"\n]+)\1\s*[,)]/g))assert.equal(typeof english[key],'string',`${name}: ${key}`);
}
for(const [source,key] of Object.entries(sources))assert.equal(english[key],source);
assert.deepEqual(Object.keys(german).sort(),Object.keys(english).sort());
assert.deepEqual(Object.keys(spanish).sort(),Object.keys(english).sort());
assert.deepEqual(Object.keys(russian).sort(),Object.keys(english).sort());
const html=fs.readFileSync(path.join(web,'index.html'),'utf8');
for(const [,key] of html.matchAll(/data-i18n="([^"]+)"/g))assert.equal(typeof english[key],'string',`index.html: ${key}`);
assert.match(html,/<button id="pause-command" data-i18n="html\.pause\.6d78e4"/);
const proxyHtml=html.match(/<form class="access-form" id="proxy-host-form">[\s\S]*?<\/form>/)?.[0];
assert.ok(proxyHtml);
for(const key of ['html.proxy_domain_title','html.proxy_domain_warning','html.proxy_domain_label','html.proxy_domain_help','html.proxy_domain_ack']){
 assert.ok(proxyHtml.includes(`data-i18n="${key}"`),key);
 assert.notEqual(russian[key],english[key],key);
}
const pauseNode={nodeValue:'Pause',parentElement:{closest:()=>null,getAttribute:name=>name==='data-i18n'?'html.pause.6d78e4':null}};
const iconNode={nodeValue:'',parentElement:{closest:()=>null,getAttribute:()=>null}};
const proxyNode={nodeValue:english['html.proxy_domain_warning'],parentElement:{closest:()=>null,getAttribute:name=>name==='data-i18n'?'html.proxy_domain_warning':null}};
const nodes=[iconNode,pauseNode,proxyNode];let nextNode;
const commandBox={value:english['html.help_show_help_status_robot_status_and_s.f20ca7']};
context.document={body:{},documentElement:{},createTreeWalker:()=>({nextNode(){nextNode=nodes.shift();return !!nextNode;},get currentNode(){return nextNode;}}),querySelectorAll:selector=>selector==='textarea[readonly]'?[commandBox]:[]};
context.NodeFilter={SHOW_TEXT:4};
vm.runInContext(fs.readFileSync(path.join(web,'i18n.js'),'utf8').match(/function translateStatic\(\)\{[\s\S]*?\n\}/)[0],context);
vm.runInContext(`zigmaI18n.language='ru';zigmaI18n.english=${JSON.stringify(english)};zigmaI18n.current=${JSON.stringify(russian)};zigmaI18n.sources=${JSON.stringify(sources)};translateStatic()`,context);
assert.equal(pauseNode.nodeValue,'Пауза');
assert.equal(iconNode.nodeValue,'');
assert.equal(proxyNode.nodeValue,russian['html.proxy_domain_warning']);
assert.equal(commandBox.value,russian['html.help_show_help_status_robot_status_and_s.f20ca7']);
for(const dictionary of [german,spanish,russian])for(const [key,value] of Object.entries(dictionary)){
 assert.equal(typeof english[key],'string',key);
 const markers=s=>[...new Set([...s.matchAll(/\{\d+\}/g)].map(x=>x[0]))].sort();
 assert.deepEqual(markers(value),markers(english[key]),key);
}
console.log('i18n dictionaries and fallback PASS');
