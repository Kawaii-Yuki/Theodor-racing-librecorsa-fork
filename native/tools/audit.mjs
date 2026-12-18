// Offline candidate inventory, never grants release approval.
import {readFileSync, readdirSync, lstatSync} from 'node:fs';
import {createHash} from 'node:crypto';
import assert from 'node:assert/strict';
const plugin='unreal/Plugins/TAWVehicleDynamics/';
const module=plugin+'Source/TAWVehicleDynamics/';
const names=['LICENSE','CREDITS.md','unreal/TAWSandbox.uproject','unreal/Config/DefaultEngine.ini','unreal/Config/DefaultInput.ini',
 plugin+'TAWVehicleDynamics.uplugin',...['AlphaVisual.h','TAWMode.h','TAWMode.cpp','TAWVehicleDynamics.Build.cs'].map(x=>module+x),
 ...['TAWSandbox.Target.cs','TAWSandboxEditor.Target.cs','TAWSandbox/TAWSandbox.Build.cs','TAWSandbox/TAWSandbox.cpp'].map(x=>'unreal/Source/'+x),
 ...'controls drive linkage mechanics quay race session sound steering tyre vehicle'.split(' ').map(x=>'native/core/'+x+'.hpp')].sort();
function check(input){
 assert.deepEqual(input.slice().sort(),names,'Unexpected or missing file');
}
for(const extra of ['../bad','public/model.glb','src/lib/sim/x.ts','unreal/a.dll','LICENSE'])assert.throws(()=>check([...names,extra]));
assert.throws(()=>check(names.slice(1)));
const root=process.argv[2]||'.';
const data=file=>readFileSync(root+'/'+file);
if(root!=='.')check(readdirSync(root,{recursive:true}).filter(p=>!lstatSync(root+'/'+p).isDirectory()).map(p=>p.replaceAll('\\','/')));
const files=names.map(file=>{
 let path=root;
 for(const part of file.split('/')){
   path+='/'+part;
   assert(!lstatSync(path).isSymbolicLink(),path);
 }
 const bytes=data(file);
 assert(!bytes.includes(0));
 if(file.endsWith('uproject')||file.endsWith('uplugin'))JSON.parse(bytes);
 if(file==='LICENSE'){
   const lf=Buffer.from(bytes.toString().replaceAll('\r\n','\n'));
   assert.equal(createHash('sha1').update('blob '+lf.length+'\0').update(lf).digest('hex'),'5b586a88f8e599a3815475cc8b91e5f1939a2d87');
 }
 return {file,sha256:createHash('sha256').update(bytes).digest('hex')};
});
console.log(JSON.stringify({release:false,scope:'local source only',files},null,2));