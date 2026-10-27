// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "UI/TaeVictoryWidget.h"
#include "UI/TaeButton.h"
#include "Kismet/GameplayStatics.h"

#define LOCTEXT_NAMESPACE "TaeVictory"

FText UTaeVictoryWidget::GetTitle() const
{
	return LOCTEXT("Title", "The Land Is Restored");
}

void UTaeVictoryWidget::BuildButtons()
{
	AddButton(LOCTEXT("Restart", "Restart"))->OnClicked().AddUObject(this, &ThisClass::Restart);
	AddButton(LOCTEXT("Quit", "Quit"))->OnClicked().AddUObject(this, &ThisClass::QuitGame);
}

void UTaeVictoryWidget::Restart()
{
	UGameplayStatics::OpenLevel(this, FName(UGameplayStatics::GetCurrentLevelName(this)));
}

#undef LOCTEXT_NAMESPACE
