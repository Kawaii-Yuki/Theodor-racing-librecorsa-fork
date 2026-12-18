// node native/tools/check-drive.mjs <UE -TAWDriveReplay log> FF|FR|AWD
import {readFileSync} from 'node:fs';
import assert from 'node:assert/strict';
const [file,layout]=process.argv.slice(2);
const rows=readFileSync(file,'utf8').split(/\r?\n/).filter(line=>line.includes('DriveInput ')).map(line=>{
    const fields=line.split('DriveInput ')[1].split(',').map(Number);
    assert(fields.length===16 && fields.every(Number.isFinite));
    const [tick,w,s,q,e,mode,gear,drive,hold,v,gas,brake,cut,wheel,generation,abs]=fields;
    assert.equal(generation,1);
    assert.equal(mode,0);
    assert.equal(drive,['FF','FR','AWD'].indexOf(layout));
    assert(cut>=0 && cut<=1 && wheel>=0 && wheel<=1);
    return {tick,w,s,q,e,gear,hold,v,gas,brake,cut,wheel,abs};
});
assert(rows.some(r=>r.abs>0) && rows.some(r=>r.cut>0));
for(let i=1;i<rows.length;i++){
    const r=rows[i],prev=rows[i-1];
    if(r.brake>0 && !r.e && prev.gear>0 && r.gear>0)assert(r.gear<=prev.gear);
}
const taps=rows.filter(r=>r.q||r.e);
assert.deepEqual(taps.map(r=>[r.q,r.e,r.gear]),[[0,1,2],[1,0,1],[0,1,2],[0,1,-1]]);
assert(taps.slice(0,3).every(r=>r.hold>0));
assert.equal(taps[3].hold,0);
assert(rows.some(r=>r.tick>taps[1].tick && r.tick<taps[2].tick && !r.hold));
for(const r of rows.filter(r=>r.hold>0))assert.equal(r.gear,taps.filter(t=>t.tick<=r.tick).at(-1).gear);
const changes=rows.filter((r,i)=>i && (r.gear<0)!==(rows[i-1].gear<0));
assert.deepEqual(changes.map(r=>r.gear),[-1,1]);
assert(changes.every(r=>Math.abs(r.v)<.2 && !r.hold));
assert(rows.some(r=>r.v>1 && r.s && r.brake>0 && !r.gas));
assert(rows.some(r=>r.v< -1 && r.w && r.brake>0 && !r.gas));
assert(rows.some(r=>r.tick>changes[1].tick && r.v>2 && r.w));
console.log(JSON.stringify({layout,taps,changes,peakAbs:Math.max(...rows.map(r=>r.abs)),peakCut:Math.max(...rows.map(r=>r.cut)),final:rows.at(-1)},null,2));