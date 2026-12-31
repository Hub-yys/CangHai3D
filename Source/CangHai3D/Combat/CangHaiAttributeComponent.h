#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CangHaiAttributeComponent.generated.h"

// =====================================================================
//  属性组件：气血 / 精力 / 内力（3D 版只剩这三条资源）
//  - 精力：攻击、闪步、格挡消耗；停手片刻后自动回复
//  - 内力：流云斩消耗；缓慢回复
// =====================================================================
UCLASS(ClassGroup = (CangHai), meta = (BlueprintSpawnableComponent))
class CANGHAI3D_API UCangHaiAttributeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCangHaiAttributeComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	float MaxHP = 100.f;
	float HP = 100.f;
	float MaxStamina = 100.f;
	float Stamina = 100.f;
	float MaxMP = 60.f;
	float MP = 60.f;

	float StaminaRegenPerSec = 24.f;
	float MPRegenPerSec = 2.5f;
	float StaminaRegenDelay = 0.55f;

	bool ConsumeStamina(float Cost);
	bool ConsumeMP(float Cost);
	/** 返回实际扣血 */
	float ApplyDamage(float Damage);
	void Heal(float HpDelta, float MpDelta = 0.f);
	void RestoreAll();
	void ResetDefaults();

	bool IsDead() const { return HP <= 0.f; }

	float GetHPRatio() const { return MaxHP > 0.f ? FMath::Clamp(HP / MaxHP, 0.f, 1.f) : 0.f; }
	float GetStaminaRatio() const { return MaxStamina > 0.f ? FMath::Clamp(Stamina / MaxStamina, 0.f, 1.f) : 0.f; }
	float GetMPRatio() const { return MaxMP > 0.f ? FMath::Clamp(MP / MaxMP, 0.f, 1.f) : 0.f; }

	void NotifyStaminaUsed() { TimeSinceStaminaUse = 0.f; }

private:
	float TimeSinceStaminaUse = 100.f;
};
