#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Spell.generated.h"

class AMage;
class AZombie;
class UPointLightComponent;
class UProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;

UCLASS()
class NIGHTSHIFT_API ASpell : public AActor
{
    GENERATED_BODY()

public:
    ASpell();
    virtual void Tick(float DeltaSeconds) override;
    void Launch(AMage* Mage, FVector Hand, FVector Target);
    void Freeze(AMage* Mage);

private:
    UPROPERTY()
    USphereComponent* Zone;

    UPROPERTY()
    UProjectileMovementComponent* Movement;

    UPROPERTY()
    UStaticMeshComponent* Core;

    UPROPERTY()
    UStaticMeshComponent* Shell;

    UPROPERTY()
    UStaticMeshComponent* Ring;

    UPROPERTY()
    UPointLightComponent* Light;

    UPROPERTY()
    TArray<UStaticMeshComponent*> Sparks;

    UPROPERTY()
    UMaterialInstanceDynamic* Glow;

    UPROPERTY()
    UMaterialInstanceDynamic* Ripple;

    UPROPERTY()
    UMaterialInstanceDynamic* Aura;

    bool bBurst = false;
    bool bIce = false;
    float Age = 0;
    float Radius = 0;

    void SetColors();
    void Burst(AZombie* DirectHit);

    UFUNCTION()
    void OnImpact(const FHitResult& Hit);
};
