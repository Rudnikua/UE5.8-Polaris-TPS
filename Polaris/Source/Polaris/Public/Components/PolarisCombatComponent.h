#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "PolarisCombatComponent.generated.h"

class APolarisBaseCharacter;
class APolarisWeapon;
class UAnimMontage;

UCLASS(ClassGroup = (Polaris), meta = (BlueprintSpawnableComponent))
class POLARIS_API UPolarisCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPolarisCombatComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Combat Actions API (called from Player Input, AI State Tree and GAS) */
	void ToggleEquipWeapon();
	void EquipWeapon();
	void UnequipWeapon();

	UFUNCTION(BlueprintCallable, Category = "Polaris|Combat|Weapon")
	void AttachWeaponToHand();

	void StartAiming();
	void StopAiming();
	void StartFiring();
	void StopFiring();
	void StartReloading();

protected:
	virtual void BeginPlay() override;

private:
	void SpawnDefaultWeapon();
	void OnEquipMontageEnded(UAnimMontage* Montage, bool bInterrupted);
	void OnHipFireRotationTimeout();
	void OnBlockAimTagChanged(const FGameplayTag CallbackTag, int32 NewCount);

	void UpdateWallCollisionTrace(float DeltaTime);
	void UpdateWeaponAimData(float DeltaTime);
	void UpdateSpreadRecovery(float DeltaTime);

	UPROPERTY()
	TObjectPtr<APolarisBaseCharacter> OwnerCharacter;

	/** Weapon Setup */
	UPROPERTY(EditDefaultsOnly, Category = "Polaris|Combat|Weapon")
	TSubclassOf<APolarisWeapon> DefaultWeaponClass;

	UPROPERTY(EditDefaultsOnly, Category = "Polaris|Combat|Weapon")
	FName WeaponAttachSocketName = FName("WeaponSocket_R");

	UPROPERTY(EditDefaultsOnly, Category = "Polaris|Combat|Weapon")
	FName WeaponHolsterSocketName = FName("WeaponSocket_Back");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Combat|Weapon", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UAnimMontage> EquipAnimMontage;

	/** Wall Collision Trace Config */
	UPROPERTY(EditDefaultsOnly, Category = "Polaris|Combat|WallTrace")
	float WeaponTraceDistance = 110.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Polaris|Combat|WallTrace")
	float WeaponTraceRadius = 12.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Polaris|Combat|WallTrace")
	float WeaponTraceHeightOffset = 45.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Polaris|Combat|WallTrace")
	float WeaponTraceRightOffset = 20.0f;

	UPROPERTY(EditAnywhere, Category = "Polaris|Combat|WallTrace")
	bool bDrawDebugWallTrace = false;

	/** Barrel Aim & Combat Rotation Config */
	UPROPERTY(EditDefaultsOnly, Category = "Polaris|Combat|Aim")
	float HipFireRotationHoldTime = 0.75f;

	UPROPERTY(EditDefaultsOnly, Category = "Polaris|Combat|Aim")
	float MinBarrelAimDistance = 200.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Polaris|Combat|Aim")
	float MaxBarrelAimAngleDeg = 20.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Polaris|Combat|Aim")
	float AimConvergenceInterpSpeed = 10.0f;

	/** Runtime State */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Polaris|Combat|Weapon", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<APolarisWeapon> CurrentWeapon;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Polaris|Combat|Weapon", meta = (AllowPrivateAccess = "true"))
	bool bIsWeaponEquipped = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Polaris|Combat|Weapon", meta = (AllowPrivateAccess = "true"))
	bool bIsEquipping = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Polaris|Combat|WallTrace", meta = (AllowPrivateAccess = "true"))
	float WallProximityAlpha = 0.0f;

	bool bIsFiring = false;
	bool bHipFireRotationActive = false;
	FTimerHandle HipFireRotationTimerHandle;

	FVector AimTargetCS = FVector(1000.0f, 0.0f, 0.0f);
	FTransform MuzzleRelativeToHandR = FTransform::Identity;
	float WeaponAimAlpha = 0.0f;
	float SmoothedInvAimDist = 0.0001f;

public:
	/** C++ & Blueprint Thread-Safe Getters */
	UFUNCTION(BlueprintPure, Category = "Polaris|Combat|Weapon", meta = (BlueprintThreadSafe))
	APolarisWeapon* GetCurrentWeapon() const { return CurrentWeapon; }

	UFUNCTION(BlueprintPure, Category = "Polaris|Combat|Weapon", meta = (BlueprintThreadSafe))
	bool IsWeaponEquipped() const { return CurrentWeapon != nullptr && bIsWeaponEquipped && !bIsEquipping; }

	FORCEINLINE bool IsInCombatRotation() const { return bIsFiring || bHipFireRotationActive; }

	UFUNCTION(BlueprintPure, Category = "Polaris|Combat|Weapon", meta = (BlueprintThreadSafe))
	bool ShouldUseLeftHandIK() const;

	UFUNCTION(BlueprintPure, Category = "Polaris|Combat|Weapon", meta = (BlueprintThreadSafe))
	FTransform GetLeftHandIKTransformCS() const;

	UFUNCTION(BlueprintPure, Category = "Polaris|Animation", meta = (BlueprintThreadSafe))
	float GetWallProximityAlpha() const { return WallProximityAlpha; }

	UFUNCTION(BlueprintPure, Category = "Polaris|Animation", meta = (BlueprintThreadSafe))
	FVector GetAimTargetCS() const { return AimTargetCS; }

	UFUNCTION(BlueprintPure, Category = "Polaris|Animation", meta = (BlueprintThreadSafe))
	FTransform GetMuzzleRelativeToHandR() const { return MuzzleRelativeToHandR; }

	UFUNCTION(BlueprintPure, Category = "Polaris|Animation", meta = (BlueprintThreadSafe))
	float GetWeaponAimAlpha() const { return WeaponAimAlpha; }
};