// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "Misc/AutomationTest.h"
#include "GameFramework/Actor.h"
#include "World/TaeRevealSubsystem.h"
#include "Tests/TaeTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FTaeRevealSubsystemTest,
	"ThroughArcaneEyes.World.RevealSubsystem",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTaeRevealSubsystemTest::RunTest(const FString& Parameters)
{
	Tae::Test::FScopedTestWorld Scoped;
	UTaeRevealSubsystem* Reveal = Scoped.World->GetSubsystem<UTaeRevealSubsystem>();
	if (!TestNotNull(TEXT("subsystem exists in the world"), Reveal))
	{
		return false;
	}

	AActor* A = Scoped.World->SpawnActor<AActor>();
	AActor* B = Scoped.World->SpawnActor<AActor>();
	Reveal->RegisterTarget(A, ETaeRevealKind::Anchor);
	Reveal->RegisterTarget(B, ETaeRevealKind::Sapling);

	TArray<TPair<AActor*, ETaeRevealKind>> Out;
	Reveal->GetTargets(Out);
	TestEqual(TEXT("two targets"), Out.Num(), 2);
	if (Out.Num() == 2)
	{
		TestTrue(TEXT("anchor kind"), Out[0].Key == A && Out[0].Value == ETaeRevealKind::Anchor);
		TestTrue(TEXT("sapling kind"), Out[1].Key == B && Out[1].Value == ETaeRevealKind::Sapling);
	}

	Reveal->RegisterTarget(A, ETaeRevealKind::Anchor);
	Reveal->GetTargets(Out);
	TestEqual(TEXT("double register keeps one entry"), Out.Num(), 2);

	Reveal->UnregisterTarget(A);
	Reveal->GetTargets(Out);
	TestEqual(TEXT("one after unregister"), Out.Num(), 1);

	B->Destroy();
	Reveal->GetTargets(Out);
	TestEqual(TEXT("destroyed actor is skipped"), Out.Num(), 0);
	return true;
}

#endif
