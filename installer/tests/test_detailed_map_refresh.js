require('./i18n_test_helper').install(require('node:vm'));
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path'),vm=require('node:vm');
const source=fs.readFileSync(path.join(__dirname,'../../src/web/app.js'),'utf8');
const current={available:true,map_id:'13',width:200,height:150,map_origin:[10,20],zones:[]};
const detail={available:true,map_id:'13',width:240,height:240,grid_origin:[10,20],preview_step:1,resolution_m:.05};
const app={page:'control',mapView:'detailed',map:current,detailMap:detail,status:{working_status:'Standby'},tool:'zone',selection:{x:1,y:2,width:3,height:4},selectionContext:{map_id:'13',width:200,height:150,map_origin:[10,20]},areaQueue:[],view:{zoom:2,panX:8,panY:5},apiBusy:false};
const elements=new Map();let toolChanges=0,nextMap=current,mapBusy=false;const calls=[];
const sandbox={app,manualHolding:false,laserView:{overlay:false},document:{},api:async url=>{calls.push(url);if(mapBusy&&url==='/api/map'){const error=new Error('map_refresh_pending');error.code='map_refresh_pending';throw error;}return url==='/api/status'?{working_status:'Standby',navigation_pose:null}:nextMap;},
 loadDetailedMap:async()=>{},setTool:()=>{toolChanges++;app.tool='pan';app.selection=null;},updateZoneFeedback(){},loadRooms:async()=>{},roomsWaiting:()=>false,roomsReady:()=>false,
 renderStatus(){},renderSelection(){},renderZones(){},renderRooms(){},drawMap(){},toast(){},showError(){},manualPad:{release(){}},
 $:id=>{if(!elements.has(id))elements.set(id,{classList:{add(){},remove(){}},textContent:'',disabled:false});return elements.get(id);},
 t:key=>key,console};
vm.createContext(sandbox);
for(const name of ['mapDisplay','detailedDisplay','detailedOverlayGeometry','editableMapFrame','displayedMap','mapContext']){
 const line=source.split('\n').find(s=>s.startsWith(`function ${name}(`));
 assert.ok(line,name);vm.runInContext(line,sandbox);
}
vm.runInContext(source.slice(source.indexOf('async function refresh()'),source.indexOf('function eventElement(')),sandbox);
(async()=>{
 await sandbox.refresh();await app.mapTask;await sandbox.refresh();await app.mapTask;
 assert.equal(app.tool,'zone');assert.deepEqual(app.selection,{x:1,y:2,width:3,height:4});assert.equal(toolChanges,0);
 assert.equal(app.view.zoom,2);
 // Status/room polling during the first saved-file read must keep the draft
 // and camera while that view temporarily has no raster to align yet.
 app.tool='rooms';app.detailBusy=true;app.detailMap=null;
 await sandbox.refresh({map:false});await app.mapTask;
 assert.equal(app.tool,'rooms');assert.equal(app.view.zoom,2);assert.equal(toolChanges,0);
 app.detailBusy=false;app.detailMap=detail;app.tool='zone';
 nextMap={...current,map_id:'14'};
 await sandbox.refresh();await app.mapTask;
 assert.equal(app.tool,'pan');assert.equal(toolChanges,1);
 calls.length=0;await sandbox.refresh({map:false});
 assert.deepEqual(calls,['/api/status']);
 mapBusy=true;const retained=app.map;await sandbox.refresh();await app.mapTask;
 assert.equal(app.map,retained);assert.equal(app.connected,true);
 console.log('Detailed map refresh keeps an aligned drawing tool and falls back when the map changes PASS');
})().catch(error=>{console.error(error);process.exitCode=1;});
