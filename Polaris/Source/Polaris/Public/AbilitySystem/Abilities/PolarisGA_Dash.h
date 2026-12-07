#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "PolarisGA_Dash.generated.h"

class APolarisBaseCharacter;
class UCurveFloat;
class UAnimMontage;
class UNiagaraSystem;
class USoundBase;

UCLASS()
class POLARIS_API UPolarisGA_Dash : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UPolarisGA_Dash();

	virtual bool CanActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags = nullptr,
		const FGameplayTagContainer* TargetTags = nullptr,
		FGameplayTagContainer* OptionalRelevantTags = nullptr
	) const override;

protected:
	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData
	) override;

private:
	FVector CalculateDashDirection(const APolarisBaseCharacter* Character) const;

	UFUNCTION()
	void OnDashFinished();

	/** Dash Movement Tuning */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Dash", meta = (AllowPrivateAccess = "true"))
	float DashStrength = 1400.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Dash", meta = (AllowPrivateAccess = "true"))
	float DashDuration = 0.22f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Dash", meta = (AllowPrivateAccess = "true"))
	float DashEndClampVelocity = 400.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Dash", meta = (AllowPrivateAccess = "true"))
	bool bAllowAirDash = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Dash", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCurveFloat> DashStrengthCurve;

	/** FX / Animation hooks */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Dash|FX", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UAnimMontage> DashMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Dash|FX", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UNiagaraSystem> DashVFX;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Dash|FX", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USoundBase> DashSound;
};