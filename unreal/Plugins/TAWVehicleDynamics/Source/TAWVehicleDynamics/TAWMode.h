#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "session.hpp"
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
 taw::Session Session;
 taw::Pedals Wheel{};
 double WheelTime=-1;
 UFUNCTION(BlueprintCallable, Category="TAW")
 void SupplyWheel(float Throttle,float Brake,float Steering);
 UFUNCTION(BlueprintPure, Category="TAW")
 float PreviewTorque() const {return float(Session.ffb);}
};
