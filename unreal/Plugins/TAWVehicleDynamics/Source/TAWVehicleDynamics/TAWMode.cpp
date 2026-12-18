#include "TAWMode.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Engine/DirectionalLight.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Camera/PlayerCameraManager.h"
#include "InputCoreTypes.h"
#include "ProceduralMeshComponent.h"
#include "Modules/ModuleManager.h"
IMPLEMENT_MODULE(FDefaultModuleImpl,TAWVehicleDynamics);

#include "AlphaVisual.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "GameFramework/GameUserSettings.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Misc/ConfigCacheIni.h"
#include "UnrealClient.h"
ATAWMode::ATAWMode(){DefaultPawnClass=nullptr;HUDClass=ATAWHud::StaticClass();}
void ATAWMode::BeginPlay(){
 Super::BeginPlay();
 auto* W=GetWorld();
 if(auto* PC=W->GetFirstPlayerController()){
   auto* Car=W->SpawnActor<ATAWCar>(FVector(0,0,48),FRotator::ZeroRotator);
   if(Car){Alpha::Venue(W,Car->Paint);PC->Possess(Car);}
 }
}
ATAWCar::ATAWCar(){
 Tuning.select(1);
 Session.controls.profiles[0].select(1);
 PrimaryActorTick.bCanEverTick=true;
 SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Frame")));
 static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
 Paint=Material.Object;
 Keys={EKeys::W,EKeys::S,EKeys::A,EKeys::D,EKeys::SpaceBar,EKeys::E,EKeys::Q,EKeys::LeftShift,EKeys::C,EKeys::B,EKeys::L,EKeys::BackSpace,EKeys::P,EKeys::R,EKeys::T,EKeys::Enter,EKeys::Down,EKeys::Up,EKeys::Left,EKeys::Right,EKeys::F1,EKeys::F2,EKeys::Gamepad_RightTriggerAxis,EKeys::Gamepad_LeftTriggerAxis,EKeys::Gamepad_LeftX,EKeys::Tab,EKeys::M,EKeys::G,EKeys::H,EKeys::Gamepad_FaceButton_Bottom,EKeys::Gamepad_RightShoulder,EKeys::Gamepad_LeftShoulder,EKeys::Gamepad_FaceButton_Left,EKeys::Gamepad_FaceButton_Right,EKeys::Gamepad_FaceButton_Top};
 Actions={TEXT("Throttle"),TEXT("Brake"),TEXT("Left"),TEXT("Right"),TEXT("Handbrake"),TEXT("Shift up"),TEXT("Shift down"),TEXT("Clutch"),TEXT("Camera"),TEXT("Look back"),TEXT("Lights"),TEXT("Reset"),TEXT("Pause"),TEXT("Garage"),TEXT("Telemetry"),TEXT("Start"),TEXT("Next"),TEXT("Previous"),TEXT("Decrease"),TEXT("Increase"),TEXT("Disable aids"),TEXT("Rebind"),TEXT("Pad throttle"),TEXT("Pad brake"),TEXT("Pad steer"),TEXT("Next row"),TEXT("Map"),TEXT("Guide"),TEXT("Automatic / manual"),TEXT("Pad handbrake"),TEXT("Pad shift up"),TEXT("Pad shift down"),TEXT("Pad clutch"),TEXT("Pad view"),TEXT("Pad reset")};
 Cam=CreateDefaultSubobject<UCameraComponent>(TEXT("Follow"));
 Cam->SetupAttachment(RootComponent);
 Cam->SetRelativeLocationAndRotation(FVector(-630,0,260),FRotator(-14,0,0));
}
void ATAWCar::ReadTelemetry(float& SpeedMS,float& EngineRPM,float& PreviewFFB,TArray<float>& NormalLoads,TArray<float>& TreadC)const{
 auto& State=Session.car;
 SpeedMS=float(std::sqrt(State.v.dot(State.v)));
 EngineRPM=float(State.drive.rpm);
 PreviewFFB=float(Session.ffb);
 NormalLoads.Reset();TreadC.Reset();
 for(int i=0;i<4;++i){NormalLoads.Add(float(State.load[i]));TreadC.Add(float(State.temperature[i]));}
}
void ATAWCar::SupplyWheel(float Throttle,float Brake,float Steering){
 Wheel={Throttle,Brake,Steering};
 WheelTime=GetWorld()->GetTimeSeconds();
}
static taw::Pedals Driver(const taw::Vehicle& car,const taw::Circuit& track){
 using namespace taw;
 V p = car.p;
 p.y = 0;
 V goal = track.gates[track.next], next = track.gates[(track.next + 1) % track.gates.size()];
 V prev = track.gates[(track.next + track.gates.size() - 1) % track.gates.size()];
 V direction = (goal - prev).unit();
 double remaining = (goal - p).dot(direction);
 constexpr double look = 9;
 V target = remaining < look ? goal + (next - goal).unit() * (look - remaining)
                             : goal - direction * (remaining - look);
 V d = target - p, forward = car.q.rot({0, 0, 1});
 double curvature = 2 * forward.cross(d).y / std::max(1., d.dot(d));
 double speed = std::sqrt(car.v.dot(car.v));
 double demand = std::clamp((remaining - 12) * .25, 0., 7.) + 6;
 double steer = std::clamp(-std::atan(2.6 * curvature) / .48869219, -1., 1.);
 Pedals controls{std::clamp(.1 + .25 * (demand - speed), 0., 1.),
                 std::clamp(.3 * (speed - demand), 0., 1.), steer};

 return controls;
}

static constexpr uint32 Paints[]={0xf25421,0x0a91ba,0xf1f1e9,0x222635,0x80bc22};
static const FIntPoint Sizes[]={{1280,720},{1920,1080},{2560,1440},{3840,2160}};
namespace {
bool ValidAction(int I,const FKey& K){
 if(!K.IsValid()||K==EKeys::AnyKey||K.IsGesture()||K.IsTouch()||!K.IsBindableInBlueprints())return false;
 return I>=22&&I<=24 ? K.IsAxis1D()&&K.IsGamepadKey() : K.IsDigital();
}
// Restore unclaimed defaults after accepting legitimate swaps. Never steal a custom key.
void RepairBindings(TArray<FKey>& Map,const TArray<FKey>& Defaults){
 TSet<FKey> Taken;
 for(int I=0;I<Map.Num();++I){
   if(!ValidAction(I,Map[I])||Taken.Contains(Map[I]))Map[I]=EKeys::Invalid;
   else Taken.Add(Map[I]);
 }
 for(int Pass=0;Pass<2;Pass++)for(int I=0;I<Map.Num();++I){
   if(Map[I].IsValid())continue;
   for(int J=0;J<Defaults.Num();++J){
     if(!Pass&&J!=I)continue;
     if(ValidAction(I,Defaults[J])&&!Taken.Contains(Defaults[J])){
       Map[I]=Defaults[J];Taken.Add(Map[I]);break;
     }
   }
 }
}
}
void ATAWCar::SaveOptions(bool Loading){
 const auto Defaults=GetDefault<ATAWCar>()->Keys;
 if(Benchmark)return;
 for(int I=0;I<Keys.Num();I++){
   FString K=FString::Printf(TEXT("Action%d"),I),Val;
   if(Loading){
     if(GConfig->GetString(TEXT("TAW.Alpha"),*K,Val,GGameUserSettingsIni)){
       FKey Key{FName(*Val)};if(Key.IsValid())Keys[I]=Key;
     }
   }else GConfig->SetString(TEXT("TAW.Alpha"),*K,*Keys[I].ToString(),GGameUserSettingsIni);
 }
 if(Loading){
#if !UE_BUILD_SHIPPING
   if(KeyReplay)Keys[34]=EKeys::AnyKey;
#endif
   const auto Original=Keys;
   RepairBindings(Keys,Defaults);
   if(Original!=Keys)UE_LOG(LogTemp,Warning,TEXT("P0 rejected invalid or duplicate binding. Recovery keys %s / %s"),*Keys[11].ToString(),*Keys[34].ToString());
 }else GConfig->Flush(false,GGameUserSettingsIni);
}
static const TCHAR* GearModes[]={TEXT("AT Normal"),TEXT("AT Sport"),TEXT("AT Race"),TEXT("MT"),TEXT("MT + Manual Clutch")};
static const TCHAR* KeyModes[]={TEXT("Raw"),TEXT("Light"),TEXT("Standard"),TEXT("Assisted")};
void ATAWCar::SetGearMode(int N){
 GearMode=N;
 if(N<3)LastAuto=N;
 AutoClutch=N!=4;
 auto& D=Session.car.drive;
 D.setMode(taw::Drive::Mode(N));
 D.paddleSeconds=PaddleSeconds;
 D.blip=Blip;D.match=Match;D.protect=Protect;
}
void ATAWCar::RestartAudio(){
 if(!Audio)return;
 Audio->Stop();
 Audio->SetPaused(false);
 Audio->SetSound(nullptr);
 auto Gains=Synth.gain;
 auto Voice=Synth.voice;
 Synth={};Synth.gain=Gains;Synth.voice=Voice;
 Wave=NewObject<USoundWaveProcedural>(this);
 Wave->SetSampleRate(48000);Wave->NumChannels=1;Wave->Duration=INDEFINITELY_LOOPING_DURATION;
 Wave->SoundGroup=SOUNDGROUP_Default;
 Audio->SetSound(Wave);
 if(!Audio->IsRegistered())Audio->RegisterComponent();
}
FString ATAWCar::Option(int Index)const{
 if(Index>=BindStart){
   int I=Index-BindStart;
   const TCHAR* Group=(I>=22&&I<=24)||I>=29?TEXT("PAD"):I<=4?TEXT("DRIVE"):I<=7||I==28?TEXT("GEAR"):I==8||I==9||I==10||I==14||I==26||I==27?TEXT("VIEW"):TEXT("MENU");
   return FString(Group)+TEXT("   ")+Actions[I]+TEXT("    /    ")+Keys[I].ToString();
 }
 if(Index>=50){
   const auto& P=Session.controls.profiles[ProfileIndex];
   if(Index==50)return FString(TEXT("Keyboard preset    "))+KeyModes[Session.controls.profiles[0].preset];
   if(Index==59)return FString::Printf(TEXT("AT paddle return    %.1f s"),PaddleSeconds);
   if(Index==52)return P.absOn?FString::Printf(TEXT("ABS level    %d"),P.absLevel):FString(TEXT("ABS    OFF"));
   if(Index==53)return P.tcs?FString::Printf(TEXT("TCS level    %d"),P.tcsLevel):FString(TEXT("TCS    OFF"));
   if(Index==57)return FString(TEXT("Rev matching    "))+(Match?TEXT("ON"):TEXT("OFF"));
   if(Index==58)return FString(TEXT("Manual overrev guard    "))+(Protect?TEXT("ON"):TEXT("OFF"));
   const TCHAR* Label[]={TEXT("Counter strength"),TEXT("ABS strength"),TEXT("TCS strength"),TEXT("ESC strength"),TEXT("Key reversal /s"),TEXT("Key launch steering")};
   const auto& Keyboard=Session.controls.profiles[0];
   double Values[]={P.counterGain,P.absGain,P.tcsGain,P.escGain,Keyboard.reversal,Keyboard.launch};
   return FString::Printf(TEXT("%s    %.2f"),Label[Index-51],Values[Index-51]);
 }
 const TCHAR* Names[]={TEXT("Transmission"),TEXT("Auto clutch"),TEXT("Auto blip"),TEXT("Guidance"),TEXT("Rotate map"),TEXT("Camera"),TEXT("Speed FOV"),TEXT("Shake"),TEXT("Follow"),TEXT("Paint"),TEXT("Quality 0-4"),TEXT("Resolution"),TEXT("Window mode"),TEXT("FPS (0 uncapped)"),TEXT("VSync"),TEXT("Master"),TEXT("Engine"),TEXT("Gearbox"),TEXT("Tyres"),TEXT("Surface"),TEXT("Air"),TEXT("Impact")};
 const TCHAR* Lines[]={TEXT("FULL"),TEXT("CORNERS"),TEXT("OFF")};
 const TCHAR* Views[]={TEXT("Chase"),TEXT("Far"),TEXT("Cockpit"),TEXT("Hood"),TEXT("Bumper")};
 const TCHAR* Modes[]={TEXT("Exclusive"),TEXT("Borderless"),TEXT("Windowed")};
 auto On=[](bool B){return B?TEXT("ON"):TEXT("OFF");};
 FString Values[]={GearModes[GearMode],On(AutoClutch),On(Blip),Lines[LineMode],On(MapRotate),Views[View],On(DynamicFov),FString::SanitizeFloat(Shake),FString::FromInt(int(Follow)),FString::FromInt(PaintIndex+1),FString::FromInt(Quality),FString::Printf(TEXT("%dx%d"),Sizes[Resolution].X,Sizes[Resolution].Y),Modes[Mode],FString::FromInt(Limit),On(VSync)};
 return FString(Names[Index-28])+TEXT("    /    ")+(Index<43?Values[Index-28]:FString::Printf(TEXT("%.0f%%"),Synth.gain[Index-43]*100));
}
void ATAWCar::StartRun(){
 ++Generation;
 Reason=TEXT("StartRun");
 for(int I=0;I<4;++I){Spins[I]=OldRoll[I]=OldSteer[I]=OldTravel[I]=0;LastTrack[I]=FVector::ZeroVector;}
 PadTime=WheelTime=-1;
 const auto Profiles=Session.controls.profiles;
 Session=taw::Session{};Session.controls.profiles=Profiles;
 Tuning.apply(Session);Session.car.integration=taw::Vehicle::Integration::Refined;
 Session.roadStep=taw::Quay::step;
 if(SkipWall)Session.roadStep=[](taw::Vehicle& Car,bool Post,double& Force){if(!Post)taw::Quay::step(Car,false,Force);};
 auto& D=Session.car.drive;
 D.player=true; SetGearMode(GearMode);
 RestartAudio();
 Line.build(Session.car);
 PhysicsTime=0;GuideTime=0;Course={};Garage=false;
 if(ApplyVideo && !Benchmark){
   auto* Settings=GEngine->GetGameUserSettings();
   Settings->SetOverallScalabilityLevel(Quality);
   Settings->SetScreenResolution(Sizes[Resolution]);
   Settings->SetFullscreenMode(EWindowMode::Type(Mode));
   Settings->SetFrameRateLimit(Limit);Settings->SetVSyncEnabled(VSync);
   Settings->ApplySettings(false);ApplyVideo=false;
 }
}
void ATAWCar::Recover(const TCHAR* Source){
 ++ResetCount;
 Reason=Source;
 UE_LOG(LogTemp,Display,TEXT("P0 ATAWCar::Recover reason=%s count=%d tick=%llu"),Source,ResetCount,Session.ticks);
 Session.clock.remainder=0;Session.impact=0;Session.filtered={};
 auto Profiles=Session.controls.profiles;
 Session.controls=taw::Controls{};Session.controls.profiles=Profiles;
 for(int I=0;I<4;++I){Spins[I]=OldRoll[I]=OldSteer[I]=OldTravel[I]=0;LastTrack[I]=FVector::ZeroVector;}
 auto Hit=taw::Quay::sample(Session.car.p);
 auto P=taw::Quay::point(Hit.index);
 auto Delta=taw::Quay::point(Hit.index+1)-P;
 double Distance=std::clamp((Session.car.p-P).dot(Hit.along),4.,std::sqrt(Delta.dot(Delta))-4);
 Session.car=taw::Vehicle(0,taw::Vehicle::Integration::Refined);
 Session.car.magic=false;Session.car.thermal=true;Tuning.apply(Session);
 auto& D=Session.car.drive;D.player=true;SetGearMode(GearMode);
 Session.controls.intent={};
 Session.previousPosition=Session.car.p=P+Hit.along*Distance+taw::V{0,.48,0};
 double A=.5*std::atan2(Hit.along.x,Hit.along.z);
 Session.previousRotation=Session.car.q=taw::Q{{0,std::sin(A),0},std::cos(A)};
 Course.invalid=true;Course.next=(Hit.index+1)%9;
}
void ATAWCar::Adjust(int Direction){
 auto Cycle=[&](int& V,int Count){V=(V+Direction+Count)%Count;};
 if(Field>=BindStart){Capture=true;return;}
 if(Field>=50){
   auto& P=Session.controls.profiles[ProfileIndex];auto& Keyboard=Session.controls.profiles[0];
   if(Field==50)Keyboard.select((Keyboard.preset+4+Direction)%4);
   else if(Field==59)PaddleSeconds=std::clamp(PaddleSeconds+Direction*.5,1.,10.);
   else if(Field==52)P.setAbs(((P.absOn?P.absLevel:0)+Direction+6)%6);
   else if(Field==53)P.setTcs(((P.tcs?P.tcsLevel:0)+Direction+6)%6);
   else if(Field==57)Match=!Match;
   else if(Field==58)Protect=!Protect;
   else{
     double* V[]={&P.counterGain,&P.absGain,&P.tcsGain,&P.escGain,&Keyboard.reversal,&Keyboard.launch};
     auto& X=*V[Field-51];
     X=Field==55?std::clamp(X+Direction*.5,.5,25.):std::clamp(X+Direction*.05,0.,1.);
   }
   return;
 }
 if(Field>=43){auto& V=Synth.gain[Field-43];V=std::clamp(V+.05*Direction,0.,1.);return;}
 if(Field>=28){
   if(Field>=38)ApplyVideo=true;
   switch(Field){
     case 28:SetGearMode((GearMode+Direction+5)%5);break;
     case 29:SetGearMode(GearMode==4?3:4);break;
     case 30:Blip=!Blip;break;
     case 31:Cycle(LineMode,3);break;
     case 32:MapRotate=!MapRotate;break;
     case 33:Cycle(View,5);break;
     case 34:DynamicFov=!DynamicFov;break;
     case 35:Shake=std::clamp(Shake+Direction*.05,0.,1.);break;
     case 36:Follow=std::clamp(Follow+Direction,3.,25.);break;
     case 37:Cycle(PaintIndex,5);Alpha::Tint(BodyMesh,Paint,Paints[PaintIndex]);break;
     case 38:Cycle(Quality,5);break;
     case 39:Cycle(Resolution,4);break;
     case 40:Cycle(Mode,3);break;
     case 41:Limit=std::clamp(Limit+Direction*15,0,360);break;
     case 42:VSync=!VSync;break;
   }
   return;
 }
 if(Field<16){Tuning.change(Field,Direction);return;}
 if(Field==16){ProfileIndex=(ProfileIndex+Direction+3)%3;return;}
 auto& P=Session.controls.profiles[ProfileIndex];
 bool* Toggles[]={&P.smooth,&P.counter,&P.absOn,&P.tcs,&P.esc};
 if(Field<=21){auto& Flag=*Toggles[Field-17];Flag=!Flag;return;}
 double* Values[]={&P.rise,&P.release,&P.speedGain,&P.throttle,&P.brake,&P.dead};
 const double Delta[]={.25,.25,.00025,.5,.5,.01};
 const double Min[]={.25,.25,0,.5,.5,0},Max[]={1000,1000,.015,500,500,.4};
 int J=Field-22;
 *Values[J]=std::clamp(*Values[J]+Delta[J]*Direction,Min[J],Max[J]);
}

void ATAWCar::Tick(float Seconds){
 Super::Tick(Seconds);
 auto* PC=Cast<APlayerController>(GetController());
 if(!PC)return;
 if(!BodyMesh){
   Alpha::Coupe(this);
   Benchmark=FParse::Param(FCommandLine::Get(),TEXT("TAWBenchmark"));
   KeyReplay=FParse::Param(FCommandLine::Get(),TEXT("TAWKeyReplay"));
   DriveReplay=FParse::Param(FCommandLine::Get(),TEXT("TAWDriveReplay"));
   InputTrace=DriveReplay||FParse::Param(FCommandLine::Get(),TEXT("TAWInputTrace"));
   ReplayStart=FPlatformTime::Seconds();
   AudioTrial=FParse::Param(FCommandLine::Get(),TEXT("TAWAudioTrial"));
   if(!AudioTrial)SaveOptions(true);
   TraceOn=KeyReplay||FParse::Param(FCommandLine::Get(),TEXT("TAWTrace"));
   if(TraceOn){
     TracePath=FPaths::ProjectSavedDir()/FString::Printf(TEXT("P0-%s.csv"),*FGuid::NewGuid().ToString());
     UE_LOG(LogTemp,Display,TEXT("P0 timeline %s"),*TracePath);
   }
   if(Benchmark||KeyReplay||DriveReplay){
     SkipWall=FParse::Param(FCommandLine::Get(),TEXT("TAWNoWall"));
     SkipRecovery=FParse::Param(FCommandLine::Get(),TEXT("TAWNoRecover"));
     FixedCamera=FParse::Param(FCommandLine::Get(),TEXT("TAWFixedCamera"));
     DirectPose=FParse::Param(FCommandLine::Get(),TEXT("TAWDirect"));
     if(FParse::Param(FCommandLine::Get(),TEXT("TAWFF")))Tuning.drive=taw::Layout::front;
     if(FParse::Param(FCommandLine::Get(),TEXT("TAWAWD")))Tuning.drive=taw::Layout::all;
     if(FParse::Param(FCommandLine::Get(),TEXT("TAWEndurance")))RunLength=186;
   }
   if(!FParse::Param(FCommandLine::Get(),TEXT("nosound"))){
     Audio=NewObject<UAudioComponent>(this);Audio->bAutoDestroy=false;Audio->bAutoActivate=false;Audio->bIsUISound=true;
     if(AudioTrial)Audio->OnAudioSingleEnvelopeValueNative.AddWeakLambda(this,[this](const UAudioComponent*,const USoundWave* Source,float Value){
       if(Source==Wave.Get()){Envelope=FMath::Max(Envelope,Value);++Envelopes;}
     });
     Audio->RegisterComponent();
   }
 }
#if !UE_BUILD_SHIPPING
 // Input-stack regression, local to this player. No OS input or config writes.
 if(DriveReplay){
   // Exercise the same key state and binding lookup as normal local play.
   const double T=FPlatformTime::Seconds()-ReplayStart;
   PaddleSeconds=1.;
   // Each event is dispatched on its own frame.
   const FKey Events[]={EKeys::Enter,EKeys::Enter,EKeys::W,EKeys::E,EKeys::E,EKeys::Q,EKeys::Q,
     EKeys::E,EKeys::E,EKeys::W,EKeys::S,EKeys::E,EKeys::E,EKeys::S,EKeys::W,EKeys::W};
   constexpr double At[]={.15,.22,.35,1.,1.1,1.55,1.65,3.1,3.2,3.5,3.7,6.8,6.9,7.2,7.4,11.8};
   constexpr bool Down[]={true,false,true,true,false,true,false,true,false,false,true,true,false,false,true,false};
   if(ReplayIndex<UE_ARRAY_COUNT(Events) && T>=At[ReplayIndex]){
     int J=ReplayIndex++;
     PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Events[J],
        Down[J]?IE_Pressed:IE_Released,Down[J]?1.f:0.f,false,FPlatformTime::Cycles64()));
   }
   if(T>12)FPlatformMisc::RequestExit(false);
 }
 if(KeyReplay){
   const double T=FPlatformTime::Seconds()-ReplayStart;
   const FKey Sequence[]={EKeys::Enter,EKeys::Enter,EKeys::W,EKeys::A,EKeys::A,EKeys::D,EKeys::D,EKeys::W,EKeys::S,EKeys::S,EKeys::BackSpace,EKeys::BackSpace,EKeys::Gamepad_FaceButton_Top,EKeys::Gamepad_FaceButton_Top};
   constexpr double Times[]={.15,.22,.35,1.5,1.65,2.3,2.45,3.4,3.55,4.3,4.8,4.95,5.5,5.65};
   constexpr bool Down[]={true,false,true,true,false,true,false,false,true,false,true,false,true,false};
   if(ReplayIndex<UE_ARRAY_COUNT(Sequence) && T>=Times[ReplayIndex]){
     int J=ReplayIndex++;
     PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Sequence[J],
        Down[J]?IE_Pressed:IE_Released,Down[J]?1.f:0.f,false,FPlatformTime::Cycles64()));
   }
   for(int I:{0,1,2,3,11,15,34})if(PC->WasInputKeyJustPressed(Keys[I]))
     UE_LOG(LogTemp,Display,TEXT("P0 input t=%.5f action=%d key=%s tick=%llu z=%.6f vz=%.6f"),T,I,*Keys[I].ToString(),Session.ticks,Session.car.p.z,Session.car.v.z);
   if(T>6.2)FPlatformMisc::RequestExit(false);
 }
#endif
#if !UE_BUILD_SHIPPING
 if(AudioTrial){
   double NowTest=FPlatformTime::Seconds();
   auto Send=[&](FKey K,bool Down){
      PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,
        Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
   };
   if(NowTest>=NextTrial){
     if(TrialStage==0){
       Envelope=0;Envelopes=0;Tuning.drive=taw::Layout(TrialRun%3);Send(EKeys::Enter,true);NextTrial=NowTest+.08;
     }else if(TrialStage==1){
       Send(EKeys::Enter,false);Send(EKeys::W,true);Send(TrialRun%2?EKeys::D:EKeys::A,true);NextTrial=NowTest+.62;
     }else if(TrialStage==2){
       UE_LOG(LogTemp,Display,TEXT("RefineTrial run=%d gen=%d playing=%d active=%d bytes=%d peak=%.7f callbacks=%d raw=%d steer=%.4f yaw=%.5f speed=%.4f"),
         TrialRun,Generation,int(Audio&&Audio->IsPlaying()),int(Audio&&Audio->IsActive()),Wave?Wave->GetAvailableAudioByteCount():-1,
         double(Envelope),Envelopes,int(PC->IsInputKeyDown(EKeys::W)),Session.filtered.steer,Session.car.omega.y,Session.car.v.z);
       Envelope=0;Envelopes=0;
       Send(EKeys::W,false);Send(TrialRun%2?EKeys::D:EKeys::A,false);Send(EKeys::P,true);NextTrial=NowTest+.08;
     }else if(TrialStage==3){Send(EKeys::P,false);NextTrial=NowTest+.08;}
     else if(TrialStage==4){Send(EKeys::P,true);NextTrial=NowTest+.08;}
     else if(TrialStage==5){Envelope=0;Envelopes=0;Send(EKeys::P,false);NextTrial=NowTest+.31;}
     else if(TrialStage==6){
       UE_LOG(LogTemp,Display,TEXT("RefineResume run=%d paused=%d playing=%d bytes=%d peak=%.7f callbacks=%d"),TrialRun,int(Session.paused),int(Audio&&Audio->IsPlaying()),Wave?Wave->GetAvailableAudioByteCount():-1,double(Envelope),Envelopes);
       Send(EKeys::R,true);NextTrial=NowTest+.10;
     }else{
       Send(EKeys::R,false);NextTrial=NowTest+.10;
       if(++TrialRun>=21)FPlatformMisc::RequestExit(false);
     }
     TrialStage=(TrialStage+1)%8;
   }
 }
#endif
 auto Press=[&](int I){return !Benchmark && ValidAction(I,Keys[I]) && PC->WasInputKeyJustPressed(Keys[I]);};
 auto Held=[&](int I){return !Benchmark && PC->IsInputKeyDown(Keys[I]);};
 if(Capture){
   TArray<FKey> List;EKeys::GetAllKeys(List);
   int J=Field-BindStart;
   for(const FKey& K:List){
     bool Axis=J>=22&&J<=24;
     if(!ValidAction(J,K)||K.IsAxis1D()!=Axis||(!Axis&&!PC->WasInputKeyJustPressed(K))||(Axis&&(!K.IsGamepadKey()||FMath::Abs(PC->GetInputAnalogKeyState(K))<.65)))continue;
     int Other=Keys.IndexOfByKey(K);
     if(Other>=0)Keys.Swap(J,Other);else Keys[J]=K;
     Capture=false;SaveOptions(false);break;
   }
   return;
 }
 const FVector ActorBefore=GetActorLocation();
 const bool WasDriving=!Garage;
 if(Press(13)){
   if(WasDriving)UE_LOG(LogTemp,Display,TEXT("P0 ATAWCar::Tick explicit garage tick=%llu"),Session.ticks);
   Garage=true;Session.paused=false;if(Audio)Audio->Stop();}
 if(Press(26))MapRotate=!MapRotate;
 if(Press(27))LineMode=(LineMode+1)%3;
 if(Press(28)&&!Session.car.drive.reverse)SetGearMode(GearMode>=3?LastAuto:3);
 if(Garage){
   if(Press(20)){
     for(auto& Pr:Session.controls.profiles)Pr.smooth=Pr.counter=Pr.absOn=Pr.tcs=Pr.esc=false;
     Session.controls.profiles[0].select(0);
   }
   int Total=BindStart+Keys.Num();
   if(Press(21))Field=BindStart;
   if(Press(25)||Press(16))Field=(Field+1)%Total;
   if(Press(17))Field=(Field+Total-1)%Total;
   if(Press(18))Adjust(-1);
   if(Press(19))Adjust(1);
   BodyMesh->SetRelativeScale3D(FVector(1,Tuning.bodyWidth/1.76,1));
   SetActorLocationAndRotation(FVector(0,0,48),FRotator::ZeroRotator);
   Cam->SetRelativeLocationAndRotation({-540,310,144},FRotator(-11,-29,0));
   if(Capture||(!Benchmark&&!Press(15))){Session.ffb=0;return;}
   StartRun();
 }
 if(Press(14))ShowData=!ShowData;
 if(Press(12)){Session.paused=!Session.paused;PhysicsTime=0;if(Audio)Audio->SetPaused(Session.paused);}
 if(Press(8)||Press(33))View=(View+1)%5;
 if(Press(10))Lights=!Lights;
 if(WasDriving&&!SkipRecovery&&(Press(11)||Press(34))){
   Recover(Press(11)?TEXT("Recover_key11"):TEXT("Recover_pad34"));PhysicsTime=0;
   UE_LOG(LogTemp,Display,TEXT("P0 Recover post tick=%llu z=%.6f vz=%.6f"),Session.ticks,Session.car.p.z,Session.car.v.z);
 }
 auto& Gearbox=Session.car.drive;
 Gearbox.hand=Held(4)||Held(29)?1:0;
 Gearbox.clutch=Gearbox.manual&&(Held(7)||Held(32))?1:0;
 if(!Session.paused&&(Press(5)||Press(30)))Gearbox.change(1,Session.car.v.dot(Session.car.q.rot({0,0,1})));
 if(!Session.paused&&(Press(6)||Press(31)))Gearbox.change(-1,Session.car.v.dot(Session.car.q.rot({0,0,1})));
 taw::Pedals U{double(Held(0)),double(Held(1)),double(Held(3))-double(Held(2))};
 taw::Pedals Pad{PC->GetInputAnalogKeyState(Keys[22]),PC->GetInputAnalogKeyState(Keys[23]),PC->GetInputAnalogKeyState(Keys[24])};
 const double Now=GetWorld()->GetTimeSeconds();
 if(Pad.throttle>.02||Pad.brake>.02||FMath::Abs(Pad.steer)>.08)PadTime=Now;
 const auto Count=Session.car.substeps;
 const double Start=FPlatformTime::Seconds();
 double Elapsed=PhysicsTime>0?Start-PhysicsTime:0.;
 PhysicsTime=Start;
 // An app suspend is a pause, not a request to drive minutes with stale input.
 if(Elapsed>10){Session.paused=true;if(Audio)Audio->SetPaused(true);Session.clock.dropped+=Elapsed;}
 const bool WheelActive=Now-WheelTime<.1;
 const bool PadActive=Now-PadTime<.5&&!U.throttle&&!U.brake&&!U.steer;
 double Correction=0,Defect=0;
 int Contacts=0;
 Session.advance(Elapsed,[&]{
   auto PriorV=Session.car.v;
   auto Old=Session.car.p;
   if(Session.ticks%2==0)for(int I=0;I<4;I++){
     OldRoll[I]=Spins[I];OldSteer[I]=Session.car.heading[I];OldTravel[I]=Session.car.travel[I];
   }
   if(Benchmark)Session.step(Driver(Session.car,Course),taw::Device::wheel);
   else if(WheelActive)Session.step(Wheel,taw::Device::wheel);
   else if(PadActive)Session.step(Pad,taw::Device::pad);
   else Session.step(U,taw::Device::keyboard);
   for(int I=0;I<4;I++)Spins[I]-=Session.car.spin[I]*.002*57.29578;
   if(TraceOn){
     const auto& Adjusted=Session.correction;
     double Magnitude=std::sqrt(Adjusted.dot(Adjusted));
     Correction+=Magnitude;Contacts+=int(Magnitude>0);
     auto Residual=Session.car.p-Old-Adjusted-(PriorV+Session.car.v)*.001;
     Defect=std::max(Defect,std::sqrt(Residual.dot(Residual)));
   }
   Course.update(Old,Session.car.p,.002,taw::Quay::outside(Session.car));
 });
 if(Benchmark){
   const double Cost=FPlatformTime::Seconds()-Start;
   if(!Started){
     Started=Previous=Start;
     Samples=TEXT("wall,frame_ms,dt,physics_ms,steps,dropped_s,speed_ms,gate\n");
   }
   Samples+=FString::Printf(TEXT("%.8f,%.6f,%.9f,%.6f,%llu,%.8f,%.4f,%d\n"),
     Start-Started,(Start-Previous)*1000,Elapsed,Cost*1000,Session.car.substeps-Count,
     Session.clock.dropped,std::sqrt(Session.car.v.dot(Session.car.v)),int(Course.next));
   Previous=Start;
   if(Start-Started>=RunLength){
     const FString Path=FPaths::ProjectSavedDir()/TEXT("TAWBenchmark.csv");
     if(!FFileHelper::SaveStringToFile(Samples,*Path)) UE_LOG(LogTemp,Error,TEXT("Benchmark write failed"));
     FPlatformMisc::RequestExit(false);
   }
 }
 auto& Sim=Session.car;
#if !UE_BUILD_SHIPPING
 if(InputTrace){
   auto& Ctl=Session.controls;
   UE_LOG(LogTemp,Display,TEXT("DriveInput %llu,%d,%d,%d,%d,%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%d,%.4f"),
      Session.ticks,int(Held(0)),int(Held(1)),int(Press(6)),int(Press(5)),int(Gearbox.mode),
      Gearbox.reverse?-1:Gearbox.gear+1,int(Gearbox.layout),Gearbox.paddleLeft,
      Sim.v.dot(Sim.q.rot({0,0,1})),Session.filtered.throttle,Session.filtered.brake,
      Ctl.tcsAmount,Ctl.brakeActivity,int(Generation),Ctl.absAmount);
 }
#endif
 double Blend=DirectPose?1.:std::clamp(Session.clock.remainder/.004,0.,1.);
 auto P=(DirectPose?Sim.p:Session.renderPosition()).ue()*100;auto Q=(DirectPose?Sim.q:Session.renderRotation()).ue();
 for(int i=0;i<4;i++){
   Wheels[i]->SetRelativeRotation(FRotator(std::fmod(std::lerp(OldRoll[i],Spins[i],Blend),360.),-std::lerp(OldSteer[i],Sim.heading[i],Blend)*57.29578,0));
   Wheels[i]->SetRelativeLocation(FVector(i<2?130:-130,i%2?80:-80,100*(Sim.hubRest-.48+std::lerp(OldTravel[i],Sim.travel[i],Blend))));
 }
 SetActorLocationAndRotation(FVector(P.x,P.y,P.z),FQuat(Q.v.x,Q.v.y,Q.v.z,Q.w));
 Present(Session.paused?0:Seconds,Held(9));
 if(TraceOn){
   const auto Actor=GetActorLocation(),Camera=Cam->GetComponentLocation();
   const auto R=GetActorQuat();
   const auto& C=Sim;
   const auto Velocity=C.v.ue();
   const auto Acc=(C.specific-taw::V{0,9.81,0}).ue();
   const auto Core=C.p.ue(),Prev=Session.previousPosition.ue();
   const auto Rot=C.q.ue();
   const auto ActualView=PC->PlayerCameraManager?PC->PlayerCameraManager->GetCameraLocation():Camera;
   const double T=Start-ReplayStart;
   if(TraceData.IsEmpty()&&!LastTrace){
     TraceData=TEXT("wall_s,frame_ms,generation,tick,snap_s,substeps,blend,px,py,pz,qx,qy,qz,qw,prevx,prevy,prevz,rx,ry,rz,ax,ay,az,aqx,aqy,aqz,aqw,cx,cy,cz,vx,vy,vz,gx,gy,gz,contacts,correction_m,resets,reason,offtrack,invalid,gate,laps,preAx,preAy,preAz,povX,povY,povZ,drift_m,dropped,brake,steer,layout,simulating\n");
   }
   TraceData+=FString::Printf(TEXT("%.9f,%.6f,%d,%llu,%.6f,%llu,%.9f,%.9f,%.9f,%.9f,%.10f,%.10f,%.10f,%.10f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,"),
     T,LastTrace?(T-LastTrace)*1000:0.,Generation,Session.ticks,Session.ticks*.002,C.substeps,Blend,
     Core.x,Core.y,Core.z,Rot.v.x,Rot.v.y,Rot.v.z,Rot.w,Prev.x,Prev.y,Prev.z,P.x*.01,P.y*.01,P.z*.01);
   TraceData+=FString::Printf(TEXT("%.9f,%.9f,%.9f,%.10f,%.10f,%.10f,%.10f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,"),
     Actor.X*.01,Actor.Y*.01,Actor.Z*.01,R.X,R.Y,R.Z,R.W,Camera.X*.01,Camera.Y*.01,Camera.Z*.01,
     Velocity.x,Velocity.y,Velocity.z,Acc.x,Acc.y,Acc.z);
   TraceData+=FString::Printf(TEXT("%d,%.10f,%d,%s,%d,%d,%d,%d,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.12f,%.8f,%.6f,%.6f,%d,%d\n"),
     Contacts,Correction,ResetCount,*Reason,int(Course.off),int(Course.invalid),Course.next,Course.laps,
     ActorBefore.X*.01,ActorBefore.Y*.01,ActorBefore.Z*.01,ActualView.X*.01,ActualView.Y*.01,ActualView.Z*.01,
     Defect,Session.clock.dropped,Session.filtered.brake,Session.filtered.steer,int(C.drive.layout),int(BodyMesh->IsSimulatingPhysics()));
   LastTrace=T;
   Reason=TEXT("none");
   if(TraceData.Len()>524288 || (Benchmark && Start-Started>=RunLength) || (KeyReplay && T>6.2))FlushTrace();
 }
}
void ATAWCar::FlushTrace(){
 if(TraceData.IsEmpty())return;
 if(!FFileHelper::SaveStringToFile(TraceData,*TracePath,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
    &IFileManager::Get(),FILEWRITE_Append)){UE_LOG(LogTemp,Error,TEXT("P0 trace write failed"));}
 else TraceData.Reset();
}
void ATAWCar::EndPlay(const EEndPlayReason::Type EndPlayReason){
 FlushTrace();
 Super::EndPlay(EndPlayReason);
}
void ATAWCar::Present(float Dt,bool Rear){
 auto& Sim=Session.car;
 double Speed=std::sqrt(Sim.v.dot(Sim.v));
 GuideTime+=Dt;
 if(GuideTime>.75){Line.build(Sim);GuideTime=0;}
 if(Wave && Dt>0){
   int Bytes=Wave->GetAvailableAudioByteCount();
   if(Bytes<6144){
     int16 Buffer[6144];
     int Count=6144-Bytes/2;
     Synth.render(Sim,Session.impact,View==2,Buffer,Count);
     Wave->QueueAudio(reinterpret_cast<const uint8*>(Buffer),Count*2);
   }
   if(!Audio->IsPlaying())Audio->Play();
 }
 if(Benchmark && Started && FPlatformTime::Seconds()-Started>6 && !Samples.IsEmpty() && FParse::Param(FCommandLine::Get(),TEXT("TAWShot"))){
   static bool Shot=false;
   if(!Shot){Shot=true;FScreenshotRequest::RequestScreenshot(TEXT("NorthQuay.png"),true,false);}
 }
 Tail->SetVisibility(Session.filtered.brake>.04||Sim.drive.hand>0);
 Reverse->SetVisibility(Sim.drive.reverse);
 Head->SetVisibility(Lights);Lamp->SetVisibility(Lights);
 for(int I=0;I<4;I++){
   FVector Now=Wheels[I]->GetComponentLocation();Now.Z=4;
   double Span=FVector::Dist(Now,LastTrack[I]);
   bool Skid=Speed>2&&Sim.load[I]>0&&(std::abs(Sim.ratio[I])>.23||std::abs(Sim.alpha[I])>.17);
   if(Skid&&Span>.28*100&&Span<500){
     UProceduralMeshComponent* Mark=nullptr;
     if(Marks.Num()<192){
       Alpha::Shape Strip;Strip.Box({0,0,0},{.5,10,.12});
       Mark=Strip.Make(this,Paint,0x191b1d);
       Mark->SetAbsolute(true,true,true);Marks.Add(Mark);
     }else Mark=Marks[MarkIndex++%192];
     Mark->SetWorldTransform(FTransform((Now-LastTrack[I]).Rotation(),(Now+LastTrack[I])*.5,FVector(Span,1,1)));
   }
   if(!Skid||Span>28)LastTrack[I]=Now;
   if(Smoke.Num()<=I){
     Alpha::Shape Puff;
     for(int J=0;J<5;J++)Puff.Box({J*-12.,double(J%2)*13,6.*J},{6.+J,5.+J,7.+J},FRotator(J*15,24,J*12));
     Smoke.Add(Puff.Make(this,Paint,0xb4babf));
   }
   Smoke[I]->SetVisibility(Skid);
   Smoke[I]->SetRelativeLocation(Wheels[I]->GetRelativeLocation()+FVector(-32,0,-21));
   Smoke[I]->SetRelativeScale3D(FVector(.85+.25*std::sin(GetWorld()->GetTimeSeconds()*21+I)));
 }
 if(FixedCamera){Cam->SetRelativeLocationAndRotation(FVector(-610,0,202),FRotator(-11,0,0));return;}
 FVector Positions[]={{-610,0,202},{-900,0,320},{-17,-33,59},{85,0,50},{222,0,10}};
 double Pitch[]={-11,-14,-4,-5,-2};
 FVector Destination=Rear?FVector(-224,0,48):Positions[View];
 double Offset=Shake*std::clamp((Sim.specific.y-9.81)*.5+Session.impact,-4.,4.);
 Destination.Z+=Offset;
 if(View<2&&!Rear){
    auto Local=taw::Q{Sim.q.v * -1,Sim.q.w}.rot(Sim.v);
    Destination.Y+=std::clamp(Local.x*9.,-60.,60.);
    Destination.X-=Speed*.9;
 }
 bool Chase=View<2&&!Rear;
 Cam->SetRelativeLocation(Chase?FMath::VInterpTo(Cam->GetRelativeLocation(),Destination,Dt,Follow):Destination);
 Cam->SetRelativeRotation(FRotator(Rear?-4:Pitch[View],Rear?180:0,Chase?-GetActorRotation().Roll*.55:0));
 Cam->SetFieldOfView(float((View==2?87:76)+(DynamicFov?std::min(14.,Speed*.33):0.)));
}
void ATAWHud::DrawHUD(){
 Super::DrawHUD();
 auto* Car=PlayerOwner?Cast<ATAWCar>(PlayerOwner->GetPawn()):nullptr;
 if(!Car)return;
 const auto& S=Car->Session;
 const auto& C=Car->Course;
 FLinearColor Mint(.1f,.95f,.64f);
 DrawRect(FLinearColor(.009f,.015f,.028f,.9f),32,32,480,172);
 DrawRect(Mint,32,32,5,172);
 DrawText(TEXT("TAW    /    NORTH QUAY     01"),Mint,54,46,nullptr,1.25f);
 if(Car->Garage){
   auto T=Car->Tuning;
   const TCHAR* Drives[]={TEXT("FF"),TEXT("FR"),TEXT("AWD")};
   FString Lines[]={FString::Printf(TEXT("Drive    %s"),Drives[int(T.drive)]),
     FString::Printf(TEXT("Downforce area    %.2f m2"),T.wing),
     FString::Printf(TEXT("Body width    %.2f m"),T.bodyWidth)};
   DrawRect(FLinearColor(.009f,.015f,.028f,.95f),32,204,480,206);
   const TCHAR* Names[]={TEXT("Street"),TEXT("Sport"),TEXT("Track")};
   const TCHAR* Devices[]={TEXT("Keyboard"),TEXT("Gamepad"),TEXT("Wheel")};
   const TCHAR* Axles[]={TEXT("Spring F N/mm"),TEXT("Spring R N/mm"),TEXT("Damper F Ns/m"),TEXT("Damper R Ns/m"),TEXT("ARB F N/mm"),TEXT("ARB R N/mm"),TEXT("Toe F deg"),TEXT("Toe R deg"),TEXT("Camber F deg"),TEXT("Camber R deg"),TEXT("LSD preload Nm"),TEXT("LSD lock scale")};
   const auto& Pr=S.controls.profiles[Car->ProfileIndex];
   const TCHAR* Options[]={TEXT("Input filtering"),TEXT("Countersteer"),TEXT("ABS"),TEXT("TCS"),TEXT("ESC"),TEXT("Steer rise /s"),TEXT("Return /s"),TEXT("Speed gain"),TEXT("Throttle /s"),TEXT("Brake /s"),TEXT("Dead zone")};
   bool Flags[]={Pr.smooth,Pr.counter,Pr.absOn,Pr.tcs,Pr.esc};
   double Values[]={Pr.rise,Pr.release,Pr.speedGain,Pr.throttle,Pr.brake,Pr.dead};
   int First=Car->Field/12*12;
   for(int I=First;I<std::min(int(Car->BindStart+Car->Keys.Num()),First+12);++I){
     FString Label;
     if(I<3)Label=Lines[I];
     else if(I==3)Label=FString::Printf(TEXT("Base preset    %s"),Names[T.preset]);
     else if(I<16)Label=FString::Printf(TEXT("%s    %.2f"),Axles[I-4],T.values[I-4]);
     else if(I==16)Label=FString::Printf(TEXT("Edit profile    %s"),Devices[Car->ProfileIndex]);
     else if(I<22)Label=FString::Printf(TEXT("%s    %s"),Options[I-17],Flags[I-17]?TEXT("ON"):TEXT("OFF"));
     else if(I<28)Label=FString::Printf(TEXT("%s    %.5f"),Options[I-17],Values[I-22]);
     else Label=Car->Option(I);
     DrawText(Label,Car->Field==I?Mint:FLinearColor::White,54,76+23*(I-First));
   }
   DrawText(Car->Capture?TEXT("PRESS NEW KEY / MOVE AXIS"):TEXT("UP DOWN select   LEFT RIGHT edit   ENTER drive   F2 keys"),Mint,54,360);
   DrawText(FString::Printf(TEXT("%d / 95    Profile: %s     F1 disable all aids"),Car->Field+1,Devices[Car->ProfileIndex]),Mint,54,382);
   DrawRect(FLinearColor(.009f,.015f,.028f,.95f),32,410,480,59);
   DrawText(FString::Printf(TEXT("H   %s      /      Keyboard  %s"),GearModes[Car->GearMode],KeyModes[S.controls.profiles[0].preset]),Mint,54,416);
   DrawText(TEXT("29  Transmission     51  Steering preset     60  Paddle return"),FLinearColor::White,54,440);
   return;
 }
 if(Car->ShowData){
   const auto& Vh=S.car;
   auto G=taw::Q{Vh.q.v * -1,Vh.q.w}.rot(Vh.specific)*(1./9.81);
   DrawRect(FLinearColor(.009f,.015f,.028f,.9f),32,210,510,268);
   const auto& Assist=S.controls;
   DrawText(FString::Printf(TEXT("ABS relief %.0f%%   pressure FL/FR/RL/RR   %.0f  %.0f  %.0f  %.0f"),
     100*Assist.absAmount,100*Assist.pressure[0],100*Assist.pressure[1],100*Assist.pressure[2],100*Assist.pressure[3]),Mint,54,427);
   DrawText(FString::Printf(TEXT("TC torque cut %.0f%%   wheel brake %.0f%%   ESC %.0f%%"),
     100*Assist.tcsAmount,100*Assist.brakeActivity,100*Assist.escAmount),Mint,54,448);
   auto In=S.controls.raw;auto Out=S.filtered;
   DrawText(FString::Printf(TEXT("Raw   steer %+.2f   gas %.2f   brake %.2f"),In.steer,In.throttle,In.brake),Mint,54,365);
   DrawText(FString::Printf(TEXT("Out    steer %+.2f   gas %.2f   brake %.2f"),Out.steer,Out.throttle,Out.brake),FLinearColor::White,54,385);
   DrawText(FString::Printf(TEXT("FL %+.1f  FR %+.1f  yaw %+.1f deg/s"),-Vh.heading[0]*57.29578,-Vh.heading[1]*57.29578,Vh.omega.y*57.29578),Mint,54,405);
   DrawText(FString::Printf(TEXT("G  fwd %+.2f   left %+.2f   up %+.2f    steer %+.1f deg"),G.z,G.x,G.y,-Vh.command*57.29578),Mint,54,222);
   DrawText(TEXT("Wheel     bump mm     load N     slip %     angle deg     T hide"),Mint,54,246);
   const TCHAR* Corners[]={TEXT("FL"),TEXT("FR"),TEXT("RL"),TEXT("RR")};
   for(int I=0;I<4;++I){
     double Data[]={Vh.travel[I]*1000,Vh.load[I],Vh.ratio[I]*100,Vh.alpha[I]*57.29578};
     DrawText(Corners[I],Mint,54,270+23*I);
     for(int J=0;J<4;++J)DrawText(FString::Printf(TEXT("%.1f"),Data[J]),FLinearColor::White,116+80*J,270+23*I);
   }
 }
 const auto& CarSim=S.car;
 const auto& D=CarSim.drive;
 const auto& InputProfile=S.controls.profiles[0];
 double Speed=std::sqrt(CarSim.v.dot(CarSim.v));
 auto Forward=CarSim.q.rot({0,0,1});
 auto Hit=taw::Quay::sample(CarSim.p);
 auto Position=CarSim.p; Position.y=0;
 const float W=Canvas->SizeX,H=Canvas->SizeY;
 const FLinearColor Night(.007f,.012f,.024f,.88f),White=FLinearColor::White,Amber(1,.54f,.04f),Red(1,.045f,.02f);
 auto Text=[&](const FString& Msg,float X,float Y,FLinearColor Color,float Scale=1.f){
   DrawText(Msg,FLinearColor::Black,X+1,Y+2,nullptr,Scale);
   DrawText(Msg,Color,X,Y,nullptr,Scale);
 };
 const auto& Guide=Car->Line;
 int NearIndex=Guide.nearest(Position);
 auto ProjectRoad=[&](taw::V P,FVector2D& Pixel,double Z){
   return PlayerOwner->ProjectWorldLocationToScreen(Alpha::World(P,Z),Pixel,true)&&Pixel.Y>0&&Pixel.Y<H&&Pixel.X>0&&Pixel.X<W;
 };
 if(!PlayerOwner->IsInputKeyDown(Car->Keys[9])){
   for(int Side:{-1,1}){
     auto Marker=taw::Quay::edge(C.next,Side*taw::Circuit::width);
     FVector2D Foot,Cap;
     if(ProjectRoad(Marker,Foot,4)&&ProjectRoad(Marker,Cap,155))
       DrawLine(Foot.X,Foot.Y,Cap.X,Cap.Y,Mint,3);
   }
 }
 if(Car->LineMode!=2 && !PlayerOwner->IsInputKeyDown(Car->Keys[9])){
   for(int J=34;J>=0;--J){
     const auto& A=Guide.path[(NearIndex+J)%taw::Guide::N];
     const auto& B=Guide.path[(NearIndex+J+1)%taw::Guide::N];
     if(Car->LineMode==1&&A.curve<.009&&B.speed>=A.speed-.02)continue;
     auto Dist=A.pos-Position;
     if(Dist.dot(Forward)<(Car->View<2?2.6:0)||Dist.dot(Dist)>11500)continue;
     FVector2D X,Y;
     if(!ProjectRoad(A.pos,X,8)||!ProjectRoad(A.pos+(B.pos-A.pos)*.8,Y,8))continue;
     double Delta=Speed-A.speed;
     auto Ink=Delta>1?Red:Delta>-2?Amber:Mint;
     float Stroke=float(FMath::Clamp(225./(6+std::sqrt(Dist.dot(Dist))),2.,25.));
     DrawLine(X.X,X.Y,Y.X,Y.Y,Ink,Stroke);
   }
 }
 for(int I=1;I<9;I++){
   if(I!=C.next)continue;
   auto P=taw::Quay::point(I),Tangent=taw::Quay::dir(I-1);
   double Sign=Tangent.cross(taw::Quay::dir(I)).y>0?1:-1;
   for(int J:{0,25,50}){
     if(J>0 && (P-taw::Quay::point(I-1)).dot(Tangent)<J+4)continue;
     auto Pos=J?P-Tangent*J-taw::Quay::normal(I-1)*(Sign*10.):taw::Quay::edge(I,-Sign*10.);
     auto Gap=Pos-Position;
     FVector2D Pixel;
     if(Gap.dot(Forward)<1||Gap.dot(Gap)>9000||!ProjectRoad(Pos,Pixel,220))continue;
     auto Message=J?FString::Printf(TEXT("%d m"),J):FString::Printf(TEXT("T%d %s"),I,Sign>0?TEXT("<<"):TEXT(">>"));
     DrawRect(J?Night:Amber,Pixel.X-27,Pixel.Y-10,54,21);
     DrawText(Message,J?White:FLinearColor::Black,Pixel.X-22,Pixel.Y-8);
   }
 }
 // Full circuit, or a driver-oriented circuit centred on the car.
 float MX=146,MY=H-150;
 DrawRect(Night,20,H-279,252,257);
 auto Map=[&](taw::V P){
   if(!Car->MapRotate)return FVector2D(MX+(-P.x-90)*.84,MY-(P.z-20)*.84);
   auto Dp=P-Position;
   return FVector2D(MX-Dp.dot(taw::V{0,1,0}.cross(Forward))*.36,MY-Dp.dot(Forward)*.36);
 };
 for(int I=0;I<9;I++){
   auto A=Map(taw::Quay::point(I)),B=Map(taw::Quay::point(I+1));
   DrawLine(A.X,A.Y,B.X,B.Y,I==((C.next+8)%9)?Mint:FLinearColor(.43f,.52f,.63f),4);
   Text(I?FString::FromInt(I):TEXT("S/F"),A.X+4,A.Y-11,White);
 }
 auto Here=Map(Position),Tip=Map(Position+Forward*(Car->MapRotate?40.:17.));
 DrawRect(Amber,Here.X-4,Here.Y-4,8,8);DrawLine(Here.X,Here.Y,Tip.X,Tip.Y,Amber,4);
 DrawRect(Night,W-358,H-179,332,156);
 Text(D.reverse?TEXT("R"):FString::FromInt(D.gear+1),W-330,H-166,Mint,3.6f);
 Text(FString::Printf(TEXT("%03.0f"),Speed*3.6),W-240,H-164,White,3.4f);
 Text(TEXT("km/h"),W-102,H-135,White);
 DrawRect(FLinearColor(.16f,.2f,.26f),W-332,H-92,280,9);
 DrawRect(D.rpm>=6500?Red:Mint,W-332,H-92,float(std::min(280.,D.rpm*.04)),9);
 DrawRect(Red,W-72,H-97,2,19);
 Text(FString::Printf(TEXT("%s   %04.0f RPM"),GearModes[int(D.mode)],D.rpm),W-332,H-74,White);
 const auto& Ctrl=S.controls;
 auto& Profile=Ctrl.profiles[int(Ctrl.last)];
 auto Indicator=[&](const TCHAR* Label,float X,bool Enabled,double Amount){
   Text(Label,X,H-49,!Enabled?FLinearColor(.31f,.35f,.39f):std::abs(Amount)>.0001?Amber:Mint);
 };
 Indicator(*FString::Printf(TEXT("ABS%d"),Profile.absOn?Profile.absLevel:0),W-331,Profile.absOn,Ctrl.absAmount);
 Indicator(*FString::Printf(TEXT("TC%d"),Profile.tcs?Profile.tcsLevel:0),W-279,Profile.tcs,std::max(Ctrl.tcsAmount,Ctrl.brakeActivity));
 Indicator(TEXT("ESC"),W-226,Profile.esc,Ctrl.escAmount);
 Indicator(TEXT("CS"),W-176,Profile.counter,Ctrl.counterAmount);
 double RoadSpeed=CarSim.v.dot(Forward);
 DrawRect(Night,W-358,H-235,332,54);
 for(int J=0;J<12;J++){
   double Threshold=3400+J*300;
   DrawRect(D.rpm<Threshold?FLinearColor(.06f,.08f,.09f):J<7?Mint:J<10?Amber:Red,W-332+J*23,H-227,19,6);
 }
 FString Help=Car->Keys[6].ToString()+TEXT(" -  ")+Car->Keys[5].ToString()+TEXT(" +  ")+
    (D.paddleLeft>0?FString::Printf(TEXT("PADDLE %.1fs"),D.paddleLeft):Car->Keys[28].ToString()+TEXT(" MT"));
 if(D.manual)Help=Car->Keys[6].ToString()+TEXT(" -  ")+Car->Keys[5].ToString()+TEXT(" +  ")+
    (D.autoClutch?TEXT("auto clutch"):*Car->Keys[7].ToString())+TEXT("    ")+Car->Keys[28].ToString()+TEXT(" AT");
 FString Ready=D.shift>0?TEXT("SHIFT") :!D.autoClutch&&D.clutch<.8?TEXT("CLUTCH"):
    FString::Printf(TEXT("%s %s"),D.canChange(-1,RoadSpeed)?TEXT("DN"):TEXT("--"),D.canChange(1,RoadSpeed)?TEXT("UP"):TEXT("--"));
 Text(Help,W-332,H-213,White);
 Text(Ready,W-106,H-213,D.shift>0?Amber:Mint);
 if(D.hand)Text(TEXT("HAND"),W-130,H-49,Red);
 Text(FString::Printf(TEXT("LAP %02d   /   S%d     %.3f s"),C.laps+1,C.sector(),C.elapsed),54,79,White,1.45f);
 Text(FString::Printf(TEXT("BEST  %.3f      LAST  %.3f      SPLIT  %.3f"),C.best,C.last,C.lastSector),54,118,Mint);
 Text(FString::Printf(TEXT("GATE %d   /   %s"),C.next,C.invalid?TEXT("INVALID LAP"):TEXT("TIME TRIAL")),54,144,C.invalid?Amber:White);
 bool Wrong=CarSim.v.dot(Hit.along)<-2;
 const TCHAR* Warning=S.paused?TEXT("PAUSED"):Wrong?TEXT("WRONG WAY"):C.off?TEXT("OFF TRACK"):TEXT("");
 if(*Warning)Text(Warning,W*.5f-80,90,Red,2);
 if(Car->LineMode!=2)DrawRect(Night,W-252,36,228,41);
 if(Car->LineMode!=2)Text(FString::Printf(TEXT("TARGET  %.0f km/h"),Guide.path[NearIndex].speed*3.6),W-236,45,Mint,1.25);
 const TCHAR* Active[]={TEXT("Keyboard"),TEXT("Gamepad"),TEXT("Wheel")};
 DrawText(FString::Printf(TEXT("%s   /   %s    P pause    R garage    T data"),Active[int(S.controls.last)],KeyModes[InputProfile.preset]),FLinearColor::White,54,172);
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTAWBindings,"TAW.Simulation.ResetBindings",
 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTAWBindings::RunTest(const FString& Parameters){
 const auto Defaults=GetDefault<ATAWCar>()->Keys;
 auto Map=Defaults;
 Map[34]=EKeys::AnyKey;
 Map.Swap(0,1);
 RepairBindings(Map,Defaults);
 TestTrue(TEXT("Wildcard restored"),Map[34]==EKeys::Gamepad_FaceButton_Top);
 TestTrue(TEXT("Custom swap retained"),Map[0]==EKeys::S && Map[1]==EKeys::W);
 Map[11]=Map[0];Map[34]=EKeys::Gamepad_LeftX;
 RepairBindings(Map,Defaults);
 TSet<FKey> Seen;
 for(int I=0;I<Map.Num();I++){
   TestTrue(TEXT("Concrete and unique"),ValidAction(I,Map[I])&&!Seen.Contains(Map[I]));
   Seen.Add(Map[I]);
 }
 TestFalse(TEXT("Cannot capture AnyKey"),ValidAction(34,EKeys::AnyKey));
 TestFalse(TEXT("Cannot bind an axis to recovery"),ValidAction(11,EKeys::Gamepad_LeftX));
 return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTAWSessionTest,"TAW.Simulation.Core",
 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTAWSessionTest::RunTest(const FString& Parameters){
 taw::Session S;
 taw::Setup Sport;
 Sport.select(1);
 Sport.apply(S);
 TestTrue(TEXT("Sport front spring"),S.car.axle[0].spring>48000);
 S.car.integration=taw::Vehicle::Integration::Refined;
 for(int i=0;i<250;++i)S.frame(.004,{1,0,0},taw::Device::keyboard);
 TestTrue(TEXT("8000 integration steps"),S.car.substeps==8000);
 TestTrue(TEXT("500 outer ticks"),S.ticks==500);
 TestTrue(TEXT("Positive forward displacement"),S.car.p.ue().x>0);
 TestTrue(TEXT("Finite steering preview"),std::abs(S.ffb)<=1);
 auto Q=S.car.q.ue();
 TestTrue(TEXT("Telemetry"),S.car.load[0]>0 && std::isfinite(S.car.alpha[0]) && std::isfinite(S.car.ratio[0]));
 TestTrue(TEXT("Unit pose"),FQuat(Q.v.x,Q.v.y,Q.v.z,Q.w).IsNormalized());
 S.paused=true;
 S.frame(.1,{},taw::Device::wheel);
 TestTrue(TEXT("Paused"),S.ticks==500&&S.ffb==0);
 return true;
}
#endif