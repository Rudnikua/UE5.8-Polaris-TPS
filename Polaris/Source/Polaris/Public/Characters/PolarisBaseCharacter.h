#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "PolarisTypes.h"
#include "PolarisBaseCharacter.generated.h"

class UAbilitySystemComponent;
class UPolarisAttributeSet;
class UPolarisCombatAttributeSet;
class UPolarisCombatComponent;
class UGameplayAbility;
class UGameplayEffect;
struct FOnAttributeChangeData;

UCLASS(Abstract)
class POLARIS_API APolarisBaseCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	APolarisBaseCharacter();

	/** IAbilitySystemInterface */
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	void UpdateCharacterRotationMode();

	virtual void ApplyWeaponRecoil() {}

	bool IsAlignedWithCamera(float MaxAngleDeg = 60.0f) const;

protected:
	virtual void PossessedBy(AController* NewController) override;

	/** Core Components (доступні для спадкоємців Player / Enemy) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Polaris|GAS")
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Polaris|GAS")
	TObjectPtr<UPolarisAttributeSet> AttributeSet;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Polaris|GAS")
	TObjectPtr<UPolarisCombatAttributeSet> CombatAttributeSet;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Polaris|Combat")
	TObjectPtr<UPolarisCombatComponent> CombatComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Polaris|Combat")
	EPolarisOverlayState OverlayState = EPolarisOverlayState::Unarmed;

private:
	void GiveStartupAbilities();
	void ApplyStartupEffects();
	void OnMoveSpeedMultiplierChanged(const FOnAttributeChangeData& Data);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|GAS", meta = (AllowPrivateAccess = "true"))
	TArray<TSubclassOf<UGameplayAbility>> StartupAbilities;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|GAS", meta = (AllowPrivateAccess = "true"))
	TArray<TSubclassOf<UGameplayEffect>> StartupEffects;

	UPROPERTY(EditDefaultsOnly, Category = "Polaris|Movement")
	float DefaultWalkSpeed = 500.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Polaris|Movement")
	float CombatWalkSpeed = 350.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Polaris|Movement")
	float DefaultRotationRateYaw = 500.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Polaris|Movement")
	float CombatRotationRateYaw = 1080.0f;

	bool bGASInitialized = false;

public:
	/** C++ Inline Getters & Setters */
	FORCEINLINE UPolarisAttributeSet* GetAttributeSet() const { return AttributeSet; }
	FORCEINLINE UPolarisCombatAttributeSet* GetCombatAttributeSet() const { return CombatAttributeSet; }
	FORCEINLINE UPolarisCombatComponent* GetCombatComponent() const { return CombatComponent; }
	FORCEINLINE EPolarisOverlayState GetOverlayState() const { return OverlayState; }
	FORCEINLINE void SetOverlayState(EPolarisOverlayState NewState) { OverlayState = NewState; }

	/** Blueprint Thread-Safe State Queries */
	UFUNCTION(BlueprintPure, Category = "Polaris|Combat", meta = (BlueprintThreadSafe))
	bool IsAiming() const;

	UFUNCTION(BlueprintPure, Category = "Polaris|Combat", meta = (BlueprintThreadSafe))
	bool IsReloading() const;

	UFUNCTION(BlueprintPure, Category = "Polaris|Combat", meta = (BlueprintThreadSafe))
	bool IsWeaponBlocked() const;

	UFUNCTION(BlueprintPure, Category = "Polaris|Movement", meta = (BlueprintThreadSafe))
	bool IsDashing() const;

	UFUNCTION(BlueprintPure, Category = "Polaris|Combat", meta = (BlueprintThreadSafe))
	bool ShouldOrientToCamera() const;

	UFUNCTION(BlueprintPure, Category = "Polaris|Animation", meta = (BlueprintThreadSafe))
	FRotator GetAimOffsets() const;
};