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

#endif
