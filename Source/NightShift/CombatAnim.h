#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "CombatAnim.generated.h"

UCLASS()
class NIGHTSHIFT_API UCombatAnim : public UAnimInstance
{
    GENERATED_BODY()

public:
    UPROPERTY(BlueprintReadOnly, Category = "Animation")
    int32 PoseIndex = 0;

    virtual void NativeUpdateAnimation(float DeltaSeconds) override;
};

UCLASS()
class NIGHTSHIFT_API UReleaseSpell : public UAnimNotify
{
    GENERATED_BODY()

public:
    virtual void Notify(USkeletalMeshComponent* Mesh, UAnimSequenceBase* Anim,
        const FAnimNotifyEventReference& Event) override;
};

UCLASS()
class NIGHTSHIFT_API UClawWindow : public UAnimNotifyState
{
    GENERATED_BODY()

public:
    virtual void NotifyBegin(USkeletalMeshComponent* Mesh, UAnimSequenceBase* Anim,
        float Duration, const FAnimNotifyEventReference& Event) override;

    virtual void NotifyEnd(USkeletalMeshComponent* Mesh, UAnimSequenceBase* Anim,
        const FAnimNotifyEventReference& Event) override;
};
