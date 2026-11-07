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

protected:
	virtual void BeginPlay() override;

private:
	void PushSaplingsToHud() const;

	// Planting stock — spent by growing a root, found in the world
	UPROPERTY(VisibleAnywhere, Category = "Saplings")
	int32 Saplings = 0;

	// Spring arm — close over-the-shoulder offset; rotation follows controller
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USpringArmComponent> SpringArm;

	// Follow camera — attached to spring arm end; inherits arm rotation
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCameraComponent> FollowCamera;

	// Ability class granted on BeginPlay — assign BP_GA_SpectralShift in BP_Hero Class Defaults
	UPROPERTY(EditDefaultsOnly, Category = "GAS")
	TSubclassOf<UGameplayAbility> SpectralShiftAbility;

	FGameplayAbilitySpecHandle SpectralShiftHandle;

	// Ability class granted on BeginPlay — assign BP_GA_GrowRoot in BP_Hero Class Defaults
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
