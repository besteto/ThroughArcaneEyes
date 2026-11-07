// Copyright © 2026 Helen Allien Poe. See LICENSE.

#pragma once

#include "CoreMinimal.h"

/** Where an arcane-overlay marker should be drawn, and which way it points when clamped to the screen edge. */
struct THROUGHARCANEEYES_API FTaeEdgeMarker
{
	FVector2D Position = FVector2D::ZeroVector;
	/** Radians, atan2(Y, X) of the direction from the screen centre; 0 when on-screen. */
	float Angle = 0.f;
	bool bOffScreen = false;
};

/** Pure maths for the Slate arcane overlay: edge-arrow placement and per-point path colours. */
struct THROUGHARCANEEYES_API FTaeOverlayMath
{
	/**
	 * ViewDir: direction to the target in camera space - X right, Y down, Z forward.
	 * ScreenPos is trusted only when ViewDir.Z > 0; otherwise the direction comes from ViewDir.
	 */
	static FTaeEdgeMarker PlaceMarker(const FVector2D& ScreenPos, const FVector& ViewDir, const FVector2D& ViewSize, float Margin);

	/** One colour per spline point: points at t = i/(N-1) <= GrowthAlpha get Grown, the rest Ungrown. */
	static void BuildPathColors(int32 NumPoints, float GrowthAlpha, const FLinearColor& Grown, const FLinearColor& Ungrown, TArray<FLinearColor>& Out);
};
