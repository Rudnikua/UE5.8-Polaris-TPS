#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "PolarisGA_FireWeapon.generated.h"

class UGameplayEffect;
class APolarisBaseCharacter;
class APolarisWeapon;

UCLASS()
class POLARIS_API UPolarisGA_FireWeapon : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UPolarisGA_FireWeapon();

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const override;

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	void FireShot();

	bool PerformHitscanTrace(APolarisBaseCharacter* Character, APolarisWeapon* Weapon, FHitResult& OutHit) const;

	float CalculateFalloffDamage(float BaseDamage, float HitDistance, const APolarisWeapon* Weapon) const;

	void ApplyDamageToTarget(const FHitResult& HitResult, float FinalDamage);

	void ConsumeAmmoAndExpandSpread(APolarisBaseCharacter* Character, const APolarisWeapon* Weapon);

	void SpawnMuzzleEffects(const APolarisWeapon* Weapon) const;
	void SpawnImpactEffects(const FHitResult& HitResult, const APolarisWeapon* Weapon) const;

	UFUNCTION()
	void OnFireDelayFinished();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Combat")
	TSubclassOf<UGameplayEffect> DamageEffectClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Debug")
	bool bDrawDebugTrace = true;
};