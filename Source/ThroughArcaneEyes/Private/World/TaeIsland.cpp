// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "World/TaeIsland.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/TaeStateComponent.h"
#include "Engine/CollisionProfile.h"
#include "World/TaeIslandMesh.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

ATaeIsland::ATaeIsland()
{
	PrimaryActorTick.bCanEverTick = false;

	MeshComponent = CreateDefaultSubobject<UDynamicMeshComponent>(TEXT("MeshComponent"));
	MeshComponent->SetMobility(EComponentMobility::Static);
	MeshComponent->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	// The character walks the generated top itself, so collision is the render mesh
	MeshComponent->SetComplexAsSimpleCollisionEnabled(true, false);
	SetRootComponent(MeshComponent);

	StateComponent = CreateDefaultSubobject<UTaeStateComponent>(TEXT("StateComponent"));
}

void ATaeIsland::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// Attached actors keep their ground: their local XY feeds the coast bulge and the flat pads
	TArray<AActor*> Attached;
	GetAttachedActors(Attached);
	TArray<FVector2D> Pads;
	uint32 Hash = GetTypeHash(Shape);
	for (const AActor* Actor : Attached)
	{
		if (Actor)
		{
			const FVector Local = GetActorTransform().InverseTransformPosition(Actor->GetActorLocation());
			Pads.Add(FVector2D(Local.X, Local.Y));
			Hash = HashCombine(Hash, GetTypeHash(Pads.Last()));
		}
	}

	if (RebuildCount > 0 && Hash == LastBuildHash)
	{
		return;
	}

	TaeIslandMesh::Build(MeshComponent->GetDynamicMesh(), Shape, Pads);
	MeshComponent->SetMaterial(0, ForestMaterial);
	LastBuildHash = Hash;
	++RebuildCount;
}

void ATaeIsland::Reroll()
{
	Modify();
	const int32 Previous = Shape.Seed;
	do
	{
		Shape.Seed = FMath::Rand();
	}
	while (Shape.Seed == Previous);
	OnConstruction(GetActorTransform());
}

void ATaeIsland::BeginPlay()
{
	Super::BeginPlay();
	StateComponent->OnArcaneStateChanged.AddDynamic(this, &ATaeIsland::OnArcaneStateChanged);
}

void ATaeIsland::OnArcaneStateChanged(bool bArcaneActive)
{
	MeshComponent->SetMaterial(0, bArcaneActive ? ArcaneMaterial : ForestMaterial);
}

#if WITH_EDITOR
EDataValidationResult ATaeIsland::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);

	if (!ForestMaterial)
	{
		Context.AddError(FText::FromString(TEXT("ForestMaterial is not set — assign M_GridCube_Forest in BP_TaeIsland")));
		Result = EDataValidationResult::Invalid;
	}
	if (!ArcaneMaterial)
	{
		Context.AddError(FText::FromString(TEXT("ArcaneMaterial is not set — assign M_GridCube_Arcane in BP_TaeIsland")));
		Result = EDataValidationResult::Invalid;
	}

	return Result;
}
#endif
