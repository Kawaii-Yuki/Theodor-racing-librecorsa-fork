// node native/tools/continuity.mjs timeline.csv FF|FR|AWD|manual|blocked|direct
import {readFileSync} from 'node:fs';
import assert from 'node:assert/strict';
const [file,mode]=process.argv.slice(2);
const [header,...lines]=readFileSync(file,'utf8').trim().split(/\r?\n/);
const keys=header.split(',');
const layout=['FF','FR','AWD'].indexOf(mode);
assert(layout>=0||['manual','blocked','direct'].includes(mode));
const vec=(r,k)=>['x','y','z'].map(s=>r[k+s]);
const minus=(a,b)=>a.map((v,j)=>v-b[j]);
const norm=a=>Math.hypot(...a);
const dot=(a,b)=>a.reduce((t,v,j)=>t+v*b[j],0);
const dist=(a,b)=>norm(minus(a,b));
const quat=(r,k)=>[...vec(r,k),r[k+'w']];
const angle=(a,b)=>2*Math.acos(Math.min(1,Math.abs(dot(a,b))/(norm(a)*norm(b))));
let noOps=0,prev,first,events=[], max={}, turn=0,braking=0,back=0,contacts=0,off=0;
function peak(name,v){assert(Number.isFinite(v),name);max[name]=Math.max(max[name]??0,v)}
for(const [i,line] of lines.entries()){
 const a=line.split(',');
 assert.equal(a.length,keys.length,'schema');
 const r=Object.fromEntries(keys.map((k,j)=>[k,k==='reason'?a[j]:Number(a[j])]));
 for(const k of keys)if(k!=='reason')assert(Number.isFinite(r[k]),k);
 first??=r;
 if(r.reason!=='none')events.push([r.tick,r.reason]);
 const reset=r.reason.startsWith('Recover_');
 assert.equal(r.generation,1);
 assert.equal(r.simulating,0);
 assert.equal(r.dropped,0);
 assert.equal(r.layout,layout<0?1:layout);
 assert.equal(r.tick%2,0);
 assert(Math.abs(r.snap_s-r.tick*.002)<1e-8);
 assert(r.blend>=0&&r.blend<=1);
 assert.equal(r.resets,(prev?.resets??0)+Number(reset));
 if(mode==='direct')assert.equal(r.blend,1);
 if(reset)assert(norm(vec(r,'v'))===0 && r.invalid && !r.offtrack && r.blend===(mode==='direct'?1:0) && dist(vec(r,'prev'),vec(r,'p'))===0);
 const p=vec(r,'p'),v=vec(r,'v'),actor=vec(r,'a'),old=vec(r,'prev');
 const expected=old.map((x,j)=>x+(p[j]-x)*r.blend);
 peak('renderResidualM',dist(expected,vec(r,'r')));
 const target=vec(r,'r');
 peak('actorResidualM',dist(actor,target));
 // UE SceneComponent may retain the exact prior transform if FVector::Equals
 // (UE_KINDA_SMALL_NUMBER in cm) finds no change. Check the actual prior value.
 const before=[r.preAx,r.preAy,r.preAz];
 const retained=dist(actor,before)===0 && dist(actor,target)>0 &&
   minus(target,before).every(d=>Math.abs(d*100)<=1e-4);
 if(retained)noOps++;
 peak('writeResidualM',dist(actor,retained?before:target));
 peak('coreActorLagM',dist(p,actor));
 peak('orientationLagRad',angle(quat(r,'q'),quat(r,'aq')));
 peak('integrationResidualM',r.drift_m);
 peak('correctionM',r.correction_m);
 peak('speedMS',norm(v));
 contacts+=r.contacts;off+=r.offtrack;
 turn+=Number(Math.abs(r.steer)>.02);braking+=Number(r.brake>.05);
 if(prev){
   assert(r.tick>=prev.tick && r.wall_s>prev.wall_s);
   peak('externalWriteM',dist([r.preAx,r.preAy,r.preAz],vec(prev,'a')));
   if(!reset){
     assert.equal(r.substeps-prev.substeps,16*(r.tick-prev.tick));
     const dt=r.snap_s-prev.snap_s;
     const step=minus(p,vec(prev,'p')), draw=minus(actor,vec(prev,'a'));
     const v0=vec(prev,'v');
     const delta=minus(step,v.map((x,j)=>.5*(x+v0[j])*dt));
     peak('frameResidualM',norm(delta));
     peak('cameraTravelM',dist(vec(r,'c'),vec(prev,'c')));
     peak('lastViewResidualM',dist([r.povX,r.povY,r.povZ],vec(prev,'c')));
     if(norm(v)>1&&(dot(step,v)<-1e-7||dot(draw,v)<-1e-7))back++;
     // Speed bound plus the actual 4 ms pose latency. No fixed jump threshold per frame.
     const upper=Math.max(norm(v),norm(v0))+20*(dt+.004);
     assert(norm(step)<=upper*dt+1e-7,'core discontinuity '+i);
     assert(norm(draw)<=upper*(dt+.004)+1e-7,'render discontinuity '+i);
     assert(angle(quat(r,'aq'),quat(prev,'aq'))<=5*(dt+.004),'rotation discontinuity '+i);
   }
 }
 prev=r;
}
assert(prev);
const result={mode,frames:lines.length,seconds:prev.wall_s-first.wall_s,ticks:prev.tick,substeps:prev.substeps,
 laps:prev.laps,resets:prev.resets,events,contacts,off,back,turn,braking,noOps,max};
console.log(JSON.stringify(result,null,2));
assert.equal(back,0);
assert(max.writeResidualM<1e-7 && max.renderResidualM<1e-7 && max.externalWriteM<1e-7);
assert(max.integrationResidualM<.0001 && max.orientationLagRad<.02);
assert.equal(events[0][1],'StartRun');
assert(braking>0&&turn>0);
if(layout>=0){
 assert(result.seconds>=180 && prev.tick>=90000 && prev.laps>=2 && prev.substeps===16*prev.tick);
 assert.equal(off,0);
 assert.equal(contacts,0);
}
assert.deepEqual(events.slice(1).map(e=>e[1]),(mode==='manual'||mode==='direct')?['Recover_key11','Recover_pad34']:[]);