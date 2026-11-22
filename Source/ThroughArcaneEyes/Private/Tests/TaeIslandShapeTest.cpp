// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "Misc/AutomationTest.h"
#include "World/TaeIslandShape.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	float AngleOf(const FVector2D& P)
	{
		return FMath::Atan2(P.Y, P.X);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FTaeIslandOutlineTest,
	"ThroughArcaneEyes.World.IslandOutline",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTaeIslandOutlineTest::RunTest(const FString& Parameters)
{
	FTaeIslandParams Params;

	// Same seed → same island; another seed → another coast
	{
		const TArray<float> A = TaeIslandShape::MakeOutlineRadii(Params, {});
		const TArray<float> B = TaeIslandShape::MakeOutlineRadii(Params, {});
		TestTrue(TEXT("same seed gives the same outline"), A == B);

		FTaeIslandParams Other = Params;
		Other.Seed = 2;
		TestFalse(TEXT("another seed gives another outline"), A == TaeIslandShape::MakeOutlineRadii(Other, {}));
	}

	// Without attached actors the coast stays within the noise band
	const float Low = Params.Radius * (1.f - Params.OutlineNoise) - 1.f;
	const float High = Params.Radius * (1.f + Params.OutlineNoise) + 1.f;
	for (int32 Seed = 1; Seed <= 50; ++Seed)
	{
		Params.Seed = Seed;
		const TArray<float> Radii = TaeIslandShape::MakeOutlineRadii(Params, {});
		if (!TestEqual(TEXT("one radius per outline point"), Radii.Num(), Params.OutlinePoints))
		{
			return false;
		}
		for (const float R : Radii)
		{
			if (R < Low || R > High)
			{
				AddError(FString::Printf(TEXT("seed %d: radius %.1f outside [%.1f, %.1f]"), Seed, R, Low, High));
				break;
			}
		}
	}

	// Attached actors always stand OutlineMargin inside the coast
	const TArray<FVector2D> Keep = { FVector2D(1400.0, 0.0), FVector2D(-900.0, 600.0) };
	for (int32 Seed = 1; Seed <= 50; ++Seed)
	{
		Params.Seed = Seed;
		const TArray<float> Radii = TaeIslandShape::MakeOutlineRadii(Params, Keep);
		for (const FVector2D& K : Keep)
		{
			const float Coast = TaeIslandShape::OutlineRadiusAt(Radii, AngleOf(K));
			if (Coast < K.Length() + Params.OutlineMargin - 1.f)
			{
				AddError(FString::Printf(TEXT("seed %d: coast %.1f too close to keep point %s"), Seed, Coast, *K.ToString()));
			}
		}
	}

	// A keep point far past the default coast is covered without a needle-thin spike
	{
		Params.Seed = 1;
		const FVector2D Far(2500.0, 0.0);
		const TArray<float> Radii = TaeIslandShape::MakeOutlineRadii(Params, { Far });
		TestTrue(TEXT("far keep point covered"),
			TaeIslandShape::OutlineRadiusAt(Radii, AngleOf(Far)) >= Far.Length() + Params.OutlineMargin - 1.f);
		for (int32 i = 0; i < Radii.Num(); ++i)
		{
			const float Step = FMath::Abs(Radii[i] - Radii[(i + 1) % Radii.Num()]);
			if (Step >= 0.25f * Params.Radius)
			{
				AddError(FString::Printf(TEXT("neighbours %d and %d differ by %.1f"), i, (i + 1) % Radii.Num(), Step));
			}
		}
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FTaeIslandPlateauTest,
	"ThroughArcaneEyes.World.IslandPlateau",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTaeIslandPlateauTest::RunTest(const FString& Parameters)
{
	using namespace TaeIslandShape;
	FTaeIslandParams Params;

	// Same seed → same ground
	{
		const TArray<float> Radii = MakeOutlineRadii(Params, {});
		bool bSame = true;
		for (int32 x = -12; x <= 12 && bSame; ++x)
		{
			for (int32 y = -12; y <= 12; ++y)
			{
				const FVector2D P(x * 100.0, y * 100.0);
				if (PlateauHeight(Params, Radii, {}, P) != PlateauHeight(Params, Radii, {}, P))
				{
					bSame = false;
					break;
				}
			}
		}
		TestTrue(TEXT("same seed gives the same ground"), bSame);
	}

	// Walkable everywhere away from the rim, and never above MoundHeight
	const float MaxSlope = FMath::Tan(FMath::DegreesToRadians(30.f));
	constexpr float Spacing = 20.f;
	for (int32 Seed = 1; Seed <= 50; ++Seed)
	{
		Params.Seed = Seed;
		const TArray<FVector2D> Pads = { FVector2D(1400.0, 0.0), FVector2D(-900.0, 600.0) };
		const TArray<float> Radii = MakeOutlineRadii(Params, Pads);
		float Steepest = 0.f;
		float Highest = -BIG_NUMBER;
		for (float x = -1.5f * Params.Radius; x <= 1.5f * Params.Radius; x += Spacing)
		{
			for (float y = -1.5f * Params.Radius; y <= 1.5f * Params.Radius; y += Spacing)
			{
				const FVector2D P(x, y);
				if (P.Length() > 0.8f * OutlineRadiusAt(Radii, FMath::Atan2(y, x)))
				{
					continue;
				}
				const float H = PlateauHeight(Params, Radii, Pads, P);
				Highest = FMath::Max(Highest, H);
				Steepest = FMath::Max(Steepest, FMath::Abs(PlateauHeight(Params, Radii, Pads, P + FVector2D(Spacing, 0.0)) - H) / Spacing);
				Steepest = FMath::Max(Steepest, FMath::Abs(PlateauHeight(Params, Radii, Pads, P + FVector2D(0.0, Spacing)) - H) / Spacing);
			}
		}
		if (Steepest > MaxSlope)
		{
			AddError(FString::Printf(TEXT("seed %d: slope %.3f over the 30 degree cap %.3f"), Seed, Steepest, MaxSlope));
		}
		if (Highest > Params.MoundHeight + 0.01f)
		{
			AddError(FString::Printf(TEXT("seed %d: ground %.2f above MoundHeight"), Seed, Highest));
		}

		// Ground under attached actors is exactly base height
		for (const FVector2D& Pad : Pads)
		{
			for (int32 i = 0; i < 30; ++i)
			{
				const float Angle = i * UE_TWO_PI / 30.f;
				const float Reach = Params.PadRadius * (i % 3 + 1) / 3.f;
				const FVector2D P = Pad + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Reach;
				const float H = PlateauHeight(Params, Radii, Pads, P);
				if (!FMath::IsNearlyZero(H, 0.01f))
				{
					AddError(FString::Printf(TEXT("seed %d: ground %.3f inside the pad at %s"), Seed, H, *P.ToString()));
					break;
				}
			}
		}
	}

	// Two actors standing close: no ridge between their pads
	{
		Params.Seed = 1;
		const TArray<FVector2D> Pads = { FVector2D(0.0, 0.0), FVector2D(300.0, 0.0) };
		const TArray<float> Radii = MakeOutlineRadii(Params, Pads);
		for (float x = 0.f; x <= 300.f; x += 10.f)
		{
			const float H = PlateauHeight(Params, Radii, Pads, FVector2D(x, 0.0));
			if (!FMath::IsNearlyZero(H, 0.01f))
			{
				AddError(FString::Printf(TEXT("ground %.3f between overlapping pads at x=%.0f"), H, x));
				break;
			}
		}
	}

	return true;
}

#endif
