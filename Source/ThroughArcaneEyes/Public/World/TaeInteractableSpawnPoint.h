// Copyright © 2026 Helen Allien Poe. See LICENSE.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TaeInteractableSpawnPoint.generated.h"

class UBillboardComponent;

// Empty marker — ATaeInteractableSpawner rolls against a pool of these and decides which ones actually
// spawn something. Place more of these per island than the number of interactables that should appear.
UCLASS()
class THROUGHARCANEEYES_API ATaeInteractableSpawnPoint : public AActor
{
	GENERATED_BODY()

public:
	ATaeInteractableSpawnPoint();

	// When set, the spawner always spawns exactly this class here and skips the SpawnChance roll
	TSubclassOf<AActor> GetGuaranteedClass() const { return GuaranteedClass; }

private:
	friend class FTaeSaplingSpawnTest;

	UPROPERTY(EditInstanceOnly, Category = "Interactable")
	TSubclassOf<AActor> GuaranteedClass;

	UPROPERTY(VisibleAnywhere, Category = "Interactable")
	TObjectPtr<USceneComponent> Root;

#if WITH_EDITORONLY_DATA
	UPROPERTY(VisibleAnywhere, Category = "Interactable")
	TObjectPtr<UBillboardComponent> Billboard;
#endif
};
