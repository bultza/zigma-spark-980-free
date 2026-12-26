'use strict';
// Language packs are data files. English is the canonical source for every key.
const zigmaI18n={language:'en',english:{},current:{},sources:{},languages:[{code:'en',name:'English'}]};
function t(key){
 const current=zigmaI18n.current[key],english=zigmaI18n.english[key];
 if(typeof english!=='string'||english==='')return key;
 return typeof current==='string'?current:english;
}
function tf(key,...values){return t(key).replace(/\{(\d+)\}/g,(part,index)=>index<values.length?String(values[index]):part);}
function languageName(code){
 try{const name=new Intl.DisplayNames([code],{type:'language'}).of(code)||code;return name[0].toLocaleUpperCase(code)+name.slice(1);}
 catch{return code;}
}
function translateStatic(){
 const walker=document.createTreeWalker(document.body,NodeFilter.SHOW_TEXT);
 const nodes=[];while(walker.nextNode())nodes.push(walker.currentNode);
 for(const node of nodes){
  if(node.parentElement?.closest('script,style,textarea,[contenteditable]'))continue;
  const raw=node.nodeValue,source=raw.trim(),key=node.parentElement?.getAttribute('data-i18n')||zigmaI18n.sources[source];
  if(key)node.nodeValue=raw.slice(0,raw.indexOf(source))+t(key)+raw.slice(raw.indexOf(source)+source.length);
 }
 for(const element of document.querySelectorAll('[title],[aria-label],[placeholder]')){
  for(const name of ['title','aria-label','placeholder']){
   const value=element.getAttribute(name),key=zigmaI18n.sources[value]||element.getAttribute(`data-i18n-${name==='aria-label'?'aria':name}`);if(key)element.setAttribute(name,t(key));
  }
 }
 for(const element of document.querySelectorAll('textarea[readonly]')){
  const key=zigmaI18n.sources[element.value.trim()];if(key)element.value=t(key);
 }
 document.documentElement.lang=zigmaI18n.language;
}
async function loadJson(path){const result=await fetch(path);if(!result.ok)throw new Error(`Language file ${path}: ${result.status}`);return result.json();}
function loadScript(path){return new Promise((resolve,reject)=>{const script=document.createElement('script');script.src=path;script.onload=resolve;script.onerror=()=>reject(new Error(`Unable to load ${path}`));document.head.append(script);});}
async function startI18n(){
 try{zigmaI18n.english=await loadJson('/lang-en.json');}catch(error){console.warn(error);}
 try{zigmaI18n.sources=await loadJson('/lang-sources.json');}catch(error){console.warn(error);}
 try{
  const codes=await loadJson('/languages.json');
  if(Array.isArray(codes)&&codes.includes('en'))zigmaI18n.languages=[...new Set(codes.filter(code=>typeof code==='string'&&/^[a-z]{2}$/.test(code)))].map(code=>({code,name:languageName(code)})).sort((a,b)=>a.code==='en'?-1:b.code==='en'?1:a.name.localeCompare(b.name));
 }catch(error){console.warn(error);}
 let requested=localStorage.getItem('zigma-language')||'en';
 try{
  const key=sessionStorage.getItem('zigma-key')||'';
  const response=await fetch('/api/settings',{headers:{...(key?{Authorization:`Bearer ${key}`}:{})}});
  if(response.ok){const settings=await response.json();if(zigmaI18n.languages.some(item=>item.code===settings.language))requested=settings.language;}
 }catch(error){console.warn(error);}
 if(zigmaI18n.languages.some(item=>item.code===requested))zigmaI18n.language=requested;
 if(zigmaI18n.language!=='en'){
  try{zigmaI18n.current=await loadJson(`/lang-${zigmaI18n.language}.json`);}catch(error){console.warn(error);}
 }
 translateStatic();
 const select=document.getElementById('settings-language');
 if(select){
  for(const item of zigmaI18n.languages){const option=document.createElement('option');option.value=item.code;option.textContent=item.name;select.append(option);}
  select.value=zigmaI18n.language;
  select.addEventListener('change',async()=>{
   const language=select.value;
   select.disabled=true;
   try{
    const key=sessionStorage.getItem('zigma-key')||'';
    const response=await fetch('/api/settings',{method:'PUT',headers:{'Content-Type':'application/json','X-Zigma-Request':'1',...(key?{Authorization:`Bearer ${key}`}:{})},body:JSON.stringify({action:'language',value:language})});
    if(!response.ok)throw new Error(`Language setting: ${response.status}`);
    localStorage.setItem('zigma-language',language);location.reload();
   }catch(error){
    select.disabled=false;select.value=zigmaI18n.language;console.error(error);
    const result=document.getElementById('settings-result');
    if(result){result.textContent={en:'Could not save the robot language. Check access and try again.',es:'No se pudo guardar el idioma del robot. Comprueba el acceso e inténtalo de nuevo.',de:'Die Robotersprache konnte nicht gespeichert werden. Prüfe den Zugriff und versuche es erneut.',ru:'Не удалось сохранить язык робота. Проверьте доступ и попробуйте снова.'}[zigmaI18n.language]||'Could not save the robot language.';result.classList.remove('hidden');}
   }
  });
 }
 await loadScript('/nor.js');await loadScript('/app.js');
}
startI18n().catch(error=>console.error(error));
