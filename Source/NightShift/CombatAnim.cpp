#include "CombatAnim.h"
#include "Mage.h"
#include "Zombie.h"
#include "Components/SkeletalMeshComponent.h"

void UCombatAnim::NativeUpdateAnimation(float DeltaSeconds)
{
    Super::NativeUpdateAnimation(DeltaSeconds);
    if (AMage* Mage = Cast<AMage>(TryGetPawnOwner()))
    {
        PoseIndex = Mage->GetPose();
    }
    else if (AZombie* Zombie = Cast<AZombie>(TryGetPawnOwner()))
    {
        PoseIndex = static_cast<int32>(Zombie->State);
    }
}

void UReleaseSpell::Notify(USkeletalMeshComponent* Mesh, UAnimSequenceBase* Anim,
    const FAnimNotifyEventReference& Event)
{
    if (AMage* Mage = Cast<AMage>(Mesh->GetOwner()))
    {
        Mage->ReleaseSpell();
    }
}

void UClawWindow::NotifyBegin(USkeletalMeshComponent* Mesh, UAnimSequenceBase* Anim,
    float Duration, const FAnimNotifyEventReference& Event)
{
    if (AZombie* Zombie = Cast<AZombie>(Mesh->GetOwner()))
    {
        Zombie->SetClawActive(true);
    }
}

void UClawWindow::NotifyEnd(USkeletalMeshComponent* Mesh, UAnimSequenceBase* Anim,
    const FAnimNotifyEventReference& Event)
{
    if (AZombie* Zombie = Cast<AZombie>(Mesh->GetOwner()))
    {
        Zombie->SetClawActive(false);
    }
}
