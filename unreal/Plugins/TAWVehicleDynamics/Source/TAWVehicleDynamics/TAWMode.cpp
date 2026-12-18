#include "TAWMode.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Engine/DirectionalLight.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "ProceduralMeshComponent.h"
#include "Modules/ModuleManager.h"
IMPLEMENT_MODULE(FDefaultModuleImpl,TAWVehicleDynamics);

static UProceduralMeshComponent* Block(AActor* Owner,FName Name,FVector Extent){
 auto* Mesh=NewObject<UProceduralMeshComponent>(Owner,Name);
 if(!Owner->GetRootComponent())Owner->SetRootComponent(Mesh);
 else Mesh->SetupAttachment(Owner->GetRootComponent());
 Mesh->RegisterComponent();
 Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 TArray<FVector> V,N; TArray<int32> I;
 for(int Axis=0;Axis<3;++Axis)for(int S:{-1,1}){
   int32 B=V.Num(); FVector Normal=FVector::ZeroVector; Normal[Axis]=S;
   for(int J=0;J<4;++J){
     FVector P=Normal; P[(Axis+1)%3]=(J==1||J==2)?1:-1; P[(Axis+2)%3]=(J>=2?1:-1)*S;
     V.Add(P*Extent); N.Add(Normal);
   }
   for(int J:{0,2,1,0,3,2})I.Add(B+J);
 }
 Mesh->CreateMeshSection(0,V,I,N,TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>(),false);
 return Mesh;
}
ATAWMode::ATAWMode(){DefaultPawnClass=nullptr;HUDClass=ATAWHud::StaticClass();}
void ATAWMode::BeginPlay(){
 Super::BeginPlay();
 auto* W=GetWorld();
 W->SpawnActor<ADirectionalLight>(FVector::ZeroVector,FRotator(-55,-30,0));
 auto* Road=W->SpawnActor<AActor>();
 Block(Road,TEXT("Surface"),FVector(50000,50000,10));
 Road->SetActorLocation(FVector(0,0,-10));
 const auto& Gates=taw::Circuit::gates;
 for(size_t i=0;i<Gates.size();++i){
   auto A=Gates[i].ue()*100,B=Gates[(i+1)%Gates.size()].ue()*100;
   FVector Start(A.x,A.y,0),End(B.x,B.y,0),D=End-Start;
   FVector Across=FVector::CrossProduct(FVector::UpVector,D.GetSafeNormal());
   for(int S:{-1,1}){
     auto* Rail=W->SpawnActor<AActor>();
     Block(Rail,TEXT("Kerb"),FVector(D.Size()*.5,15,8));
     Rail->SetActorLocationAndRotation((Start+End)*.5+Across*(S*900.),D.Rotation());
     auto* Marker=W->SpawnActor<AActor>();
     Block(Marker,TEXT("Marker"),FVector(30,30,i?100:220));
     Marker->SetActorLocation(End+Across*(S*900.));
   }
 }
 if(auto* PC=W->GetFirstPlayerController()){
   auto* Car=W->SpawnActor<ATAWCar>(FVector(0,0,48),FRotator::ZeroRotator);
   if(Car)PC->Possess(Car);
 }
}
ATAWCar::ATAWCar(){
 PrimaryActorTick.bCanEverTick=true;
 SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Frame")));
 auto* Cam=CreateDefaultSubobject<UCameraComponent>(TEXT("Follow"));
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

void ATAWCar::Tick(float Seconds){
 Super::Tick(Seconds);
 auto* PC=Cast<APlayerController>(GetController());
 if(!PC)return;
 if(!BodyMesh){
   BodyMesh=Block(this,TEXT("Body"),FVector(200,88,30));
   for(int i=0;i<4;i++){
     auto* WheelMesh=Block(this,FName(*FString::Printf(TEXT("Wheel%d"),i)),FVector(29,12,32));
     WheelMesh->SetRelativeLocation(FVector(i<2?130:-130,i%2?80:-80,-16));
     Wheels.Add(WheelMesh);
   }
   Block(this,TEXT("Cabin"),FVector(90,72,26))->SetRelativeLocation(FVector(-18,0,55));
 }
 if(PC->WasInputKeyJustPressed(EKeys::R)){Garage=true;Session.paused=false;}
 if(Garage){
   if(PC->WasInputKeyJustPressed(EKeys::Tab))Field=(Field+1)%3;
   if(PC->WasInputKeyJustPressed(EKeys::Left))Tuning.change(Field,-1);
   if(PC->WasInputKeyJustPressed(EKeys::Right))Tuning.change(Field,1);
   BodyMesh->SetRelativeScale3D(FVector(1,Tuning.bodyWidth/1.76,1));
   SetActorLocationAndRotation(FVector(0,0,48),FRotator::ZeroRotator);
   Benchmark=FParse::Param(FCommandLine::Get(),TEXT("TAWBenchmark"));
   if(!Benchmark&&!PC->WasInputKeyJustPressed(EKeys::Enter)){Session.ffb=0;return;}
   Session=taw::Session{};Tuning.apply(Session);Session.car.integration=taw::Vehicle::Integration::Refined;Course={};Garage=false;
 }
 if(PC->WasInputKeyJustPressed(EKeys::P))Session.paused=!Session.paused;
 taw::Pedals U{double(PC->IsInputKeyDown(EKeys::W)),double(PC->IsInputKeyDown(EKeys::S)),
  double(PC->IsInputKeyDown(EKeys::D))-double(PC->IsInputKeyDown(EKeys::A))};
 taw::Pedals Pad{PC->GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis),
  PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis),PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX)};
 auto Old=Session.car.p;
 auto Steps=Session.ticks;
 const auto Count=Session.car.substeps;
 const double Start=FPlatformTime::Seconds();
 if(Benchmark) Session.frame(Seconds,Driver(Session.car,Course),taw::Device::wheel);
 else if(GetWorld()->GetTimeSeconds()-WheelTime<.1) Session.frame(Seconds,Wheel,taw::Device::wheel);
 else if(Pad.throttle>.02||Pad.brake>.02||FMath::Abs(Pad.steer)>.08)Session.frame(Seconds,Pad,taw::Device::pad);
 else Session.frame(Seconds,U,taw::Device::keyboard);
 if(Benchmark){
   const double Cost=FPlatformTime::Seconds()-Start;
   if(!Started){
     Started=Previous=Start;
     Samples=TEXT("wall,frame_ms,dt,physics_ms,steps,dropped_s,speed_ms,gate\n");
   }
   Samples+=FString::Printf(TEXT("%.8f,%.6f,%.9f,%.6f,%llu,%.8f,%.4f,%d\n"),
     Start-Started,(Start-Previous)*1000,double(Seconds),Cost*1000,Session.car.substeps-Count,
     Session.clock.dropped,std::sqrt(Session.car.v.dot(Session.car.v)),int(Course.next));
   Previous=Start;
   if(Start-Started>=35){
     const FString Path=FPaths::ProjectSavedDir()/TEXT("TAWBenchmark.csv");
     if(!FFileHelper::SaveStringToFile(Samples,*Path)) UE_LOG(LogTemp,Error,TEXT("Benchmark write failed"));
     FPlatformMisc::RequestExit(false);
   }
 }
 auto& Sim=Session.car;
 for(auto Step=Steps;Step<Session.ticks;++Step){
   const auto Current=Session.log[Step%Session.log.size()].position;
   Course.update(Old,Current,.002);
   Old=Current;
 }
 auto P=Session.renderPosition().ue()*100;auto Q=Session.renderRotation().ue();
 for(int i=0;i<4;i++){
   Wheels[i]->SetRelativeRotation(FRotator(0,i<2?Session.filtered.steer*28:0,0));
   Wheels[i]->SetRelativeLocation(FVector(i<2?130:-130,i%2?80:-80,100*(Sim.hub[i]-Sim.p.y)));
 }
 SetActorLocationAndRotation(FVector(P.x,P.y,P.z),FQuat(Q.v.x,Q.v.y,Q.v.z,Q.w));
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
   for(int i=0;i<3;i++)DrawText(Lines[i],Car->Field==i?Mint:FLinearColor::White,54,78+24*i);
   DrawText(TEXT("TAB select    LEFT / RIGHT adjust    ENTER drive"),Mint,54,171);
   return;
 }
 DrawText(FString::Printf(TEXT("%03.0f km/h    G%d     %04.0f rpm"),3.6*std::sqrt(S.car.v.dot(S.car.v)),S.car.drive.gear+1,S.car.drive.rpm),FLinearColor::White,54,79,nullptr,1.6f);
 DrawText(FString::Printf(TEXT("LAP %d     %.3f s      BEST %.3f     GATE %d"),C.laps+1,C.elapsed,C.best,C.next),Mint,54,117);
 DrawText(S.paused?TEXT("PAUSED"):C.invalid?TEXT("OFF COURSE   /   LAP INVALID"):TEXT("TIME TRIAL"),C.invalid?FLinearColor::Red:Mint,54,144);
 DrawText(TEXT("WASD drive     P pause     R garage"),FLinearColor::White,54,172);
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTAWSessionTest,"TAW.Simulation.Core",
 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTAWSessionTest::RunTest(const FString& Parameters){
 taw::Session S;
 S.car.integration=taw::Vehicle::Integration::Refined;
 for(int i=0;i<250;++i)S.frame(.004,{1,0,0},taw::Device::keyboard);
 TestTrue(TEXT("8000 integration steps"),S.car.substeps==8000);
 TestTrue(TEXT("500 outer ticks"),S.ticks==500);
 TestTrue(TEXT("Positive forward displacement"),S.car.p.ue().x>0);
 TestTrue(TEXT("Finite steering preview"),std::abs(S.ffb)<=1);
 auto Q=S.car.q.ue();
 TestTrue(TEXT("Unit pose"),FQuat(Q.v.x,Q.v.y,Q.v.z,Q.w).IsNormalized());
 S.paused=true;
 S.frame(.1,{},taw::Device::wheel);
 TestTrue(TEXT("Paused"),S.ticks==500&&S.ffb==0);
 return true;
}
#endif
