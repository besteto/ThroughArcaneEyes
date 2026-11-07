// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "Misc/AutomationTest.h"
#include "UI/TaeOverlayMath.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FTaeOverlayMathTest,
	"ThroughArcaneEyes.UI.OverlayMath",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTaeOverlayMathTest::RunTest(const FString& Parameters)
{
	const FVector2D ViewSize(1000.0, 500.0);
	const float Margin = 20.f;
	const double Tol = 0.01;

	// On-screen target is left where it is
	{
		const FTaeEdgeMarker M = FTaeOverlayMath::PlaceMarker(FVector2D(300, 200), FVector(0.1, 0, 1), ViewSize, Margin);
		TestFalse(TEXT("on-screen is not off-screen"), M.bOffScreen);
		TestEqual(TEXT("on-screen X"), M.Position.X, 300.0, Tol);
		TestEqual(TEXT("on-screen Y"), M.Position.Y, 200.0, Tol);
	}

	// Off to the right clamps to the right edge
	{
		const FTaeEdgeMarker M = FTaeOverlayMath::PlaceMarker(FVector2D(5000, 250), FVector(1, 0, 1), ViewSize, Margin);
		TestTrue(TEXT("off right is off-screen"), M.bOffScreen);
		TestEqual(TEXT("off right X"), M.Position.X, 980.0, Tol);
		TestEqual(TEXT("off right Y"), M.Position.Y, 250.0, Tol);
	}

	// Behind-left stays on the left edge, not mirrored by the bogus ScreenPos
	{
		const FTaeEdgeMarker M = FTaeOverlayMath::PlaceMarker(FVector2D(700, 250), FVector(-1, 0, -1), ViewSize, Margin);
		TestTrue(TEXT("behind-left is off-screen"), M.bOffScreen);
		TestEqual(TEXT("behind-left X"), M.Position.X, 20.0, Tol);
	}

	// Straight behind points down
	{
		const FTaeEdgeMarker M = FTaeOverlayMath::PlaceMarker(FVector2D(500, 250), FVector(0, 0, -1), ViewSize, Margin);
		TestTrue(TEXT("behind is off-screen"), M.bOffScreen);
		TestEqual(TEXT("behind X"), M.Position.X, 500.0, Tol);
		TestEqual(TEXT("behind Y"), M.Position.Y, 480.0, Tol);
	}

	// Degenerate viewport and oversized margin stay finite
	{
		const FTaeEdgeMarker M = FTaeOverlayMath::PlaceMarker(FVector2D(10, 10), FVector(1, 1, 1), FVector2D::ZeroVector, Margin);
		TestTrue(TEXT("degenerate X finite"), FMath::IsFinite(M.Position.X));
		TestTrue(TEXT("degenerate Y finite"), FMath::IsFinite(M.Position.Y));
		TestTrue(TEXT("degenerate angle finite"), FMath::IsFinite(M.Angle));

		const FTaeEdgeMarker Big = FTaeOverlayMath::PlaceMarker(FVector2D(10, 10), FVector(1, 1, -1), ViewSize, 900.f);
		TestTrue(TEXT("big margin X finite"), FMath::IsFinite(Big.Position.X));
		TestTrue(TEXT("big margin Y finite"), FMath::IsFinite(Big.Position.Y));
		TestTrue(TEXT("big margin angle finite"), FMath::IsFinite(Big.Angle));
	}

	// Path colours
	{
		const FLinearColor G(0, 1, 0, 1);
		const FLinearColor U(0.5f, 0.5f, 0.5f, 1);
		TArray<FLinearColor> Out;

		FTaeOverlayMath::BuildPathColors(5, 0.5f, G, U, Out);
		TestEqual(TEXT("five points"), Out.Num(), 5);
		if (Out.Num() == 5)
		{
			TestTrue(TEXT("p0 grown"), Out[0].Equals(G));
			TestTrue(TEXT("p1 grown"), Out[1].Equals(G));
			TestTrue(TEXT("p2 grown"), Out[2].Equals(G));
			TestTrue(TEXT("p3 ungrown"), Out[3].Equals(U));
			TestTrue(TEXT("p4 ungrown"), Out[4].Equals(U));
		}

		FTaeOverlayMath::BuildPathColors(1, 0.f, G, U, Out);
		TestEqual(TEXT("one point"), Out.Num(), 1);
		if (Out.Num() == 1)
		{
			TestTrue(TEXT("single point grown"), Out[0].Equals(G));
		}

		FTaeOverlayMath::BuildPathColors(0, 1.f, G, U, Out);
		TestEqual(TEXT("zero points"), Out.Num(), 0);
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
