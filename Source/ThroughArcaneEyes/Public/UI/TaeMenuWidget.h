// Copyright © 2026 Helen Allien Poe. See LICENSE.

#pragma once

#include "CoreMinimal.h"
#include "UI/TaeActivatableWidget.h"
#include "TaeMenuWidget.generated.h"

class UCommonButtonBase;

// Base for full-screen menus. While active: game paused, menu input, free cursor.
// On deactivation hands input back to the game. Button logic lives in C++ subclasses;
// the WBP only lays out widgets whose names match the BindWidget properties.
UCLASS(Abstract)
class THROUGHARCANEEYES_API UTaeMenuWidget : public UTaeActivatableWidget
{
	GENERATED_BODY()

public:
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;

protected:
	virtual void NativeOnActivated() override;
	virtual void NativeOnDeactivated() override;

	void QuitGame();
};
