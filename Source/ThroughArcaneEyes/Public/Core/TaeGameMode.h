// Copyright © 2026 Helen Allien Poe. See LICENSE.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameMode.h"
#include "TaeGameMode.generated.h"

// Framework class slots are set in BP_TaeGameMode Class Defaults, not here. The mode owns the win
// condition: once every root connection in the level is restored, the victory screen follows.
UCLASS()
class THROUGHARCANEEYES_API ATaeGameMode : public AGameMode
{
	GENERATED_BODY()

public:
	ATaeGameMode();

	// True when the level has connections and all of them are restored. Static so it can be tested.
	static bool IsNetworkRestored(int32 RestoredCount, int32 RequiredCount);

	virtual void StartPlay() override;

private:
	UFUNCTION()
	void HandleNetworkChanged(int32 RestoredCount, int32 RequiredCount);

	void ShowVictory();

	// Pause between the last root completing and the victory screen, so the player sees it land
	UPROPERTY(EditDefaultsOnly, Category = "Victory", meta = (ClampMin = "0.0"))
	float VictoryDelay = 2.5f;

	FTimerHandle VictoryTimer;
};
