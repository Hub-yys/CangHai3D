#include "CangHaiAttributeComponent.h"

UCangHaiAttributeComponent::UCangHaiAttributeComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UCangHaiAttributeComponent::ResetDefaults()
{
	MaxHP = 100.f;
	HP = MaxHP;
	MaxStamina = 100.f;
	Stamina = MaxStamina;
	MaxMP = 60.f;
	MP = MaxMP;
	TimeSinceStaminaUse = 100.f;
}

void UCangHaiAttributeComponent::RestoreAll()
{
	HP = MaxHP;
	Stamina = MaxStamina;
	MP = MaxMP;
	TimeSinceStaminaUse = 100.f;
}

bool UCangHaiAttributeComponent::ConsumeStamina(float Cost)
{
	if (Cost <= 0.f)
	{
		return true;
	}
	if (Stamina < Cost)
	{
		return false;
	}
	Stamina = FMath::Max(0.f, Stamina - Cost);
	TimeSinceStaminaUse = 0.f;
	return true;
}

bool UCangHaiAttributeComponent::ConsumeMP(float Cost)
{
	if (Cost <= 0.f)
	{
		return true;
	}
	if (MP < Cost)
	{
		return false;
	}
	MP = FMath::Max(0.f, MP - Cost);
	return true;
}

float UCangHaiAttributeComponent::ApplyDamage(float Damage)
{
	if (Damage <= 0.f)
	{
		return 0.f;
	}
	const float Before = HP;
	HP = FMath::Max(0.f, HP - Damage);
	return Before - HP;
}

void UCangHaiAttributeComponent::Heal(float HpDelta, float MpDelta)
{
	if (HpDelta > 0.f)
	{
		HP = FMath::Min(MaxHP, HP + HpDelta);
	}
	if (MpDelta > 0.f)
	{
		MP = FMath::Min(MaxMP, MP + MpDelta);
	}
}

void UCangHaiAttributeComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (HP <= 0.f)
	{
		return;
	}
	TimeSinceStaminaUse += DeltaTime;
	if (TimeSinceStaminaUse >= StaminaRegenDelay && Stamina < MaxStamina)
	{
		Stamina = FMath::Min(MaxStamina, Stamina + StaminaRegenPerSec * DeltaTime);
	}
	if (MP < MaxMP)
	{
		MP = FMath::Min(MaxMP, MP + MPRegenPerSec * DeltaTime);
	}
}
