// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "Character/TaeCharacter.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "AbilitySystemComponent.h"
#include "GAS/TaeManaAttributeSet.h"
#include "Abilities/GameplayAbility.h"
#include "ThroughArcaneEyes.h"
#include "Core/TaeGameInstance.h"
#include "UI/TaeHudViewModel.h"
#include "Engine/World.h"

ATaeCharacter::ATaeCharacter()
{
	// Close over-the-shoulder spring arm — short length, right-shoulder offset
	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(GetRootComponent());
	SpringArm->TargetArmLength = 80.f;
	SpringArm->SocketOffset = FVector(0.f, 50.f, 20.f); // right of spine, slightly up
	SpringArm->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false; // inherits from arm

	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	ManaAttributeSet = CreateDefaultSubobject<UTaeManaAttributeSet>(TEXT("ManaAttributeSet"));
}

UAbilitySystemComponent* ATaeCharacter::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void ATaeCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (ManaAttributeSet)
	{
		ManaAttributeSet->SetRecoveryFraction(ExhaustionRecoveryFraction);
	}

	AbilitySystemComponent->InitAbilityActorInfo(this, this);
	if (SpectralShiftAbility)
	{
		SpectralShiftHandle = AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(SpectralShiftAbility));
	}

	if (GrowRootAbility)
	{
		GrowRootHandle = AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(GrowRootAbility));
	}
	else
	{
		UE_LOG(LogTae, Warning, TEXT("[Character] GrowRootAbility is NULL — assign it in BP_Hero Class Defaults"));
	}
}

void ATaeCharacter::AddSapling()
{
	++Saplings;
	PushSaplingsToHud();
}

bool ATaeCharacter::TrySpendSapling()
{
	if (Saplings <= 0)
	{
		return false;
	}
	--Saplings;
	PushSaplingsToHud();
	return true;
}

void ATaeCharacter::PushSaplingsToHud() const
{
	// Test worlds have no game instance
	const UWorld* World = GetWorld();
	const UTaeGameInstance* GI = World ? World->GetGameInstance<UTaeGameInstance>() : nullptr;
	if (UTaeHudViewModel* VM = GI ? GI->GetHudViewModel() : nullptr)
	{
		VM->SetSaplings(Saplings);
	}
}
