// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "Misc/AutomationTest.h"
#include "World/TaeInteractableSpawner.h"
#include "World/TaeInteractableSpawnPoint.h"
#include "World/TaeSapling.h"
#include "EngineUtils.h"
#include "Logging/LogScopedVerbosityOverride.h"
#include "Tests/TaeTestWorld.h"
#include "ThroughArcaneEyes.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FTaeSaplingSpawnTest,
	"ThroughArcaneEyes.World.SaplingSpawn",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTaeSaplingSpawnTest::RunTest(const FString& Parameters)
{
	Tae::Test::FScopedTestWorld Scoped;
	UWorld* World = Scoped.World;

	// No player in this world on purpose, so the sapling's state component finds no ASC and warns
	LOG_SCOPE_VERBOSITY_OVERRIDE(LogTae, ELogVerbosity::Error);

	ATaeInteractableSpawnPoint* Guaranteed = World->SpawnActor<ATaeInteractableSpawnPoint>();
	ATaeInteractableSpawnPoint* Plain = World->SpawnActor<ATaeInteractableSpawnPoint>();
	if (!TestNotNull(TEXT("points spawned"), Guaranteed) || !TestNotNull(TEXT("plain point spawned"), Plain))
	{
		return false;
	}
	Guaranteed->GuaranteedClass = ATaeSapling::StaticClass();

	// Deferred so the properties are set before BeginPlay rolls the points
	ATaeInteractableSpawner* Spawner = World->SpawnActorDeferred<ATaeInteractableSpawner>(
		ATaeInteractableSpawner::StaticClass(), FTransform::Identity);
	Spawner->SpawnChance = 0.f;
	Spawner->SpawnPoints = { Guaranteed, Plain };
	Spawner->FinishSpawning(FTransform::Identity);
	// The bare test world has no game mode, so it never reports begun play; start the spawner by hand
	if (!Spawner->HasActorBegunPlay())
	{
		Spawner->DispatchBeginPlay();
	}

	int32 SaplingCount = 0;
	for (TActorIterator<ATaeSapling> It(World); It; ++It)
	{
		++SaplingCount;
	}
	TestEqual(TEXT("exactly one sapling, from the guaranteed point"), SaplingCount, 1);

	return true;
}

#endif
