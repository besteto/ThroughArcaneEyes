// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "Core/TaeGameMode.h"
#include "Core/TaeHud.h"
#include "World/TaeWorldManager.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "GameFramework/PlayerController.h"

ATaeGameMode::ATaeGameMode()
{
}

bool ATaeGameMode::IsNetworkRestored(const int32 RestoredCount, const int32 RequiredCount)
{
	return RequiredCount > 0 && RestoredCount >= RequiredCount;
}

void ATaeGameMode::StartPlay()
{
	// Bind before Super starts BeginPlay, so the manager's first broadcast is not missed
	for (TActorIterator<ATaeWorldManager> It(GetWorld()); It; ++It)
	{
		It->OnNetworkChanged.AddDynamic(this, &ATaeGameMode::HandleNetworkChanged);
	}

	Super::StartPlay();
}

void ATaeGameMode::HandleNetworkChanged(const int32 RestoredCount, const int32 RequiredCount)
{
	if (!IsNetworkRestored(RestoredCount, RequiredCount) || VictoryTimer.IsValid())
	{
		return;
	}

	if (VictoryDelay > 0.f)
	{
		GetWorldTimerManager().SetTimer(VictoryTimer, this, &ATaeGameMode::ShowVictory, VictoryDelay, false);
	}
	else
	{
		ShowVictory();
	}
}

void ATaeGameMode::ShowVictory()
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (ATaeHud* Hud = It->IsValid() ? (*It)->GetHUD<ATaeHud>() : nullptr)
		{
			Hud->ShowVictoryScreen();
		}
	}
}
