// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "UI/TaeVictoryWidget.h"
#include "CommonButtonBase.h"
#include "Kismet/GameplayStatics.h"

void UTaeVictoryWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	// BindWidget fails the WBP compile when a name is missing, but a stale WBP can still load
	if (RestartButton)
	{
		RestartButton->OnClicked().AddUObject(this, &ThisClass::Restart);
	}
	if (QuitButton)
	{
		QuitButton->OnClicked().AddUObject(this, &ThisClass::QuitGame);
	}
}

UWidget* UTaeVictoryWidget::NativeGetDesiredFocusTarget() const
{
	return RestartButton;
}

void UTaeVictoryWidget::Restart()
{
	UGameplayStatics::OpenLevel(this, FName(UGameplayStatics::GetCurrentLevelName(this)));
}
