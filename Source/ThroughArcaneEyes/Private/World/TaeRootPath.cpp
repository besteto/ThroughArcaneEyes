// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "World/TaeRootPath.h"
#include "Components/SplineComponent.h"
#include "Components/SplineMeshComponent.h"
#include "Components/TaeStateComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "World/TaeArcaneStencil.h"
#include "World/TaeConnectionTypes.h"
#include "World/TaeRevealSubsystem.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

ATaeRootPath::ATaeRootPath()
{
	PrimaryActorTick.bCanEverTick = false;

	Spline = CreateDefaultSubobject<USplineComponent>(TEXT("Spline"));
	SetRootComponent(Spline);

	StateComponent = CreateDefaultSubobject<UTaeStateComponent>(TEXT("StateComponent"));
}

void ATaeRootPath::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RebuildSplineMeshes();
}

void ATaeRootPath::RebuildSplineMeshes()
{
	// Destroy EVERY spline mesh this actor owns, not just the ones the tracking array knows about.
	// SplineMeshSegments is Transient, so it is empty after PIE duplication and after a construction
	// rerun — while the duplicated components themselves survive. Iterating the array here therefore
	// destroyed nothing and leaked a full orphaned set on every rebuild.
	TArray<USplineMeshComponent*> ExistingSegments;
	GetComponents(ExistingSegments);
	for (USplineMeshComponent* Segment : ExistingSegments)
	{
		if (Segment)
		{
			Segment->DestroyComponent();
		}
	}
	SplineMeshSegments.Reset();

	if (!PathMesh)
	{
		return;
	}

	const int32 NumSegments = Spline->GetNumberOfSplinePoints() - 1;
	SplineMeshSegments.Reserve(FMath::Max(NumSegments, 0));

	for (int32 Index = 0; Index < NumSegments; ++Index)
	{
		USplineMeshComponent* Segment = NewObject<USplineMeshComponent>(this);
		Segment->SetMobility(EComponentMobility::Movable);
		Segment->SetStaticMesh(PathMesh);
		if (PathMaterial)
		{
			Segment->SetMaterial(0, PathMaterial);
		}
		Segment->SetupAttachment(Spline);
		Segment->RegisterComponent();
		AddInstanceComponent(Segment);

		const FVector StartPos = Spline->GetLocationAtSplinePoint(Index, ESplineCoordinateSpace::Local);
		const FVector StartTangent = Spline->GetTangentAtSplinePoint(Index, ESplineCoordinateSpace::Local);
		const FVector EndPos = Spline->GetLocationAtSplinePoint(Index + 1, ESplineCoordinateSpace::Local);
		const FVector EndTangent = Spline->GetTangentAtSplinePoint(Index + 1, ESplineCoordinateSpace::Local);

		Segment->SetStartAndEnd(StartPos, StartTangent, EndPos, EndTangent);

		SplineMeshSegments.Add(Segment);
	}
}

void ATaeRootPath::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		if (UTaeRevealSubsystem* Reveal = World->GetSubsystem<UTaeRevealSubsystem>())
		{
			Reveal->UnregisterPath(this);
		}
	}

	Super::EndPlay(EndPlayReason);
}

void ATaeRootPath::GetSplinePoints(TArray<FVector>& OutWorldPoints, int32 SamplesPerSegment) const
{
	OutWorldPoints.Reset();
	const int32 NumPoints = Spline ? Spline->GetNumberOfSplinePoints() : 0;
	if (NumPoints < 1 || SamplesPerSegment < 1)
	{
		return;
	}

	const int32 NumSegments = Spline->IsClosedLoop() ? NumPoints : NumPoints - 1;
	for (int32 Segment = 0; Segment < NumSegments; ++Segment)
	{
		const float Start = Spline->GetDistanceAlongSplineAtSplinePoint(Segment);
		const float End = (Segment + 1 < NumPoints) ? Spline->GetDistanceAlongSplineAtSplinePoint(Segment + 1) : Spline->GetSplineLength();
		for (int32 Sample = 0; Sample < SamplesPerSegment; ++Sample)
		{
			const float Distance = FMath::Lerp(Start, End, static_cast<float>(Sample) / SamplesPerSegment);
			OutWorldPoints.Add(Spline->GetLocationAtDistanceAlongSpline(Distance, ESplineCoordinateSpace::World));
		}
	}
	OutWorldPoints.Add(Spline->GetLocationAtDistanceAlongSpline(Spline->GetSplineLength(), ESplineCoordinateSpace::World));
}

void ATaeRootPath::BeginPlay()
{
	Super::BeginPlay();

	if (UTaeRevealSubsystem* Reveal = GetWorld()->GetSubsystem<UTaeRevealSubsystem>())
	{
		Reveal->RegisterPath(this);
	}

	StateComponent->OnArcaneStateChanged.AddDynamic(this, &ATaeRootPath::OnArcaneStateChanged);

	// SplineMeshSegments is Transient and does not survive PIE duplication or a construction rerun, so
	// by the time play starts the array is empty even though the components exist. Rebuild so the array
	// again matches reality — without this, RefreshSegments early-returns and the root never reveals.
	if (SplineMeshSegments.Num() == 0)
	{
		RebuildSplineMeshes();
	}

	// Segments stay visible in the editor so the spline can be authored; they only hide once play starts,
	// same as ATaeGridCube's bStartHidden handling.
	RefreshSegments();

	if (GrowthFrontSystem)
	{
		// SpawnSystemAttached is UnsafeDuringActorConstruction, so this cannot move to the constructor
		GrowthFrontComponent = UNiagaraFunctionLibrary::SpawnSystemAttached(
			GrowthFrontSystem, Spline, NAME_None, FVector::ZeroVector, FRotator::ZeroRotator,
			EAttachLocation::KeepRelativeOffset, /*bAutoDestroy=*/false, /*bAutoActivate=*/false);
	}

	if (GrowthFrontComponent)
	{
		GrowthFrontComponent->SetVariableBool(TaeRootParams::IsGrowing, false);
	}

	RefreshGrowthFront();
}

void ATaeRootPath::AdvanceGrowth(const float DeltaAlpha)
{
	const float NewAlpha = FTaeGrowthStep::Advance(GrowthAlpha, DeltaAlpha);
	if (NewAlpha == GrowthAlpha)
	{
		return;
	}

	GrowthAlpha = NewAlpha;

	const ETaeConnectionState NewState = FTaeGrowthStep::StateFor(GrowthAlpha);
	const bool bStateChanged = NewState != ConnectionState;
	ConnectionState = NewState;

	RefreshSegments();
	RefreshGrowthFront();

	if (bStateChanged)
	{
		OnConnectionStateChanged.Broadcast(this, ConnectionState);
	}
}

void ATaeRootPath::OnArcaneStateChanged(const bool bInArcaneActive)
{
	bArcaneActive = bInArcaneActive;
	RefreshSegments();
}

void ATaeRootPath::RefreshSegments()
{
	const int32 NumSegments = SplineMeshSegments.Num();
	if (NumSegments == 0)
	{
		return;
	}

	// Segments materialise in order as the root grows
	const float GrownSegments = GrowthAlpha * static_cast<float>(NumSegments);

	for (int32 Index = 0; Index < NumSegments; ++Index)
	{
		USplineMeshComponent* Segment = SplineMeshSegments[Index];
		if (!Segment)
		{
			continue;
		}

		const bool bGrown = static_cast<float>(Index) < GrownSegments;

		// Grown segments are solid in both modes; ungrown ones are ghosts only Arcane can see
		const bool bVisible = bGrown || bArcaneActive;
		const bool bCollides = bGrown;

		Segment->SetVisibility(bVisible);

		// Ungrown segments glow through rock while Arcane is active
		Segment->SetCustomDepthStencilValue(TaeArcaneStencil::Target);
		Segment->SetRenderCustomDepth(bArcaneActive && !bGrown);
		Segment->SetCollisionEnabled(bCollides
			? ECollisionEnabled::QueryAndPhysics
			: ECollisionEnabled::NoCollision);
	}
}

float ATaeRootPath::GrowthFrontDistance(const float InGrowthAlpha, const float SplineLength)
{
	return FMath::Clamp(InGrowthAlpha, 0.f, 1.f) * FMath::Max(SplineLength, 0.f);
}

void ATaeRootPath::RefreshGrowthFront()
{
	if (!GrowthFrontComponent || !Spline)
	{
		return;
	}

	const float Distance = GrowthFrontDistance(GrowthAlpha, Spline->GetSplineLength());
	GrowthFrontComponent->SetWorldLocation(
		Spline->GetLocationAtDistanceAlongSpline(Distance, ESplineCoordinateSpace::World));
	GrowthFrontComponent->SetVariableFloat(TaeRootParams::GrowthAlpha, GrowthAlpha);
}

void ATaeRootPath::SetGrowing(const bool bNewGrowing)
{
	if (!GrowthFrontComponent)
	{
		return;
	}

	// A finished connection has no growing tip, whatever the ability thinks
	const bool bActuallyGrowing = bNewGrowing && ConnectionState != ETaeConnectionState::Restored;

	GrowthFrontComponent->SetVariableBool(TaeRootParams::IsGrowing, bActuallyGrowing);
	if (bActuallyGrowing)
	{
		GrowthFrontComponent->Activate();
	}
	else
	{
		GrowthFrontComponent->Deactivate();
	}
}

#if WITH_EDITOR
EDataValidationResult ATaeRootPath::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);

	if (!PathMesh)
	{
		Context.AddError(FText::FromString(TEXT("PathMesh is not set — assign the root/vine mesh in BP_RootPath")));
		Result = EDataValidationResult::Invalid;
	}

	if (!GrowthFrontSystem)
	{
		Context.AddWarning(FText::FromString(TEXT("GrowthFrontSystem is not set — this root path grows invisibly, assign NS_GrowthFront in BP_RootPath")));
	}

	return Result;
}
#endif
