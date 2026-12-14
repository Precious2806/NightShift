#include "NightMode.h"
#include "Mage.h"
#include "NightHUD.h"
#include "Zombie.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "TimerManager.h"

ANightMode::ANightMode()
{
    DefaultPawnClass = AMage::StaticClass();
    HUDClass = ANightHUD::StaticClass();
}

void ANightMode::BeginPlay()
{
    Super::BeginPlay();
    GetWorldTimerManager().SetTimer(SpawnTimer, this, &ANightMode::SpawnZombie, 7.f);
}

void ANightMode::SpawnZombie()
{
    AMage* Mage = Cast<AMage>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (!Mage || Mage->Health <= 0) return;

    int32 Alive = 0;
    for (TActorIterator<AZombie> It(GetWorld()); It; ++It)
    {
        if (It->Health > 0) Alive++;
    }

    UNavigationSystemV1* Nav = UNavigationSystemV1::GetCurrent(GetWorld());
    if (Nav && Alive < 20)
    {
        const FVector Center = Mage->GetActorLocation();
        for (int32 i = 0; i < 16; ++i)
        {
            FNavLocation Spot;
            if (!Nav->GetRandomReachablePointInRadius(Center, 1630, Spot)) continue;
            if (FVector::Dist2D(Center, Spot.Location) < 1120) continue;
            const FRotator Facing(0, (Center - Spot.Location).Rotation().Yaw, 0);
            const FVector Start = Spot.Location + FVector(0, 0, 100);
            if (GetWorld()->SpawnActor<AZombie>(Start, Facing)) break;
        }
    }

    const float Delay = FMath::Max(1.65f, 4.9f - Mage->SurvivalTime / 32);
    GetWorldTimerManager().SetTimer(SpawnTimer, this, &ANightMode::SpawnZombie, Delay);
}
