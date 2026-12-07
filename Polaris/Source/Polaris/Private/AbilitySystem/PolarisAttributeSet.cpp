#include "AbilitySystem/PolarisAttributeSet.h"
#include "GameplayEffectExtension.h"

UPolarisAttributeSet::UPolarisAttributeSet()
{
	InitMaxHealth(100.0f);
	InitHealth(100.0f);

	InitShield(100.0f);
	InitMaxShield(100.0f);

	InitMaxStamina(100.0f);
	InitStamina(100.0f);

	InitMoveSpeedMultiplier(1.0f);
	InitIncomingDamage(0.0f);
}

void UPolarisAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	if (Attribute == GetHealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxHealth());
	}
	else if (Attribute == GetShieldAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxShield());
	}
	else if (Attribute == GetStaminaAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxStamina());
	}
	else if (Attribute == GetMoveSpeedMultiplierAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, 3.0f);
	}
}

void UPolarisAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	const FGameplayAttribute& ModifiedAttribute = Data.EvaluatedData.Attribute;

	if (ModifiedAttribute == GetHealthAttribute())
	{
		SetHealth(FMath::Clamp(GetHealth(), 0.0f, GetMaxHealth()));
	}
	else if (ModifiedAttribute == GetShieldAttribute())
	{
		SetShield(FMath::Clamp(GetShield(), 0.0f, GetMaxShield()));
	}
	else if (ModifiedAttribute == GetStaminaAttribute())
	{
		SetStamina(FMath::Clamp(GetStamina(), 0.0f, GetMaxStamina()));
	}
	else if (ModifiedAttribute == GetIncomingDamageAttribute())
	{
		const float LocalIncomingDamage = FMath::Abs(GetIncomingDamage());
		SetIncomingDamage(0.0f);

		if (LocalIncomingDamage > 0.0f)
		{
			float RemainingDamage = LocalIncomingDamage;

			const float CurrentShield = GetShield();
			if (CurrentShield > 0.0f)
			{
				const float ShieldAbsorbed = FMath::Min(CurrentShield, RemainingDamage);
				SetShield(FMath::Clamp(CurrentShield - ShieldAbsorbed, 0.0f, GetMaxShield()));
				RemainingDamage -= ShieldAbsorbed;
			}

			if (RemainingDamage > 0.0f)
			{
				const float NewHealth = FMath::Clamp(GetHealth() - RemainingDamage, 0.0f, GetMaxHealth());
				SetHealth(NewHealth);
			}

			UE_LOG(LogTemp, Log, TEXT("[PolarisAttributeSet] Damage: %.1f | Shield: %.1f/%.1f | Health: %.1f/%.1f"),
				LocalIncomingDamage, GetShield(), GetMaxShield(), GetHealth(), GetMaxHealth());
		}
	}
}