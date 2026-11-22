#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "PolarisGA_Reload.generated.h"

UCLASS()
class POLARIS_API UPolarisGA_Reload : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UPolarisGA_Reload();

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

	UFUNCTION()
	void OnReloadCommitEvent(FGameplayEventData Payload);

	UFUNCTION()
	void OnMontageBlendOut();

	UFUNCTION()
	void OnMontageCancelled();

	void CommitAmmoReload();

	bool bAmmoCommitted = false;
};