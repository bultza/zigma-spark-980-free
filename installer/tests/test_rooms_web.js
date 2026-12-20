'use strict';
// Room selection geometry in the web UI; no browser or robot commands.
const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict'),path=require('node:path');
const text=fs.readFileSync(path.join(__dirname,'../../src/web/app.js'),'utf8');
const ctx=vm.createContext({});
vm.runInContext('var app={};function mapContext(map){return {map_id:map?.map_id,width:map?.width,height:map?.height,map_origin:map?.map_origin?.slice()};}'+text.slice(text.indexOf('const roomPalette='),text.indexOf('function toggleRoom(')),ctx);
const run=code=>vm.runInContext(code,ctx);
// An L-shaped room and a square room beside it, in map cells.
run(`var rooms=[{room_id:4,points:[{x:0,y:0},{x:10,y:0},{x:10,y:4},{x:4,y:4},{x:4,y:10},{x:0,y:10}]},{room_id:7,points:[{x:10,y:0},{x:20,y:0},{x:20,y:10},{x:10,y:10}]}]`);
assert.equal(run('roomAtPoint({x:2,y:8},rooms)'),4);
assert.equal(run('roomAtPoint({x:7,y:7},rooms)'),null,'inside the L notch is outside room 4');
assert.equal(run('roomAtPoint({x:15,y:5},rooms)'),7);
assert.equal(run('roomAtPoint(null,rooms)'),null);
const c=JSON.parse(run('JSON.stringify(roomCentroid(rooms[1].points))'));
assert.deepEqual(c,{x:15,y:5});
// Degenerate outline falls back to the vertex mean instead of dividing by zero.
assert.deepEqual(JSON.parse(run('JSON.stringify(roomCentroid([{x:0,y:0},{x:2,y:0},{x:4,y:0}]))')),{x:2,y:0});
// Rooms are shown only on the map they were read from; map_id type does not matter.
run(`app={map:{map_id:'21',width:171,height:341,map_origin:[120,83]},rooms:{available:true,rooms:[],map_context:{map_id:21,width:171,height:341,map_origin:[120,83]}}}`);
assert.equal(run('roomsAligned()'),true);
run('app.map.map_origin=[121,83]');assert.equal(run('roomsAligned()'),false);
run('app.map.map_origin=[120,83];app.rooms.available=false');assert.equal(run('roomsAligned()'),false);
assert.equal(run('roomColor(3)'),run('roomColor(11)'),'palette wraps');
// The view selector starts unset, which the rest of the UI treats as the raster map.
run(`function displayedMap(){return {geometry:false};}app.connected=true;app.status={capabilities:{rooms:true}};app.map.available=true`);
assert.equal(run('roomsReady()'),true,'unset mapView counts as map');
run(`app.mapView='laser'`);assert.equal(run('roomsReady()'),false);
run(`app.mapView='map';app.status.capabilities.rooms=false`);assert.equal(run('roomsReady()'),false);
const outcomes=vm.createContext({t:key=>key});
vm.runInContext(text.slice(text.indexOf('function roomOutcomeText('),text.indexOf('function roomsStatusText(')),outcomes);
assert.equal(vm.runInContext("roomOutcomeText({phase:'unconfirmed'})",outcomes),'app.rooms_unconfirmed');
assert.equal(vm.runInContext("roomOutcomeText({phase:'unsaved'})",outcomes),'app.rooms_unsaved');
assert.equal(vm.runInContext("roomOutcomeText({phase:'unchanged',action:'room_split'})",outcomes),'app.rooms_split_unchanged');
console.log('Room hit-testing, centroids, map alignment and outcome labels: PASS');
