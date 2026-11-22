// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "Misc/AutomationTest.h"
#include "Engine/StaticMeshActor.h"
#include "Tests/TaeTestWorld.h"
#include "World/TaeIsland.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	// Ground height under XY, or nullopt when the trace misses — proves the island is walkable, not just drawn
	TOptional<double> GroundAt(UWorld* World, const FVector2D& XY)
	{
		FHitResult Hit;
		const FVector From(XY.X, XY.Y, 1000.0);
		const FVector To(XY.X, XY.Y, -1000.0);
		if (World->LineTraceSingleByChannel(Hit, From, To, ECC_WorldStatic))
		{
			return Hit.ImpactPoint.Z;
		}
		return {};
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FTaeIslandActorTest,
	"ThroughArcaneEyes.World.IslandActor",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTaeIslandActorTest::RunTest(const FString& Parameters)
{
	Tae::Test::FScopedTestWorld TestWorld;
	UWorld* World = TestWorld.World;

	ATaeIsland* Island = World->SpawnActor<ATaeIsland>(FVector::ZeroVector, FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("island spawned"), Island))
	{
		return false;
	}
	TestEqual(TEXT("spawning builds once"), Island->GetRebuildCount(), 1);
	TestTrue(TEXT("the top can be walked on"), GroundAt(World, FVector2D::ZeroVector).IsSet());

	// Any attached actor — here a plain mesh actor, standing in for a player start or grove — gets flat ground
	const FVector Standing(1400.0, 0.0, 0.0);
	AStaticMeshActor* Visitor = World->SpawnActor<AStaticMeshActor>(Standing, FRotator::ZeroRotator);
	Visitor->AttachToActor(Island, FAttachmentTransformRules::KeepWorldTransform);
	Island->OnConstruction(Island->GetActorTransform());
	TestEqual(TEXT("attaching an actor rebuilds"), Island->GetRebuildCount(), 2);
	TestTrue(TEXT("the attached actor did not move"), Visitor->GetActorLocation().Equals(Standing, 0.01));
	const TOptional<double> Under = GroundAt(World, FVector2D(Standing.X, Standing.Y));
	TestTrue(TEXT("ground under the attached actor is base height"), Under.IsSet() && FMath::IsNearlyZero(*Under, 0.5));

	// Dragging the island doesn't rebuild it
	Island->SetActorLocation(FVector(500.0, 300.0, 0.0));
	Island->OnConstruction(Island->GetActorTransform());
	TestEqual(TEXT("transform-only change skips rebuild"), Island->GetRebuildCount(), 2);

	// A new seed does
	FTaeIslandParams Shape = Island->GetShape();
	Shape.Seed += 1;
	Island->SetShape(Shape);
	Island->OnConstruction(Island->GetActorTransform());
	TestEqual(TEXT("a new seed rebuilds"), Island->GetRebuildCount(), 3);

	const int32 SeedBefore = Island->GetShape().Seed;
	Island->Reroll();
	TestNotEqual(TEXT("reroll picks a new seed"), Island->GetShape().Seed, SeedBefore);
	TestEqual(TEXT("reroll rebuilds"), Island->GetRebuildCount(), 4);

	return true;
}

#endif
