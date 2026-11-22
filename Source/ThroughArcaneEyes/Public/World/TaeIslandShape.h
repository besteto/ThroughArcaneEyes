// Copyright © 2026 Helen Allien Poe. See LICENSE.

#pragma once

#include "CoreMinimal.h"
#include "TaeIslandShape.generated.h"

// Everything that decides an island's shape. One seed drives all the randomness; the rest is tuning.
// Distances in cm, in the island's local space: origin at the centre of the plateau top, Z = 0 is base height.
USTRUCT(BlueprintType)
struct THROUGHARCANEEYES_API FTaeIslandParams
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Island")
	int32 Seed = 1;

	// Mean radius of the walkable top
	UPROPERTY(EditAnywhere, Category = "Island", meta = (ClampMin = "100"))
	float Radius = 1200.f;

	UPROPERTY(EditAnywhere, Category = "Island", meta = (ClampMin = "8"))
	int32 OutlinePoints = 48;

	// How far the coast wanders in and out, as a fraction of Radius
	UPROPERTY(EditAnywhere, Category = "Island", meta = (ClampMin = "0", ClampMax = "0.5"))
	float OutlineNoise = 0.18f;

	// Highest mound above base height
	UPROPERTY(EditAnywhere, Category = "Island", meta = (ClampMin = "0"))
	float MoundHeight = 60.f;

	// Flat ground at base height around each attached actor
	UPROPERTY(EditAnywhere, Category = "Island", meta = (ClampMin = "0"))
	float PadRadius = 250.f;

	// Land kept beyond each attached actor towards the coast
	UPROPERTY(EditAnywhere, Category = "Island", meta = (ClampMin = "0"))
	float OutlineMargin = 300.f;

	// Rounded drop where the top meets the coast
	UPROPERTY(EditAnywhere, Category = "Island", meta = (ClampMin = "0"))
	float RimDrop = 80.f;

	// Depth below base of the deepest underside tip
	UPROPERTY(EditAnywhere, Category = "Island", meta = (ClampMin = "100"))
	float UndersideDepth = 1400.f;

	UPROPERTY(EditAnywhere, Category = "Island", meta = (ClampMin = "1"))
	int32 RingCount = 5;

	UPROPERTY(EditAnywhere, Category = "Island", meta = (ClampMin = "0"))
	int32 TipCount = 4;

	// Perlin noise magnitude on the underside only
	UPROPERTY(EditAnywhere, Category = "Island", meta = (ClampMin = "0"))
	float UndersideNoise = 90.f;
};

THROUGHARCANEEYES_API uint32 GetTypeHash(const FTaeIslandParams& Params);

// Pure shape maths, no world needed
namespace TaeIslandShape
{
	// Coast radius per outline point, point i at angle i * 2π / OutlinePoints. The coast bulges out so every
	// Keep point (local XY of an attached actor) sits OutlineMargin inside it.
	THROUGHARCANEEYES_API TArray<float> MakeOutlineRadii(const FTaeIslandParams& Params, TConstArrayView<FVector2D> Keep);

	// Coast radius at any angle, linear between outline points
	THROUGHARCANEEYES_API float OutlineRadiusAt(TConstArrayView<float> Radii, float AngleRad);

	// Local Z of the walkable top at XY: base 0, plus low mounds, minus the rounded drop near the coast.
	// Exactly 0 within PadRadius of any Pad (local XY of an attached actor).
	THROUGHARCANEEYES_API float PlateauHeight(const FTaeIslandParams& Params, TConstArrayView<float> Radii, TConstArrayView<FVector2D> Pads, FVector2D XY);
}
