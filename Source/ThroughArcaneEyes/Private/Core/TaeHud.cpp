// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "Core/TaeHud.h"
#include "UI/TaeMainMenuWidget.h"
#include "UI/TaePauseMenuWidget.h"
#include "UI/TaeVictoryWidget.h"
#include "Blueprint/UserWidget.h"
#include "UI/STaeConnectionNetwork.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

ATaeHud::ATaeHud()
{
	MainMenuClass = UTaeMainMenuWidget::StaticClass();
	PauseMenuClass = UTaePauseMenuWidget::StaticClass();
	VictoryScreenClass = UTaeVictoryWidget::StaticClass();
}

void ATaeHud::BeginPlay()
{
	Super::BeginPlay();

	if (MainMenuClass)
	{
		MainMenu = CreateWidget<UTaeMainMenuWidget>(GetOwningPlayerController(), MainMenuClass);
		if (MainMenu)
		{
			MainMenu->AddToPlayerScreen(1);
			MainMenu->ActivateWidget();
		}
	}

	if (HudWidgetClass)
	{
		HudWidget = CreateWidget<UUserWidget>(GetOwningPlayerController(), HudWidgetClass);
		if (HudWidget)
		{
			HudWidget->AddToPlayerScreen(0);
		}
	}

	AddConnectionNetwork();
}

void ATaeHud::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	RemoveConnectionNetwork();
	Super::EndPlay(EndPlayReason);
}

// Below WBP_HUD (0), the main menu (1) and the pause/victory screens (2). It goes into the same
// player layer as those (AddToPlayerScreen) rather than AddViewportWidgetContent: the viewport
// overlay sits above the whole player layer, so no ZOrder there could keep menus on top.
static constexpr int32 ConnectionNetworkZOrder = -1;

void ATaeHud::AddConnectionNetwork()
{
	APlayerController* PC = GetOwningPlayerController();
	ULocalPlayer* LocalPlayer = PC && PC->IsLocalController() ? PC->GetLocalPlayer() : nullptr;
	// The world's own viewport, not GEngine->GameViewport, so each PIE client gets its own overlay
	UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (!LocalPlayer || !Viewport)
	{
		return;
	}

	ConnectionNetwork = SNew(STaeConnectionNetwork).PlayerController(PC);
	ConnectionNetworkPlayer = LocalPlayer;
	Viewport->AddViewportWidgetForPlayer(LocalPlayer, ConnectionNetwork.ToSharedRef(), ConnectionNetworkZOrder);
}

void ATaeHud::RemoveConnectionNetwork()
{
	if (!ConnectionNetwork.IsValid())
	{
		return;
	}

	ULocalPlayer* LocalPlayer = ConnectionNetworkPlayer.Get();
	UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (LocalPlayer && Viewport)
	{
		Viewport->RemoveViewportWidgetForPlayer(LocalPlayer, ConnectionNetwork.ToSharedRef());
	}
	ConnectionNetwork.Reset();
	ConnectionNetworkPlayer.Reset();
}


void ATaeHud::ShowMainMenu()
{
	if (VictoryScreen) VictoryScreen->DeactivateWidget();
	if (PauseMenu) PauseMenu->DeactivateWidget();
	if (MainMenu) MainMenu->ActivateWidget();
}

void ATaeHud::TogglePauseMenu()
{
	if (!PauseMenuClass) return;

	if (!PauseMenu)
	{
		PauseMenu = CreateWidget<UTaePauseMenuWidget>(GetOwningPlayerController(), PauseMenuClass);
		PauseMenu->AddToPlayerScreen(2);
	}

	if (PauseMenu->IsActivated())
	{
		PauseMenu->DeactivateWidget();
	}
	else
	{
		PauseMenu->ActivateWidget();
	}
}

void ATaeHud::ShowVictoryScreen()
{
	if (!VictoryScreenClass) return;

	if (!VictoryScreen)
	{
		VictoryScreen = CreateWidget<UTaeVictoryWidget>(GetOwningPlayerController(), VictoryScreenClass);
		VictoryScreen->AddToPlayerScreen(2);
	}

	if (!VictoryScreen->IsActivated())
	{
		VictoryScreen->ActivateWidget();
	}
}

#if WITH_EDITOR
EDataValidationResult ATaeHud::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);

	if (!MainMenuClass)
	{
		Context.AddError(NSLOCTEXT("TaeValidation", "NoMainMenuClass", "TaeHud: MainMenuClass is not assigned."));
		Result = EDataValidationResult::Invalid;
	}
	if (!HudWidgetClass)
	{
		Context.AddError(NSLOCTEXT("TaeValidation", "NoHudWidgetClass", "TaeHud: HudWidgetClass is not assigned."));
		Result = EDataValidationResult::Invalid;
	}
	if (!PauseMenuClass)
	{
		Context.AddError(NSLOCTEXT("TaeValidation", "NoPauseMenuClass", "TaeHud: PauseMenuClass is not assigned."));
		Result = EDataValidationResult::Invalid;
	}
	if (!VictoryScreenClass)
	{
		Context.AddError(NSLOCTEXT("TaeValidation", "NoVictoryScreenClass", "TaeHud: VictoryScreenClass is not assigned."));
		Result = EDataValidationResult::Invalid;
	}
	return Result;
}
#endif
