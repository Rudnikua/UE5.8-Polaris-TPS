#include "Characters/PolarisBaseCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "AbilitySystemComponent.h"
#include "Abilities/GameplayAbility.h"
#include "GameplayEffect.h"
#include "GameplayEffectTypes.h"
#include "AbilitySystem/PolarisAttributeSet.h"
#include "AbilitySystem/PolarisCombatAttributeSet.h"
#include "AbilitySystem/PolarisGameplayTags.h"
#include "Components/PolarisCombatComponent.h"

APolarisBaseCharacter::APolarisBaseCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->bUseControllerDesiredRotation = false;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, DefaultRotationRateYaw, 0.0f);
	GetCharacterMovement()->MaxWalkSpeed = DefaultWalkSpeed;

	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	AttributeSet = CreateDefaultSubobject<UPolarisAttributeSet>(TEXT("AttributeSet"));
	CombatAttributeSet = CreateDefaultSubobject<UPolarisCombatAttributeSet>(TEXT("CombatAttributeSet"));

	CombatComponent = CreateDefaultSubobject<UPolarisCombatComponent>(TEXT("CombatComponent"));
}

UAbilitySystemComponent* APolarisBaseCharacter::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void APolarisBaseCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this, this);

		if (!bGASInitialized)
		{
			bGASInitialized = true;

			GiveStartupAbilities();
			ApplyStartupEffects();

			if (AttributeSet)
			{
				AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(AttributeSet->GetMoveSpeedMultiplierAttribute())
					.AddUObject(this, &APolarisBaseCharacter::OnMoveSpeedMultiplierChanged);
			}
		}
	}
}

void APolarisBaseCharacter::GiveStartupAbilities()
{
	if (!AbilitySystemComponent) return;

	for (const TSubclassOf<UGameplayAbility>& AbilityClass : StartupAbilities)
	{
		if (AbilityClass)
		{
			FGameplayAbilitySpec AbilitySpec(AbilityClass, 1);
			AbilitySystemComponent->GiveAbility(AbilitySpec);
		}
	}
}

void APolarisBaseCharacter::ApplyStartupEffects()
{
	if (!AbilitySystemComponent) return;

	FGameplayEffectContextHandle ContextHandle = AbilitySystemComponent->MakeEffectContext();
	ContextHandle.AddSourceObject(this);

	for (const TSubclassOf<UGameplayEffect>& EffectClass : StartupEffects)
	{
		if (EffectClass)
		{
			FGameplayEffectSpecHandle SpecHandle = AbilitySystemComponent->MakeOutgoingSpec(EffectClass, 1.0f, ContextHandle);
			if (SpecHandle.IsValid())
			{
				AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
			}
		}
	}
}

void APolarisBaseCharacter::OnMoveSpeedMultiplierChanged(const FOnAttributeChangeData& Data)
{
	UpdateCharacterRotationMode();
}

void APolarisBaseCharacter::UpdateCharacterRotationMode()
{
	const bool bOrientToCam = ShouldOrientToCamera();

	bUseControllerRotationYaw = false;

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		const float BaseWalkSpeed = bOrientToCam ? CombatWalkSpeed : DefaultWalkSpeed;
		const float SpeedMultiplier = AttributeSet ? AttributeSet->GetMoveSpeedMultiplier() : 1.0f;

		MoveComp->bOrientRotationToMovement = !bOrientToCam;
		MoveComp->bUseControllerDesiredRotation = bOrientToCam;
		MoveComp->RotationRate = FRotator(0.0f, bOrientToCam ? CombatRotationRateYaw : DefaultRotationRateYaw, 0.0f);
		MoveComp->MaxWalkSpeed = BaseWalkSpeed * SpeedMultiplier;
	}
}

bool APolarisBaseCharacter::IsAlignedWithCamera(float MaxAngleDeg) const
{
	if (!Controller) return true;

	const float ControlYaw = Controller->GetControlRotation().Yaw;
	const float ActorYaw = GetActorRotation().Yaw;
	const float DeltaYaw = FMath::Abs(FMath::FindDeltaAngleDegrees(ActorYaw, ControlYaw));

	return DeltaYaw <= MaxAngleDeg;
}

bool APolarisBaseCharacter::IsAiming() const
{
	return AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(PolarisGameplayTags::State_Aiming);
}

bool APolarisBaseCharacter::IsReloading() const
{
	return AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(PolarisGameplayTags::State_Action_Reloading);
}

bool APolarisBaseCharacter::IsWeaponBlocked() const
{
	return AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(PolarisGameplayTags::State_WeaponBlocked);
}

bool APolarisBaseCharacter::IsDashing() const
{
	return AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(PolarisGameplayTags::State_Action_Dashing);
}

bool APolarisBaseCharacter::ShouldOrientToCamera() const
{
	return IsAiming() || (CombatComponent && CombatComponent->IsInCombatRotation());
}

FRotator APolarisBaseCharacter::GetAimOffsets() const
{
	const FRotator ControlRotation = GetControlRotation();
	const FRotator ActorRotation = GetActorRotation();

	return (ControlRotation - ActorRotation).GetNormalized();
}