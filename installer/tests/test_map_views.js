'use strict';
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path'),vm=require('node:vm');
const source=fs.readFileSync(path.join(__dirname,'../../src/web/app.js'),'utf8');
const rect={width:900,height:700,left:0,top:0};let reads=0,pending=null;
const app={mapView:'map',page:'control',connected:true,map:{available:true,map_id:'16',width:283,height:289,map_origin:[253,193]},status:{working_status:'PileCharging',capabilities:{rooms:true}},view:{zoom:2,panX:21,panY:-17},tool:'rooms'};
app.map.cells=Array(app.map.width*app.map.height).fill(0);
const preview=id=>({id,revision:'same-revision',preview_width:400,preview_height:480,grid_origin:[320,320],preview_step:1,resolution_m:.05});
const ctx=vm.createContext({app,document:{hidden:false,documentElement:{dataset:{theme:'light'}},createElement:()=>({getContext:()=>({putImageData(){}})})},api:async url=>{reads++;if(pending)return pending;return preview(url.split('/')[3]);},savedPreviewPixels:()=>new Uint8ClampedArray(16),ImageData:function(){},renderStatus(){},renderRooms(){},renderZones(){},drawMap(){},laserSchedule(){},setTool:tool=>{app.tool=tool;},requestAnimationFrame:fn=>fn(),$:()=>({getBoundingClientRect:()=>({...rect}),textContent:''}),t:k=>k});
for(const name of ['mapDisplay','detailedDisplay','detailedOverlayGeometry','editableMapFrame','displayedMap','mapContext','roomsReady'])vm.runInContext(source.split('\n').find(s=>s.startsWith(`function ${name}(`)),ctx);
vm.runInContext(source.slice(source.indexOf('function detailContextKey('),source.indexOf('function toScreen(')),ctx);
const camera=()=>JSON.parse(JSON.stringify(ctx.mapViewCamera()));
const sameCamera=(actual,expected)=>{assert.equal(actual.context,expected.context);for(const key of ['scale','x','y'])assert(Math.abs(actual[key]-expected[key])<1e-8,key);};
(async()=>{
 const initial=camera();
 await ctx.changeMapView('detailed');assert.equal(reads,1);assert.equal(app.tool,'rooms');assert(ctx.roomsReady());
 sameCamera(camera(),initial);
 for(let i=0;i<4;i++){await ctx.loadDetailedMap();await ctx.changeMapView('map');await ctx.changeMapView('detailed');}
 assert.equal(reads,1,'status/map refreshes and view toggles reuse the saved preview');
 sameCamera(camera(),initial);
 // Caption wrapping/layout can resize the canvas while switching views.
 ctx.renderStatus=()=>{rect.height=app.mapView==='map'?660:700;};
 await ctx.changeMapView('map');const resized=camera();
 for(const key of ['scale','x','y'])assert(Math.abs(resized[key]-initial[key])<1e-8,key);
 await ctx.changeMapView('detailed');assert.equal(reads,1);
 app.status.map_restore={operation_uid:'restore-again',at:10};await ctx.loadDetailedMap();assert.equal(reads,2,'same-slot restore invalidates the preview');
 app.map={...app.map,map_id:'17'};await ctx.loadDetailedMap();assert.equal(reads,3);assert.equal(app.detailMap.map_id,'17');
 app.status.map_reset_pending=true;await ctx.loadDetailedMap();assert.equal(app.detailMap,null);assert(!ctx.roomsReady());
 app.status.map_reset_pending=false;await ctx.loadDetailedMap();assert.equal(reads,4);
 let finish;pending=new Promise(resolve=>{finish=resolve;});app.detailMap=null;
 const stale=ctx.loadDetailedMap();app.status.map_restore.operation_uid='another-restore';finish(preview('17'));await stale;
 assert.equal(app.detailMap,null,'late response from an earlier restoration cannot populate the cache');
 pending=null;await ctx.loadDetailedMap();assert(ctx.roomsReady());
 app.detailMap.grid_origin=null;assert(!ctx.roomsReady(),'unproven saved/current alignment stays read-only');
 console.log('Map views PASS: cached native preview, restore/reset/identity invalidation, stale response, rooms, physical zoom and centre across layout changes');
})().catch(error=>{console.error(error);process.exitCode=1;});
