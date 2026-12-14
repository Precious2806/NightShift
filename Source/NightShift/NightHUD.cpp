#include "NightHUD.h"
#include "Mage.h"
#include "Zombie.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"

void ANightHUD::Text(const FString& Label, float X, float Y, float Size, FLinearColor Color)
{
    UFont* Font = GEngine->GetLargeFont();
    float Width, Height;
    const float TextScale = Size * Scale * 1.65f;
    GetTextSize(Label, Width, Height, Font, TextScale);
    DrawText(Label, Color, X - Width / 2, Y - Height / 2, Font, TextScale);
}

void ANightHUD::SpellBar(const FString& Label, float X, float Y, float TimeLeft, float Duration, FLinearColor Color)
{
    const float Width = 190 * Scale;
    DrawRect(FLinearColor(0.005f, 0.01f, 0.022f, 0.85f), X - Width / 2, Y - 21 * Scale, Width, 42 * Scale);
    DrawRect(Color, X - Width / 2, Y + 18 * Scale, Width * (1 - TimeLeft / Duration), 3 * Scale);
    FString Caption = Label;
    if (TimeLeft > 0)
    {
        Caption += FString::Printf(TEXT("  %.1f"), TimeLeft);
        Color = FLinearColor(0.62f, 0.68f, 0.74f);
    }
    Text(Caption, X, Y, 0.75f, Color);
}

void ANightHUD::DrawHUD()
{
    Super::DrawHUD();
    AMage* Mage = Cast<AMage>(GetOwningPawn());
    if (!Mage || !Canvas) return;

    const float W = Canvas->SizeX;
    const float H = Canvas->SizeY;
    Scale = FMath::Clamp(FMath::Min(W / 1280, H / 720), 0.54f, 2.5f);
    const float S = Scale;
    const FLinearColor Gold(1, 0.56f, 0.19f);
    const FLinearColor Ice(0.25f, 0.8f, 1);
    const FLinearColor White(0.94f, 0.95f, 1);
    const FLinearColor Dark(0.005f, 0.01f, 0.022f, 0.82f);
    const int32 Seconds = FMath::FloorToInt(Mage->SurvivalTime);
    const FString Time = FString::Printf(TEXT("%02d:%02d"), Seconds / 60, Seconds % 60);
    const FString Count = FString::Printf(TEXT("Убито   %d"), Mage->Kills);

    if (Mage->HitFlash > 0)
    {
        DrawRect(FLinearColor(0.7f, 0.025f, 0.01f, Mage->HitFlash * 0.54f), 0, 0, W, H);
    }

    if (Mage->Health <= 0)
    {
        if (Mage->DeadTime < AMage::DeathDuration) return;
        DrawRect(FLinearColor(0.004f, 0.008f, 0.02f, 0.78f), 0, 0, W, H);
        Text(TEXT("Ночь окончена"), W / 2, H / 2 - 74 * S, 1.94f, Gold);
        Text(Count + TEXT("     /     Время   ") + Time, W / 2, H / 2 - 6 * S, 1.02f, White);
        Text(TEXT("R    Начать заново"), W / 2, H / 2 + 77 * S, 0.84f, Ice);
        return;
    }

    for (TActorIterator<AZombie> It(GetWorld()); It; ++It)
    {
        if (It->Health <= 0 || It->Health >= 100) continue;
        const FVector Point = Project(It->GetActorLocation() + FVector(0, 0, 118));
        if (Point.Z <= 0 || !PlayerOwner->LineOfSightTo(*It)) continue;
        DrawRect(Dark, Point.X - 25 * S, Point.Y, 50 * S, 6 * S);
        DrawRect(Gold, Point.X - 24 * S, Point.Y + S, 48 * S * It->Health / 100, 4 * S);
    }

    DrawRect(Dark, 24 * S, 24 * S, 251 * S, 50 * S);
    Text(FString::FromInt(Mage->Health), 56 * S, 49 * S, 0.92f, White);
    for (int32 i = 0; i < 5; i++)
    {
        const FLinearColor Tint = i * 20 < Mage->Health ? FLinearColor(0.96f, 0.19f, 0.115f) : FLinearColor(0.12f, 0.06f, 0.08f);
        DrawRect(Tint, (89 + i * 35) * S, 42 * S, 31 * S, 14 * S);
    }

    DrawRect(Dark, W - 269 * S, 24 * S, 245 * S, 50 * S);
    Text(Count, W - 207 * S, 49 * S, 0.82f, Gold);
    DrawRect(FLinearColor(0.24f, 0.32f, 0.4f), W - 146 * S, 38 * S, S, 22 * S);
    Text(Time, W - 86 * S, 49 * S, 0.95f, White);

    SpellBar(TEXT("ЛКМ   Огонь"), W / 2 - 101 * S, H - 51 * S, Mage->FireDelay, AMage::FireCooldown, Gold);
    SpellBar(TEXT("ПКМ   Лёд"), W / 2 + 101 * S, H - 51 * S, Mage->FrostDelay, AMage::FrostCooldown, Ice);

    const float X = W / 2;
    const float Y = H / 2;
    DrawRect(White, X - S, Y - S, S * 2, S * 2);
    for (int32 i = 0; i < 4; i++)
    {
        const float Angle = i * PI / 2 + (Mage->KillFlash > 0 ? PI / 4 : 0);
        const float DX = FMath::Cos(Angle) * S;
        const float DY = FMath::Sin(Angle) * S;
        DrawLine(X + DX * 6, Y + DY * 6, X + DX * 13, Y + DY * 13, Dark, S * 4);
        DrawLine(X + DX * 6, Y + DY * 6, X + DX * 13, Y + DY * 13, Mage->KillFlash > 0 ? Gold : White, S * 2);
    }
}
