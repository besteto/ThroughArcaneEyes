// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "Misc/AutomationTest.h"
#include "Character/TaeCharacter.h"
#include "UI/TaeHudViewModel.h"
#include "Tests/TaeTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FTaeSaplingCountTest,
	"ThroughArcaneEyes.Character.SaplingCount",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTaeSaplingCountTest::RunTest(const FString& Parameters)
{
	Tae::Test::FScopedTestWorld Scoped;
	ATaeCharacter* Ant = Scoped.World->SpawnActor<ATaeCharacter>();
	if (!TestNotNull(TEXT("Ant spawned"), Ant))
	{
		return false;
	}

	TestFalse(TEXT("cannot spend from zero"), Ant->TrySpendSapling());
	TestEqual(TEXT("zero stays zero"), Ant->GetSaplings(), 0);
	Ant->AddSapling();
	Ant->AddSapling();
	TestTrue(TEXT("spend with stock"), Ant->TrySpendSapling());
	TestEqual(TEXT("one left"), Ant->GetSaplings(), 1);

	UTaeHudViewModel* VM = NewObject<UTaeHudViewModel>();
	VM->SetSaplings(3);
	TestEqual(TEXT("view model count"), VM->Saplings, 3);
	TestEqual(TEXT("view model text"), VM->SaplingText.ToString(), FString(TEXT("3")));

	return true;
}

#endif
