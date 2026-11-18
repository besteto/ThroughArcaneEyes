// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "Character/TaeCharacter.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "AbilitySystemComponent.h"
#include "GAS/TaeManaAttributeSet.h"
#include "Abilities/GameplayAbility.h"
#include "ThroughArcaneEyes.h"
#include "Core/TaeGameInstance.h"
#include "Core/TaeArcaneSubsystem.h"
#include "UI/TaeHudViewModel.h"
#include "Engine/World.h"

ATaeCharacter::ATaeCharacter()
{
	// Ticks only to follow the Arcane blend with the camera
	PrimaryActorTick.bCanEverTick = true;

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

	NormalArmLength = SpringArm->TargetArmLength;
	NormalSocketOffset = SpringArm->SocketOffset;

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
		UE_LOG(LogTae, Warning, TEXT("[Character] GrowRootAbility is NULL — assign it in BP_TaeCharacter Class Defaults"));
	}
}

void ATaeCharacter::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const UWorld* World = GetWorld();
	const UTaeArcaneSubsystem* Arcane = World ? World->GetSubsystem<UTaeArcaneSubsystem>() : nullptr;
	const float Blend = Arcane ? Arcane->GetArcaneBlendAlpha() : 0.f;

	// The subsystem already eases the alpha; smoothstep on top softens the start and end of the move
	const float Eased = FMath::SmoothStep(0.f, 1.f, Blend);
	SpringArm->TargetArmLength = ArmLengthFor(Eased, NormalArmLength, ArcaneArmLength);
	SpringArm->SocketOffset = FMath::Lerp(NormalSocketOffset, ArcaneSocketOffset, Eased);
}

float ATaeCharacter::ArmLengthFor(const float BlendAlpha, const float NormalLength, const float ArcaneLength)
{
	return FMath::Lerp(NormalLength, ArcaneLength, FMath::Clamp(BlendAlpha, 0.f, 1.f));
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
