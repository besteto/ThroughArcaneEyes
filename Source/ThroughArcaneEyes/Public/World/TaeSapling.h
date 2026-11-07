// Copyright © 2026 Helen Allien Poe. See LICENSE.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TaeSapling.generated.h"

class ATaeCharacter;
class UStaticMeshComponent;
class UStaticMesh;
class UTaeStateComponent;

// A sapling Ant can plant to start a root. Invisible outside Arcane Vision; inside it, it glows
// through rock via custom depth and shows on the reveal overlay.
UCLASS()
class THROUGHARCANEEYES_API ATaeSapling : public AActor
{
	GENERATED_BODY()

public:
	ATaeSapling();

	// Hands the sapling to the collector and removes it from the world.
	void Collect(ATaeCharacter* Collector);

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void OnArcaneStateChanged(bool bArcaneActive);

	UPROPERTY(VisibleAnywhere, Category = "Sapling")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, Category = "Sapling")
	TObjectPtr<UTaeStateComponent> StateComponent;
};
