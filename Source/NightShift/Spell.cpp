#include "Spell.h"
#include "Mage.h"
#include "Zombie.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundWave.h"
#include "UObject/ConstructorHelpers.h"

ASpell::ASpell()
{
    PrimaryActorTick.bCanEverTick = true;

    Zone = CreateDefaultSubobject<USphereComponent>(TEXT("SpellCollision"));
    SetRootComponent(Zone);
    Zone->InitSphereRadius(24);
    Zone->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Zone->SetCollisionResponseToAllChannels(ECR_Ignore);
    Zone->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
    Zone->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
    Zone->SetGenerateOverlapEvents(false);

    Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Flight"));
    Movement->UpdatedComponent = Zone;
    Movement->ProjectileGravityScale = 0;
    Movement->bAutoActivate = false;
    Movement->bRotationFollowsVelocity = true;

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Ball(TEXT("/Engine/BasicShapes/Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Fire(TEXT("/Game/Art/M_Light"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Wave(TEXT("/Game/Art/M_Wave"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Rim(TEXT("/Game/Art/M_Aura"));

    Core = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Fire"));
    Shell = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shell"));
    Ring = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ring"));
    for (UStaticMeshComponent* Part : {Core, Shell, Ring})
    {
        Part->SetupAttachment(Zone);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCastShadow(false);
        Part->SetStaticMesh(Ball.Object);
    }
    Core->SetMaterial(0, Fire.Object);
    Core->SetRelativeScale3D(FVector(0.39));
    Shell->SetMaterial(0, Rim.Object);
    Shell->SetRelativeScale3D(FVector(0.62));
    Ring->SetStaticMesh(Plane.Object);
    Ring->SetMaterial(0, Wave.Object);
    Ring->SetVisibility(false);

    for (int32 i = 0; i < 16; i++)
    {
        FName Name(*FString::Printf(TEXT("Spark%d"), i));
        UStaticMeshComponent* Spark = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Spark->SetupAttachment(Zone);
        Spark->SetStaticMesh(Ball.Object);
        Spark->SetMaterial(0, Fire.Object);
        Spark->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Spark->SetCastShadow(false);
        Spark->SetRelativeScale3D(FVector(0.06));
        Sparks.Add(Spark);
    }

    Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
    Light->SetupAttachment(Zone);
    Light->SetIntensityUnits(ELightUnits::Candelas);
    Light->SetIntensity(22);
    Light->SetAttenuationRadius(480);
    Light->SetCastShadows(false);
}

void ASpell::SetColors()
{
    const FLinearColor Tint = bIce ? FLinearColor(0.05f, 0.62f, 1) : FLinearColor(1, 0.16f, 0.014f);
    Light->SetLightColor(Tint);
    Glow = Core->CreateDynamicMaterialInstance(0);
    Aura = Shell->CreateDynamicMaterialInstance(0);
    Ripple = Ring->CreateDynamicMaterialInstance(0);
    Glow->SetVectorParameterValue(TEXT("Tint"), Tint);
    Aura->SetVectorParameterValue(TEXT("Tint"), Tint);
    Ripple->SetVectorParameterValue(TEXT("Tint"), Tint);
    for (UStaticMeshComponent* Spark : Sparks) Spark->SetMaterial(0, Glow);
}

void ASpell::Launch(AMage* Mage, FVector Hand, FVector Target)
{
    SetOwner(Mage);
    SetColors();
    SetLifeSpan(4);
    Zone->IgnoreActorWhenMoving(Mage, true);
    Movement->OnProjectileStop.AddDynamic(this, &ASpell::OnImpact);
    UGameplayStatics::PlaySound2D(this, LoadObject<USoundWave>(nullptr, TEXT("/Game/Sounds/Cast.Cast")), 0.65f);

    FHitResult Hit;
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(Mage);
    const FVector Start = Mage->GetActorLocation() + FVector(0, 0, 24);
    if (GetWorld()->SweepSingleByChannel(Hit, Start, Hand, FQuat::Identity, ECC_Visibility,
        FCollisionShape::MakeSphere(Zone->GetScaledSphereRadius()), Params))
    {
        SetActorLocation(Hit.Location);
        OnImpact(Hit);
        return;
    }

    SetActorLocation(Hand);
    Zone->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Movement->Velocity = (Target - Hand).GetSafeNormal() * 2350;
    Movement->Activate();
}

void ASpell::Freeze(AMage* Mage)
{
    SetOwner(Mage);
    bIce = true;
    SetColors();
    Burst(nullptr);
}

void ASpell::OnImpact(const FHitResult& Hit)
{
    if (!bBurst) Burst(Cast<AZombie>(Hit.GetActor()));
}

void ASpell::Burst(AZombie* DirectHit)
{
    bBurst = true;
    Age = 0;
    Radius = bIce ? 820 : 440;
    Movement->Deactivate();
    Zone->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SetActorRotation(FRotator::ZeroRotator);
    SetLifeSpan(0.68f);

    const FVector Center = GetActorLocation();
    if (DirectHit) DirectHit->Die(Cast<AMage>(GetOwner()));

    TArray<FOverlapResult> Targets;
    GetWorld()->OverlapMultiByObjectType(Targets, Center, FQuat::Identity,
        FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(Radius));
    for (const FOverlapResult& Result : Targets)
    {
        AZombie* Zombie = Cast<AZombie>(Result.GetActor());
        if (!Zombie || Zombie == DirectHit || Zombie->Health <= 0) continue;
        const FVector Position = Zombie->GetActorLocation();
        const float Distance = FVector::Distance(Position, Center);
        if (Distance >= Radius) continue;
        if (GetWorld()->LineTraceTestByObjectType(Center, Position, FCollisionObjectQueryParams(ECC_WorldStatic))) continue;
        const float Damage = bIce ? 0 : 80 * (1 - Distance / Radius);
        Zombie->Stun(bIce, Damage);
    }

    const TCHAR* Sound = bIce ? TEXT("/Game/Sounds/Frost.Frost") : TEXT("/Game/Sounds/Impact.Impact");
    UGameplayStatics::PlaySoundAtLocation(this, LoadObject<USoundWave>(nullptr, Sound), Center, 0.65f);
    Core->SetVisibility(false);
    Ring->SetVisibility(true);
    Ring->SetRelativeScale3D(FVector(0.1));
    Ring->SetRelativeLocation(FVector(0, 0, 6 - Center.Z));
    Light->SetAttenuationRadius(Radius + 250);
}

void ASpell::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    Age += DeltaSeconds;
    if (!Glow) return;

    if (!bBurst)
    {
        Glow->SetScalarParameterValue(TEXT("Power"), 12 + 3 * FMath::Sin(Age * 30));
        Aura->SetScalarParameterValue(TEXT("Power"), 3.2f);
        for (int32 i = 0; i < Sparks.Num(); i++)
        {
            const float Angle = Age * 17 + i * 2.4f;
            const float Size = 0.13f - i * 0.007f;
            Sparks[i]->SetRelativeLocation(FVector(-10 * i, 16 * FMath::Sin(Angle), 16 * FMath::Cos(Angle)));
            Sparks[i]->SetRelativeScale3D(FVector(2 * Size, Size, Size));
        }
        return;
    }

    const float Fade = FMath::Max(0.f, 1 - Age / 0.68f);
    const float Range = Radius * (1 - Fade * Fade * Fade);
    Light->SetIntensity(172 * Fade * Fade);
    Ripple->SetScalarParameterValue(TEXT("Power"), 5 * Fade);
    Glow->SetScalarParameterValue(TEXT("Power"), 9 * Fade);
    Aura->SetScalarParameterValue(TEXT("Power"), 1.15f * Fade * Fade);
    Ring->SetRelativeScale3D(FVector(Range / 50));
    Ring->SetRelativeRotation(FRotator(0, Age * 45, 0));
    Shell->SetRelativeScale3D(FVector(Range / 50, Range / 50, Range / 160));
    for (int32 i = 0; i < Sparks.Num(); i++)
    {
        const float Angle = 2 * PI * i / Sparks.Num();
        const float Height = (90 + (i % 5) * 23) * FMath::Sin(PI * Fade) - Age * 120;
        Sparks[i]->SetRelativeLocation(FVector(Range * FMath::Cos(Angle), Range * FMath::Sin(Angle), Height));
        Sparks[i]->SetRelativeScale3D(FVector(0.075, 0.075, bIce ? 0.68 : 0.18) * Fade);
    }
}
