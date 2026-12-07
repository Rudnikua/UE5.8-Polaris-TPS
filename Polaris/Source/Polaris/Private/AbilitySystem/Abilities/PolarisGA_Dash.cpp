#include "AbilitySystem/Abilities/PolarisGA_Dash.h"
#include "Abilities/Tasks/AbilityTask_ApplyRootMotionConstantForce.h"
#include "AbilitySystem/PolarisGameplayTags.h"
#include "Characters/PolarisBaseCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"
#include "Animation/AnimInstance.h"
#include "NiagaraFunctionLibrary.h"
#include "Kismet/GameplayStatics.h"

UPolarisGA_Dash::UPolarisGA_Dash()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	FGameplayTagContainer AssetTags;
	AssetTags.AddTag(PolarisGameplayTags::Ability_Mobility_Dash);
	SetAssetTags(AssetTags);

	ActivationOwnedTags.AddTag(PolarisGameplayTags::State_Action_Dashing);
	ActivationOwnedTags.AddTag(PolarisGameplayTags::State_Block_Fire);
	ActivationOwnedTags.AddTag(PolarisGameplayTags::State_Block_Reload);
	ActivationOwnedTags.AddTag(PolarisGameplayTags::State_Block_Aim);
	ActivationOwnedTags.AddTag(PolarisGameplayTags::State_Block_StaminaRegen);

	ActivationBlockedTags.AddTag(PolarisGameplayTags::State_Action_Dashing);
	ActivationBlockedTags.AddTag(PolarisGameplayTags::State_Block_Dash);

	CancelAbilitiesWithTag.AddTag(PolarisGameplayTags::Ability_Combat_Fire);
	CancelAbilitiesWithTag.AddTag(PolarisGameplayTags::Ability_Combat_Reload);
}

bool UPolarisGA_Dash::CanActivateAbility(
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
	const UCharacterMovementComponent* MoveComp = Character ? Character->GetCharacterMovement() : nullptr;
	if (!MoveComp)
	{
		return false;
	}

	if (!bAllowAirDash && MoveComp->IsFalling())
	{
		return false;
	}

	return true;
}

void UPolarisGA_Dash::ActivateAbility(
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
	if (!Character)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	const FVector DashDirection = CalculateDashDirection(Character);

	if (DashMontage)
	{
		if (UAnimInstance* AnimInstance = Character->GetMesh() ? Character->GetMesh()->GetAnimInstance() : nullptr)
		{
			AnimInstance->Montage_Play(DashMontage);
		}
	}

	if (DashVFX)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(),
			DashVFX,
			Character->GetActorLocation(),
			DashDirection.Rotation()
		);
	}

	if (DashSound)
	{
		UGameplayStatics::PlaySoundAtLocation(GetWorld(), DashSound, Character->GetActorLocation());
	}

	UAbilityTask_ApplyRootMotionConstantForce* DashTask =
		UAbilityTask_ApplyRootMotionConstantForce::ApplyRootMotionConstantForce(
			this,
			FName("PolarisDashForce"),
			DashDirection,
			DashStrength,
			DashDuration,
			false,
			DashStrengthCurve,
			ERootMotionFinishVelocityMode::ClampVelocity,
			FVector::ZeroVector,
			DashEndClampVelocity,
			true
		);

	if (!DashTask)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	DashTask->OnFinish.AddDynamic(this, &UPolarisGA_Dash::OnDashFinished);
	DashTask->ReadyForActivation();
}

FVector UPolarisGA_Dash::CalculateDashDirection(const APolarisBaseCharacter* Character) const
{
	if (!Character) return FVector::ForwardVector;

	FVector Direction = FVector::ZeroVector;

	if (const UCharacterMovementComponent* MoveComp = Character->GetCharacterMovement())
	{
		Direction = MoveComp->GetCurrentAcceleration();
		Direction.Z = 0.0f;
	}

	if (Direction.IsNearlyZero())
	{
		Direction = Character->GetLastMovementInputVector();
		Direction.Z = 0.0f;
	}

	if (Direction.IsNearlyZero())
	{
		Direction = Character->GetActorForwardVector();
		Direction.Z = 0.0f;
	}

	return Direction.GetSafeNormal();
}

void UPolarisGA_Dash::OnDashFinished()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}