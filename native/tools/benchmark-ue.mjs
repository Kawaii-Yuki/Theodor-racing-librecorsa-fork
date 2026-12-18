// Usage: node native/tools/benchmark-ue.mjs path/to/TAWBenchmark.csv
import {readFileSync} from 'node:fs';
const [header,...lines]=readFileSync(process.argv[2],'utf8').trim().split(/\r?\n/);
if(header!=='wall,frame_ms,dt,physics_ms,steps,dropped_s,speed_ms,gate') throw Error('schema');
const rows=lines.map(line=>line.split(',').map(Number));
if(rows.some((r,i)=>r.length!==8 || !r.every(Number.isFinite) || r[4]%32!==0 ||
  r[4]<0 || r[3]<0 || (i && r[0]<=rows[i-1][0]))) throw Error('invalid sample');
const start=rows.findIndex(r=>r[0]>=5);
const end=rows.at(-1);
if(start<0 || end[0]<35) throw Error('incomplete run');
const data=rows.slice(start+1);
const seconds=end[0]-rows[start][0];
const sum=a=>a.reduce((x,y)=>x+y,0);
const total=i=>sum(data.map(r=>r[i]));
const frames=data.map(r=>r[1]).sort((a,b)=>a-b);
const physics=data.map(r=>r[3]).sort((a,b)=>a-b);
const active=data.filter(r=>r[4]>0);
const slow=frames.slice(-Math.ceil(frames.length/100));
const stats=a=>Object.fromEntries([.5,.95,.99,1].map(p=>[100*p,a[Math.ceil(p*a.length)-1]]));
const dropped=end[5]-rows[start][5];
const result={seconds,frames:data.length,fps:data.length/seconds,slowestPercentFPS:1000*slow.length/sum(slow),
  frameMs:stats(frames),physicsMs:stats(physics),activeFrames:active.length,
  steps:total(4),stepsPerWallSecond:total(4)/seconds,meanUsPerStep:total(3)*1000/total(4),
  overBudgetBatches:active.filter(r=>r[3]>r[4]*.125).length,dropped,
  simulatedSeconds:total(4)/8000,engineSeconds:total(2),peakSpeed:Math.max(...data.map(r=>r[6])),
  gates:[...new Set(data.map(r=>r[7]))]};
console.log(JSON.stringify(result,null,2));
if(!active.length || result.peakSpeed<=0 || result.gates.length<2 || dropped>0 ||
   Math.abs(result.simulatedSeconds-result.engineSeconds)>.00401) process.exitCode=1;
