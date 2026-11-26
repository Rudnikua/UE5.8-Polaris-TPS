#include "Characters/PolarisPlayerCharacter.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "Components/PolarisCombatComponent.h"
#include "Weapons/PolarisWeapon.h"
#include "Curves/CurveVector.h"

APolarisPlayerCharacter::APolarisPlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = DefaultArmLength;
	CameraBoom->SocketOffset = DefaultSocketOffset;
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
}

void APolarisPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (const APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}
}

void APolarisPlayerCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateRecoil(DeltaTime);
	UpdateADSCamera(DeltaTime);
}

void APolarisPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhancedInputComponent = CastChecked<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &APolarisPlayerCharacter::Move);
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &APolarisPlayerCharacter::Look);

		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		EnhancedInputComponent->BindAction(EquipAction, ETriggerEvent::Started, this, &APolarisPlayerCharacter::Input_ToggleEquip);

		EnhancedInputComponent->BindAction(AimAction, ETriggerEvent::Started, this, &APolarisPlayerCharacter::Input_StartAiming);
		EnhancedInputComponent->BindAction(AimAction, ETriggerEvent::Completed, this, &APolarisPlayerCharacter::Input_StopAiming);

		EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Started, this, &APolarisPlayerCharacter::Input_StartFiring);
		EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Completed, this, &APolarisPlayerCharacter::Input_StopFiring);

		EnhancedInputComponent->BindAction(ReloadAction, ETriggerEvent::Started, this, &APolarisPlayerCharacter::Input_StartReloading);
	}
}

void APolarisPlayerCharacter::ApplyWeaponRecoil()
{
	APolarisWeapon* CurrentWeapon = CombatComponent ? CombatComponent->GetCurrentWeapon() : nullptr;
	if (!CurrentWeapon) return;

	TimeSinceLastShot = 0.0f;

	float YawKick = 0.0f;
	float PitchKick = 0.0f;

	if (const UCurveVector* RecoilCurve = CurrentWeapon->GetRecoilCurve())
	{
		const FVector CurveValue = RecoilCurve->GetVectorValue(static_cast<float>(RecoilShotIndex));
		YawKick = CurveValue.X;
		PitchKick = CurveValue.Y;
	}
	else
	{
		YawKick = FMath::RandRange(-CurrentWeapon->GetFallbackRecoilYaw(), CurrentWeapon->GetFallbackRecoilYaw());
		PitchKick = CurrentWeapon->GetFallbackRecoilPitch();
	}

	const float Multiplier = IsAiming() ? CurrentWeapon->GetADSRecoilMultiplier() : 1.0f;

	TargetRecoil.X += YawKick * Multiplier;
	TargetRecoil.Y += PitchKick * Multiplier;
	RecoilShotIndex++;
}

void APolarisPlayerCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D MovementVector = Value.Get<FVector2D>();

	if (Controller)
	{
		const FRotator YawRotation(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		AddMovementInput(ForwardDirection, MovementVector.Y);
		AddMovementInput(RightDirection, MovementVector.X);
	}
}

void APolarisPlayerCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D LookAxisVector = Value.Get<FVector2D>();

	if (Controller)
	{
		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}

void APolarisPlayerCharacter::Input_ToggleEquip()
{
	if (CombatComponent) CombatComponent->ToggleEquipWeapon();
}

void APolarisPlayerCharacter::Input_StartAiming()
{
	if (CombatComponent) CombatComponent->StartAiming();
}

void APolarisPlayerCharacter::Input_StopAiming()
{
	if (CombatComponent) CombatComponent->StopAiming();
}

void APolarisPlayerCharacter::Input_StartFiring()
{
	if (CombatComponent) CombatComponent->StartFiring();
}

void APolarisPlayerCharacter::Input_StopFiring()
{
	if (CombatComponent) CombatComponent->StopFiring();
}

void APolarisPlayerCharacter::Input_StartReloading()
{
	if (CombatComponent) CombatComponent->StartReloading();
}

void APolarisPlayerCharacter::UpdateADSCamera(float DeltaTime)
{
	if (!CameraBoom || !FollowCamera) return;

	const bool bCurrentlyAiming = IsAiming() && !IsWeaponBlocked();
	const float TargetFOV = bCurrentlyAiming ? AimFOV : DefaultFOV;
	const float TargetArmLength = bCurrentlyAiming ? AimArmLength : DefaultArmLength;
	const FVector TargetSocketOffset = bCurrentlyAiming ? AimSocketOffset : DefaultSocketOffset;

	FollowCamera->SetFieldOfView(FMath::FInterpTo(FollowCamera->FieldOfView, TargetFOV, DeltaTime, CameraInterpSpeed));
	CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, TargetArmLength, DeltaTime, CameraInterpSpeed);
	CameraBoom->SocketOffset = FMath::VInterpTo(CameraBoom->SocketOffset, TargetSocketOffset, DeltaTime, CameraInterpSpeed);
}

void APolarisPlayerCharacter::UpdateRecoil(float DeltaTime)
{
	APolarisWeapon* CurrentWeapon = CombatComponent ? CombatComponent->GetCurrentWeapon() : nullptr;
	if (!CurrentWeapon) return;

	if (CurrentRecoil.IsNearlyZero(0.001f) && TargetRecoil.IsNearlyZero(0.001f))
	{
		return;
	}

	TimeSinceLastShot += DeltaTime;

	const float RecoveryDelay = CurrentWeapon->GetTimeBetweenShots() + 0.06f;
	const bool bIsRecovering = TimeSinceLastShot > RecoveryDelay;

	if (bIsRecovering)
	{
		TargetRecoil = FVector2D::ZeroVector;
		RecoilShotIndex = 0;
	}

	const float InterpSpeed = bIsRecovering
		? CurrentWeapon->GetRecoilRecoverySpeed()
		: CurrentWeapon->GetRecoilKickSpeed();

	const FVector2D NewRecoil = FMath::Vector2DInterpTo(CurrentRecoil, TargetRecoil, DeltaTime, InterpSpeed);
	const FVector2D RecoilDelta = NewRecoil - CurrentRecoil;
	CurrentRecoil = NewRecoil;

	if (Controller)
	{
		AddControllerYawInput(RecoilDelta.X);
		AddControllerPitchInput(-RecoilDelta.Y);
	}
}