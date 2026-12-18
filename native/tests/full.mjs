// Local MIT reference only. Never import the production car definitions.
import {registerHooks,stripTypeScriptTypes} from 'node:module';
import {readFileSync} from 'node:fs';
import {createHash} from 'node:crypto';
const base=new URL('../../src/lib/sim/',import.meta.url);
const car='f12026-car/';
const allowed=new Set(('lut tyre-pressure ac-tyre suspension-kinematics brake-physics aero-wake track-evolution wet-tyres sim-realism track-surfaces auto-gearbox road-texture').split(' ')
  .concat('VehiclePhysics F12026CarConfig TrackColliderQuery ContactPatch steering-torque brush-tyre settle-memo'.split(' ').map(x=>car+x)));
const hash=x=>createHash('sha256').update(x).digest('hex');
const feedback=process.argv.includes('--feedback');
const channels=[];
if(feedback)globalThis.capture=(sim)=>channels.push(sim.wheels.flatMap(w=>[
 w.vx,w.vy,w.fz,w.rollingRadius,w.slipVelX,w.slipRatio,w.tanSlipAngle,w.combinedSlip,w.fx,w.fy,
 w.mz,w.mzTwist,w.twistRad,w.omega,w.driveTorqueNm,w.brakeTorqueNm,sim.telemetry.ffbTorqueNorm
]));
const resolution=Number(process.argv.find(a=>a.startsWith('--resolution='))?.split('=')[1]??4);
if(![4,8,16,32].includes(resolution))throw Error('unsupported refinement');
const finiteTrace=process.argv.includes('--finite-trace');
const settling=process.argv.includes('--settle')||finiteTrace;
const tracing=process.argv.includes("--trace")||settling; const trace=[]; if(tracing)globalThis.record=(...args)=>trace.push(args.flat());
const sources={}; const pins=JSON.parse(readFileSync(new URL("./sources.json",import.meta.url)));
registerHooks({
 resolve(id,ctx){
   if(id==='three') return {shortCircuit:true,url:new URL('../../../package/build/three.core.js',import.meta.url).href};
   const url=new URL(id+'.ts',ctx.parentURL).href;
   if(!url.startsWith(base.href)||!allowed.has(url.slice(base.href.length,-3))) throw Error(id);
   return {url,shortCircuit:true};
 },
 load(url){
   let source=readFileSync(new URL(url),'utf8').replaceAll('\r\n','\n');
   const key=url.split('/').pop(); if(pins[key]!==hash(source)) throw Error(key); sources[key]=hash(source);
   const lines=source.split('\n');
   if(url.endsWith('/F12026CarConfig.ts')) source=lines.slice(0,939).filter((_,i)=>i!==14).join('\n');
   if(url.endsWith('/wet-tyres.ts')) source=lines.slice(0,45).concat(lines.slice(112)).join('\n');
   if(url.endsWith('/suspension-kinematics.ts')) source=lines.filter((_,i)=>i!==138&&(i<145||i>=175)).join('\n')
     .replace(/const hp =[^;]+;/,'if(rawHardpoints?.length!==8) throw Error("geometry"); const hp=rawHardpoints;');
   if(url.endsWith('/VehiclePhysics.ts')) source=source.replace('  F12026_CAR_CONFIG,','').replace('options.config ?? F12026_CAR_CONFIG','options.config');
   if(tracing&&url.endsWith('/VehiclePhysics.ts'))source=source.replace('w.twistRad = stepPatchTwist', 'w.audit=[h,psiRate,absVx,w.patchHalfLengthM,.5*(muX+muY)*fz,cfa,cfk,w.twistRad];w.twistRad = stepPatchTwist').replace('ffbMz += tyreKingpinNm',`
     globalThis.record(i,w.isLeft?-1:1,w.steerRad,w.loadedRadius,kin.kpiRad,kin.casterRad,kin.kingpinScrubM,kin.kingpinTrailM,
     fx,fy,fz,w.mz,w.mzTwist,w.mx,w.gyroSteerNm,tyreKingpinNm,
     ...[_n,_fw,_lw].map(axis=>[_ex.dot(axis),_ey.dot(axis),_ez.dot(axis)]),w.deflection,w.combinedSlip,w.omega,w.hubY,w.camberLeftRad,w.audit);
     ffbMz += tyreKingpinNm`);
   if(feedback&&url.endsWith('/VehiclePhysics.ts'))source=source.replace('this.applyWallContacts();','globalThis.capture(this);this.applyWallContacts();');
   if(process.argv.includes('--initial')&&url.endsWith('/VehiclePhysics.ts'))source=source.replace('this.applyWallContacts();',`
     if((this.auditCounter=(this.auditCounter??0)+1)<=3)console.error(JSON.stringify([this.position.toArray(),this.velocity.toArray(),this.angularVelocity.toArray(),this.wheels.map(w=>[w.omega,w.hubVy,w.fx,w.fy,w.mzTwist,w.steerRad,w.compression,w.vx,w.fz])]));
     this.applyWallContacts();`);
   if(!url.endsWith('.js')) source=stripTypeScriptTypes(source,{mode:'transform'});
   if(/LC26_CHASSIS|F1_RAIN_TYRE_PACK|F12026_CAR_CONFIG|GT3_FRONT_HARDPOINTS/.test(source)) throw Error(url);
   return {shortCircuit:true,format:'module',source};
 }
});
const {VehiclePhysics}=await import('../../src/lib/sim/f12026-car/VehiclePhysics');
const constant=y=>[[0,y],[10000,y]];
const geometry={width:.22,radius:.32,rimRadius:.22,verticalRateScale:1};
const tyre={name:'Test',shortName:'S',tyre_compound:'soft',front:geometry,rear:geometry,
 modelData:{Dy0:1,Dx0:1,lsExpY:.9,lsExpX:.9,Fz0:3000,pKy2:2,slip_ratio_limit:.1,friction_limit_angle:7,
 new_combined:false,fx_shift_SA:0,fx_scale_SA:1,fy_shift_SR:0,fy_scale_SR:1,use_slip_falloff:false,falloff_level:1,falloff_slope:0,
 relaxationLengthX:.25,relaxationLengthY:.3,rollingResistance:.012,verticalDamping:1300},
 thermalData:{thermalPerformanceCurve:constant(1),optimalTempC:[25,45],surfaceHeatCapacity:4500,coreHeatCapacity:16000,slipHeatShare:.45,hysteresis:.01,surfaceToCore:50,surfaceCooling:[12,1],coreCooling:[5,.5],thermalVerticalK:0,thermalVerticalRefC:30},
 pressureData:{optimalPsi:30,pressureSpringCurve:constant(205000),pressureGripSensitivity:0,coldRefC:25},
 camberData:{camberGain:0,contact_camber_c1:0,contact_camber_c2:0,dcamber0:0,dcamber1:0,dcamber0_x:0,dcamber1_x:0}};
const axle={type:'DWB',actuation:'push_rod',staticCamber:0,camberGainKinematic:0,
 hardpoints:[[.42,.14,.18],[.42,.14,-.18],[.5,-.1,.2],[.5,-.1,-.2],[.08,.16,0],[.05,-.1,0],[.5,0,-.12],[.05,0,-.12]],
 springs:{wheel_rate:36000,helper_rate:100000,helper_range:0},heave:{rate:0,gap:.1,packerGap:.1,packerRate:0},
 bumpStop:{range:.06,rate:90000,progression:0},droopTravel:.09,rollCentreHeight:.06,arb:9000};
const damper=n=>({slow_bump:n,fast_bump:n,slow_rebound:n,fast_rebound:n});
const damp={base:damper(3000),heave:damper(0),roll:damper(0),pitch:damper(0),fastThresholdMs:.2};
const config={screenName:'Synthetic 1200',chassis:{totalMassKg:1200,frontWeightFraction:.5,wheelbase:2.6,trackWidthFront:1.6,trackWidthRear:1.6,cgHeight:.48,
 inertia:{pitch:1600,roll:520,yaw:1800},unsprungMassFront:35,unsprungMassRear:35,wheelInertiaFront:1.3,wheelInertiaRear:1.3,maxRoadWheelDeg:28,steeringRatio:14},
 engine:{powerCurve:[[0,0],[2000,45],[6000,140],[7000,130]],coastCurve:constant(25),throttleResponseCurve:[[0,0],[1,1]],idleRpm:900,inertia:.23,limiterCutS:.05},
 ers:{torqueLut:constant(0),coastLut:constant(0),ERS_MAX_DEPLOY:0,maxHarvestW:0,ERS_MAX_CHARGE:1000,deployPerLapJ:1000,harvestPerLapJ:1000,deployEfficiency:1,harvestEfficiency:1,liftThrottle:0,topGearLiftHarvestW:0},
 performanceModes:Object.fromEntries(['PSH','RAC','BAL','LIC','CHR'].map(k=>[k,{performance_mode_name:k,deployFraction:0,deployVsSpeed:constant(0),socFloor:0,brakeHarvestScale:0,liftHarvestScale:0,topGearClipHarvestW:0,partThrottleHarvestW:0,coastTorqueScale:1,ebbOffset:0}])),
 gearbox:{ratios:[3,2,1.4,1,.8],reverse:-3,finalDrive:3.6,shiftTimeS:.1,shiftTorqueFraction:0,neutralS:.05,clutchReleaseS:.08,clutchHomeS:.1,efficiency:.94,gears:{redline_rpm:7000,upshift_rpm:6500,downshift_rpm:2200}},
 clutch:{maxTorqueNm:400,biteRpm:1200,lockRpm:2200},
 differential:{type:'LSD_Ramp',settings:{power:.25,coast:.15,preload:20,friction_faces:4,power_ramp_deg:50,coast_ramp_deg:65}},
 brakes:{maxTorqueNm:1600,front_bias:.6,ebbStep:.01,discStartTempC:250},
 suspensions:{front:axle,rear:axle,dampers_controller:{front:damp,rear:damp}},
 aero:{front_lift:1,rear_lift:1,drag:1,wings:[],front_target_height:.14,rear_target_height:.14,floorOffsetY:-.34,drsTransitionS:.3,drsCloseThrottle:.8,airDensity:1.2},
 tyreCompounds:{soft:tyre},compoundSlots:{soft:'soft'}};
const ground={query(x,z,y,h){Object.assign(h,{height:0,nx:0,ny:1,nz:0,surface:'road',grip:1});return true}};
const sim=new VehiclePhysics({config,ground});
sim.reset(0,0,0,10);
if(settling)console.error('settle rows',trace.length);
else trace.length=0; const rows=[]; if(tracing)console.error(sim.position.toArray(),sim.velocity.toArray(),sim.quaternion.toArray());
for(let i=0;i<1000;i++){
 sim.step(.002,{throttle:i<500?.4:0,brake:i>=750?.35:0,steer:i>=500&&i<750?.08:0});
 const row=[...sim.position.toArray(),...sim.velocity.toArray(),...sim.quaternion.toArray(),...sim.wheels.map(w=>w.omega),sim.takeFfbAverage()];
 if(!sim.stateIsSane()||!row.every(Number.isFinite)) throw Error(i+' '+row);
 rows.push(row);
}
if(hash(JSON.stringify(rows))!=="70cc2ae2bfba5a39095b06f19cf3c73ea2e346267c0d532c448cd0ff08fa86e2") throw Error("full trace divergence");
if(feedback){
 if(channels.length!==5200||channels.some(row=>row.length!==68||!row.every(Number.isFinite)))throw Error('bad feedback trace');
 console.log(channels.map(row=>row.join(' ')).join('\n'));
}else if(process.argv.includes('--isolated')){
 const {createTyreRuntime,combinedSlipForces}=await import('../../src/lib/sim/f12026-car/VehiclePhysics');
 for(const level of [1,.8]){
   const t=structuredClone(tyre);
   t.modelData.falloff_level=level;
   const rt=createTyreRuntime(t);
   const h=.0005,n=3000,roll=.32-n/205000/3;
   let k=0,w=10/roll,a=0;
   for(let j=0;j<4000;j++){
     const vx=10,vy=j>=2000&&j<3000?.15:0;
     a=(a+h*vy/.3)/(1+h*vx/.3);
     k=(k+h*(w*roll-vx)/.25)/(1+h*vx/.25);
     const out={};
     combinedSlipForces(rt,t.modelData,k/.1,a/rt.tanPeakAngle,out);
     const fx=out.fx*n;
     w+=h*(150-fx*roll)/1.3;
     console.log(level,j,k,fx,w);
   }
 }
}else if(settling&&!finiteTrace){
 if(trace.length!==10400)throw Error('unexpected settle length');
 console.log(trace.map(r=>r.join(' ')).join('\n'));
}else if(resolution!==4||finiteTrace||process.argv.includes('--finite-shape')){
 trace.length=0;
 // Additional conditioning control only. Original trial and its digest above remain mandatory.
 const alternate=structuredClone(config);
 if(resolution===4)alternate.tyreCompounds.soft.modelData.falloff_level=.8;
 else {
   // Separate process, only after the unmodified 4-step run has passed its original digest.
   // TS declares this member readonly. This experiment varies only its runtime value.
   if(process.argv.length!==3||VehiclePhysics.SUBSTEPS!==4)throw Error('resolution needs a separate invocation');
   VehiclePhysics.SUBSTEPS=resolution;
 }
 const control=new VehiclePhysics({config:alternate,ground});
 control.reset(0,0,0,10);
 const result=[];
 for(let i=0;i<rows.length;i++){
   control.step(.002,{throttle:i<500?.4:0,brake:i>=750?.35:0,steer:i>=500&&i<750?.08:0});
   const row=[...control.position.toArray(),...control.velocity.toArray(),...control.quaternion.toArray(),...control.wheels.map(w=>w.omega),control.takeFfbAverage()];
   if(!control.stateIsSane()||!row.every(Number.isFinite))throw Error('control');
   result.push(row);
 }
 const refinementHashes={
  8:'bec075d64afa6e33beb554e2f9891e5fc5bec3b707bf2bd40ff9d5c63979483e',
  16:'03642848ba924a353985b029b7e209e8c5d3f9a34172d25d7379634df703e812',
  32:'ef219c4f4777712304d5957592a7fb0e143ae3508d7035a21aaff1a0fb7eee83'};
 if(resolution!==4){if(hash(JSON.stringify(result))!==refinementHashes[resolution])throw Error('resolution digest mismatch');}
 else if(hash(JSON.stringify(result))!=='41c3874aa9a1b620c0bf871bbb091fbc86731207b730843b0036b94cb7fa024e')throw Error("control trace divergence");
 if(finiteTrace)console.log(trace.map(r=>r.join(' ')).join('\n'));
 else console.log(result.map(row=>row.join(',')).join('\n'));
}else if(process.argv.includes('--sensitivity')){
 const perturbed=new VehiclePhysics({config,ground});
 perturbed.reset(0,0,0,10);
 perturbed.velocity.x+=1e-12;
 const peaks=[0,0,0,0],first=[-1,-1,-1,-1];
 for(let i=0;i<rows.length;i++){
   perturbed.step(.002,{throttle:i<500?.4:0,brake:i>=750?.35:0,steer:i>=500&&i<750?.08:0});
   const r=rows[i];
   const diff=[Math.hypot(...perturbed.position.toArray().map((x,j)=>x-r[j])),
    Math.hypot(...perturbed.velocity.toArray().map((x,j)=>x-r[3+j])),
    Math.max(...perturbed.wheels.map((w,j)=>Math.abs(w.omega-r[j+10]))),
    Math.abs(perturbed.takeFfbAverage()-r[14])];
   diff.forEach((e,j)=>{ if(!Number.isFinite(e))throw Error('nonfinite');peaks[j]=Math.max(e,peaks[j]); if(first[j]<0&&e>[.05,.1,1,.5][j])first[j]=i; });
 }
 console.log({peaks,first});
}else if(tracing){if(trace.length!==8000||trace.some(r=>!r.every(Number.isFinite)))throw Error('trace'); console.log(trace.map(r=>r.join(' ')).join('\n'));}else if(process.argv.includes("--csv")) console.log(rows.map(row=>row.join(",")).join("\n")); else if(!process.argv.includes("--components")) console.log(hash(JSON.stringify(sources)),hash(JSON.stringify(config)),hash(JSON.stringify(rows)),[499,749,999].map(i=>rows[i].slice(0,6)));

if(process.argv.includes('--components')){
 const {buildDoubleWishboneHardpoints,solveAxleKinematics3D}=await import('../../src/lib/sim/suspension-kinematics');
 const {brushForces,createBrushTyre}=await import('../../src/lib/sim/f12026-car/brush-tyre');
 const {queryContactPatch}=await import('../../src/lib/sim/f12026-car/ContactPatch');
 const hp=buildDoubleWishboneHardpoints(axle.hardpoints,true,'push_rod',{geometry:'gt3'});
 for(let i=-16;i<=16;i++){
   const d=i*.005, a=solveAxleKinematics3D(hp,d,d,0,1.6,.306,.306);
   console.log('K',d,a.left.uprightCamberRad,a.left.wheelSteerRad,a.rollCentreHeightM);
 }
 const t=createBrushTyre(tyre.modelData,.12,3000);
 for(const k of [-1,-.08,0,.025,.1,.8]) for(const a of [-.15,0,.04]){
   const out={}; brushForces(t,k,a,.12,out); console.log('T',k,a,out.fx,out.fy);
 }
 for(const z of [-.2,-.04,.01,.12]){
   const h={}; queryContactPatch({query(x,z,y,h){h.height=.03*x+(z>=0?.05:0);return true}},0,z,1,0,1,.1,.08,.32,1,h);
   console.log('P',z,h.height,h.nx,h.ny,h.nz);
 }
}
