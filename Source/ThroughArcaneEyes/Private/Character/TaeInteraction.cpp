// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "Character/TaeInteraction.h"

ETaeInteraction FTaeInteraction::Choose(const bool bSaplingInRange, const bool bPlantableAnchorInRange)
{
	if (bSaplingInRange)
	{
		return ETaeInteraction::Collect;
	}
	return bPlantableAnchorInRange ? ETaeInteraction::Plant : ETaeInteraction::None;
}
