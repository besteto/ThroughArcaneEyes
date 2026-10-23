// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "UI/TaePauseMenuWidget.h"
#include "CommonButtonBase.h"

UTaePauseMenuWidget::UTaePauseMenuWidget()
{
	bIsBackHandler = true;
}

void UTaePauseMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	// BindWidget fails the WBP compile when a name is missing, but a stale WBP can still load
	if (ResumeButton)
	{
		ResumeButton->OnClicked().AddUObject(this, &ThisClass::DeactivateWidget);
	}
	if (QuitButton)
	{
		QuitButton->OnClicked().AddUObject(this, &ThisClass::QuitGame);
	}
}

UWidget* UTaePauseMenuWidget::NativeGetDesiredFocusTarget() const
{
	return ResumeButton;
}
