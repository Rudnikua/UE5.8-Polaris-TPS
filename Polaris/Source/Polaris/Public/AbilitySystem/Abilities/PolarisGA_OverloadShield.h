#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "PolarisGA_OverloadShield.generated.h"

class UGameplayEffect;
class UNiagaraSystem;
class USoundBase;

UCLASS()
class POLARIS_API UPolarisGA_OverloadShield : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UPolarisGA_OverloadShield();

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
	/** Duration GE */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|OverloadShield", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UGameplayEffect> SpeedBoostEffectClass;

	/** Instant GE */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|OverloadShield", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UGameplayEffect> ShieldRestoreEffectClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|OverloadShield", meta = (AllowPrivateAccess = "true"))
	bool bAllowActivateAtFullShield = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|OverloadShield|FX", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UNiagaraSystem> ActivationVFX;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|OverloadShield|FX", meta = (AllowPrivateAccess = "true"))
	FName VFXAttachSocketName = NAME_None;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|OverloadShield|FX", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USoundBase> ActivationSound;
};