// Copyright © 2026 Helen Allien Poe. See LICENSE.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

class APlayerController;
class ATaeRootPath;
class UTaeArcanePalette;
class UTaeOverlaySettings;
class UTaeRevealSubsystem;

// Arcane Vision's "constellation": the root network drawn over the world as lines, with rings on
// anchors, nodes on saplings and edge arrows for the ones off screen. Pure paint — reads the reveal
// subsystem every frame and holds nothing but a weak controller, so it is null-safe by construction.
class THROUGHARCANEEYES_API STaeConnectionNetwork : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(STaeConnectionNetwork) {}
		SLATE_ARGUMENT(TWeakObjectPtr<APlayerController>, PlayerController)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
	// One world point seen from this frame's camera.
	struct FProjectedPoint
	{
		FVector2f Local = FVector2f::ZeroVector; // widget local space; valid only when bInFront
		FVector ViewDir = FVector::ZeroVector;   // camera space: X right, Y down, Z forward
		bool bInFront = false;
	};

	// This frame's camera, captured once and reused for every point.
	struct FFrameView
	{
		const APlayerController* Controller = nullptr;
		FVector Location = FVector::ZeroVector;
		FVector Forward = FVector::ForwardVector;
		FVector Right = FVector::RightVector;
		FVector Up = FVector::UpVector;
		FVector2D PixelToLocal = FVector2D::UnitVector;
		FVector2D LocalSize = FVector2D::ZeroVector;
	};

	// Everything a draw call needs that does not change within a frame.
	struct FPaintContext
	{
		const FGeometry& Geometry;
		FSlateWindowElementList& Elements;
		const UTaeOverlaySettings& Settings;
		int32 LayerId = 0;
		float BlendAlpha = 0.f;     // drives the fringe spread
		float Alpha = 0.f;          // final opacity multiplier: blend alpha times Settings.Opacity
		FLinearColor FringeRed = FLinearColor::Red;    // from the palette
		FLinearColor FringeBlue = FLinearColor::Blue;
	};

	static FProjectedPoint Project(const FFrameView& View, const FVector& World);

	static void PaintPaths(const FPaintContext& Ctx, const FFrameView& View, const UTaeArcanePalette& Palette, const UTaeRevealSubsystem& Reveal);
	static void PaintTargets(const FPaintContext& Ctx, const FFrameView& View, const UTaeArcanePalette& Palette, const UTaeRevealSubsystem& Reveal, float Pulse);

	// The three-pass chromatic look: red pass, blue pass, then the base on top.
	static void DrawLines(const FPaintContext& Ctx, const TArray<FVector2f>& Points, const TArray<FLinearColor>& Colors, float Thickness);
	static void DrawLines(const FPaintContext& Ctx, const TArray<FVector2f>& Points, const FLinearColor& Color, float Thickness);
	static void DrawRing(const FPaintContext& Ctx, const FVector2f& Center, float Radius, const FLinearColor& Color, float Thickness);
	static void DrawNode(const FPaintContext& Ctx, const FVector2f& Center, const FLinearColor& Color);
	static void DrawArrow(const FPaintContext& Ctx, const FVector2f& Tip, float Angle, const FLinearColor& Color);

	TWeakObjectPtr<APlayerController> PlayerController;
};
