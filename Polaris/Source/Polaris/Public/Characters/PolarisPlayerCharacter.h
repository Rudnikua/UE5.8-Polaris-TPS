#pragma once

#include "CoreMinimal.h"
#include "Characters/PolarisBaseCharacter.h"
#include "InputActionValue.h"
#include "PolarisPlayerCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputMappingContext;
class UInputAction;

UCLASS()
class POLARIS_API APolarisPlayerCharacter : public APolarisBaseCharacter
{
	GENERATED_BODY()

public:
	APolarisPlayerCharacter();

	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void ApplyWeaponRecoil() override;

	/** Debug console commands for Phase 3 testing */
	UFUNCTION(Exec)
	void TestSelfDamage(float DamageAmount = 35.0f);

	UFUNCTION(Exec)
	void TestSpendStamina(float Amount = 40.0f);

protected:
	virtual void BeginPlay() override;

private:
	/** Input Handlers */
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void Input_ToggleEquip();
	void Input_StartAiming();
	void Input_StopAiming();
	void Input_StartFiring();
	void Input_StopFiring();
	void Input_StartReloading();
	void Input_Dash();
	void Input_OverloadShield();

	/** Camera & Recoil Update Loops */
	void UpdateADSCamera(float DeltaTime);
	void UpdateRecoil(float DeltaTime);

	/** Camera Components */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Polaris|Camera", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Polaris|Camera", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCameraComponent> FollowCamera;

	/** Enhanced Input Assets */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> EquipAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> AimAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> FireAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> ReloadAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> DashAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> OverloadShieldAction;

	/** ADS Camera Settings */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Polaris|Camera|ADS", meta = (AllowPrivateAccess = "true"))
	float DefaultFOV = 90.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Polaris|Camera|ADS", meta = (AllowPrivateAccess = "true"))
	float AimFOV = 65.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Polaris|Camera|ADS", meta = (AllowPrivateAccess = "true"))
	float DefaultArmLength = 300.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Polaris|Camera|ADS", meta = (AllowPrivateAccess = "true"))
	float AimArmLength = 160.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Polaris|Camera|ADS", meta = (AllowPrivateAccess = "true"))
	FVector DefaultSocketOffset = FVector(0.0f, 50.0f, 50.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Polaris|Camera|ADS", meta = (AllowPrivateAccess = "true"))
	FVector AimSocketOffset = FVector(0.0f, 75.0f, 65.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Polaris|Camera|ADS", meta = (AllowPrivateAccess = "true"))
	float CameraInterpSpeed = 12.0f;

	/** Dash Camera Punch Settings */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Polaris|Camera|Dash", meta = (AllowPrivateAccess = "true"))
	float DashFOV = 104.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Polaris|Camera|Dash", meta = (AllowPrivateAccess = "true"))
	float DashArmLength = 345.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Polaris|Camera|Dash", meta = (AllowPrivateAccess = "true"))
	float DashCameraInterpSpeed = 18.0f;

	/** Recoil Runtime State */
	FVector2D TargetRecoil = FVector2D::ZeroVector;
	FVector2D CurrentRecoil = FVector2D::ZeroVector;
	int32 RecoilShotIndex = 0;
	float TimeSinceLastShot = 0.0f;

public:
	/** C++ Inline Getters */
	FORCEINLINE USpringArmComponent* GetCameraBoom() const { return CameraBoom; }
	FORCEINLINE UCameraComponent* GetFollowCamera() const { return FollowCamera; }
};