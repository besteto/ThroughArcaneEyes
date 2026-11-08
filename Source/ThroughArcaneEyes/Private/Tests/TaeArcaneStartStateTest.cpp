// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "Misc/AutomationTest.h"
#include "AbilitySystemComponent.h"
#include "Character/TaeCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "GAS/TaeGASTypes.h"
#include "World/TaeSapling.h"
#include "Tests/TaeTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FTaeArcaneStartStateTest,
	"ThroughArcaneEyes.Components.ArcaneStartState",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

// An actor that begins play while Arcane Vision is already on must start in the Arcane state, not wait
// for the next change. M4 spawns saplings mid-Arcane; without this they stay hidden.
bool FTaeArcaneStartStateTest::RunTest(const FString& Parameters)
{
	Tae::Test::FScopedTestWorld Scoped;
	UWorld* World = Scoped.World;

	// Ant without BeginPlay: it would warn about unassigned Blueprint abilities and dirty the log
	ATaeCharacter* Ant = World->SpawnActor<ATaeCharacter>();
	APlayerController* PC = World->SpawnActor<APlayerController>();
	if (!TestNotNull(TEXT("Ant spawned"), Ant) || !TestNotNull(TEXT("controller spawned"), PC))
	{
		return false;
	}
	PC->Possess(Ant);
	UAbilitySystemComponent* ASC = Ant->GetAbilitySystemComponent();
	ASC->InitAbilityActorInfo(Ant, Ant);
	ASC->AddLooseGameplayTag(TAG_Arcane_Vision);

	ATaeSapling* Sapling = World->SpawnActor<ATaeSapling>();
	if (!TestNotNull(TEXT("sapling spawned"), Sapling))
	{
		return false;
	}
	// The bare test world has no game mode, so it never reports begun play; start the sapling by hand
	if (!Sapling->HasActorBegunPlay())
	{
		Sapling->DispatchBeginPlay();
	}
	Tae::Test::TickWorld(World, 0.1f);

	const UStaticMeshComponent* Mesh = Sapling->FindComponentByClass<UStaticMeshComponent>();
	TestTrue(TEXT("sapling begun in Arcane is visible"), Mesh && Mesh->IsVisible());

	ASC->RemoveLooseGameplayTag(TAG_Arcane_Vision);
	TestFalse(TEXT("leaving Arcane still hides it"), Mesh && Mesh->IsVisible());

	return true;
}

#endif
