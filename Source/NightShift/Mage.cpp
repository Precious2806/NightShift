#include "Mage.h"
#include "Spell.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "UObject/ConstructorHelpers.h"

AMage::AMage()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(37, 91);
    bUseControllerRotationYaw = true;
    GetCharacterMovement()->MaxWalkSpeed = 505;
    GetCharacterMovement()->MaxAcceleration = 3400;
    GetCharacterMovement()->BrakingDecelerationWalking = 2600;

    static ConstructorHelpers::FObjectFinder<USkeletalMesh> Body(TEXT("/Game/Hero/Hero"));
    GetMesh()->SetSkeletalMesh(Body.Object);
    GetMesh()->SetRelativeScale3D(FVector(0.105));
    GetMesh()->SetRelativeLocationAndRotation(FVector(0, 0, -91), FRotator(0, -90, 0));
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

    USpringArmComponent* Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraArm"));
    Arm->SetupAttachment(GetRootComponent());
    Arm->TargetArmLength = 490;
    Arm->TargetOffset = FVector(0, 0, 55);
    Arm->SocketOffset = FVector(0, 67, 25);
    Arm->bUsePawnControlRotation = true;
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(Arm);
    Camera->FieldOfView = 85;

    HandLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("HandLight"));
    HandLight->SetupAttachment(GetMesh(), TEXT("RightHand"));
    HandLight->SetAttenuationRadius(265);
    HandLight->SetIntensityUnits(ELightUnits::Candelas);
    HandLight->SetCastShadows(false);
    HandLight->SetIntensity(0);
}

void AMage::BeginPlay()
{
    Super::BeginPlay();
    GetMesh()->SetAnimInstanceClass(LoadClass<UAnimInstance>(nullptr, TEXT("/Game/Hero/ABP_Hero.ABP_Hero_C")));
    if (Controller)
    {
        Controller->SetControlRotation(FRotator(-3.3, GetActorRotation().Yaw - 2.6, 0));
    }
}

void AMage::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis("Forward", this, &AMage::MoveForward);
    Input->BindAxis("Right", this, &AMage::MoveRight);
    Input->BindAxis("Turn", this, &AMage::Turn);
    Input->BindAxis("Look", this, &AMage::Look);
    Input->BindAction("Walk", IE_Pressed, this, &AMage::Walk);
    Input->BindAction("Walk", IE_Released, this, &AMage::Run);
    Input->BindAction("Fire", IE_Pressed, this, &AMage::Fire);
    Input->BindAction("Frost", IE_Pressed, this, &AMage::Frost);
    Input->BindAction("Restart", IE_Pressed, this, &AMage::RestartGame);
}

void AMage::MoveForward(float Value)
{
    if (Health > 0 && CastTime <= 0)
    {
        AddMovementInput(GetActorForwardVector(), Value);
    }
}

void AMage::MoveRight(float Value)
{
    if (Health > 0 && CastTime <= 0)
    {
        AddMovementInput(GetActorRightVector(), Value);
    }
}

void AMage::Look(float Value)
{
    if (Health > 0)
    {
        AddControllerPitchInput(Value);
    }
}

void AMage::Turn(float Value)
{
    if (Health > 0)
    {
        AddControllerYawInput(Value);
    }
}

void AMage::Walk()
{
    bWalking = true;
    GetCharacterMovement()->MaxWalkSpeed = 195;
}

void AMage::Run()
{
    bWalking = false;
    GetCharacterMovement()->MaxWalkSpeed = 505;
}

void AMage::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    HitFlash = FMath::Max(0.f, HitFlash - DeltaSeconds);
    KillFlash = FMath::Max(0.f, KillFlash - DeltaSeconds);
    if (Health <= 0)
    {
        DeadTime += DeltaSeconds;
        if (Controller)
        {
            FRotator View = Controller->GetControlRotation();
            View.Pitch = FMath::FInterpTo(FRotator::NormalizeAxis(View.Pitch), -33.0, DeltaSeconds, 1.4);
            Controller->SetControlRotation(View);
        }
        return;
    }

    SurvivalTime += DeltaSeconds;
    FireDelay = FMath::Max(0.f, FireDelay - DeltaSeconds);
    FrostDelay = FMath::Max(0.f, FrostDelay - DeltaSeconds);
    CastTime = FMath::Max(0.f, CastTime - DeltaSeconds);
    if (CastTime <= 0)
    {
        HandLight->SetIntensity(0);
    }
}

int32 AMage::GetPose() const
{
    if (Health <= 0) return 7;
    if (CastTime > 0) return bFrost ? 6 : 5;
    if (GetVelocity().Size2D() < 12) return 0;

    const FVector Speed = GetActorRotation().UnrotateVector(GetVelocity());
    int32 Direction = Speed.X >= 0 ? 1 : 2;
    if (FMath::Abs(Speed.Y) > FMath::Abs(Speed.X))
    {
        Direction = Speed.Y < 0 ? 3 : 4;
    }
    return bWalking ? Direction + 7 : Direction;
}

void AMage::Fire()
{
    if (FireDelay <= 0) StartSpell(false);
}

void AMage::Frost()
{
    if (FrostDelay <= 0) StartSpell(true);
}

void AMage::StartSpell(bool FrostSpell)
{
    if (Health <= 0 || CastTime > 0) return;

    bFrost = FrostSpell;
    bReleased = false;
    GetCharacterMovement()->StopMovementImmediately();
    if (bFrost)
    {
        CastTime = 1.12f;
        FrostDelay = FrostCooldown;
        HandLight->SetLightColor(FLinearColor(0.08f, 0.6f, 1));
    }
    else
    {
        CastTime = 0.81f;
        FireDelay = FireCooldown;
        HandLight->SetLightColor(FLinearColor(1, 0.2f, 0.025f));
    }
    HandLight->SetIntensity(9);
}

void AMage::ReleaseSpell()
{
    if (Health <= 0 || CastTime <= 0 || bReleased) return;
    bReleased = true;
    HandLight->SetIntensity(0);

    ASpell* Spell = GetWorld()->SpawnActor<ASpell>(GetActorLocation(), FRotator::ZeroRotator);
    if (!Spell) return;
    if (bFrost)
    {
        Spell->Freeze(this);
        return;
    }

    const FVector Hand = GetMesh()->GetSocketLocation(TEXT("RightHand"));
    const FVector View = Camera->GetComponentLocation();
    FVector Target = View + Camera->GetForwardVector() * 9000;
    FHitResult Hit;
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(this);
    if (GetWorld()->LineTraceSingleByChannel(Hit, View, Target, ECC_Visibility, Params))
    {
        Target = Hit.ImpactPoint;
    }
    Spell->Launch(this, Hand, Target);
}

void AMage::TakeHit()
{
    if (Health <= 0 || HitFlash > 0) return;
    Health -= 20;
    HitFlash = 0.45f;
    UGameplayStatics::PlaySound2D(this, LoadObject<USoundWave>(nullptr, TEXT("/Game/Sounds/Strike.Strike")));
    if (Health == 0)
    {
        CastTime = 0;
        HandLight->SetIntensity(0);
        GetCharacterMovement()->StopMovementImmediately();
        GetCharacterMovement()->DisableMovement();
        bUseControllerRotationYaw = false;
    }
}

void AMage::RestartGame()
{
    if (Health <= 0 && DeadTime >= DeathDuration)
    {
        UGameplayStatics::OpenLevel(this, TEXT("/Game/Maps/Courtyard"));
    }
}
