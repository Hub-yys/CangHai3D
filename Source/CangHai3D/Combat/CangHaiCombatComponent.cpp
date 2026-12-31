#include "CangHaiCombatComponent.h"

#include "CangHaiCharacter.h"
#include "CangHaiAttributeComponent.h"
#include "AI/CangHaiEnemy.h"
#include "EngineUtils.h"
#include "Engine/World.h"

namespace
{
	// 轻击三段：前摇短、第三段伤害与收招都更重
	const FCangHaiAttackSpec GLightSpecs[3] = {
		{ 0.16f, 0.12f, 0.20f, 12.f, 6.f, 0.f, 230.f, 110.f, 120.f, 1.f },
		{ 0.16f, 0.12f, 0.22f, 14.f, 7.f, 0.f, 230.f, 110.f, 120.f, 1.f },
		{ 0.22f, 0.16f, 0.38f, 22.f, 10.f, 0.f, 250.f, 130.f, 260.f, 2.f },
	};
	// 重击：前摇长、破防（高失衡）、精力消耗大
	const FCangHaiAttackSpec GHeavySpec = { 0.42f, 0.18f, 0.50f, 30.f, 22.f, 0.f, 260.f, 100.f, 400.f, 2.f };
	// 流云斩：耗内力，短前摇，宽扇形，带短位移
	const FCangHaiAttackSpec GSkillSpec = { 0.14f, 0.22f, 0.40f, 36.f, 0.f, 15.f, 300.f, 180.f, 300.f, 2.f };

	const float GBlockDamageFactor = 0.3f;      // 格挡后只吃 30% 伤害
	const float GBlockStaminaPerHit = 12.f;
	const float GDodgeStaminaCost = 18.f;
	const float GDodgeDuration = 0.34f;
	const float GDodgeMoveSpeed = 1250.f;
	const float GDodgeIFrameStart = 0.02f;
	const float GDodgeIFrameEnd = 0.24f;
	const float GPotionDuration = 0.60f;
	const float GInputBufferTime = 0.20f;
}

UCangHaiCombatComponent::UCangHaiCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

ACangHaiCharacter* UCangHaiCombatComponent::OwnerChar() const
{
	return Cast<ACangHaiCharacter>(GetOwner());
}

const FCangHaiAttackSpec& UCangHaiCombatComponent::LightSpec(int32 Index)
{
	return GLightSpecs[FMath::Clamp(Index, 0, 2)];
}

const FCangHaiAttackSpec& UCangHaiCombatComponent::HeavySpec()
{
	return GHeavySpec;
}

const FCangHaiAttackSpec& UCangHaiCombatComponent::SkillSpec()
{
	return GSkillSpec;
}

void UCangHaiCombatComponent::ResetState()
{
	State = EPlayerCombatState::Idle;
	StateTime = 0.f;
	ComboIndex = 0;
	bBlockHeld = false;
	BufferedLight = 0.f;
	HitSet.Reset();
	bHasPrevTip = false;
	PrevTip = FVector::ZeroVector;
	LockTarget = nullptr;
	LastFailText.Reset();
	LastFailTime = -100.f;
}

void UCangHaiCombatComponent::EnterState(EPlayerCombatState NewState)
{
	State = NewState;
	StateTime = 0.f;
	HitSet.Reset();
	bHasPrevTip = false;
	PrevTip = FVector::ZeroVector;
}

void UCangHaiCombatComponent::SetFail(const FString& UITextKey)
{
	LastFailText = UITextKey;
	LastFailTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
}

FString UCangHaiCombatComponent::GetLastFailText() const
{
	if (LastFailText.IsEmpty())
	{
		return FString();
	}
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	if (Now - LastFailTime > 1.8f)
	{
		return FString();
	}
	return LastFailText;
}

bool UCangHaiCombatComponent::IsAttacking() const
{
	return State == EPlayerCombatState::LightAttack || State == EPlayerCombatState::HeavyAttack || State == EPlayerCombatState::Skill;
}

bool UCangHaiCombatComponent::IsBusy() const
{
	switch (State)
	{
	case EPlayerCombatState::Idle:
	case EPlayerCombatState::Dead:
		return false;
	default:
		return true;
	}
}

bool UCangHaiCombatComponent::IsInvulnerable() const
{
	if (State == EPlayerCombatState::Dodge)
	{
		return StateTime >= GDodgeIFrameStart && StateTime <= GDodgeIFrameEnd;
	}
	return false;
}

void UCangHaiCombatComponent::NotifyDamaged()
{
	// 用药可被打断：受击即取消，不消耗药品、不回复
	if (State == EPlayerCombatState::Potion)
	{
		EnterState(EPlayerCombatState::Idle);
	}
}

void UCangHaiCombatComponent::NotifyDead()
{
	EnterState(EPlayerCombatState::Dead);
}

void UCangHaiCombatComponent::NotifyStagger(float Seconds)
{
	if (State == EPlayerCombatState::Dead)
	{
		return;
	}
	StaggerDuration = Seconds;
	EnterState(EPlayerCombatState::Stagger);
}

// ---------------------------------------------------------------------
//  输入
// ---------------------------------------------------------------------
void UCangHaiCombatComponent::InputLightAttack()
{
	ACangHaiCharacter* C = OwnerChar();
	if (C == nullptr || State == EPlayerCombatState::Dead || State == EPlayerCombatState::Stagger)
	{
		return;
	}
	if (State == EPlayerCombatState::Idle)
	{
		StartLight(0);
		return;
	}
	if (State == EPlayerCombatState::LightAttack)
	{
		const FCangHaiAttackSpec& S = LightSpec(ComboIndex);
		if (StateTime >= S.Windup + S.Active * 0.5f && ComboIndex < 2)
		{
			StartLight(ComboIndex + 1);
		}
		else
		{
			BufferedLight = GInputBufferTime;
		}
		return;
	}
	if (State == EPlayerCombatState::HeavyAttack || State == EPlayerCombatState::Skill)
	{
		BufferedLight = GInputBufferTime;
	}
}

void UCangHaiCombatComponent::InputHeavyAttack()
{
	if (State == EPlayerCombatState::Dead || State == EPlayerCombatState::Stagger)
	{
		return;
	}
	if (State == EPlayerCombatState::Idle)
	{
		StartHeavy();
	}
}

void UCangHaiCombatComponent::InputDodge()
{
	if (State == EPlayerCombatState::Dead || State == EPlayerCombatState::Stagger || State == EPlayerCombatState::Dodge)
	{
		return;
	}
	ACangHaiCharacter* C = OwnerChar();
	if (C == nullptr)
	{
		return;
	}
	// 闪步可以取消攻击收招（手感：出招后摇可被打断）
	if (State == EPlayerCombatState::LightAttack)
	{
		const FCangHaiAttackSpec& S = LightSpec(ComboIndex);
		if (StateTime < S.Windup + S.Active)
		{
			return; // 挥砍中不能取消
		}
	}
	else if (State == EPlayerCombatState::HeavyAttack)
	{
		if (StateTime < HeavySpec().Windup + HeavySpec().Active)
		{
			return;
		}
	}
	else if (State == EPlayerCombatState::Skill)
	{
		if (StateTime < SkillSpec().Windup + SkillSpec().Active)
		{
			return;
		}
	}
	StartDodge();
}

void UCangHaiCombatComponent::InputSkill()
{
	if (State != EPlayerCombatState::Idle)
	{
		return;
	}
	StartSkill();
}

void UCangHaiCombatComponent::InputPotion()
{
	if (State != EPlayerCombatState::Idle)
	{
		return;
	}
	StartPotion();
}

void UCangHaiCombatComponent::SetBlockHeld(bool bHeld)
{
	bBlockHeld = bHeld;
	if (bHeld)
	{
		if (State == EPlayerCombatState::Idle)
		{
			EnterState(EPlayerCombatState::Block);
		}
	}
	else if (State == EPlayerCombatState::Block)
	{
		EnterState(EPlayerCombatState::Idle);
	}
}

// ---------------------------------------------------------------------
//  起手
// ---------------------------------------------------------------------
bool UCangHaiCombatComponent::StartLight(int32 Index)
{
	ACangHaiCharacter* C = OwnerChar();
	if (C == nullptr || C->GetAttributes() == nullptr)
	{
		return false;
	}
	const FCangHaiAttackSpec& S = LightSpec(Index);
	if (!C->GetAttributes()->ConsumeStamina(S.StaminaCost))
	{
		SetFail(TEXT("msg.no_stamina"));
		return false;
	}
	ComboIndex = Index;
	BufferedLight = 0.f;
	EnterState(EPlayerCombatState::LightAttack);
	return true;
}

void UCangHaiCombatComponent::StartHeavy()
{
	ACangHaiCharacter* C = OwnerChar();
	if (C == nullptr || C->GetAttributes() == nullptr)
	{
		return;
	}
	if (!C->GetAttributes()->ConsumeStamina(GHeavySpec.StaminaCost))
	{
		SetFail(TEXT("msg.no_stamina"));
		return;
	}
	EnterState(EPlayerCombatState::HeavyAttack);
}

void UCangHaiCombatComponent::StartSkill()
{
	ACangHaiCharacter* C = OwnerChar();
	if (C == nullptr || C->GetAttributes() == nullptr)
	{
		return;
	}
	if (!C->GetAttributes()->ConsumeMP(GSkillSpec.MPCost))
	{
		SetFail(TEXT("msg.no_mp"));
		return;
	}
	EnterState(EPlayerCombatState::Skill);
	// 短位移：沿当前朝向
	const FVector Fwd = C->GetActorForwardVector().GetSafeNormal2D();
	C->LaunchCharacter(Fwd * 520.f, true, false);
}

void UCangHaiCombatComponent::StartDodge()
{
	ACangHaiCharacter* C = OwnerChar();
	if (C == nullptr || C->GetAttributes() == nullptr)
	{
		return;
	}
	if (!C->GetAttributes()->ConsumeStamina(GDodgeStaminaCost))
	{
		SetFail(TEXT("msg.no_stamina"));
		return;
	}
	FVector Dir = C->GetMoveInputWorldDir();
	if (Dir.SizeSquared() < 0.01f)
	{
		Dir = C->GetActorForwardVector();
	}
	Dir = Dir.GetSafeNormal2D();
	C->SetActorRotation(Dir.Rotation());
	EnterState(EPlayerCombatState::Dodge);
	C->LaunchCharacter(Dir * GDodgeMoveSpeed, true, false);
}

void UCangHaiCombatComponent::StartPotion()
{
	ACangHaiCharacter* C = OwnerChar();
	if (C == nullptr)
	{
		return;
	}
	if (!C->HasPotion())
	{
		SetFail(TEXT("msg.no_potion"));
		return;
	}
	EnterState(EPlayerCombatState::Potion);
}

// ---------------------------------------------------------------------
//  Tick
// ---------------------------------------------------------------------
void UCangHaiCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	ACangHaiCharacter* C = OwnerChar();
	if (C == nullptr)
	{
		return;
	}
	StateTime += DeltaTime;
	if (BufferedLight > 0.f)
	{
		BufferedLight = FMath::Max(0.f, BufferedLight - DeltaTime);
	}

	switch (State)
	{
	case EPlayerCombatState::Idle:
		break;
	case EPlayerCombatState::LightAttack:
		TickLightAttack(DeltaTime);
		break;
	case EPlayerCombatState::HeavyAttack:
		TickHeavyAttack(DeltaTime);
		break;
	case EPlayerCombatState::Skill:
		TickSkill(DeltaTime);
		break;
	case EPlayerCombatState::Dodge:
		TickDodge(DeltaTime);
		break;
	case EPlayerCombatState::Potion:
		TickPotion(DeltaTime);
		break;
	case EPlayerCombatState::Stagger:
		TickStagger(DeltaTime);
		break;
	case EPlayerCombatState::Block:
		TickBlock(DeltaTime);
		break;
	case EPlayerCombatState::Dead:
		break;
	default:
		break;
	}
}

void UCangHaiCombatComponent::TickLightAttack(float Dt)
{
	TickAttackTimeline(Dt, LightSpec(ComboIndex), false, false);
}

void UCangHaiCombatComponent::TickHeavyAttack(float Dt)
{
	TickAttackTimeline(Dt, HeavySpec(), true, false);
}

void UCangHaiCombatComponent::TickSkill(float Dt)
{
	TickAttackTimeline(Dt, SkillSpec(), false, true);
}

void UCangHaiCombatComponent::TickAttackTimeline(float Dt, const FCangHaiAttackSpec& Spec, bool bHeavy, bool bSkill)
{
	const float ActiveStart = Spec.Windup;
	const float ActiveEnd = Spec.Windup + Spec.Active;
	const float Total = ActiveEnd + Spec.Recover;

	if (StateTime >= ActiveStart && StateTime <= ActiveEnd)
	{
		const float Progress = FMath::Clamp((StateTime - ActiveStart) / FMath::Max(0.001f, Spec.Active), 0.f, 1.f);
		DoSweep(Progress, Spec, bHeavy, bSkill);
	}

	if (StateTime >= Total)
	{
		// 连击续段：若缓冲里有下一次轻击则接上（三段为止）
		if (State == EPlayerCombatState::LightAttack && ComboIndex < 2 && BufferedLight > 0.f)
		{
			if (StartLight(ComboIndex + 1))
			{
				return;
			}
		}
		EnterState(EPlayerCombatState::Idle);
		if (bBlockHeld)
		{
			EnterState(EPlayerCombatState::Block);
		}
		return;
	}

	// Active 结束后的 Recover 窗口里也允许直接接下一段（不等收招结束）
	if (State == EPlayerCombatState::LightAttack && StateTime >= ActiveEnd && ComboIndex < 2 && BufferedLight > 0.f)
	{
		if (StartLight(ComboIndex + 1))
		{
			return;
		}
	}
}

void UCangHaiCombatComponent::DoSweep(float Progress01, const FCangHaiAttackSpec& Spec, bool bHeavy, bool bSkill)
{
	ACangHaiCharacter* C = OwnerChar();
	UWorld* W = C ? C->GetWorld() : nullptr;
	if (C == nullptr || W == nullptr)
	{
		return;
	}

	FVector Fwd = C->GetActorForwardVector();
	Fwd.Z = 0.f;
	Fwd = Fwd.GetSafeNormal();
	if (Fwd.IsNearlyZero())
	{
		Fwd = FVector::ForwardVector;
	}
	FVector Origin = C->GetActorLocation();
	Origin.Z = 0.f;

	const float ArcRad = FMath::DegreesToRadians(Spec.ArcDeg);
	const float AngleRad = -ArcRad * 0.5f + ArcRad * Progress01;
	const FVector Dir = Fwd.RotateAngleAxis(FMath::RadiansToDegrees(AngleRad), FVector::UpVector).GetSafeNormal2D();
	const FVector Tip = Origin + Dir * Spec.Range;
	const FVector Start = bHasPrevTip ? PrevTip : Origin;

	PrevTip = Tip;
	bHasPrevTip = true;

	for (TActorIterator<ACangHaiEnemy> It(W); It; ++It)
	{
		ACangHaiEnemy* E = *It;
		if (E == nullptr || E->IsDead())
		{
			continue;
		}
		if (HitSet.Contains(E))
		{
			continue;
		}
		FVector EP = E->GetActorLocation();
		EP.Z = 0.f;
		const float Dist = FMath::PointDistToSegment(EP, Start, Tip);
		// 命中半径：角色胶囊半径量级 + 剑身宽度余量
		if (Dist <= 58.f)
		{
			HitSet.Add(E);
			E->ReceivePlayerHit(Spec.Damage, bHeavy || bSkill, Spec.Knockback, C);
		}
	}
}

void UCangHaiCombatComponent::TickDodge(float Dt)
{
	if (StateTime >= GDodgeDuration)
	{
		EnterState(EPlayerCombatState::Idle);
	}
}

void UCangHaiCombatComponent::TickPotion(float Dt)
{
	if (StateTime >= GPotionDuration)
	{
		ACangHaiCharacter* C = OwnerChar();
		if (C != nullptr && C->ConsumePotion())
		{
			C->GetAttributes()->Heal(35.f, 0.f);
		}
		EnterState(EPlayerCombatState::Idle);
	}
}

void UCangHaiCombatComponent::TickStagger(float Dt)
{
	if (StateTime >= StaggerDuration)
	{
		EnterState(EPlayerCombatState::Idle);
	}
}

void UCangHaiCombatComponent::TickBlock(float Dt)
{
	if (!bBlockHeld)
	{
		EnterState(EPlayerCombatState::Idle);
	}
}
