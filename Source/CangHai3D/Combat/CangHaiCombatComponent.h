#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CangHaiCombatComponent.generated.h"

class ACangHaiCharacter;
class ACangHaiEnemy;

// 玩家战斗状态机
enum class EPlayerCombatState : uint8
{
	Idle,
	LightAttack,
	HeavyAttack,
	Skill,
	Dodge,
	Block,
	Potion,
	Stagger,
	Dead
};

struct FCangHaiAttackSpec
{
	float Windup = 0.16f;      // 前摇
	float Active = 0.12f;      // 命中窗口
	float Recover = 0.20f;     // 收招
	float Damage = 10.f;
	float StaminaCost = 6.f;
	float MPCost = 0.f;
	float Range = 230.f;       // cm，武器触及半径
	float ArcDeg = 110.f;      // 挥砍扇形角度
	float Knockback = 120.f;
	float Stagger = 1.f;       // 对敌人的失衡强度
};

// =====================================================================
//  玩家战斗组件：轻击三段连击 / 重击 / 格挡 / 闪步 / 流云斩 / 用药
//  - 输入缓冲 0.20s，连段窗口在 Active 后半段 ~ Recover
//  - 命中来自"武器扫掠"：把剑尖沿扇形轨迹逐帧扫过，无状态世界里的敌人按线段距离判定
//  - 每次挥击对同一目标只结算一次
// =====================================================================
UCLASS(ClassGroup = (CangHai), meta = (BlueprintSpawnableComponent))
class CANGHAI3D_API UCangHaiCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCangHaiCombatComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void ResetState();

	// ---------------- 输入入口 ----------------
	void InputLightAttack();
	void InputHeavyAttack();
	void InputDodge();
	void InputSkill();
	void InputPotion();
	void SetBlockHeld(bool bHeld);

	// ---------------- 事件入口 ----------------
	void NotifyDamaged();
	void NotifyDead();
	void NotifyStagger(float Seconds);

	// ---------------- 查询 ----------------
	bool IsBusy() const;              // 出招/闪步/硬直/用药中，不能自由移动
	bool IsAttacking() const;
	bool IsBlocking() const { return State == EPlayerCombatState::Block; }
	bool IsInvulnerable() const;
	bool IsDead() const { return State == EPlayerCombatState::Dead; }
	bool IsPotionActive() const { return State == EPlayerCombatState::Potion; }
	EPlayerCombatState GetState() const { return State; }
	float GetStateTime() const { return StateTime; }
	int32 GetComboIndex() const { return ComboIndex; }
	float GetCurrentStaggerThreshold() const { return StaggerDuration; }

	FString GetLastFailText() const;
	void SetFail(const FString& UITextKey);

	void SetLockTarget(ACangHaiEnemy* Target) { LockTarget = Target; }
	ACangHaiEnemy* GetLockTarget() const { return LockTarget.Get(); }

private:
	EPlayerCombatState State = EPlayerCombatState::Idle;
	float StateTime = 0.f;
	int32 ComboIndex = 0;
	float StaggerDuration = 0.8f;

	bool bBlockHeld = false;
	float BufferedLight = 0.f;

	TWeakObjectPtr<ACangHaiEnemy> LockTarget;

	// 一次挥击的命中记录
	bool bHasPrevTip = false;
	FVector PrevTip = FVector::ZeroVector;
	TSet<TWeakObjectPtr<ACangHaiEnemy>> HitSet;

	// 失败提示（ui_texts 的 key）
	FString LastFailText;
	float LastFailTime = -100.f;

	ACangHaiCharacter* OwnerChar() const;
	void EnterState(EPlayerCombatState NewState);
	void TickLightAttack(float Dt);
	void TickHeavyAttack(float Dt);
	void TickSkill(float Dt);
	void TickDodge(float Dt);
	void TickPotion(float Dt);
	void TickStagger(float Dt);
	void TickBlock(float Dt);

	bool StartLight(int32 Index);
	void StartHeavy();
	void StartSkill();
	void StartDodge();
	void StartPotion();

	void TickAttackTimeline(float Dt, const FCangHaiAttackSpec& Spec, bool bHeavy, bool bSkill);
	void DoSweep(float Progress01, const FCangHaiAttackSpec& Spec, bool bHeavy, bool bSkill);

	static const FCangHaiAttackSpec& LightSpec(int32 Index);
	static const FCangHaiAttackSpec& HeavySpec();
	static const FCangHaiAttackSpec& SkillSpec();
};
