// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "World/TaeRootAnchor.h"
#include "World/TaeRootPath.h"
#include "World/TaeRevealSubsystem.h"
#include "World/TaeArcaneStencil.h"
#include "World/TaeConnectionTypes.h"
#include "Components/TaeStateComponent.h"
#include "Components/SphereComponent.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

ATaeRootAnchor::ATaeRootAnchor()
{
	PrimaryActorTick.bCanEverTick = false;

	ChannelRange = CreateDefaultSubobject<USphereComponent>(TEXT("ChannelRange"));
	SetRootComponent(ChannelRange);
	ChannelRange->SetSphereRadius(200.f);
	ChannelRange->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	ChannelRange->SetCollisionResponseToAllChannels(ECR_Overlap);

	StateComponent = CreateDefaultSubobject<UTaeStateComponent>(TEXT("StateComponent"));
}

ATaeRootAnchor* ATaeRootAnchor::FindNearestInRange(const AActor* Actor)
{
	if (!Actor)
	{
		return nullptr;
	}

	TArray<AActor*> Overlapping;
	Actor->GetOverlappingActors(Overlapping, StaticClass());

	ATaeRootAnchor* Nearest = nullptr;
	float NearestDistSq = TNumericLimits<float>::Max();

	for (AActor* Other : Overlapping)
	{
		ATaeRootAnchor* Anchor = Cast<ATaeRootAnchor>(Other);
		if (!Anchor || !Anchor->GetPath())
		{
			continue;
		}

		const float DistSq = FVector::DistSquared(Actor->GetActorLocation(), Anchor->GetActorLocation());
		if (DistSq < NearestDistSq)
		{
			NearestDistSq = DistSq;
			Nearest = Anchor;
		}
	}

	return Nearest;
}

void ATaeRootAnchor::BeginPlay()
{
	Super::BeginPlay();

	if (UTaeRevealSubsystem* Reveal = GetWorld()->GetSubsystem<UTaeRevealSubsystem>())
	{
		Reveal->RegisterTarget(this, ETaeRevealKind::Anchor);
	}

	StateComponent->OnArcaneStateChanged.AddDynamic(this, &ATaeRootAnchor::OnArcaneStateChanged);
	if (Path)
	{
		Path->OnConnectionStateChanged.AddDynamic(this, &ATaeRootAnchor::OnPathStateChanged);
	}
}

void ATaeRootAnchor::OnArcaneStateChanged(const bool bInArcaneActive)
{
	bArcaneActive = bInArcaneActive;
	RefreshCustomDepth();
}

void ATaeRootAnchor::OnPathStateChanged(ATaeRootPath*, ETaeConnectionState)
{
	RefreshCustomDepth();
}

void ATaeRootAnchor::RefreshCustomDepth()
{
	const bool bRestored = Path && Path->GetConnectionState() == ETaeConnectionState::Restored;
	const bool bGlow = bArcaneActive && !bRestored;

	TArray<UPrimitiveComponent*> Primitives;
	GetComponents(Primitives);
	for (UPrimitiveComponent* Primitive : Primitives)
	{
		Primitive->SetCustomDepthStencilValue(TaeArcaneStencil::Target);
		Primitive->SetRenderCustomDepth(bGlow);
	}
}

void ATaeRootAnchor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		if (UTaeRevealSubsystem* Reveal = World->GetSubsystem<UTaeRevealSubsystem>())
		{
			Reveal->UnregisterTarget(this);
		}
	}

	Super::EndPlay(EndPlayReason);
}

#if WITH_EDITOR
EDataValidationResult ATaeRootAnchor::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);

	// Path is EditInstanceOnly — it can only ever be set on an anchor placed in a level, never on the
	// Blueprint's class default object. Validating the template would fail permanently by construction.
	if (IsTemplate())
	{
		return Result;
	}

	if (!Path)
	{
		Context.AddError(FText::FromString(TEXT("Path is not set — assign the ATaeRootPath this anchor grows")));
		Result = EDataValidationResult::Invalid;
	}

	return Result;
}
#endif
