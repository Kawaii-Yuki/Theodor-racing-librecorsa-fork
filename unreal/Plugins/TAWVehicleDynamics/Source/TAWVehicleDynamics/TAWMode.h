#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/HUD.h"
#include "race.hpp"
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
 taw::Session Session;
 taw::Circuit Course;
 taw::Setup Tuning;
 int32 Field=3, ProfileIndex=0;
 bool ShowData=true;
 double PadTime=-1;
 void Adjust(int Direction);
 bool Garage=true;
 bool Benchmark=false;
 double Started=0,Previous=0;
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
