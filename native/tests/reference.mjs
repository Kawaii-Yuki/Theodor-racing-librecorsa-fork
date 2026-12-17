import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'
import {stripTypeScriptTypes} from 'node:module'
import {createHash} from 'node:crypto'
const hash=x=>createHash('sha256').update(x).digest('hex')
async function load(name,digest){
  let src=readFileSync('src/lib/sim/f12026-car/'+name+'.ts','utf8').replaceAll('\r\n','\n')
  assert.equal(hash(src),digest)
  if(name==='ContactPatch') src=src.replace("import { createGroundHit } from './TrackColliderQuery';","const createGroundHit=()=>({})")
  return import('data:text/javascript;base64,'+Buffer.from(stripTypeScriptTypes(src)).toString('base64'))
}
const {queryContactPatch}=await load('ContactPatch','e1dd7c09579b7a9e33a83d1637c00d68ff15012577c276a70e2691e1ad950b4f')
const {createBrushTyre,brushForces}=await load('brush-tyre','7a0f9761f1ef059a6edade6e56fa347e3eb86b7fc7bc0733f64822c85c571bfc')
const cfg={mass:1200,r:0.31,I:1.6,g:9.81,mu:0.95,peak:0.12,
  model:{slip_ratio_limit:0.1,falloff_level:0.8,use_slip_falloff:false,relaxationLengthY:0.4},
  wheels:[[-.8,1.3],[.8,1.3],[-.8,-1.3],[.8,-1.3]],v0:10}
const {mass,r,I,g,mu,peak,model,wheels,v0}=cfg
const N=mass*g/4, tyre=createBrushTyre(model,peak,N)
let probes=0
function plane(a,b,smooth=false){
  return {smooth,query(x,z,y,out){
    probes++
    const height=a*x+b*z
    if(height>y)return false
    Object.assign(out,{height,nx:0,ny:1,nz:0,grip:mu})
    return true
  }}
}
const patch=(ground,x,z,y,out)=>queryContactPatch(ground,x,z,y,0,1,.06,.1,r,1,out)
const hit={}, flat=plane(0,0)
assert.ok(patch(plane(.1,-.2),0,0,1,hit))
assert.equal(probes,5)
const norm=Math.hypot(.1,1,.2)
for(const [k,v] of Object.entries({height:0,nx:-.1/norm,ny:1/norm,nz:.2/norm}))
  assert.ok(Math.abs(hit[k]-v)<1e-12)
assert.equal(patch(flat,0,0,-.01,hit),false)
probes=0
assert.ok(patch(plane(0,0,true),0,0,1,hit))
assert.equal(probes,1)
function run(frames,n=4,drive=true){
  let z=0,v=v0,omega=wheels.map(()=>v/r),us=0,tick=0,sub=0
  const trace=[],h=.002/n
  probes=0
  for(const frame of frames){
    us+=frame
    while(us>=2000){
      us-=2000
      const torque=!drive||tick<100?0:tick<300?350:-250
      for(let j=0;j<n;j++){
        let total=0
        for(const [i,[x,dz]] of wheels.entries()){
          assert.ok(patch(flat,x,z+dz,r,hit))
          assert.equal(hit.height,0)
          const f={}
          brushForces(tyre,(omega[i]*r-v)/v,0,peak,f)
          const force=N*hit.grip*f.fx
          assert.ok(Number.isFinite(force)&&f.fy===0)
          omega[i]+=(torque-force*r)*h/I
          total+=force
        }
        v+=total*h/mass
        z+=v*h
        assert.ok(v>0&&[v,z,...omega].every(Number.isFinite))
        sub++
      }
      tick++
      trace.push([z,v,...omega])
    }
  }
  assert.deepEqual([tick,sub,us,probes],[500,500*n,0,500*n*20])
  return trace
}
const frames=Array(250).fill(4000)
const ref=run(frames)
assert.deepEqual(ref,run(Array(500).fill(2000)))
assert.deepEqual(ref,run(Array(100).fill([500,3300,6200]).flat()))
assert.ok(ref[299][1]>v0&&ref[499][1]<ref[299][1])
const coast=run(frames,4,false).at(-1)
assert.ok(Math.abs(coast[0]-10)<1e-10&&Math.abs(coast[1]-10)<1e-10)
const fine=run(frames,8), finer=run(frames,16)
function delta(a,b){return [0,1,2].map(k=>Math.max(...a.map((row,i)=>Math.abs(row[k]-b[i][k]))))}
assert.equal(hash(JSON.stringify(ref)), 'b5e56b09681955d854d31bac1770e389dd36484d34e38ffbc0d57acd42bd3a56')
if(process.argv.includes('--csv')){
  for(const row of ref) console.log(row.join(','))
} else console.log(JSON.stringify({config:hash(JSON.stringify(cfg)),trace:hash(JSON.stringify(ref)),end:ref.at(-1),d48:delta(ref,fine),d816:delta(fine,finer)},null,2))
