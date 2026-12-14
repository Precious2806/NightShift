#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "NightHUD.generated.h"

UCLASS()
class NIGHTSHIFT_API ANightHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;

private:
    void Text(const FString& Label, float X, float Y, float Size, FLinearColor Color);
    void SpellBar(const FString& Label, float X, float Y, float TimeLeft, float Duration, FLinearColor Color);
    float Scale = 1;
};
