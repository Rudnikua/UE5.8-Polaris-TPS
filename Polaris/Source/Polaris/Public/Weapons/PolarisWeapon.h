#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PolarisWeapon.generated.h"

class UCurveVector;
class UAnimMontage;
class UNiagaraSystem;
class USoundBase;
class UPolarisImpactDataAsset;

UENUM(BlueprintType)
enum class EPolarisFireMode : uint8
{
	Single		UMETA(DisplayName = "Single (Semi-Auto)"),
	Burst		UMETA(DisplayName = "Burst"),
	FullAuto	UMETA(DisplayName = "Full Auto")
};

UCLASS()
class POLARIS_API APolarisWeapon : public AActor
{
	GENERATED_BODY()

public:
	APolarisWeapon();

	FVector GetMuzzleLocation() const;
	FRotator GetMuzzleRotation() const;

	UFUNCTION(BlueprintPure, Category = "Polaris|Weapon")
	FTransform GetLeftHandIKTransform() const;

	FORCEINLINE float GetTimeBetweenShots() const { return 60.0f / FMath::Max(1.0f, FireRateRPM); }
	FORCEINLINE EPolarisFireMode GetFireMode() const { return FireMode; }
	FORCEINLINE float GetMaxRange() const { return MaxRange; }
	FORCEINLINE float GetDamageFalloffStart() const { return DamageFalloffStart; }

	FORCEINLINE bool IsFullAuto() const { return FireMode == EPolarisFireMode::FullAuto; }
	FORCEINLINE float GetMinDamageMultiplier() const { return MinDamageMultiplier; }

	FORCEINLINE float GetHipBaseSpread() const { return HipBaseSpread; }
	FORCEINLINE float GetADSBaseSpread() const { return ADSBaseSpread; }
	FORCEINLINE float GetSpreadPerShot() const { return SpreadPerShot; }
	FORCEINLINE float GetMaxSpread() const { return MaxSpread; }
	FORCEINLINE float GetSpreadRecoveryRate() const { return SpreadRecoveryRate; }

	FORCEINLINE UAnimMontage* GetFireAnimMontage() const { return FireAnimMontage; }
	FORCEINLINE UAnimMontage* GetReloadAnimMontage() const { return ReloadAnimMontage; }

	FORCEINLINE UCurveVector* GetRecoilCurve() const { return RecoilCurve; }
	FORCEINLINE float GetRecoilKickSpeed() const { return RecoilKickSpeed; }
	FORCEINLINE float GetRecoilRecoverySpeed() const { return RecoilRecoverySpeed; }
	FORCEINLINE float GetADSRecoilMultiplier() const { return ADSRecoilMultiplier; }
	FORCEINLINE float GetFallbackRecoilPitch() const { return FallbackRecoilPitch; }
	FORCEINLINE float GetFallbackRecoilYaw() const { return FallbackRecoilYaw; }

	FORCEINLINE UStaticMeshComponent* GetWeaponMesh() const { return WeaponMesh; }
	FORCEINLINE FName GetMuzzleSocketName() const { return MuzzleSocketName; }
	FORCEINLINE UNiagaraSystem* GetMuzzleFlashVFX() const { return MuzzleFlashVFX; }
	FORCEINLINE USoundBase* GetFireSound() const { return FireSound; }
	FORCEINLINE UPolarisImpactDataAsset* GetImpactData() const { return ImpactData; }
protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Polaris|Weapon")
	TObjectPtr<UStaticMeshComponent> WeaponMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Weapon|Sockets")
	FName MuzzleSocketName = FName("Muzzle");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Weapon|Sockets")
	FName LeftHandIKSocketName = FName("LeftHandIK");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Weapon|FX")
	TObjectPtr<UNiagaraSystem> MuzzleFlashVFX;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Weapon|FX")
	TObjectPtr<USoundBase> FireSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Weapon|FX")
	TObjectPtr<UPolarisImpactDataAsset> ImpactData;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Polaris|Weapon|Stats")
	EPolarisFireMode FireMode = EPolarisFireMode::FullAuto;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Polaris|Weapon|Stats")
	float FireRateRPM = 750.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Polaris|Weapon|Stats")
	float DamageFalloffStart = 2500.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Polaris|Weapon|Stats")
	float MaxRange = 10000.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Polaris|Weapon|Stats", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MinDamageMultiplier = 0.4f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Polaris|Weapon|Spread")
	float HipBaseSpread = 1.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Polaris|Weapon|Spread")
	float ADSBaseSpread = 0.25f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Polaris|Weapon|Spread")
	float SpreadPerShot = 0.45f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Polaris|Weapon|Spread")
	float MaxSpread = 5.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Polaris|Weapon|Spread")
	float SpreadRecoveryRate = 4.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Weapon|Animation")
	TObjectPtr<UAnimMontage> FireAnimMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Weapon|Animation")
	TObjectPtr<UAnimMontage> ReloadAnimMontage;

	// Крива віддачі: вісь Time = номер пострілу (0..30), X = Yaw (вліво/вправо), Y = Pitch (вгору)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Weapon|Recoil")
	TObjectPtr<UCurveVector> RecoilCurve;

	// Швидкість підкидання камери та швидкість її повернення назад
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Polaris|Weapon|Recoil")
	float RecoilKickSpeed = 18.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Polaris|Weapon|Recoil")
	float RecoilRecoverySpeed = 8.0f;

	// Зменшення віддачі в режимі ADS (0.65 = 65% від базової)
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Polaris|Weapon|Recoil")
	float ADSRecoilMultiplier = 0.65f;

	// Запасні значення, щоб віддача працювала ще до створення UCurveVector
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Polaris|Weapon|Recoil")
	float FallbackRecoilPitch = 0.45f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Polaris|Weapon|Recoil")
	float FallbackRecoilYaw = 0.15f;
};