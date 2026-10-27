// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "UI/TaeMainMenuWidget.h"
#include "UI/TaeButton.h"

#define LOCTEXT_NAMESPACE "TaeMainMenu"

FText UTaeMainMenuWidget::GetTitle() const
{
	return LOCTEXT("Title", "Through Arcane Eyes");
}

void UTaeMainMenuWidget::BuildButtons()
{
	AddButton(LOCTEXT("Play", "Play"))->OnClicked().AddUObject(this, &ThisClass::DeactivateWidget);
	AddButton(LOCTEXT("Quit", "Quit"))->OnClicked().AddUObject(this, &ThisClass::QuitGame);
}

#undef LOCTEXT_NAMESPACE
