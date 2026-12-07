#include "AbilitySystem/Abilities/PolarisGA_Reload.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "AbilitySystem/PolarisCombatAttributeSet.h"
#include "AbilitySystem/PolarisGameplayTags.h"
#include "Characters/PolarisBaseCharacter.h"
#include "Components/PolarisCombatComponent.h"
#include "Weapons/PolarisWeapon.h"

UPolarisGA_Reload::UPolarisGA_Reload()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	FGameplayTagContainer AssetTags;
	AssetTags.AddTag(PolarisGameplayTags::Ability_Combat_Reload);
	SetAssetTags(AssetTags);

	ActivationOwnedTags.AddTag(PolarisGameplayTags::State_Action_Reloading);
	ActivationOwnedTags.AddTag(PolarisGameplayTags::State_Block_Fire);
	ActivationOwnedTags.AddTag(PolarisGameplayTags::State_Block_Aim);

	ActivationBlockedTags.AddTag(PolarisGameplayTags::State_Action_Reloading);
	ActivationBlockedTags.AddTag(PolarisGameplayTags::State_Block_Reload);

	CancelAbilitiesWithTag.AddTag(PolarisGameplayTags::Ability_Combat_Fire);
}

bool UPolarisGA_Reload::CanActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags,
	const FGameplayTagContainer* TargetTags,
	FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}

	const APolarisBaseCharacter* Character = Cast<APolarisBaseCharacter>(ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr);
	const UPolarisCombatComponent* CombatComp = Character ? Character->GetCombatComponent() : nullptr;
	if (!CombatComp || !CombatComp->IsWeaponEquipped())
	{
		return false;
	}

	const UPolarisCombatAttributeSet* CombatAttr = Character->GetCombatAttributeSet();
	if (!CombatAttr)
	{
		return false;
	}

	const bool bNeedsReload = CombatAttr->GetMagazineAmmo() < CombatAttr->GetMaxMagazineAmmo();
	const bool bHasReserve = CombatAttr->GetReserveAmmo() > 0.0f;

	return bNeedsReload && bHasReserve;
}

void UPolarisGA_Reload::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	bAmmoCommitted = false;

	APolarisBaseCharacter* Character = Cast<APolarisBaseCharacter>(GetAvatarActorFromActorInfo());
	UPolarisCombatComponent* CombatComp = Character ? Character->GetCombatComponent() : nullptr;
	APolarisWeapon* Weapon = CombatComp ? CombatComp->GetCurrentWeapon() : nullptr;

	if (!Character || !CombatComp || !Weapon)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	CombatComp->StopAiming();

	UAnimMontage* ReloadMontage = Weapon->GetReloadAnimMontage();
	if (!ReloadMontage)
	{
		CommitAmmoReload();
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	UAbilityTask_WaitGameplayEvent* WaitEventTask = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(
		this,
		PolarisGameplayTags::Event_Montage_ReloadCommit,
		nullptr,
		true
	);
	WaitEventTask->EventReceived.AddDynamic(this, &UPolarisGA_Reload::OnReloadCommitEvent);
	WaitEventTask->ReadyForActivation();

	UAbilityTask_PlayMontageAndWait* MontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
		this,
		NAME_None,
		ReloadMontage,
		1.0f,
		NAME_None,
		true
	);
	MontageTask->OnBlendOut.AddDynamic(this, &UPolarisGA_Reload::OnMontageBlendOut);
	MontageTask->OnCompleted.AddDynamic(this, &UPolarisGA_Reload::OnMontageBlendOut);
	MontageTask->OnInterrupted.AddDynamic(this, &UPolarisGA_Reload::OnMontageCancelled);
	MontageTask->OnCancelled.AddDynamic(this, &UPolarisGA_Reload::OnMontageCancelled);
	MontageTask->ReadyForActivation();
}

void UPolarisGA_Reload::OnReloadCommitEvent(FGameplayEventData Payload)
{
	CommitAmmoReload();
}

void UPolarisGA_Reload::OnMontageBlendOut()
{
	if (!bAmmoCommitted)
	{
		CommitAmmoReload();
	}

	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UPolarisGA_Reload::OnMontageCancelled()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
}

void UPolarisGA_Reload::CommitAmmoReload()
{
	if (bAmmoCommitted) return;

	APolarisBaseCharacter* Character = Cast<APolarisBaseCharacter>(GetAvatarActorFromActorInfo());
	UPolarisCombatAttributeSet* CombatAttr = Character ? Character->GetCombatAttributeSet() : nullptr;
	if (!CombatAttr) return;

	const float CurrentMag = CombatAttr->GetMagazineAmmo();
	const float MaxMag = CombatAttr->GetMaxMagazineAmmo();
	const float Reserve = CombatAttr->GetReserveAmmo();

	const float AmmoNeeded = FMath::Max(0.0f, MaxMag - CurrentMag);
	const float AmmoToLoad = FMath::Min(AmmoNeeded, Reserve);

	if (AmmoToLoad > 0.0f)
	{
		CombatAttr->SetMagazineAmmo(CurrentMag + AmmoToLoad);
		CombatAttr->SetReserveAmmo(Reserve - AmmoToLoad);
	}

	bAmmoCommitted = true;

	UE_LOG(LogTemp, Log, TEXT("[GA_Reload] Reload committed | Mag: %.0f/%.0f | Reserve: %.0f"),
		CombatAttr->GetMagazineAmmo(), MaxMag, CombatAttr->GetReserveAmmo());
}