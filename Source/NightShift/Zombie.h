#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AIController.h"
#include "BehaviorTree/BTService.h"
#include "BehaviorTree/BTTaskNode.h"
#include "Zombie.generated.h"

class AMage;
class USphereComponent;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EZombieState : uint8
{
    Idle, Walk, Run, Roar, Strike, Stunned, Dead
};

UCLASS()
class NIGHTSHIFT_API AZombie : public ACharacter
{
    GENERATED_BODY()

public:
    AZombie();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zombie", meta = (ClampMin = "0"))
    float WakeRadius = 1720.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zombie", meta = (ClampMin = "0"))
    float RoarRadius = 760.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Zombie")
    EZombieState State = EZombieState::Idle;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Zombie")
    float Health = 100;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Zombie")
    USphereComponent* Claw;

    bool bAwake = false;
    bool bFast = false;
    bool bSlowed = false;
    float BusyTime = 0;

    void StartAction(EZombieState Action, AMage* Mage);
    void SetClawActive(bool Active);
    void Stun(bool Freeze, float Damage);
    void Die(AMage* Mage);

private:
    UPROPERTY()
    UStaticMeshComponent* Ice;

    bool bHit = false;

    UFUNCTION()
    void OnClawOverlap(UPrimitiveComponent* Component, AActor* Other, UPrimitiveComponent* OtherComp,
        int32 BodyIndex, bool bSweep, const FHitResult& Hit);
};

UCLASS()
class NIGHTSHIFT_API AZombieController : public AAIController
{
    GENERATED_BODY()

protected:
    virtual void OnPossess(APawn* Pawn) override;
};

UCLASS()
class NIGHTSHIFT_API UCheckPlayer : public UBTService
{
    GENERATED_BODY()

public:
    UCheckPlayer();
    virtual void TickNode(UBehaviorTreeComponent& Owner, uint8* Memory, float DeltaSeconds) override;
};

UCLASS()
class NIGHTSHIFT_API UZombieAction : public UBTTaskNode
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, Category = "Zombie")
    EZombieState Action = EZombieState::Strike;

    virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& Owner, uint8* Memory) override;
};
