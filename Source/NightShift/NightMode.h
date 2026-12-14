#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "NightMode.generated.h"

UCLASS()
class NIGHTSHIFT_API ANightMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ANightMode();
    virtual void BeginPlay() override;

private:
    FTimerHandle SpawnTimer;
    void SpawnZombie();
};
