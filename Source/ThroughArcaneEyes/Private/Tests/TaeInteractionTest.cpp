// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "Misc/AutomationTest.h"
#include "Character/TaeInteraction.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FTaeInteractionTest,
	"ThroughArcaneEyes.Character.Interaction",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTaeInteractionTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("nothing near"),         FTaeInteraction::Choose(false, false), ETaeInteraction::None);
	TestEqual(TEXT("sapling only"),         FTaeInteraction::Choose(true,  false), ETaeInteraction::Collect);
	TestEqual(TEXT("anchor only"),          FTaeInteraction::Choose(false, true),  ETaeInteraction::Plant);
	TestEqual(TEXT("sapling beats anchor"), FTaeInteraction::Choose(true,  true),  ETaeInteraction::Collect);
	return true;
}

#endif
