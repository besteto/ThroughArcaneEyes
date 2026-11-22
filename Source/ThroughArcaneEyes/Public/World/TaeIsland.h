// Copyright © 2026 Helen Allien Poe. See LICENSE.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/TaeIslandShape.h"
#include "TaeIsland.generated.h"

class UDynamicMeshComponent;
class UMaterialInterface;
class UTaeStateComponent;

// A floating rock island generated from a seed with Geometry Script. Placing it and picking a seed is the
// whole authoring job. Actors attached to it in the level (anchors, player start, grove, spawn points)
// never move: the coast bulges out under them and the ground there stays flat at base height.
// The actor origin is the centre of the top at base height.
UCLASS()
class THROUGHARCANEEYES_API ATaeIsland : public AActor
{
	GENERATED_BODY()

public:
	ATaeIsland();

	virtual void OnConstruction(const FTransform& Transform) override;

	// New random seed and rebuild — the editor button for trying islands
	UFUNCTION(CallInEditor, Category = "Island")
	void Reroll();

	const FTaeIslandParams& GetShape() const { return Shape; }

	// Takes effect on the next construction
	void SetShape(const FTaeIslandParams& InShape) { Shape = InShape; }

	int32 GetRebuildCount() const { return RebuildCount; }

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void OnArcaneStateChanged(bool bArcaneActive);

	UPROPERTY(VisibleAnywhere, Category = "Island")
	TObjectPtr<UDynamicMeshComponent> MeshComponent;

	UPROPERTY(VisibleAnywhere, Category = "Island")
	TObjectPtr<UTaeStateComponent> StateComponent;

	UPROPERTY(EditAnywhere, Category = "Island", meta = (ShowOnlyInnerProperties))
	FTaeIslandParams Shape;

	// Assigned in BP_TaeIsland
	UPROPERTY(EditDefaultsOnly, Category = "Island|Materials")
	TObjectPtr<UMaterialInterface> ForestMaterial;

	// Assigned in BP_TaeIsland
	UPROPERTY(EditDefaultsOnly, Category = "Island|Materials")
	TObjectPtr<UMaterialInterface> ArcaneMaterial;

	// Shape and attached actors at the last rebuild — dragging the island changes neither, so no rebuild
	UPROPERTY(Transient)
	uint32 LastBuildHash = 0;

	UPROPERTY(Transient)
	int32 RebuildCount = 0;
};
