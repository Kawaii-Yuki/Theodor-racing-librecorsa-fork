// Run with the UE -TAWAudioTrial -DeterministicAudio log.
import {readFileSync} from 'node:fs';
import assert from 'node:assert/strict';
const log=readFileSync(process.argv[2],'utf8');
const rows=log.split(/\r?\n/).filter(line=>/Refine(Trial|Resume) run=/.test(line));
assert.equal(rows.length,42);
let minimumPeak=Infinity;
for(const [i,line] of rows.entries()){
    const data=Object.fromEntries([...line.matchAll(/(\w+)=([-\d.]+)/g)].map(([,key,value])=>[key,Number(value)]));
    assert.equal(data.run,Math.floor(i/2));
    assert(data.playing===1 && data.peak>0 && data.callbacks>0,line);
    minimumPeak=Math.min(minimumPeak,data.peak);
    if(i%2===0){
        assert(line.includes('RefineTrial') && data.active===1 && data.gen===data.run+1,line);
        assert(data.raw===1 && data.speed>0 && data.steer*(data.run%2?1:-1)>0,line);
    }else assert(line.includes('RefineResume') && data.paused===0,line);
}
console.log(JSON.stringify({starts:21,returns:20,resumes:21,minimumPeak}));
