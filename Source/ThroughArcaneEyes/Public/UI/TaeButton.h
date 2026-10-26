// Copyright © 2026 Helen Allien Poe. See LICENSE.

#pragma once

#include "CoreMinimal.h"
#include "CommonButtonBase.h"
#include "TaeButton.generated.h"

class UTextBlock;

// Default look for every Tae button, defined in code so no style asset is needed.
UCLASS()
class THROUGHARCANEEYES_API UTaeButtonStyle : public UCommonButtonStyle
{
	GENERATED_BODY()

public:
	UTaeButtonStyle();
};

// Text button built entirely in C++ — no WBP. Create through a parent's WidgetTree, then SetLabel.
UCLASS()
class THROUGHARCANEEYES_API UTaeButton : public UCommonButtonBase
{
	GENERATED_BODY()

public:
	UTaeButton();

	virtual bool Initialize() override;

	void SetLabel(const FText& InLabel);

private:
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Label;
};
