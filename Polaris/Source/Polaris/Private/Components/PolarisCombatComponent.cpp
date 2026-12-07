#include "Components/PolarisCombatComponent.h"
#include "Characters/PolarisBaseCharacter.h"
#include "Weapons/PolarisWeapon.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/PolarisCombatAttributeSet.h"
#include "AbilitySystem/PolarisGameplayTags.h"
#include "Animation/AnimInstance.h"
#include "Kismet/KismetSystemLibrary.h"
#include "TimerManager.h"

UPolarisCombatComponent::UPolarisCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UPolarisCombatComponent::BeginPlay()
{
	Super::BeginPlay();

	OwnerCharacter = Cast<APolarisBaseCharacter>(GetOwner());
	SpawnDefaultWeapon();

	if (UAbilitySystemComponent* ASC = OwnerCharacter ? OwnerCharacter->GetAbilitySystemComponent() : nullptr)
	{
		ASC->RegisterGameplayTagEvent(PolarisGameplayTags::State_Block_Aim, EGameplayTagEventType::NewOrRemoved)
			.AddUObject(this, &UPolarisCombatComponent::OnBlockAimTagChanged);
	}
}

void UPolarisCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!OwnerCharacter) return;

	UpdateWallCollisionTrace(DeltaTime);
	UpdateWeaponAimData(DeltaTime);
	UpdateSpreadRecovery(DeltaTime);
}

void UPolarisCombatComponent::SpawnDefaultWeapon()
{
	if (!DefaultWeaponClass || !OwnerCharacter || !GetWorld()) return;

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = OwnerCharacter;
	SpawnParams.Instigator = OwnerCharacter;

	CurrentWeapon = GetWorld()->SpawnActor<APolarisWeapon>(DefaultWeaponClass, SpawnParams);
	if (CurrentWeapon && OwnerCharacter->GetMesh())
	{
		UnequipWeapon();
	}
}

void UPolarisCombatComponent::ToggleEquipWeapon()
{
	if (!CurrentWeapon || bIsEquipping) return;

	if (bIsWeaponEquipped)
	{
		UnequipWeapon();
	}
	else
	{
		EquipWeapon();
	}
}

void UPolarisCombatComponent::EquipWeapon()
{
	if (!CurrentWeapon || !OwnerCharacter || !OwnerCharacter->GetMesh()) return;

	bIsWeaponEquipped = true;
	OwnerCharacter->SetOverlayState(EPolarisOverlayState::Rifle);

	UAnimInstance* AnimInstance = OwnerCharacter->GetMesh()->GetAnimInstance();
	if (EquipAnimMontage && AnimInstance)
	{
		bIsEquipping = true;
		AnimInstance->Montage_Play(EquipAnimMontage);

		FOnMontageEnded EndDelegate;
		EndDelegate.BindUObject(this, &UPolarisCombatComponent::OnEquipMontageEnded);
		AnimInstance->Montage_SetEndDelegate(EndDelegate, EquipAnimMontage);
	}
	else
	{
		AttachWeaponToHand();
	}
}

void UPolarisCombatComponent::UnequipWeapon()
{
	if (!CurrentWeapon || !OwnerCharacter || !OwnerCharacter->GetMesh()) return;

	if (OwnerCharacter->IsAiming())
	{
		StopAiming();
	}

	bIsEquipping = false;
	bIsWeaponEquipped = false;
	bIsFiring = false;
	bHipFireRotationActive = false;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(HipFireRotationTimerHandle);
	}

	OwnerCharacter->SetOverlayState(EPolarisOverlayState::Unarmed);
	OwnerCharacter->UpdateCharacterRotationMode();

	CurrentWeapon->AttachToComponent(
		OwnerCharacter->GetMesh(),
		FAttachmentTransformRules::SnapToTargetNotIncludingScale,
		WeaponHolsterSocketName
	);

	if (UAbilitySystemComponent* ASC = OwnerCharacter->GetAbilitySystemComponent())
	{
		if (OwnerCharacter->IsReloading())
		{
			FGameplayTagContainer ReloadTagContainer;
			ReloadTagContainer.AddTag(PolarisGameplayTags::Ability_Combat_Reload);
			ASC->CancelAbilities(&ReloadTagContainer);
		}
	}
}

void UPolarisCombatComponent::AttachWeaponToHand()
{
	if (!CurrentWeapon || !OwnerCharacter || !OwnerCharacter->GetMesh()) return;

	CurrentWeapon->AttachToComponent(
		OwnerCharacter->GetMesh(),
		FAttachmentTransformRules::SnapToTargetNotIncludingScale,
		WeaponAttachSocketName
	);
}

void UPolarisCombatComponent::OnEquipMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	bIsEquipping = false;

	if (bIsWeaponEquipped)
	{
		AttachWeaponToHand();
	}
}

void UPolarisCombatComponent::StartAiming()
{
	if (!OwnerCharacter || !IsWeaponEquipped() || OwnerCharacter->IsReloading()) return;

	UAbilitySystemComponent* ASC = OwnerCharacter->GetAbilitySystemComponent();
	if (!ASC || ASC->HasMatchingGameplayTag(PolarisGameplayTags::State_Block_Aim)) return;

	ASC->SetLooseGameplayTagCount(PolarisGameplayTags::State_Aiming, 1);

	OwnerCharacter->UpdateCharacterRotationMode();
}

void UPolarisCombatComponent::StopAiming()
{
	if (!OwnerCharacter) return;

	if (UAbilitySystemComponent* ASC = OwnerCharacter->GetAbilitySystemComponent())
	{
		ASC->SetLooseGameplayTagCount(PolarisGameplayTags::State_Aiming, 0);
	}

	OwnerCharacter->UpdateCharacterRotationMode();
}

void UPolarisCombatComponent::StartFiring()
{
	if (!OwnerCharacter || !IsWeaponEquipped() || OwnerCharacter->IsWeaponBlocked() || OwnerCharacter->IsReloading()) return;

	UAbilitySystemComponent* ASC = OwnerCharacter->GetAbilitySystemComponent();
	if (!ASC || ASC->HasMatchingGameplayTag(PolarisGameplayTags::State_Block_Fire)) return;

	bIsFiring = true;
	bHipFireRotationActive = true;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(HipFireRotationTimerHandle);
	}

	OwnerCharacter->UpdateCharacterRotationMode();

	FGameplayTagContainer FireTagContainer;
	FireTagContainer.AddTag(PolarisGameplayTags::Ability_Combat_Fire);
	ASC->TryActivateAbilitiesByTag(FireTagContainer);
}

void UPolarisCombatComponent::StopFiring()
{
	if (!OwnerCharacter) return;

	UAbilitySystemComponent* ASC = OwnerCharacter->GetAbilitySystemComponent();
	if (!ASC) return;

	bIsFiring = false;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			HipFireRotationTimerHandle,
			this,
			&UPolarisCombatComponent::OnHipFireRotationTimeout,
			HipFireRotationHoldTime,
			false
		);
	}

	FGameplayTagContainer FireTagContainer;
	FireTagContainer.AddTag(PolarisGameplayTags::Ability_Combat_Fire);
	ASC->CancelAbilities(&FireTagContainer);
}

void UPolarisCombatComponent::StartReloading()
{
	if (!OwnerCharacter || !IsWeaponEquipped() || OwnerCharacter->IsReloading()) return;

	UAbilitySystemComponent* ASC = OwnerCharacter->GetAbilitySystemComponent();
	if (!ASC || ASC->HasMatchingGameplayTag(PolarisGameplayTags::State_Block_Reload)) return;

	FGameplayTagContainer ReloadTagContainer;
	ReloadTagContainer.AddTag(PolarisGameplayTags::Ability_Combat_Reload);
	ASC->TryActivateAbilitiesByTag(ReloadTagContainer);
}

void UPolarisCombatComponent::OnHipFireRotationTimeout()
{
	bHipFireRotationActive = false;

	if (OwnerCharacter)
	{
		OwnerCharacter->UpdateCharacterRotationMode();
	}
}

void UPolarisCombatComponent::OnBlockAimTagChanged(const FGameplayTag CallbackTag, int32 NewCount)
{
	if (NewCount > 0 && OwnerCharacter && OwnerCharacter->IsAiming())
	{
		StopAiming();
	}
}

void UPolarisCombatComponent::UpdateWallCollisionTrace(float DeltaTime)
{
	UAbilitySystemComponent* ASC = OwnerCharacter->GetAbilitySystemComponent();

	if (OwnerCharacter->GetOverlayState() == EPolarisOverlayState::Unarmed)
	{
		WallProximityAlpha = FMath::FInterpTo(WallProximityAlpha, 0.0f, DeltaTime, 12.0f);
		if (ASC && OwnerCharacter->IsWeaponBlocked())
		{
			ASC->SetLooseGameplayTagCount(PolarisGameplayTags::State_WeaponBlocked, 0);
		}
		return;
	}

	const FVector StartLocation = OwnerCharacter->GetActorLocation()
		+ (OwnerCharacter->GetActorUpVector() * WeaponTraceHeightOffset)
		+ (OwnerCharacter->GetActorRightVector() * WeaponTraceRightOffset);

	FRotator TraceRotation = OwnerCharacter->GetActorRotation();
	if (OwnerCharacter->IsAiming())
	{
		TraceRotation.Pitch = FMath::ClampAngle(OwnerCharacter->GetControlRotation().Pitch, -45.0f, 45.0f);
	}

	const FVector EndLocation = StartLocation + (TraceRotation.Vector() * WeaponTraceDistance);

	TArray<AActor*> ActorsToIgnore;
	ActorsToIgnore.Add(OwnerCharacter);
	if (CurrentWeapon) ActorsToIgnore.Add(CurrentWeapon);

	const EDrawDebugTrace::Type DrawDebugType = bDrawDebugWallTrace
		? EDrawDebugTrace::ForOneFrame
		: EDrawDebugTrace::None;

	FHitResult HitResult;
	const bool bHit = UKismetSystemLibrary::SphereTraceSingle(
		OwnerCharacter,
		StartLocation,
		EndLocation,
		WeaponTraceRadius,
		UEngineTypes::ConvertToTraceType(ECC_Visibility),
		false,
		ActorsToIgnore,
		DrawDebugType,
		HitResult,
		true,
		FLinearColor::Green,
		FLinearColor::Red
	);

	float TargetAlpha = 0.0f;

	if (bHit && HitResult.bBlockingHit)
	{
		const float SurfaceDot = FVector::DotProduct(HitResult.ImpactNormal, FVector::UpVector);
		if (SurfaceDot < 0.7f)
		{
			const float MinWallDistance = 25.0f;
			TargetAlpha = FMath::GetMappedRangeValueClamped(
				FVector2D(MinWallDistance, WeaponTraceDistance),
				FVector2D(1.0f, 0.0f),
				HitResult.Distance
			);
		}
	}

	WallProximityAlpha = FMath::FInterpTo(WallProximityAlpha, TargetAlpha, DeltaTime, 15.0f);

	const bool bShouldBlock = WallProximityAlpha > 0.35f;
	if (ASC)
	{
		if (bShouldBlock != OwnerCharacter->IsWeaponBlocked())
		{
			ASC->SetLooseGameplayTagCount(PolarisGameplayTags::State_WeaponBlocked, bShouldBlock ? 1 : 0);
		}
	}
}

void UPolarisCombatComponent::UpdateWeaponAimData(float DeltaTime)
{
	const bool bCanAimBarrel = IsWeaponEquipped()
		&& !OwnerCharacter->IsReloading()
		&& !OwnerCharacter->IsWeaponBlocked()
		&& OwnerCharacter->ShouldOrientToCamera()
		&& OwnerCharacter->IsAlignedWithCamera(35.0f);

	const float TargetAlpha = bCanAimBarrel ? FMath::Clamp(1.0f - WallProximityAlpha, 0.0f, 1.0f) : 0.0f;
	WeaponAimAlpha = FMath::FInterpTo(WeaponAimAlpha, TargetAlpha, DeltaTime, 12.0f);

	AController* Controller = OwnerCharacter->GetController();
	USkeletalMeshComponent* Mesh = OwnerCharacter->GetMesh();

	if (!CurrentWeapon || !Mesh || !Controller || !IsWeaponEquipped())
	{
		return;
	}

	const FVector MuzzleWorldLoc = CurrentWeapon->GetMuzzleLocation();
	const FTransform MuzzleWorld(CurrentWeapon->GetMuzzleRotation(), MuzzleWorldLoc);
	const FTransform HandRWorld = Mesh->GetSocketTransform(FName("hand_r"), RTS_World);
	MuzzleRelativeToHandR = MuzzleWorld.GetRelativeTransform(HandRWorld);

	FVector ViewLoc;
	FRotator ViewRot;
	Controller->GetPlayerViewPoint(ViewLoc, ViewRot);
	const FVector ViewForward = ViewRot.Vector();

	const float TraceRange = CurrentWeapon->GetMaxRange();
	const float CamToMuzzleDist = FMath::Max(0.0f, FVector::DotProduct(MuzzleWorldLoc - ViewLoc, ViewForward));

	const FVector TraceStart = ViewLoc + (ViewForward * CamToMuzzleDist);
	const FVector TraceEnd = ViewLoc + (ViewForward * TraceRange);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(OwnerCharacter);
	QueryParams.AddIgnoredActor(CurrentWeapon);

	FHitResult Hit;
	const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_Visibility, QueryParams);

	const float RawDistFromMuzzle = (bHit && !Hit.bStartPenetrating)
		? FMath::Max(Hit.Distance, MinBarrelAimDistance)
		: FMath::Max(TraceRange - CamToMuzzleDist, MinBarrelAimDistance);

	const float TargetInvDist = 1.0f / RawDistFromMuzzle;
	SmoothedInvAimDist = FMath::FInterpTo(SmoothedInvAimDist, TargetInvDist, DeltaTime, AimConvergenceInterpSpeed);
	const float SmoothedDistFromMuzzle = 1.0f / FMath::Max(SmoothedInvAimDist, 0.0001f);

	const FVector WorldAimPoint = TraceStart + (ViewForward * SmoothedDistFromMuzzle);

	const FVector PivotLoc = HandRWorld.GetLocation();
	const FVector ToAimPoint = WorldAimPoint - PivotLoc;
	const float DistToAim = ToAimPoint.Size();
	FVector AimDirWS = (DistToAim > KINDA_SMALL_NUMBER) ? (ToAimPoint / DistToAim) : ViewForward;

	const float CosAngle = FMath::Clamp(FVector::DotProduct(ViewForward, AimDirWS), -1.0f, 1.0f);
	const float AngleDeg = FMath::RadiansToDegrees(FMath::Acos(CosAngle));

	if (AngleDeg > MaxBarrelAimAngleDeg)
	{
		const FVector RotAxis = FVector::CrossProduct(ViewForward, AimDirWS).GetSafeNormal();
		if (!RotAxis.IsNearlyZero())
		{
			AimDirWS = ViewForward.RotateAngleAxis(MaxBarrelAimAngleDeg, RotAxis);
		}
	}

	const FVector ClampedWorldAimPoint = PivotLoc + (AimDirWS * FMath::Max(DistToAim, MinBarrelAimDistance));
	AimTargetCS = Mesh->GetComponentTransform().InverseTransformPosition(ClampedWorldAimPoint);
}

void UPolarisCombatComponent::UpdateSpreadRecovery(float DeltaTime)
{
	UPolarisCombatAttributeSet* CombatAttr = OwnerCharacter->GetCombatAttributeSet();
	if (!CombatAttr || !CurrentWeapon) return;

	const float TargetSpread = OwnerCharacter->IsAiming()
		? CurrentWeapon->GetADSBaseSpread()
		: CurrentWeapon->GetHipBaseSpread();
	const float CurrentSpread = CombatAttr->GetWeaponSpread();

	if (!FMath::IsNearlyEqual(CurrentSpread, TargetSpread, 0.01f))
	{
		const float InterpedSpread = FMath::FInterpTo(CurrentSpread, TargetSpread, DeltaTime, CurrentWeapon->GetSpreadRecoveryRate());
		CombatAttr->SetWeaponSpread(InterpedSpread);
	}
}

bool UPolarisCombatComponent::ShouldUseLeftHandIK() const
{
	return OwnerCharacter != nullptr
		&& IsWeaponEquipped()
		&& !OwnerCharacter->IsReloading()
		&& OwnerCharacter->GetOverlayState() == EPolarisOverlayState::Rifle;
}

FTransform UPolarisCombatComponent::GetLeftHandIKTransformCS() const
{
	if (CurrentWeapon && OwnerCharacter && OwnerCharacter->GetMesh())
	{
		const FTransform LeftHandToWeapon = CurrentWeapon->GetLeftHandIKTransform();
		const FTransform WeaponToHandR = OwnerCharacter->GetMesh()->GetSocketTransform(WeaponAttachSocketName, RTS_ParentBoneSpace);

		return LeftHandToWeapon * WeaponToHandR;
	}
	return FTransform::Identity;
}