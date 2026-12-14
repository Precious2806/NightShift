#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Mage.generated.h"

class UCameraComponent;
class UPointLightComponent;

UCLASS()
class NIGHTSHIFT_API AMage : public ACharacter
{
    GENERATED_BODY()

public:
    AMage();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;

    int32 GetPose() const;
    void ReleaseSpell();
    void TakeHit();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Game")
    int32 Health = 100;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Game")
    int32 Kills = 0;

    float SurvivalTime = 0;
    float FireDelay = 0;
    float FrostDelay = 0;
    float HitFlash = 0;
    float KillFlash = 0;
    float DeadTime = 0;
    static constexpr float DeathDuration = 3.55f;
    static constexpr float FireCooldown = 0.96f;
    static constexpr float FrostCooldown = 5.5f;

private:
    UPROPERTY()
    UCameraComponent* Camera;

    UPROPERTY()
    UPointLightComponent* HandLight;

    bool bWalking = false;
    bool bReleased = false;
    bool bFrost = false;
    float CastTime = 0;

    void MoveForward(float Value);
    void MoveRight(float Value);
    void Look(float Value);
    void Turn(float Value);
    void Walk();
    void Run();
    void Fire();
    void Frost();
    void StartSpell(bool FrostSpell);
    void RestartGame();
};
