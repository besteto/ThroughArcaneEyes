// Copyright © 2026 Helen Allien Poe. See LICENSE.

#pragma once

#include "CoreMinimal.h"
#include "UI/TaeMenuWidget.h"
#include "TaeMainMenuWidget.generated.h"

// Title menu shown at startup. Play dismisses it into the game.
UCLASS()
class THROUGHARCANEEYES_API UTaeMainMenuWidget : public UTaeMenuWidget
{
	GENERATED_BODY()

protected:
	virtual FText GetTitle() const override;
	virtual void BuildButtons() override;
};
