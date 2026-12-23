#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "ManorMode.generated.h"

class FManorSession;

UCLASS()
class AManorMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AManorMode();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
private:
    TSharedPtr<FManorSession> Session;
};

UCLASS()
class AManorHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
    FString Hint;
    bool bShowHelp = false;
};
