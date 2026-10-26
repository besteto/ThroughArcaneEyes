// Copyright © 2026 Helen Allien Poe. See LICENSE.

#pragma once

#include "CoreMinimal.h"
#include "UI/TaeMenuWidget.h"
#include "TaePauseMenuWidget.generated.h"

// In-game pause menu. Resume (or the CommonUI back action) closes it.
UCLASS()
class THROUGHARCANEEYES_API UTaePauseMenuWidget : public UTaeMenuWidget
{
	GENERATED_BODY()

public:
	UTaePauseMenuWidget();

protected:
	virtual FText GetTitle() const override;
	virtual void BuildButtons() override;
};
