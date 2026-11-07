// Copyright © 2026 Helen Allien Poe. See LICENSE.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "TaeHud.generated.h"

class UTaeMainMenuWidget;
class UTaePauseMenuWidget;
class UTaeVictoryWidget;
class UUserWidget;
class ULocalPlayer;
class STaeConnectionNetwork;

UCLASS()
class THROUGHARCANEEYES_API ATaeHud : public AHUD
{
	GENERATED_BODY()

public:
	ATaeHud();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(BlueprintCallable, Category = "UI")
	void TogglePauseMenu();

	UFUNCTION(BlueprintCallable, Category = "UI")
	void ShowVictoryScreen();

	UFUNCTION(BlueprintCallable, Category = "UI")
	void ShowMainMenu();

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	// Menus default to their code-built C++ classes; only HudWidgetClass needs assigning in BP_TaeHud
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UTaeMainMenuWidget> MainMenuClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> HudWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UTaePauseMenuWidget> PauseMenuClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UTaeVictoryWidget> VictoryScreenClass;

private:
	UPROPERTY()
	TObjectPtr<UTaeMainMenuWidget> MainMenu;

	UPROPERTY()
	TObjectPtr<UUserWidget> HudWidget;

	UPROPERTY()
	TObjectPtr<UTaePauseMenuWidget> PauseMenu;

	UPROPERTY()
	TObjectPtr<UTaeVictoryWidget> VictoryScreen;

	void AddConnectionNetwork();
	void RemoveConnectionNetwork();

	// Arcane Vision overlay — a raw Slate widget in the player's screen layer, under every UMG widget
	TSharedPtr<STaeConnectionNetwork> ConnectionNetwork;
	TWeakObjectPtr<ULocalPlayer> ConnectionNetworkPlayer;
};
