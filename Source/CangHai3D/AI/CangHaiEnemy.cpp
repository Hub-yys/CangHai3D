#include "CangHaiEnemy.h"

#include "CangHaiAIController.h"
#include "Character/CangHaiCharacter.h"
#include "World/VillageEventDirector.h"
#include "CangHaiTypes.h"

#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

ACangHaiEnemy::ACangHaiEnemy()
{
	PrimaryActorTick.bCanEverTick = true;

	AIControllerClass = ACangHaiAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	GetCapsuleComponent()->InitCapsuleSize(36.f, 86.f);
	GetCharacterMovement()->MaxWalkSpeed = 280.f;
	GetCharacterMovement()->bOrientRotationToMovement = false;
	GetCharacterMovement()->GravityScale = 1.6f;
	GetCharacterMovement()->BrakingDecelerationWalking = 1400.f;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeFinder.Succeeded())
	{
		BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
		BodyMesh->SetupAttachment(RootComponent);
		BodyMesh->SetStaticMesh(CubeFinder.Object);
		BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -18.f));
		BodyMesh->SetRelativeScale3D(FVector(0.34f, 0.34f, 1.0f));
		BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

		WeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponMesh"));
		WeaponMesh->SetupAttachment(RootComponent);
		WeaponMesh->SetStaticMesh(CubeFinder.Object);
		WeaponMesh->SetRelativeLocation(FVector(56.f, 22.f, 16.f));
		WeaponMesh->SetRelativeScale3D(FVector(0.72f, 0.06f, 0.06f));
		WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}

void ACangHaiEnemy::BeginPlay()
{
	Super::BeginPlay();
}

void ACangHaiEnemy::ApplyGrayboxLook()
{
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (Base == nullptr || BodyMesh == nullptr)
	{
		return;
	}
	BodyMID = UMaterialInstanceDynamic::Create(Base, this);
	BaseColor = bIsBoss ? FLinearColor(0.46f, 0.06f, 0.06f) : FLinearColor(0.34f, 0.13f, 0.10f);
	BodyMID->SetVectorParameterValue(TEXT("Color"), BaseColor);
	BodyMesh->SetMaterial(0, BodyMID);

	if (WeaponMesh != nullptr)
	{
		UMaterialInstanceDynamic* WM = UMaterialInstanceDynamic::Create(Base, this);
		WM->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.55f, 0.58f, 0.62f));
		WeaponMesh->SetMaterial(0, WM);
	}
}

void ACangHaiEnemy::InitFromDef(const FEnemyDef& Def, ACangHaiCharacter* InTarget, AVillageEventDirector* InDirector)
{
	EnemyId = Def.Id;
	DisplayName = Def.Name;
	bIsBoss = Def.bBoss;
	MaxHP = Def.MaxHP;
	HP = MaxHP;
	MoveSpeed = Def.MoveSpeed;
	BaseAttackRange = Def.AttackRange;
	Damage = Def.Damage;
	WindupTime = Def.Windup;
	ActiveTime = Def.Active;
	RecoverTime = Def.Recover;
	StrikeRange = Def.AttackRange;
	StrikeHalfAngle = 65.f;
	bDashOnActive = false;
	Target = InTarget;
	Director = InDirector;

	State = EEnemyState::Idle;
	StateTime = 0.f;
	Cooldown = 0.4f;
	bActivated = false;
	bHitApplied = false;
	ComboStep = 0;
	CurrentMove = EBossMove::None;

	GetCharacterMovement()->MaxWalkSpeed = MoveSpeed;

	if (bIsBoss)
	{
		GetCapsuleComponent()->SetCapsuleSize(54.f, 104.f);
		if (BodyMesh != nullptr)
		{
			BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -20.f));
			BodyMesh->SetRelativeScale3D(FVector(0.56f, 0.56f, 1.22f));
		}
		if (WeaponMesh != nullptr)
		{
			WeaponMesh->SetRelativeLocation(FVector(74.f, 30.f, 18.f));
			WeaponMesh->SetRelativeScale3D(FVector(1.05f, 0.09f, 0.09f));
		}
	}

	ApplyGrayboxLook();
}

void ACangHaiEnemy::Activate()
{
	if (State == EEnemyState::Dead)
	{
		return;
	}
	bActivated = true;
	Cooldown = 0.45f;
	EnterState(EEnemyState::Chase);
}

void ACangHaiEnemy::EnterState(EEnemyState NewState)
{
	State = NewState;
	StateTime = 0.f;
	bHitApplied = false;
}

void ACangHaiEnemy::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UpdateFlash(DeltaSeconds);

	if (State == EEnemyState::Dead || !bActivated)
	{
		return;
	}
	if (!Target.IsValid() || Target->GetCombat() == nullptr || Target->GetCombat()->IsDead())
	{
		// 玩家倒下或目标失效：停下待机（由 Director 负责重置或重新点爆）
		GetCharacterMovement()->StopMovementImmediately();
		return;
	}

	StateTime += DeltaSeconds;
	if (Cooldown > 0.f)
	{
		Cooldown = FMath::Max(0.f, Cooldown - DeltaSeconds);
	}

	switch (State)
	{
	case EEnemyState::Idle:
		break;
	case EEnemyState::Chase:
		TickChase(DeltaSeconds);
		break;
	case EEnemyState::Windup:
		TickWindup(DeltaSeconds);
		break;
	case EEnemyState::Active:
		TickActive(DeltaSeconds);
		break;
	case EEnemyState::Recover:
		TickRecover(DeltaSeconds);
		break;
	case EEnemyState::Stagger:
		TickStagger(DeltaSeconds);
		break;
	case EEnemyState::Dead:
		break;
	}
}

void ACangHaiEnemy::FaceTarget(float Dt, float Speed)
{
	if (!Target.IsValid())
	{
		return;
	}
	FVector To = Target->GetActorLocation() - GetActorLocation();
	To.Z = 0.f;
	if (To.IsNearlyZero())
	{
		return;
	}
	const FRotator Want(0.f, To.Rotation().Yaw, 0.f);
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), Want, Dt, Speed));
}

void ACangHaiEnemy::TickChase(float Dt)
{
	if (!Target.IsValid())
	{
		return;
	}
	FaceTarget(Dt, 8.f);

	FVector To = Target->GetActorLocation() - GetActorLocation();
	To.Z = 0.f;
	const float Dist = To.Size();
	const float StopDist = BaseAttackRange * (bIsBoss ? 0.78f : 0.88f);

	if (Dist > FMath::Max(StopDist, 60.f))
	{
		AddMovementInput(To.GetSafeNormal2D(), 1.f);
	}

	if (Dist <= BaseAttackRange * 0.98f && Cooldown <= 0.f && StateTime > 0.05f)
	{
		if (bIsBoss)
		{
			ChooseBossMove();
		}
		else
		{
			CurrentMove = EBossMove::None;
			StrikeRange = BaseAttackRange;
			StrikeHalfAngle = 65.f;
			bDashOnActive = false;
			EnterState(EEnemyState::Windup);
		}
	}
}

void ACangHaiEnemy::ChooseBossMove()
{
	const float Dist = Target.IsValid() ? FVector::Dist2D(Target->GetActorLocation(), GetActorLocation()) : 0.f;
	const bool bLow = GetHPRatio() < 0.4f;

	EBossMove Pick = EBossMove::SlashCombo;
	const int32 R = FMath::RandRange(0, 99);
	if (Dist > 430.f)
	{
		Pick = EBossMove::DashCleave;
	}
	else if (bLow)
	{
		Pick = (R < 40) ? EBossMove::DashCleave : ((R < 76) ? EBossMove::SlashCombo : EBossMove::OverheadSlam);
	}
	else
	{
		Pick = (R < 46) ? EBossMove::SlashCombo : ((R < 76) ? EBossMove::OverheadSlam : EBossMove::DashCleave);
	}
	ComboStep = 0;
	CurrentMove = Pick;
	ConfigureMove(Pick, 0);
	EnterState(EEnemyState::Windup);
}

void ACangHaiEnemy::ConfigureMove(EBossMove Move, int32 InComboStep)
{
	switch (Move)
	{
	case EBossMove::SlashCombo:
		if (InComboStep == 0)
		{
			WindupTime = 0.65f;
			ActiveTime = 0.12f;
			RecoverTime = 0.22f;
			Damage = 14.f;
		}
		else
		{
			WindupTime = 0.30f;
			ActiveTime = 0.12f;
			RecoverTime = 0.85f;
			Damage = 16.f;
		}
		StrikeRange = 255.f;
		StrikeHalfAngle = 72.f;
		bDashOnActive = false;
		break;
	case EBossMove::OverheadSlam:
		WindupTime = 1.05f;
		ActiveTime = 0.20f;
		RecoverTime = 1.00f;
		Damage = 24.f;
		StrikeRange = 285.f;
		StrikeHalfAngle = 70.f;
		bDashOnActive = false;
		break;
	case EBossMove::DashCleave:
		WindupTime = 0.85f;
		ActiveTime = 0.25f;
		RecoverTime = 0.90f;
		Damage = 20.f;
		StrikeRange = 235.f;
		StrikeHalfAngle = 80.f;
		bDashOnActive = true;
		DashSpeed = 1150.f;
		break;
	default:
		break;
	}
}

void ACangHaiEnemy::TickWindup(float Dt)
{
	FaceTarget(Dt, 6.f);
	if (StateTime >= WindupTime)
	{
		EnterState(EEnemyState::Active);
		if (bDashOnActive)
		{
			const FVector Fwd = GetActorForwardVector().GetSafeNormal2D();
			LaunchCharacter(Fwd * DashSpeed, true, false);
		}
	}
}

bool ACangHaiEnemy::IsPlayerInStrike() const
{
	if (!Target.IsValid())
	{
		return false;
	}
	FVector To = Target->GetActorLocation() - GetActorLocation();
	To.Z = 0.f;
	const float Dist = To.Size();
	if (Dist > StrikeRange + 30.f)
	{
		return false;
	}
	if (Dist <= 1.f)
	{
		return true;
	}
	const FVector Fwd = GetActorForwardVector().GetSafeNormal2D();
	const float Dot = FVector::DotProduct(Fwd, To.GetSafeNormal2D());
	const float CosHalf = FMath::Cos(FMath::DegreesToRadians(StrikeHalfAngle));
	return Dot >= CosHalf;
}

void ACangHaiEnemy::DealHitToPlayer()
{
	if (Target.IsValid())
	{
		Target->ReceiveEnemyHit(Damage, this);
	}
}

void ACangHaiEnemy::TickActive(float Dt)
{
	if (!bHitApplied && StateTime >= 0.015f)
	{
		if (IsPlayerInStrike())
		{
			DealHitToPlayer();
			bHitApplied = true;
		}
	}
	if (StateTime >= ActiveTime)
	{
		EnterState(EEnemyState::Recover);
	}
}

void ACangHaiEnemy::TickRecover(float Dt)
{
	if (StateTime < RecoverTime)
	{
		return;
	}
	if (bIsBoss && CurrentMove == EBossMove::SlashCombo && ComboStep == 0)
	{
		// 横斩连段第二刀
		ComboStep = 1;
		ConfigureMove(EBossMove::SlashCombo, 1);
		EnterState(EEnemyState::Windup);
		return;
	}

	// 收招 -> 回到追击，按血量调整首领侵略性
	const bool bLow = bIsBoss && GetHPRatio() < 0.4f;
	Cooldown = bIsBoss ? (bLow ? 0.55f : 1.05f) : 0.6f;
	CurrentMove = EBossMove::None;
	ComboStep = 0;
	// 恢复普通攻击的基础参数
	StrikeRange = BaseAttackRange;
	StrikeHalfAngle = 65.f;
	bDashOnActive = false;
	EnterState(EEnemyState::Chase);
}

void ACangHaiEnemy::TickStagger(float Dt)
{
	if (StateTime >= StaggerDuration)
	{
		EnterState(EEnemyState::Chase);
	}
}

void ACangHaiEnemy::ReceivePlayerHit(float Damage, bool bHeavy, float Knockback, AActor* Attacker)
{
	if (State == EEnemyState::Dead)
	{
		return;
	}
	HP = FMath::Max(0.f, HP - Damage);
	HitFlash = 0.12f;
	if (HP <= 0.f)
	{
		Die();
		return;
	}

	// 重击/技能可打断敌人前摇并打出短暂硬直；首领硬直时间更短
	if (bHeavy)
	{
		StaggerDuration = bIsBoss ? 0.35f : 0.9f;
		CurrentMove = EBossMove::None;
		ComboStep = 0;
		EnterState(EEnemyState::Stagger);
	}

	if (Attacker != nullptr && Knockback > 0.f)
	{
		FVector Away = GetActorLocation() - Attacker->GetActorLocation();
		Away.Z = 0.f;
		Away = Away.GetSafeNormal2D();
		LaunchCharacter(Away * Knockback, true, false);
	}
}

void ACangHaiEnemy::Die()
{
	State = EEnemyState::Dead;
	GetCharacterMovement()->StopMovementImmediately();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (BodyMesh != nullptr)
	{
		BodyMesh->SetRelativeRotation(FRotator(0.f, 0.f, 80.f));
	}
	if (AVillageEventDirector* D = Director.Get())
	{
		D->NotifyEnemyDied(this);
	}
}

void ACangHaiEnemy::UpdateFlash(float Dt)
{
	if (HitFlash <= 0.f)
	{
		return;
	}
	HitFlash -= Dt;
	if (BodyMID == nullptr)
	{
		return;
	}
	if (HitFlash > 0.f)
	{
		BodyMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, 0.95f, 0.85f));
	}
	else
	{
		BodyMID->SetVectorParameterValue(TEXT("Color"), BaseColor);
	}
}
