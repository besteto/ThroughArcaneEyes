// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "UI/TaePauseMenuWidget.h"
#include "UI/TaeButton.h"

#define LOCTEXT_NAMESPACE "TaePauseMenu"

UTaePauseMenuWidget::UTaePauseMenuWidget()
{
	bIsBackHandler = true;
}

FText UTaePauseMenuWidget::GetTitle() const
{
	return LOCTEXT("Title", "Paused");
}

void UTaePauseMenuWidget::BuildButtons()
{
	AddButton(LOCTEXT("Resume", "Resume"))->OnClicked().AddUObject(this, &ThisClass::DeactivateWidget);
	AddButton(LOCTEXT("Quit", "Quit"))->OnClicked().AddUObject(this, &ThisClass::QuitGame);
}

#undef LOCTEXT_NAMESPACE
