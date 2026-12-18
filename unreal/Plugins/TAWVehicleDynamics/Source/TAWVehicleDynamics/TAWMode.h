#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "vehicle.hpp"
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
 taw::Vehicle Sim;
 taw::Clock Clock;
};
