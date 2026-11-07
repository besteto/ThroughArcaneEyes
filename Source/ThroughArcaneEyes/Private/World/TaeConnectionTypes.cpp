// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "World/TaeConnectionTypes.h"

float FTaeGrowthStep::Advance(const float CurrentAlpha, const float DeltaAlpha)
{
	return FMath::Clamp(CurrentAlpha + DeltaAlpha, 0.f, 1.f);
}

ETaeConnectionState FTaeGrowthStep::StateFor(const float Alpha)
{
	if (Alpha >= 1.f)
	{
		return ETaeConnectionState::Restored;
	}
	if (Alpha > 0.f)
	{
		return ETaeConnectionState::Growing;
	}
	return ETaeConnectionState::Broken;
}

bool FTaePlantingRules::CanPlant(const ETaeConnectionState State, const bool bPlanted, const int32 Saplings)
{
	return State == ETaeConnectionState::Broken && !bPlanted && Saplings > 0;
}

bool FTaePlantingRules::CanGrow(const ETaeConnectionState State, const bool bPlanted)
{
	return State != ETaeConnectionState::Restored && (bPlanted || State == ETaeConnectionState::Growing);
}
