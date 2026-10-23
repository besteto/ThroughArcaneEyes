// Copyright © 2026 Helen Allien Poe. See LICENSE.

#pragma once

#include "CoreMinimal.h"
#include "UI/TaeMenuWidget.h"
#include "TaeVictoryWidget.generated.h"

// Shown when the root network is restored. Restart reloads the current level.
UCLASS(Abstract)
class THROUGHARCANEEYES_API UTaeVictoryWidget : public UTaeMenuWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual UWidget* NativeGetDesiredFocusTarget() const override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonButtonBase> RestartButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonButtonBase> QuitButton;

private:
	void Restart();
};
