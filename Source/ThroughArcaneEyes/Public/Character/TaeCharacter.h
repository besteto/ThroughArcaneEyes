// Copyright © 2026 Helen Allien Poe. See LICENSE.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "GameplayAbilitySpec.h"
#include "TaeCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UAbilitySystemComponent;
class UTaeManaAttributeSet;
class UGameplayAbility;

UCLASS()
class THROUGHARCANEEYES_API ATaeCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	ATaeCharacter();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	FGameplayAbilitySpecHandle GetSpectralShiftHandle() const { return SpectralShiftHandle; }
	FGameplayAbilitySpecHandle GetGrowRootHandle() const { return GrowRootHandle; }

	int32 GetSaplings() const { return Saplings; }
	void AddSapling();
	// False and no change when out of saplings
	bool TrySpendSapling();

	// Spring-arm length for a given Arcane blend: lerps from the normal length to the pulled-back one.
	// Static so it can be tested without a character.
	static float ArmLengthFor(float BlendAlpha, float NormalLength, float ArcaneLength);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	void PushSaplingsToHud() const;

	// Arm length read from the spring arm at BeginPlay, so a BP_TaeCharacter override is respected
	float NormalArmLength = 0.f;
	FVector NormalSocketOffset = FVector::ZeroVector;

	// Arcane Vision pulls the camera back so the constellation has room. Follows the same blend alpha as
	// the post-process and the overlay, so all three move together. Tune in BP_TaeCharacter.
	UPROPERTY(EditDefaultsOnly, Category = "Camera", meta = (ClampMin = "0.0"))
	float ArcaneArmLength = 260.f;

	// Socket offset at full Arcane blend — higher, so the view looks down over the islands
	UPROPERTY(EditDefaultsOnly, Category = "Camera")
	FVector ArcaneSocketOffset = FVector(0.f, 60.f, 90.f);

	// Planting stock — spent by growing a root, found in the world
	UPROPERTY(VisibleAnywhere, Category = "Saplings")
	int32 Saplings = 0;

	// Spring arm — close over-the-shoulder offset; rotation follows controller
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USpringArmComponent> SpringArm;

	// Follow camera — attached to spring arm end; inherits arm rotation
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCameraComponent> FollowCamera;

	// Ability class granted on BeginPlay — assign BP_GA_SpectralShift in BP_TaeCharacter Class Defaults
	UPROPERTY(EditDefaultsOnly, Category = "GAS")
	TSubclassOf<UGameplayAbility> SpectralShiftAbility;

	FGameplayAbilitySpecHandle SpectralShiftHandle;

	// Ability class granted on BeginPlay — assign BP_GA_GrowRoot in BP_TaeCharacter Class Defaults
	UPROPERTY(EditDefaultsOnly, Category = "GAS")
	TSubclassOf<UGameplayAbility> GrowRootAbility;

	FGameplayAbilitySpecHandle GrowRootHandle;

	// Fraction of MaxMana required to leave exhaustion and re-enter Arcane Vision.
	// Tune in BP_TaeCharacter Class Defaults.
	UPROPERTY(EditDefaultsOnly, Category = "GAS", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ExhaustionRecoveryFraction = 0.25f;

	UPROPERTY()
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY()
	TObjectPtr<UTaeManaAttributeSet> ManaAttributeSet;
};
