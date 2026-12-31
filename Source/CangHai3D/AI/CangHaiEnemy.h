#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "CangHaiEnemy.generated.h"

class ACangHaiCharacter;
class AVillageEventDirector;
class UMaterialInstanceDynamic;
struct FEnemyDef;

enum class EEnemyState : uint8
{
	Idle,
	Chase,
	Windup,
	Active,
	Recover,
	Stagger,
	Dead
};

enum class EBossMove : uint8
{
	None,
	SlashCombo,     // 横斩连段（两刀）
	OverheadSlam,   // 蓄力下劈
	DashCleave      // 前冲劈砍
};

// =====================================================================
//  敌人：普通山贼 / 首领独眼豹
//    - 紧凑 C++ 状态机：Idle -> Chase -> Windup -> Active -> Recover
//    - 前摇可读（普通 0.55~0.8s，首领强招 0.8~1.2s）
//    - 首领三套招式：横斩连段 / 蓄力下劈 / 前冲劈砍；低血量更激进
// =====================================================================
UCLASS()
class CANGHAI3D_API ACangHaiEnemy : public ACharacter
{
	GENERATED_BODY()

public:
	ACangHaiEnemy();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	void InitFromDef(const FEnemyDef& Def, ACangHaiCharacter* InTarget, AVillageEventDirector* InDirector);
	void Activate();

	bool IsDead() const { return State == EEnemyState::Dead; }
	bool IsActive() const { return bActivated && State != EEnemyState::Dead; }
	bool IsBoss() const { return bIsBoss; }
	EEnemyState GetState() const { return State; }
	float GetHPRatio() const { return MaxHP > 0.f ? FMath::Clamp(HP / MaxHP, 0.f, 1.f) : 0.f; }
	FString GetDisplayName() const { return DisplayName; }
	bool IsInWindup() const { return State == EEnemyState::Windup; }
	float GetWindupRemaining() const { return State == EEnemyState::Windup ? FMath::Max(0.f, WindupTime - StateTime) : 0.f; }

	/** 玩家武器扫掠命中 */
	void ReceivePlayerHit(float Damage, bool bHeavy, float Knockback, AActor* Attacker);

	FString EnemyId;
	FString DisplayName;
	float MaxHP = 60.f;
	float HP = 60.f;

private:
	bool bIsBoss = false;
	TWeakObjectPtr<ACangHaiCharacter> Target;
	TWeakObjectPtr<AVillageEventDirector> Director;

	EEnemyState State = EEnemyState::Idle;
	EBossMove CurrentMove = EBossMove::None;

	float StateTime = 0.f;
	float Cooldown = 0.f;

	// 由 def / 招式决定
	float MoveSpeed = 280.f;
	float BaseAttackRange = 240.f;
	float WindupTime = 0.65f;
	float ActiveTime = 0.15f;
	float RecoverTime = 0.8f;
	float Damage = 12.f;
	float StrikeRange = 240.f;
	float StrikeHalfAngle = 65.f;
	bool bDashOnActive = false;
	float DashSpeed = 0.f;

	bool bActivated = false;
	bool bHitApplied = false;
	int32 ComboStep = 0;
	float StaggerDuration = 0.9f;

	float HitFlash = 0.f;

	UPROPERTY()
	UStaticMeshComponent* BodyMesh;

	UPROPERTY()
	UStaticMeshComponent* WeaponMesh;

	UPROPERTY()
	UMaterialInstanceDynamic* BodyMID;

	FLinearColor BaseColor = FLinearColor(0.35f, 0.12f, 0.10f);

	void EnterState(EEnemyState NewState);
	void TickChase(float Dt);
	void TickWindup(float Dt);
	void TickActive(float Dt);
	void TickRecover(float Dt);
	void TickStagger(float Dt);
	void FaceTarget(float Dt, float Speed = 8.f);
	bool IsPlayerInStrike() const;
	void DealHitToPlayer();
	void Die();
	void UpdateFlash(float Dt);
	void ApplyGrayboxLook();
	void ChooseBossMove();
	void ConfigureMove(EBossMove Move, int32 InComboStep);
};
