#include "TAWMode.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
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
ATAWMode::ATAWMode(){DefaultPawnClass=nullptr;}
void ATAWMode::BeginPlay(){
 Super::BeginPlay();
 auto* W=GetWorld();
 W->SpawnActor<ADirectionalLight>(FVector::ZeroVector,FRotator(-55,-30,0));
 auto* Road=W->SpawnActor<AActor>();
 Block(Road,TEXT("Surface"),FVector(50000,50000,10));
 Road->SetActorLocation(FVector(0,0,-10));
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
void ATAWCar::SupplyWheel(float Throttle,float Brake,float Steering){
 Wheel={Throttle,Brake,Steering};
 WheelTime=GetWorld()->GetTimeSeconds();
}
void ATAWCar::Tick(float Seconds){
 Super::Tick(Seconds);
 auto* PC=Cast<APlayerController>(GetController());
 if(!PC)return;
 if(!FindComponentByClass<UProceduralMeshComponent>()){
   Block(this,TEXT("Body"),FVector(200,88,30));
   Block(this,TEXT("Cabin"),FVector(90,72,26))->SetRelativeLocation(FVector(-18,0,55));
 }
 taw::Pedals U{double(PC->IsInputKeyDown(EKeys::W)),double(PC->IsInputKeyDown(EKeys::S)),
  double(PC->IsInputKeyDown(EKeys::D))-double(PC->IsInputKeyDown(EKeys::A))};
 taw::Pedals Pad{PC->GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis),
  PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis),PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX)};
 if(GetWorld()->GetTimeSeconds()-WheelTime<.1) Session.frame(Seconds,Wheel,taw::Device::wheel);
 else if(Pad.throttle>.02||Pad.brake>.02||FMath::Abs(Pad.steer)>.08)Session.frame(Seconds,Pad,taw::Device::pad);
 else Session.frame(Seconds,U,taw::Device::keyboard);
 auto& Sim=Session.car;
 auto P=Sim.p.ue()*100;auto Q=Sim.q.ue();
 SetActorLocationAndRotation(FVector(P.x,P.y,P.z),FQuat(Q.v.x,Q.v.y,Q.v.z,Q.w));
}
