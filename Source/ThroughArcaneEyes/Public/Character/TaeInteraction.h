// Copyright © 2026 Helen Allien Poe. See LICENSE.

#pragma once

#include "CoreMinimal.h"
#include "TaeInteraction.generated.h"

// What one Interact press does.
UENUM()
enum class ETaeInteraction : uint8
{
	None,
	Collect,
	Plant,
};

// Pure interact rules, free of actor/world dependencies so they can be tested directly.
struct THROUGHARCANEEYES_API FTaeInteraction
{
	// A sapling in range always wins over planting.
	static ETaeInteraction Choose(bool bSaplingInRange, bool bPlantableAnchorInRange);
};
