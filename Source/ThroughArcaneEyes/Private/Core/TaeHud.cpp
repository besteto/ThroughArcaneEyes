// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "Core/TaeHud.h"
#include "UI/TaeMainMenuWidget.h"
#include "UI/TaePauseMenuWidget.h"
#include "UI/TaeVictoryWidget.h"
#include "Blueprint/UserWidget.h"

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
