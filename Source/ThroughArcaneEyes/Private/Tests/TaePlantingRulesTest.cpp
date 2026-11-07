// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "Misc/AutomationTest.h"
#include "World/TaeConnectionTypes.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FTaePlantingRulesTest,
	"ThroughArcaneEyes.World.PlantingRules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTaePlantingRulesTest::RunTest(const FString& Parameters)
{
	TestTrue (TEXT("broken, unplanted, one sapling plants"), FTaePlantingRules::CanPlant(ETaeConnectionState::Broken, false, 1));
	TestFalse(TEXT("no sapling never plants"),               FTaePlantingRules::CanPlant(ETaeConnectionState::Broken, false, 0));
	TestFalse(TEXT("already planted is not charged twice"),  FTaePlantingRules::CanPlant(ETaeConnectionState::Broken, true, 3));
	TestFalse(TEXT("half grown is not charged again"),       FTaePlantingRules::CanPlant(ETaeConnectionState::Growing, false, 3));
	TestFalse(TEXT("restored cannot be planted"),            FTaePlantingRules::CanPlant(ETaeConnectionState::Restored, false, 3));
	TestFalse(TEXT("unplanted broken cannot grow"),          FTaePlantingRules::CanGrow(ETaeConnectionState::Broken, false));
	TestTrue (TEXT("planted broken can grow"),               FTaePlantingRules::CanGrow(ETaeConnectionState::Broken, true));
	TestTrue (TEXT("half grown resumes without planting"),   FTaePlantingRules::CanGrow(ETaeConnectionState::Growing, false));
	TestFalse(TEXT("restored has nothing to grow"),          FTaePlantingRules::CanGrow(ETaeConnectionState::Restored, true));
	return true;
}

#endif
