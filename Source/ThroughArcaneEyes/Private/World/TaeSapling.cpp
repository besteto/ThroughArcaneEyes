// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "World/TaeSapling.h"
#include "Character/TaeCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TaeStateComponent.h"
#include "World/TaeArcaneStencil.h"
#include "World/TaeRevealSubsystem.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

ATaeSapling::ATaeSapling()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetVisibility(false);
	Mesh->SetRenderCustomDepth(true);
	Mesh->SetCustomDepthStencilValue(TaeArcaneStencil::Target);

	StateComponent = CreateDefaultSubobject<UTaeStateComponent>(TEXT("StateComponent"));
}

void ATaeSapling::BeginPlay()
{
	Super::BeginPlay();

	StateComponent->OnArcaneStateChanged.AddDynamic(this, &ATaeSapling::OnArcaneStateChanged);

	if (UTaeRevealSubsystem* Reveal = GetWorld()->GetSubsystem<UTaeRevealSubsystem>())
	{
		Reveal->RegisterTarget(this, ETaeRevealKind::Sapling);
	}
}

void ATaeSapling::EndPlay(const EEndPlayReason::Type EndPlayReason)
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

void ATaeSapling::OnArcaneStateChanged(const bool bArcaneActive)
{
	Mesh->SetVisibility(bArcaneActive);
}

void ATaeSapling::Collect(ATaeCharacter* Collector)
{
	if (!Collector)
	{
		return;
	}

	Collector->AddSapling();
	Destroy();
}

#if WITH_EDITOR
EDataValidationResult ATaeSapling::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);

	if (IsTemplate())
	{
		return Result;
	}

	if (!Mesh || !Mesh->GetStaticMesh())
	{
		Context.AddError(FText::FromString(TEXT("Mesh has no static mesh — assign one in BP_Sapling")));
		Result = EDataValidationResult::Invalid;
	}

	return Result;
}
#endif
