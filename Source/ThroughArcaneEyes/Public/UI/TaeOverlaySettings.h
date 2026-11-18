// Copyright © 2026 Helen Allien Poe. See LICENSE.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "TaeOverlaySettings.generated.h"

// Look of the Arcane Vision constellation (STaeConnectionNetwork). Lives in Project Settings > Game >
// Arcane Overlay and is read every paint, so it tunes live in PIE without a rebuild. Sizes are Slate
// units (pixels at DPI scale 1).
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Arcane Overlay"))
class THROUGHARCANEEYES_API UTaeOverlaySettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	// Multiplies every element's opacity on top of the Arcane blend
	UPROPERTY(Config, EditAnywhere, Category = "Overall", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Opacity = 1.f;

	// Red and blue passes are offset this far (times blend alpha) either side of the base
	UPROPERTY(Config, EditAnywhere, Category = "Overall", meta = (ClampMin = "0.0"))
	float FringeOffset = 3.f;

	UPROPERTY(Config, EditAnywhere, Category = "Overall", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FringeOpacity = 0.45f;

	UPROPERTY(Config, EditAnywhere, Category = "Paths", meta = (ClampMin = "0.5"))
	float PathThickness = 6.f;

	UPROPERTY(Config, EditAnywhere, Category = "Paths", meta = (ClampMin = "0.5"))
	float RestoredThickness = 2.5f;

	UPROPERTY(Config, EditAnywhere, Category = "Paths", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float RestoredOpacity = 0.35f;

	// The not-yet-grown part of a path, relative to the grown part
	UPROPERTY(Config, EditAnywhere, Category = "Paths", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float UngrownOpacity = 0.5f;

	UPROPERTY(Config, EditAnywhere, Category = "Anchors", meta = (ClampMin = "1.0"))
	float RingRadius = 14.f;

	// Extra radius at the top of the pulse
	UPROPERTY(Config, EditAnywhere, Category = "Anchors", meta = (ClampMin = "0.0"))
	float RingPulseGrow = 5.f;

	UPROPERTY(Config, EditAnywhere, Category = "Anchors", meta = (ClampMin = "0.5"))
	float RingThickness = 3.5f;

	UPROPERTY(Config, EditAnywhere, Category = "Anchors", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float RingOpacityMin = 0.6f;

	// Unplanted anchor while the player holds no sapling
	UPROPERTY(Config, EditAnywhere, Category = "Anchors", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float NeedsSaplingOpacity = 0.35f;

	UPROPERTY(Config, EditAnywhere, Category = "Saplings", meta = (ClampMin = "1.0"))
	float NodeRadius = 7.f;

	// Distance from the screen edge to an off-screen arrow's tip
	UPROPERTY(Config, EditAnywhere, Category = "Arrows", meta = (ClampMin = "0.0"))
	float EdgeMargin = 48.f;

	UPROPERTY(Config, EditAnywhere, Category = "Arrows", meta = (ClampMin = "1.0"))
	float ArrowLength = 26.f;

	UPROPERTY(Config, EditAnywhere, Category = "Arrows", meta = (ClampMin = "1.0"))
	float ArrowHalfWidth = 18.f;

	UPROPERTY(Config, EditAnywhere, Category = "Arrows", meta = (ClampMin = "0.5"))
	float ArrowThickness = 5.f;
};
