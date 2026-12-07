#include "AbilitySystem/Abilities/PolarisGA_OverloadShield.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/PolarisAttributeSet.h"
#include "AbilitySystem/PolarisGameplayTags.h"
#include "Characters/PolarisBaseCharacter.h"
#include "NiagaraFunctionLibrary.h"
#include "Kismet/GameplayStatics.h"

UPolarisGA_OverloadShield::UPolarisGA_OverloadShield()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	FGameplayTagContainer AssetTags;
	AssetTags.AddTag(PolarisGameplayTags::Ability_Defense_OverloadShield);
	SetAssetTags(AssetTags);

	ActivationBlockedTags.AddTag(PolarisGameplayTags::State_Buff_OverloadShield);
}

bool UPolarisGA_OverloadShield::CanActivateAbility(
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
	const UPolarisAttributeSet* AttrSet = Character ? Character->GetAttributeSet() : nullptr;
	if (!AttrSet)
	{
		return false;
	}

	if (!bAllowActivateAtFullShield && AttrSet->GetShield() >= AttrSet->GetMaxShield())
	{
		return false;
	}

	return true;
}

void UPolarisGA_OverloadShield::ActivateAbility(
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

	APolarisBaseCharacter* Character = Cast<APolarisBaseCharacter>(GetAvatarActorFromActorInfo());
	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	UPolarisAttributeSet* AttrSet = Character ? Character->GetAttributeSet() : nullptr;

	if (!Character || !ASC || !AttrSet)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (SpeedBoostEffectClass)
	{
		FGameplayEffectContextHandle ContextHandle = ASC->MakeEffectContext();
		ContextHandle.AddSourceObject(Character);

		FGameplayEffectSpecHandle SpecHandle = ASC->MakeOutgoingSpec(SpeedBoostEffectClass, GetAbilityLevel(), ContextHandle);
		if (SpecHandle.IsValid())
		{
			ASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
		}
	}

	if (ShieldRestoreEffectClass)
	{
		FGameplayEffectContextHandle ContextHandle = ASC->MakeEffectContext();
		ContextHandle.AddSourceObject(Character);

		FGameplayEffectSpecHandle SpecHandle = ASC->MakeOutgoingSpec(ShieldRestoreEffectClass, GetAbilityLevel(), ContextHandle);
		if (SpecHandle.IsValid())
		{
			ASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
		}
	}
	else
	{
		AttrSet->SetShield(AttrSet->GetMaxShield());
	}

	if (ActivationVFX && Character->GetMesh())
	{
		UNiagaraFunctionLibrary::SpawnSystemAttached(
			ActivationVFX,
			Character->GetMesh(),
			VFXAttachSocketName,
			FVector::ZeroVector,
			FRotator::ZeroRotator,
			EAttachLocation::SnapToTarget,
			true
		);
	}

	if (ActivationSound)
	{
		UGameplayStatics::PlaySoundAtLocation(GetWorld(), ActivationSound, Character->GetActorLocation());
	}

	UE_LOG(LogTemp, Log, TEXT("[GA_OverloadShield] Activated | Shield: %.1f/%.1f | SpeedMult: %.2f"),
		AttrSet->GetShield(), AttrSet->GetMaxShield(), AttrSet->GetMoveSpeedMultiplier());

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}