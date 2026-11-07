// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "UI/TaeOverlayMath.h"

FTaeEdgeMarker FTaeOverlayMath::PlaceMarker(const FVector2D& ScreenPos, const FVector& ViewDir, const FVector2D& ViewSize, const float Margin)
{
	FTaeEdgeMarker Marker;
	const FVector2D Center = ViewSize * 0.5;

	// Degenerate viewport: nothing sensible to clamp to
	if (ViewSize.X <= 0.0 || ViewSize.Y <= 0.0)
	{
		Marker.Position = Center;
		Marker.bOffScreen = true;
		return Marker;
	}

	// Inset half-extents, never negative so an oversized margin collapses to the centre
	const double HalfW = FMath::Max(0.0, Center.X - Margin);
	const double HalfH = FMath::Max(0.0, Center.Y - Margin);

	if (ViewDir.Z > 0.0
		&& ScreenPos.X >= Center.X - HalfW && ScreenPos.X <= Center.X + HalfW
		&& ScreenPos.Y >= Center.Y - HalfH && ScreenPos.Y <= Center.Y + HalfH)
	{
		Marker.Position = ScreenPos;
		return Marker;
	}

	FVector2D Dir(ViewDir.X, ViewDir.Y);
	if (Dir.SizeSquared() < UE_SMALL_NUMBER)
	{
		Dir = FVector2D(0.0, 1.0); // straight behind (or dead ahead but off-rect) points down
	}
	else
	{
		Dir.Normalize();
	}

	// Scale the direction until it touches the inset rect
	const double ScaleX = FMath::Abs(Dir.X) > UE_SMALL_NUMBER ? HalfW / FMath::Abs(Dir.X) : TNumericLimits<double>::Max();
	const double ScaleY = FMath::Abs(Dir.Y) > UE_SMALL_NUMBER ? HalfH / FMath::Abs(Dir.Y) : TNumericLimits<double>::Max();
	const double Scale = FMath::Min(ScaleX, ScaleY);

	Marker.Position = Center + Dir * Scale;
	Marker.Angle = static_cast<float>(FMath::Atan2(Dir.Y, Dir.X));
	Marker.bOffScreen = true;
	return Marker;
}

void FTaeOverlayMath::BuildPathColors(const int32 NumPoints, const float GrowthAlpha, const FLinearColor& Grown, const FLinearColor& Ungrown, TArray<FLinearColor>& Out)
{
	Out.Reset();
	if (NumPoints <= 0)
	{
		return;
	}

	Out.Reserve(NumPoints);
	for (int32 i = 0; i < NumPoints; ++i)
	{
		const float T = NumPoints > 1 ? static_cast<float>(i) / static_cast<float>(NumPoints - 1) : 0.f;
		Out.Add(T <= GrowthAlpha ? Grown : Ungrown);
	}
}
