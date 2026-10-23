// Copyright © 2026 Helen Allien Poe. See LICENSE.

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "TaeActivatableWidget.generated.h"

// Base class for all Tae activatable widgets.
// Automatically collapses on deactivation and restores visibility on activation.
// Menus derive from UTaeMenuWidget; WBP_HUD-style overlays can use this directly.
UCLASS()
class THROUGHARCANEEYES_API UTaeActivatableWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnActivated() override;
	virtual void NativeOnDeactivated() override;
};
