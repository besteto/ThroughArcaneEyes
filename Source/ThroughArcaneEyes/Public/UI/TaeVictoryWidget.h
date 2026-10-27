// Copyright © 2026 Helen Allien Poe. See LICENSE.

#pragma once

#include "CoreMinimal.h"
#include "UI/TaeMenuWidget.h"
#include "TaeVictoryWidget.generated.h"

// Shown when the root network is restored. Restart reloads the current level.
UCLASS()
class THROUGHARCANEEYES_API UTaeVictoryWidget : public UTaeMenuWidget
{
	GENERATED_BODY()

protected:
	virtual FText GetTitle() const override;
	virtual void BuildButtons() override;

private:
	void Restart();
};
