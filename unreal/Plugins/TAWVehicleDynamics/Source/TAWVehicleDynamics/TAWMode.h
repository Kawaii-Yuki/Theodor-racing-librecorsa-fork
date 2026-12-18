#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/HUD.h"
#include "quay.hpp"
#include "sound.hpp"
#include "TAWMode.generated.h"
UCLASS()
class TAWVEHICLEDYNAMICS_API ATAWMode : public AGameModeBase {
 GENERATED_BODY()
public:
 ATAWMode();
 virtual void BeginPlay() override;
};
UCLASS()
class TAWVEHICLEDYNAMICS_API ATAWCar : public APawn {
 GENERATED_BODY()
public:
 ATAWCar();
 virtual void Tick(float Seconds) override;
 UPROPERTY(Transient)
 TObjectPtr<class UProceduralMeshComponent> BodyMesh;
 UPROPERTY(Transient)
 TArray<TObjectPtr<class UProceduralMeshComponent>> Wheels;
 UPROPERTY(Transient)
 TObjectPtr<class UMaterialInterface> Paint;
 UPROPERTY(Transient)
 TObjectPtr<class USoundWaveProcedural> Wave;
 UPROPERTY(Transient)
 TObjectPtr<class UAudioComponent> Audio;
 UPROPERTY(Transient)
 TObjectPtr<class UCameraComponent> Cam;
 UPROPERTY(Transient)
 TObjectPtr<class USpotLightComponent> Lamp;
 UProceduralMeshComponent *Tail=nullptr,*Head=nullptr,*Reverse=nullptr;
 TArray<UProceduralMeshComponent*> Marks,Smoke;
 double Spins[4]{};
 FVector LastTrack[4]{};
 int MarkIndex=0;
 taw::Guide Line;
 taw::Sound Synth;
 TArray<FKey> Keys;
 TArray<FString> Actions;
 static constexpr int BindStart=60;
 double PaddleSeconds=4;
 bool DriveReplay=false,InputTrace=false;
 int GearMode=0,LastAuto=0;
 bool Match=true,Protect=true;
 void SetGearMode(int N);
 void RestartAudio();
 int View=0,LineMode=0,Quality=2,Resolution=1,Limit=120,Mode=2,PaintIndex=0;
 bool MapRotate=false,DynamicFov=true,AutoClutch=true,Blip=true,Lights=false,VSync=false,Capture=false,ApplyVideo=false;
 double Shake=.1,Follow=9,GuideTime=0;
 void Present(float Dt,bool Rear);
 void Recover(const TCHAR* Source);
 void StartRun();
 void SaveOptions(bool Loading);
 FString Option(int Index)const;
 taw::Session Session;
 taw::Circuit Course;
 taw::Setup Tuning;
 int32 Field=3, ProfileIndex=0;
 bool ShowData=false;
 double PadTime=-1;
 void Adjust(int Direction);
 bool Garage=true;
 bool TraceOn=false,SkipWall=false,SkipRecovery=false,DirectPose=false,FixedCamera=false;
 double RunLength=35,LastTrace=0;
 int ResetCount=0,Generation=0;
 FString TracePath,TraceData,Reason;
 void FlushTrace();
 virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
 bool AudioTrial=false;
 double NextTrial=0;
 int TrialStage=0,TrialRun=0,Envelopes=0;
 float Envelope=0;
 bool KeyReplay=false;
 double ReplayStart=0;
 int ReplayIndex=0;
 bool Benchmark=false;
 double Started=0,Previous=0,PhysicsTime=0,LastShift=0;
 double OldRoll[4]{},OldSteer[4]{},OldTravel[4]{};
 FString Samples;

 UFUNCTION(BlueprintPure, Category="TAW")
 void ReadTelemetry(float& SpeedMS,float& EngineRPM,float& PreviewFFB,TArray<float>& NormalLoads,TArray<float>& TreadC) const;
 taw::Pedals Wheel{};
 double WheelTime=-1;
 UFUNCTION(BlueprintCallable, Category="TAW")
 void SupplyWheel(float Throttle,float Brake,float Steering);
 UFUNCTION(BlueprintPure, Category="TAW")
 float PreviewTorque() const {return float(Session.ffb);}
};
UCLASS()
class TAWVEHICLEDYNAMICS_API ATAWHud : public AHUD {
 GENERATED_BODY()
public:
 virtual void DrawHUD() override;
};