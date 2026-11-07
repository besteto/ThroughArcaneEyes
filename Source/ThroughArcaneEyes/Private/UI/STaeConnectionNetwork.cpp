// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "UI/STaeConnectionNetwork.h"
#include "UI/TaeOverlayMath.h"
#include "Core/TaeArcanePalette.h"
#include "Core/TaeArcaneSubsystem.h"
#include "Core/TaeGameInstance.h"
#include "Character/TaeCharacter.h"
#include "World/TaeRevealSubsystem.h"
#include "World/TaeRootAnchor.h"
#include "World/TaeRootPath.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Rendering/DrawElements.h"

namespace TaeConstellation
{
	// Paths
	constexpr int32 SamplesPerSegment = 4;
	constexpr float PathThickness = 3.f;
	constexpr float RestoredThickness = 1.f;
	constexpr float RestoredOpacity = 0.25f;
	constexpr float UngrownOpacity = 0.35f;

	// Anchors: ring radius and opacity swing with the pulse
	constexpr float RingRadius = 10.f;
	constexpr float RingPulseGrow = 4.f;
	constexpr float RingThickness = 2.f;
	constexpr float RingOpacityMin = 0.55f;
	constexpr float NeedsSaplingOpacity = 0.3f; // unplanted anchor and no sapling in hand
	constexpr int32 RingSegments = 20;

	// Saplings
	constexpr float NodeRadius = 5.f;

	// Off-screen arrows
	constexpr float EdgeMargin = 32.f;
	constexpr float ArrowLength = 12.f;
	constexpr float ArrowHalfWidth = 9.f;
	constexpr float ArrowThickness = 2.5f;

	// Chromatic split: red and blue passes offset this far (times blend alpha) either side of the base
	constexpr float FringeOffset = 2.f;
	constexpr float FringeOpacity = 0.45f;
	const FLinearColor FringeRed(1.f, 0.15f, 0.2f);
	const FLinearColor FringeBlue(0.2f, 0.35f, 1.f);

	// Pulse quantised like M_SpectralEdge: Floor(Time * Steps) / Steps
	constexpr double PulseSteps = 4.0;
	constexpr double PulseHz = 0.5;

	FLinearColor WithOpacity(const FLinearColor& Color, const float Opacity)
	{
		return FLinearColor(Color.R, Color.G, Color.B, Color.A * Opacity);
	}

	FLinearColor Fringe(const FLinearColor& Tint, const FLinearColor& Source)
	{
		return FLinearColor(Tint.R, Tint.G, Tint.B, Source.A * FringeOpacity);
	}
}

void STaeConnectionNetwork::Construct(const FArguments& InArgs)
{
	PlayerController = InArgs._PlayerController;
	SetVisibility(EVisibility::HitTestInvisible);
	SetCanTick(false);
}

FVector2D STaeConnectionNetwork::ComputeDesiredSize(float) const
{
	// Fills whatever slot it is given; asks for nothing itself
	return FVector2D::ZeroVector;
}

int32 STaeConnectionNetwork::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect&,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle&, bool) const
{
	const APlayerController* PC = PlayerController.Get();
	const UWorld* World = PC ? PC->GetWorld() : nullptr;
	if (!World || !PC->PlayerCameraManager)
	{
		return LayerId;
	}

	const UTaeArcaneSubsystem* Arcane = World->GetSubsystem<UTaeArcaneSubsystem>();
	const float BlendAlpha = Arcane ? Arcane->GetArcaneBlendAlpha() : 0.f;
	if (BlendAlpha <= 0.f)
	{
		return LayerId;
	}

	const UTaeRevealSubsystem* Reveal = World->GetSubsystem<UTaeRevealSubsystem>();
	const UTaeGameInstance* GameInstance = World->GetGameInstance<UTaeGameInstance>();
	const UTaeArcanePalette* Palette = GameInstance ? GameInstance->GetArcanePalette() : nullptr;
	if (!Reveal || !Palette)
	{
		return LayerId;
	}

	int32 ViewportX = 0;
	int32 ViewportY = 0;
	PC->GetViewportSize(ViewportX, ViewportY);
	const FVector2D LocalSize(AllottedGeometry.GetLocalSize());
	if (ViewportX <= 0 || ViewportY <= 0 || LocalSize.X <= 0.0 || LocalSize.Y <= 0.0)
	{
		return LayerId;
	}

	// One camera read per frame. Camera space for the overlay maths is X right, Y down, Z forward.
	const FRotator CamRot = PC->PlayerCameraManager->GetCameraRotation();
	const FRotationMatrix CamMatrix(CamRot);
	FFrameView View;
	View.Controller = PC;
	View.Location = PC->PlayerCameraManager->GetCameraLocation();
	View.Forward = CamMatrix.GetUnitAxis(EAxis::X);
	View.Right = CamMatrix.GetUnitAxis(EAxis::Y);
	View.Up = CamMatrix.GetUnitAxis(EAxis::Z);
	View.LocalSize = LocalSize;
	View.PixelToLocal = LocalSize / FVector2D(ViewportX, ViewportY);

	const double SteppedTime = FMath::Floor(Args.GetCurrentTime() * TaeConstellation::PulseSteps) / TaeConstellation::PulseSteps;
	const float Pulse = 0.5f + 0.5f * static_cast<float>(FMath::Sin(UE_TWO_PI * TaeConstellation::PulseHz * SteppedTime));

	const FPaintContext Ctx{ AllottedGeometry, OutDrawElements, LayerId, BlendAlpha };
	PaintPaths(Ctx, View, *Palette, *Reveal);
	PaintTargets(Ctx, View, *Palette, *Reveal, Pulse);
	return LayerId;
}

STaeConnectionNetwork::FProjectedPoint STaeConnectionNetwork::Project(const FFrameView& View, const FVector& World)
{
	FProjectedPoint Out;
	const FVector D = World - View.Location;
	// Screen down is world-up negated; getting this sign wrong mirrors every edge arrow vertically
	Out.ViewDir = FVector(FVector::DotProduct(D, View.Right), -FVector::DotProduct(D, View.Up), FVector::DotProduct(D, View.Forward));

	FVector2D Pixel;
	if (Out.ViewDir.Z > 0.0 && View.Controller->ProjectWorldLocationToScreen(World, Pixel))
	{
		Out.Local = FVector2f(Pixel * View.PixelToLocal);
		Out.bInFront = true;
	}
	return Out;
}

void STaeConnectionNetwork::PaintPaths(const FPaintContext& Ctx, const FFrameView& View, const UTaeArcanePalette& Palette, const UTaeRevealSubsystem& Reveal)
{
	TArray<FVector> WorldPoints;
	TArray<FLinearColor> Colors;
	TArray<FVector2f> RunPoints;
	TArray<FLinearColor> RunColors;

	for (const TWeakObjectPtr<ATaeRootPath>& WeakPath : Reveal.GetPaths())
	{
		const ATaeRootPath* Path = WeakPath.Get();
		if (!Path)
		{
			continue;
		}

		Path->GetSplinePoints(WorldPoints, TaeConstellation::SamplesPerSegment);
		if (WorldPoints.Num() < 2)
		{
			continue;
		}

		const bool bRestored = Path->GetConnectionState() == ETaeConnectionState::Restored;
		const float Opacity = bRestored ? TaeConstellation::RestoredOpacity : 1.f;
		const float Thickness = bRestored ? TaeConstellation::RestoredThickness : TaeConstellation::PathThickness;
		FTaeOverlayMath::BuildPathColors(WorldPoints.Num(), Path->GetGrowthAlpha(),
			TaeConstellation::WithOpacity(Palette.GrowthFront, Opacity),
			TaeConstellation::WithOpacity(Palette.SpectralEdge, Opacity * TaeConstellation::UngrownOpacity),
			Colors);

		// A point behind the camera has no screen position, so it ends the current run
		RunPoints.Reset();
		RunColors.Reset();
		for (int32 i = 0; i < WorldPoints.Num(); ++i)
		{
			const FProjectedPoint P = Project(View, WorldPoints[i]);
			if (P.bInFront)
			{
				RunPoints.Add(P.Local);
				RunColors.Add(Colors[i]);
			}
			if (!P.bInFront || i == WorldPoints.Num() - 1)
			{
				if (RunPoints.Num() >= 2)
				{
					DrawLines(Ctx, RunPoints, RunColors, Thickness);
				}
				RunPoints.Reset();
				RunColors.Reset();
			}
		}
	}
}

void STaeConnectionNetwork::PaintTargets(const FPaintContext& Ctx, const FFrameView& View, const UTaeArcanePalette& Palette, const UTaeRevealSubsystem& Reveal, const float Pulse)
{
	const ATaeCharacter* Pawn = Cast<ATaeCharacter>(View.Controller->GetPawn());
	const bool bHasSapling = Pawn && Pawn->GetSaplings() > 0;

	TArray<TPair<AActor*, ETaeRevealKind>> Targets;
	Reveal.GetTargets(Targets);

	for (const TPair<AActor*, ETaeRevealKind>& Target : Targets)
	{
		FLinearColor Color;
		if (Target.Value == ETaeRevealKind::Anchor)
		{
			const ATaeRootAnchor* Anchor = Cast<ATaeRootAnchor>(Target.Key);
			const ATaeRootPath* Path = Anchor ? Anchor->GetPath() : nullptr;
			if (!Path || Path->GetConnectionState() == ETaeConnectionState::Restored)
			{
				continue;
			}
			const bool bNeedsSapling = !Path->IsPlanted() && !bHasSapling;
			Color = bNeedsSapling ? TaeConstellation::WithOpacity(Palette.SpectralEdge, TaeConstellation::NeedsSaplingOpacity) : Palette.SpectralEdge;
		}
		else
		{
			Color = Palette.GroveBloom;
		}

		const FProjectedPoint P = Project(View, Target.Key->GetActorLocation());
		const FTaeEdgeMarker Marker = FTaeOverlayMath::PlaceMarker(FVector2D(P.Local), P.ViewDir, View.LocalSize, TaeConstellation::EdgeMargin);
		const FVector2f Position(Marker.Position);

		if (Marker.bOffScreen)
		{
			DrawArrow(Ctx, Position, Marker.Angle, Color);
		}
		else if (Target.Value == ETaeRevealKind::Anchor)
		{
			const float Radius = TaeConstellation::RingRadius + TaeConstellation::RingPulseGrow * Pulse;
			const float Opacity = FMath::Lerp(TaeConstellation::RingOpacityMin, 1.f, Pulse);
			DrawRing(Ctx, Position, Radius, TaeConstellation::WithOpacity(Color, Opacity), TaeConstellation::RingThickness);
		}
		else
		{
			DrawNode(Ctx, Position, Color);
		}
	}
}

void STaeConnectionNetwork::DrawLines(const FPaintContext& Ctx, const TArray<FVector2f>& Points, const TArray<FLinearColor>& Colors, const float Thickness)
{
	const float Offset = TaeConstellation::FringeOffset * Ctx.BlendAlpha;

	TArray<FLinearColor> Pass;
	Pass.SetNumUninitialized(Colors.Num());

	for (int32 i = 0; i < Colors.Num(); ++i)
	{
		Pass[i] = TaeConstellation::Fringe(TaeConstellation::FringeRed, Colors[i]) * FLinearColor(1.f, 1.f, 1.f, Ctx.BlendAlpha);
	}
	FSlateDrawElement::MakeLines(Ctx.Elements, Ctx.LayerId, Ctx.Geometry.ToOffsetPaintGeometry(FVector2f(-Offset, 0.f)), Points, Pass, ESlateDrawEffect::None, FLinearColor::White, true, Thickness);

	for (int32 i = 0; i < Colors.Num(); ++i)
	{
		Pass[i] = TaeConstellation::Fringe(TaeConstellation::FringeBlue, Colors[i]) * FLinearColor(1.f, 1.f, 1.f, Ctx.BlendAlpha);
	}
	FSlateDrawElement::MakeLines(Ctx.Elements, Ctx.LayerId, Ctx.Geometry.ToOffsetPaintGeometry(FVector2f(Offset, 0.f)), Points, Pass, ESlateDrawEffect::None, FLinearColor::White, true, Thickness);

	for (int32 i = 0; i < Colors.Num(); ++i)
	{
		Pass[i] = Colors[i] * FLinearColor(1.f, 1.f, 1.f, Ctx.BlendAlpha);
	}
	FSlateDrawElement::MakeLines(Ctx.Elements, Ctx.LayerId, Ctx.Geometry.ToPaintGeometry(), Points, Pass, ESlateDrawEffect::None, FLinearColor::White, true, Thickness);
}

void STaeConnectionNetwork::DrawLines(const FPaintContext& Ctx, const TArray<FVector2f>& Points, const FLinearColor& Color, const float Thickness)
{
	TArray<FLinearColor> Colors;
	Colors.Init(Color, Points.Num());
	DrawLines(Ctx, Points, Colors, Thickness);
}

void STaeConnectionNetwork::DrawRing(const FPaintContext& Ctx, const FVector2f& Center, const float Radius, const FLinearColor& Color, const float Thickness)
{
	TArray<FVector2f> Points;
	Points.Reserve(TaeConstellation::RingSegments + 1);
	for (int32 i = 0; i <= TaeConstellation::RingSegments; ++i)
	{
		const float A = UE_TWO_PI * static_cast<float>(i) / static_cast<float>(TaeConstellation::RingSegments);
		Points.Add(Center + FVector2f(FMath::Cos(A), FMath::Sin(A)) * Radius);
	}
	DrawLines(Ctx, Points, Color, Thickness);
}

void STaeConnectionNetwork::DrawNode(const FPaintContext& Ctx, const FVector2f& Center, const FLinearColor& Color)
{
	// White brush tinted per draw, so one static brush serves every colour
	constexpr float Radius = TaeConstellation::NodeRadius;
	static const FSlateRoundedBoxBrush NodeBrush(FLinearColor::White, Radius);

	const float Offset = TaeConstellation::FringeOffset * Ctx.BlendAlpha;
	const FVector2f Size(Radius * 2.f, Radius * 2.f);
	const FVector2f TopLeft = Center - FVector2f(Radius, Radius);
	const FLinearColor Alpha(1.f, 1.f, 1.f, Ctx.BlendAlpha);

	auto Box = [&](const float DX, const FLinearColor& Tint)
	{
		FSlateDrawElement::MakeBox(Ctx.Elements, Ctx.LayerId,
			Ctx.Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(TopLeft + FVector2f(DX, 0.f))),
			&NodeBrush, ESlateDrawEffect::None, Tint * Alpha);
	};
	Box(-Offset, TaeConstellation::Fringe(TaeConstellation::FringeRed, Color));
	Box(Offset, TaeConstellation::Fringe(TaeConstellation::FringeBlue, Color));
	Box(0.f, Color);
}

void STaeConnectionNetwork::DrawArrow(const FPaintContext& Ctx, const FVector2f& Tip, const float Angle, const FLinearColor& Color)
{
	// Chevron whose point sits on the edge marker and faces the target
	const FVector2f Dir(FMath::Cos(Angle), FMath::Sin(Angle));
	const FVector2f Perp(-Dir.Y, Dir.X);
	const FVector2f Back = Tip - Dir * TaeConstellation::ArrowLength;

	const TArray<FVector2f> Points = {
		Back + Perp * TaeConstellation::ArrowHalfWidth,
		Tip,
		Back - Perp * TaeConstellation::ArrowHalfWidth,
	};
	DrawLines(Ctx, Points, Color, TaeConstellation::ArrowThickness);
}
