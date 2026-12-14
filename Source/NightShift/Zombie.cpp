#include "Zombie.h"
#include "Mage.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundWave.h"
#include "UObject/ConstructorHelpers.h"

AZombie::AZombie()
{
    PrimaryActorTick.bCanEverTick = true;
    AIControllerClass = AZombieController::StaticClass();
    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
    bUseControllerRotationYaw = false;
    GetCapsuleComponent()->InitCapsuleSize(37, 94);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0, 540, 0);
    GetCharacterMovement()->MaxWalkSpeed = 140;

    static ConstructorHelpers::FObjectFinder<USkeletalMesh> Body(TEXT("/Game/Zombie/Zombie"));
    GetMesh()->SetSkeletalMesh(Body.Object);
    GetMesh()->SetRelativeScale3D(FVector(0.96));
    GetMesh()->SetRelativeLocationAndRotation(FVector(0, 0, -94), FRotator(0, -90, 0));
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

    Claw = CreateDefaultSubobject<USphereComponent>(TEXT("Claw"));
    Claw->SetupAttachment(GetMesh(), TEXT("RightHandMiddle2"));
    Claw->SetUsingAbsoluteScale(true);
    Claw->InitSphereRadius(34);
    Claw->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Claw->SetCollisionResponseToAllChannels(ECR_Ignore);
    Claw->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    Claw->SetGenerateOverlapEvents(true);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Frost(TEXT("/Game/Art/M_Aura"));
    Ice = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ice"));
    Ice->SetupAttachment(GetRootComponent());
    Ice->SetStaticMesh(Sphere.Object);
    Ice->SetMaterial(0, Frost.Object);
    Ice->SetRelativeScale3D(FVector(1.46, 1.46, 2.15));
    Ice->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Ice->SetCastShadow(false);
    Ice->SetVisibility(false);
}

void AZombie::BeginPlay()
{
    Super::BeginPlay();
    GetMesh()->SetAnimInstanceClass(LoadClass<UAnimInstance>(nullptr, TEXT("/Game/Zombie/ABP_Zombie.ABP_Zombie_C")));
    Claw->OnComponentBeginOverlap.AddDynamic(this, &AZombie::OnClawOverlap);
    Ice->SetVectorParameterValueOnMaterials(TEXT("Tint"), FVector(0.06, 0.63, 1.5));
}

void AZombie::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (BusyTime <= 0 || State == EZombieState::Dead) return;

    BusyTime -= DeltaSeconds;
    if (BusyTime <= 0)
    {
        SetClawActive(false);
        Ice->SetVisibility(false);
        if (State == EZombieState::Strike) BusyTime = 0.24f;
        State = EZombieState::Idle;
    }
}

void AZombie::StartAction(EZombieState Action, AMage* Mage)
{
    if (State == EZombieState::Dead || BusyTime > 0) return;

    GetCharacterMovement()->StopMovementImmediately();
    SetActorRotation(FRotator(0, (Mage->GetActorLocation() - GetActorLocation()).Rotation().Yaw, 0));
    State = Action;
    if (Action == EZombieState::Roar)
    {
        bFast = true;
        BusyTime = 1.4f;
        USoundWave* Voice = LoadObject<USoundWave>(nullptr, TEXT("/Game/Sounds/Roar.Roar"));
        UGameplayStatics::PlaySoundAtLocation(this, Voice, GetActorLocation(), 0.72f, FMath::FRandRange(0.88f, 1.08f));
    }
    else
    {
        bHit = false;
        BusyTime = 1.25f;
    }
}

void AZombie::SetClawActive(bool Active)
{
    const bool bCanHit = Active && State == EZombieState::Strike && !bHit;
    Claw->SetCollisionEnabled(bCanHit ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
}

void AZombie::OnClawOverlap(UPrimitiveComponent* Component, AActor* Other, UPrimitiveComponent* OtherComp,
    int32 BodyIndex, bool bSweep, const FHitResult& Hit)
{
    AMage* Mage = Cast<AMage>(Other);
    if (!Mage || bHit || State != EZombieState::Strike) return;
    if (Controller && Controller->LineOfSightTo(Mage))
    {
        bHit = true;
        Mage->TakeHit();
    }
}

void AZombie::Stun(bool Freeze, float Damage)
{
    if (State == EZombieState::Dead) return;
    if (Controller) Controller->StopMovement();
    GetCharacterMovement()->StopMovementImmediately();
    SetClawActive(false);
    bAwake = true;
    bFast = !Freeze;
    bSlowed = Freeze;
    Health = FMath::Max(1.f, Health - Damage);
    State = EZombieState::Stunned;
    BusyTime = Freeze ? 2.5f : 0.85f;
    Ice->SetVisibility(Freeze);
}

void AZombie::Die(AMage* Mage)
{
    if (State == EZombieState::Dead) return;
    Health = 0;
    State = EZombieState::Dead;
    SetClawActive(false);
    Ice->SetVisibility(false);
    SetActorEnableCollision(false);
    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->DisableMovement();
    DetachFromControllerPendingDestroy();
    SetLifeSpan(4.4f);
    if (Mage && Mage->Health > 0)
    {
        Mage->Kills++;
        Mage->KillFlash = 0.32f;
    }
}

void AZombieController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);
    UBehaviorTree* Tree = LoadObject<UBehaviorTree>(nullptr, TEXT("/Game/AI/BT_Zombie.BT_Zombie"));
    if (Tree) RunBehaviorTree(Tree);
}

UCheckPlayer::UCheckPlayer()
{
    NodeName = TEXT("Check distance and state");
    Interval = 0.1f;
    RandomDeviation = 0;
    bNotifyTick = true;
    bCallTickOnSearchStart = true;
}

void UCheckPlayer::TickNode(UBehaviorTreeComponent& Owner, uint8* Memory, float DeltaSeconds)
{
    Super::TickNode(Owner, Memory, DeltaSeconds);
    AAIController* AI = Owner.GetAIOwner();
    AZombie* Zombie = AI ? Cast<AZombie>(AI->GetPawn()) : nullptr;
    AMage* Mage = Cast<AMage>(UGameplayStatics::GetPlayerPawn(&Owner, 0));
    UBlackboardComponent* Board = Owner.GetBlackboardComponent();
    if (!Board || !Zombie || Zombie->State == EZombieState::Dead) return;

    const bool bWaiting = Zombie->BusyTime > 0 || Zombie->GetGameTimeSinceCreation() < 1.f ||
        !Mage || Mage->Health <= 0;
    Board->SetValueAsBool(TEXT("Waiting"), bWaiting);
    if (bWaiting)
    {
        if (Zombie->BusyTime <= 0) Zombie->State = EZombieState::Idle;
        return;
    }

    const float Distance = Zombie->GetHorizontalDistanceTo(Mage);
    if (Distance <= Zombie->WakeRadius) Zombie->bAwake = true;
    if (!Zombie->bAwake) return;

    const bool bClose = Distance <= 126 && AI->LineOfSightTo(Mage);
    const bool bRoar = Distance <= Zombie->RoarRadius && !Zombie->bFast && !Zombie->bSlowed;
    Board->SetValueAsBool(TEXT("CanStrike"), bClose);
    Board->SetValueAsBool(TEXT("CanRoar"), bRoar);
    Board->SetValueAsObject(TEXT("Player"), Mage);

    float Speed = Zombie->bSlowed ? 92 : 142;
    if (Zombie->bFast) Speed = 425;
    Zombie->GetCharacterMovement()->MaxWalkSpeed = Speed;
    Zombie->State = Zombie->bFast ? EZombieState::Run : EZombieState::Walk;
}

EBTNodeResult::Type UZombieAction::ExecuteTask(UBehaviorTreeComponent& Owner, uint8* Memory)
{
    AAIController* AI = Owner.GetAIOwner();
    AZombie* Zombie = AI ? Cast<AZombie>(AI->GetPawn()) : nullptr;
    AMage* Mage = Cast<AMage>(UGameplayStatics::GetPlayerPawn(&Owner, 0));
    if (!Zombie || !Mage || Mage->Health <= 0) return EBTNodeResult::Failed;

    Zombie->StartAction(Action, Mage);
    Owner.GetBlackboardComponent()->SetValueAsBool(TEXT("Waiting"), true);
    return EBTNodeResult::Succeeded;
}
