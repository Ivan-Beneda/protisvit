#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "OpticGame.generated.h"

class UCameraComponent;
struct FProtisvit;

UCLASS()
class PROTISVIT_API AOpticGameMode final : public AGameModeBase
{
    GENERATED_BODY()
public:
    AOpticGameMode();
};

UCLASS()
class PROTISVIT_API APhotographer final : public APawn
{
    GENERATED_BODY()
public:
    APhotographer();
    UPROPERTY(Transient) TObjectPtr<UCameraComponent> Finder;
    UPROPERTY(Transient) TArray<TObjectPtr<UObject>> Collection;
};

UCLASS()
class PROTISVIT_API AOpticController final : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual bool InputKey(const FInputKeyEventArgs& Event) override;
    virtual void PlayerTick(float Delta) override;
    FProtisvit* Session=nullptr;
};

UCLASS()
class PROTISVIT_API AOpticHUD final : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
