// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "UI/TaeMainMenuWidget.h"
#include "CommonButtonBase.h"

void UTaeMainMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	// BindWidget fails the WBP compile when a name is missing, but a stale WBP can still load
	if (PlayButton)
	{
		PlayButton->OnClicked().AddUObject(this, &ThisClass::DeactivateWidget);
	}
	if (QuitButton)
	{
		QuitButton->OnClicked().AddUObject(this, &ThisClass::QuitGame);
	}
}

UWidget* UTaeMainMenuWidget::NativeGetDesiredFocusTarget() const
{
	return PlayButton;
}
