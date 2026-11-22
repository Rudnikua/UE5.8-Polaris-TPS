#include "AbilitySystem/Abilities/PolarisGA_FireWeapon.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "AbilitySystem/PolarisCombatAttributeSet.h"
#include "AbilitySystem/PolarisGameplayTags.h"
#include "Characters/PolarisBaseCharacter.h"
#include "Weapons/PolarisWeapon.h"
#include "DrawDebugHelpers.h"
#include "Animation/AnimInstance.h"

UPolarisGA_FireWeapon::UPolarisGA_FireWeapon()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	FGameplayTagContainer AssetTags;
	AssetTags.AddTag(PolarisGameplayTags::Ability_Combat_Fire);
	SetAssetTags(AssetTags);

	ActivationOwnedTags.AddTag(PolarisGameplayTags::State_Action_Firing);

	ActivationBlockedTags.AddTag(PolarisGameplayTags::State_WeaponBlocked);
	ActivationBlockedTags.AddTag(PolarisGameplayTags::State_Action_Reloading);
}

bool UPolarisGA_FireWeapon::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}

	const APolarisBaseCharacter* Character = Cast<APolarisBaseCharacter>(ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr);
	if (!Character || !Character->IsWeaponEquipped())
	{
		return false;
	}

	const UPolarisCombatAttributeSet* CombatAttr = Character->GetCombatAttributeSet();
	return CombatAttr && CombatAttr->GetMagazineAmmo() > 0.0f;
}

void UPolarisGA_FireWeapon::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	FireShot();
}

void UPolarisGA_FireWeapon::FireShot()
{
	APolarisBaseCharacter* Character = Cast<APolarisBaseCharacter>(GetAvatarActorFromActorInfo());
	APolarisWeapon* Weapon = Character ? Character->GetCurrentWeapon() : nullptr;
	UPolarisCombatAttributeSet* CombatAttr = Character ? Character->GetCombatAttributeSet() : nullptr;

	if (!Character || !Weapon || !CombatAttr || !Character->IsWeaponEquipped() || CombatAttr->GetMagazineAmmo() <= 0.0f)
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
		return;
	}

	if (GetAbilitySystemComponentFromActorInfo()->HasMatchingGameplayTag(PolarisGameplayTags::State_WeaponBlocked))
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	if (!Character->IsAlignedWithCamera(55.0f))
	{
		UAbilityTask_WaitDelay* AlignWaitTask = UAbilityTask_WaitDelay::WaitDelay(this, 0.04f);
		AlignWaitTask->OnFinish.AddDynamic(this, &UPolarisGA_FireWeapon::OnFireDelayFinished);
		AlignWaitTask->ReadyForActivation();
		return;
	}

	FHitResult FinalHit;
	if (PerformHitscanTrace(Character, Weapon, FinalHit))
	{
		const float HitDistance = FVector::Dist(Weapon->GetMuzzleLocation(), FinalHit.ImpactPoint);
		const float FinalDamage = CalculateFalloffDamage(CombatAttr->GetBaseDamage(), HitDistance, Weapon);

		ApplyDamageToTarget(FinalHit, FinalDamage);

		if (bDrawDebugTrace)
		{
			UE_LOG(LogTemp, Log, TEXT("[GA_FireWeapon] Hit: %s | Dist: %.1fm | Damage: %.1f | Spread: %.2f deg"),
				*GetNameSafe(FinalHit.GetActor()), HitDistance / 100.0f, FinalDamage, CombatAttr->GetWeaponSpread());
		}
	}

	ConsumeAmmoAndExpandSpread(Character, Weapon);

	Character->ApplyWeaponRecoil();

	if (UAnimMontage* FireMontage = Weapon->GetFireAnimMontage())
	{
		if (UAnimInstance* AnimInstance = Character->GetMesh() ? Character->GetMesh()->GetAnimInstance() : nullptr)
		{
			AnimInstance->Montage_Play(FireMontage);
		}
	}

	const float TimeBetweenShots = Weapon->GetTimeBetweenShots();

	if (Weapon->IsFullAuto() && CombatAttr->GetMagazineAmmo() > 0.0f)
	{
		UAbilityTask_WaitDelay* WaitDelayTask = UAbilityTask_WaitDelay::WaitDelay(this, TimeBetweenShots);
		WaitDelayTask->OnFinish.AddDynamic(this, &UPolarisGA_FireWeapon::OnFireDelayFinished);
		WaitDelayTask->ReadyForActivation();
	}
	else
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
	}
}

bool UPolarisGA_FireWeapon::PerformHitscanTrace(APolarisBaseCharacter* Character, APolarisWeapon* Weapon, FHitResult& OutHit) const
{
	UWorld* World = GetWorld();
	AController* Controller = Character->GetController();
	if (!World || !Controller) return false;

	FVector ViewLoc;
	FRotator ViewRot;
	Controller->GetPlayerViewPoint(ViewLoc, ViewRot);

	const float CurrentSpreadDeg = Character->GetCombatAttributeSet()->GetWeaponSpread();
	const FVector AimDir = FMath::VRandCone(ViewRot.Vector(), FMath::DegreesToRadians(CurrentSpreadDeg));
	
	const float MaxRange = Weapon->GetMaxRange();
	const FVector CameraTraceEnd = ViewLoc + (AimDir * MaxRange);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(Character);
	QueryParams.AddIgnoredActor(Weapon);
	QueryParams.bReturnPhysicalMaterial = true; // Готовий фундамент під Impact surface detection (пункт 5 Phase 2)

	const FVector MuzzleLoc = Weapon->GetMuzzleLocation();
	const float CamToMuzzleDist = FMath::Max(0.0f, FVector::DotProduct(MuzzleLoc - ViewLoc, ViewRot.Vector()));
	const FVector CameraTraceStart = ViewLoc + (AimDir * CamToMuzzleDist);

	FHitResult CameraHit;
	const bool bCameraHit = World->LineTraceSingleByChannel(CameraHit, CameraTraceStart, CameraTraceEnd, ECC_Visibility, QueryParams);
	const FVector AimPoint = bCameraHit ? CameraHit.ImpactPoint : CameraTraceEnd;

	const FVector MuzzleDir = (AimPoint - MuzzleLoc).GetSafeNormal();
	const FVector MuzzleTraceEnd = MuzzleLoc + (MuzzleDir * (FVector::Dist(MuzzleLoc, AimPoint) + 25.0f));

	const bool bMuzzleHit = World->LineTraceSingleByChannel(OutHit, MuzzleLoc, MuzzleTraceEnd, ECC_Visibility, QueryParams);

	if (bDrawDebugTrace)
	{
		DrawDebugLine(World, MuzzleLoc, bMuzzleHit ? OutHit.ImpactPoint : MuzzleTraceEnd, FColor::Orange, false, 1.5f, 0, 0.8f);
		if (bMuzzleHit)
		{
			DrawDebugSphere(World, OutHit.ImpactPoint, 5.0f, 8, FColor::Red, false, 1.5f);
		}
	}

	return bMuzzleHit;
}

float UPolarisGA_FireWeapon::CalculateFalloffDamage(float BaseDamage, float HitDistance, const APolarisWeapon* Weapon) const
{
	const float EffectiveRange = Weapon->GetDamageFalloffStart();
	const float MaxRange = Weapon->GetMaxRange();
	const float MinMultiplier = Weapon->GetMinDamageMultiplier();

	const float DamageMultiplier = FMath::GetMappedRangeValueClamped(
		FVector2D(EffectiveRange, MaxRange),
		FVector2D(1.0f, MinMultiplier),
		HitDistance
	);

	return BaseDamage * DamageMultiplier;
}

void UPolarisGA_FireWeapon::ApplyDamageToTarget(const FHitResult& HitResult, float FinalDamage)
{
	if (!DamageEffectClass || !HitResult.GetActor()) return;

	UAbilitySystemComponent* SourceASC = GetAbilitySystemComponentFromActorInfo();
	UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(HitResult.GetActor());

	if (SourceASC && TargetASC)
	{
		FGameplayEffectContextHandle ContextHandle = SourceASC->MakeEffectContext();
		ContextHandle.AddHitResult(HitResult);

		FGameplayEffectSpecHandle SpecHandle = SourceASC->MakeOutgoingSpec(DamageEffectClass, GetAbilityLevel(), ContextHandle);
		if (SpecHandle.IsValid())
		{
			SpecHandle.Data->SetSetByCallerMagnitude(PolarisGameplayTags::Data_Damage, -FinalDamage);
			SourceASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), TargetASC);
		}
	}
}

void UPolarisGA_FireWeapon::ConsumeAmmoAndExpandSpread(APolarisBaseCharacter* Character, const APolarisWeapon* Weapon)
{
	UPolarisCombatAttributeSet* CombatAttr = Character->GetCombatAttributeSet();
	if (!CombatAttr) return;

	const float NewAmmo = FMath::Max(CombatAttr->GetMagazineAmmo() - 1.0f, 0.0f);
	CombatAttr->SetMagazineAmmo(NewAmmo);

	const bool bAiming = GetAbilitySystemComponentFromActorInfo()->HasMatchingGameplayTag(PolarisGameplayTags::State_Aiming);
	const float SpreadAdd = bAiming ? (Weapon->GetSpreadPerShot() * 0.5f) : Weapon->GetSpreadPerShot();
	const float NewSpread = FMath::Clamp(CombatAttr->GetWeaponSpread() + SpreadAdd, 0.0f, Weapon->GetMaxSpread());
	CombatAttr->SetWeaponSpread(NewSpread);
}

void UPolarisGA_FireWeapon::OnFireDelayFinished()
{
	FireShot();
}