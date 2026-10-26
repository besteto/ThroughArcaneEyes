// Copyright © 2026 Helen Allien Poe. See LICENSE.

#pragma once

#include "CoreMinimal.h"
#include "UI/TaeActivatableWidget.h"
#include "TaeMenuWidget.generated.h"

class UTaeButton;
class UVerticalBox;

// Base for full-screen menus, laid out entirely in C++ — no WBP. While active: game paused,
// menu input, free cursor. On deactivation hands input back to the game.
// Subclasses supply a title and add their buttons in BuildButtons().
UCLASS(Abstract)
class THROUGHARCANEEYES_API UTaeMenuWidget : public UTaeActivatableWidget
{
	GENERATED_BODY()

public:
	virtual bool Initialize() override;
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;

protected:
	virtual void NativeOnActivated() override;
	virtual void NativeOnDeactivated() override;
	virtual UWidget* NativeGetDesiredFocusTarget() const override;

	virtual FText GetTitle() const PURE_VIRTUAL(UTaeMenuWidget::GetTitle, return FText::GetEmpty(););
	virtual void BuildButtons() PURE_VIRTUAL(UTaeMenuWidget::BuildButtons, );

	// Appends a button to the menu column; the first one added gets initial focus
	UTaeButton* AddButton(const FText& InLabel);

	void QuitGame();

private:
	void BuildLayout();

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> Column;

	UPROPERTY(Transient)
	TObjectPtr<UTaeButton> FirstButton;
};
