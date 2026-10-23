// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "UI/TaeMenuWidget.h"
#include "Input/CommonUIActionRouterBase.h"
#include "Kismet/KismetSystemLibrary.h"

TOptional<FUIInputConfig> UTaeMenuWidget::GetDesiredInputConfig() const
{
	return FUIInputConfig(ECommonInputMode::Menu, EMouseCaptureMode::NoCapture);
}

void UTaeMenuWidget::NativeOnActivated()
{
	Super::NativeOnActivated();
	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->SetPause(true);
	}
}

void UTaeMenuWidget::NativeOnDeactivated()
{
	Super::NativeOnDeactivated();
	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->SetPause(false);
	}

	// CommonUI keeps the last config when no activatable is left, so restore game input explicitly
	if (UCommonUIActionRouterBase* Router = UCommonUIActionRouterBase::Get(*this))
	{
		Router->SetActiveUIInputConfig(FUIInputConfig(ECommonInputMode::Game, EMouseCaptureMode::CapturePermanently), this);
	}
}

void UTaeMenuWidget::QuitGame()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}
