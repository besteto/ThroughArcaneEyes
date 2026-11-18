// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "Misc/AutomationTest.h"
#include "Character/TaeCharacter.h"
#include "Core/TaeGameMode.h"
#include "World/TaeRootPath.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FTaeVictoryRuleTest,
	"ThroughArcaneEyes.Core.VictoryRule",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTaeVictoryRuleTest::RunTest(const FString& Parameters)
{
	TestTrue (TEXT("all restored wins"),          ATaeGameMode::IsNetworkRestored(2, 2));
	TestFalse(TEXT("one left does not win"),      ATaeGameMode::IsNetworkRestored(1, 2));
	TestFalse(TEXT("a level with no roots never wins"), ATaeGameMode::IsNetworkRestored(0, 0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FTaeGrowDirectionTest,
	"ThroughArcaneEyes.World.GrowDirection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTaeGrowDirectionTest::RunTest(const FString& Parameters)
{
	const FVector Start(0.0, 0.0, 0.0);
	const FVector End(1000.0, 0.0, 0.0);
	TestFalse(TEXT("planted at the start grows forward"), ATaeRootPath::ShouldGrowFromEnd(FVector(-50.0, 30.0, 0.0), Start, End));
	TestTrue (TEXT("planted at the end grows backward"),  ATaeRootPath::ShouldGrowFromEnd(FVector(1050.0, -30.0, 0.0), Start, End));
	TestFalse(TEXT("a tie goes to the start"),            ATaeRootPath::ShouldGrowFromEnd(FVector(500.0, 0.0, 0.0), Start, End));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FTaeArcanePullBackTest,
	"ThroughArcaneEyes.Character.ArcanePullBack",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTaeArcanePullBackTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("no blend keeps the normal arm"), ATaeCharacter::ArmLengthFor(0.f, 80.f, 260.f), 80.f);
	TestEqual(TEXT("full blend pulls back"),         ATaeCharacter::ArmLengthFor(1.f, 80.f, 260.f), 260.f);
	TestEqual(TEXT("half blend is halfway"),         ATaeCharacter::ArmLengthFor(0.5f, 80.f, 260.f), 170.f);
	TestEqual(TEXT("blend is clamped"),              ATaeCharacter::ArmLengthFor(2.f, 80.f, 260.f), 260.f);
	return true;
}

#endif
