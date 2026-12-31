#include "CangHaiCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

#include "AI/CangHaiEnemy.h"
#include "CangHaiAttributeComponent.h"
#include "CangHaiCombatComponent.h"
#include "CangHaiInventoryComponent.h"
#include "CangHaiInteractionComponent.h"
#include "Data/CangHaiDataSubsystem.h"

ACangHaiCharacter::ACangHaiCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCapsuleComponent()->InitCapsuleSize(38.f, 88.f);

	// --- 第三人称相机臂：随控制旋转，做碰撞检测防穿墙 ---
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 430.f;
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bDoCollisionTest = true;
	CameraBoom->ProbeSize = 12.f;
	CameraBoom->SetRelativeLocation(FVector(0.f, 0.f, 60.f));
	CameraBoom->SocketOffset = FVector(0.f, 40.f, 20.f);

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->FieldOfView = 82.f;

	// --- 移动 ---
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->MaxWalkSpeed = 420.f;
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0.f, 560.f, 0.f);
	Move->BrakingDecelerationWalking = 1500.f;
	Move->GravityScale = 1.6f;
	Move->MaxStepHeight = 45.f;

	// --- 组件 ---
	Attributes = CreateDefaultSubobject<UCangHaiAttributeComponent>(TEXT("Attributes"));
	Combat = CreateDefaultSubobject<UCangHaiCombatComponent>(TEXT("Combat"));
	Inventory = CreateDefaultSubobject<UCangHaiInventoryComponent>(TEXT("Inventory"));
	Interaction = CreateDefaultSubobject<UCangHaiInteractionComponent>(TEXT("Interaction"));

	// --- 灰盒视觉占位 ---
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeFinder.Succeeded())
	{
		BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
		BodyMesh->SetupAttachment(RootComponent);
		BodyMesh->SetStaticMesh(CubeFinder.Object);
		BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -18.f));
		BodyMesh->SetRelativeScale3D(FVector(0.34f, 0.34f, 1.05f));
		BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

		WeaponPivot = CreateDefaultSubobject<USceneComponent>(TEXT("WeaponPivot"));
		WeaponPivot->SetupAttachment(RootComponent);
		WeaponPivot->SetRelativeLocation(FVector(0.f, 26.f, 16.f));

		SwordMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SwordMesh"));
		SwordMesh->SetupAttachment(WeaponPivot);
		SwordMesh->SetStaticMesh(CubeFinder.Object);
		SwordMesh->SetRelativeLocation(FVector(64.f, 0.f, 0.f));
		SwordMesh->SetRelativeScale3D(FVector(0.88f, 0.045f, 0.045f));
		SwordMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	AutoPossessPlayer = EAutoReceiveInput::Disabled;
}

void ACangHaiCharacter::BeginPlay()
{
	Super::BeginPlay();
	ApplyGrayboxLook();
}

void ACangHaiCharacter::ApplyGrayboxLook()
{
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (Base == nullptr)
	{
		return;
	}
	// 沈青崖：靛青外衣 + 灰白内衫；断剑：冷铁色
	if (BodyMesh != nullptr)
	{
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Base, this);
		M->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.13f, 0.22f, 0.36f));
		BodyMesh->SetMaterial(0, M);
	}
	if (SwordMesh != nullptr)
	{
		UMaterialInstanceDynamic* M2 = UMaterialInstanceDynamic::Create(Base, this);
		M2->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.62f, 0.66f, 0.72f));
		SwordMesh->SetMaterial(0, M2);
	}
}

// ---------------------------------------------------------------------
//  输入转发
// ---------------------------------------------------------------------
void ACangHaiCharacter::MoveForward(float Value)
{
	InputForward = Value;
}

void ACangHaiCharacter::MoveRight(float Value)
{
	InputRight = Value;
}

void ACangHaiCharacter::InputAttackLight()
{
	if (Combat == nullptr || Combat->IsDead())
	{
		return;
	}
	if (// 只在允许起手或连段时朝目标
		Combat->GetState() == EPlayerCombatState::Idle ||
		Combat->GetState() == EPlayerCombatState::LightAttack ||
		Combat->GetState() == EPlayerCombatState::HeavyAttack ||
		Combat->GetState() == EPlayerCombatState::Skill)
	{
		const FVector Aim = GetAimDirection();
		if (!Aim.IsNearlyZero())
		{
			SetActorRotation(Aim.Rotation());
		}
	}
	Combat->InputLightAttack();
}

void ACangHaiCharacter::InputAttackHeavy()
{
	if (Combat == nullptr || Combat->IsDead())
	{
		return;
	}
	const FVector Aim = GetAimDirection();
	if (!Aim.IsNearlyZero())
	{
		SetActorRotation(Aim.Rotation());
	}
	Combat->InputHeavyAttack();
}

void ACangHaiCharacter::InputDodge()
{
	if (Combat != nullptr)
	{
		Combat->InputDodge();
	}
}

void ACangHaiCharacter::InputSkill()
{
	if (Combat == nullptr || Combat->IsDead())
	{
		return;
	}
	const FVector Aim = GetAimDirection();
	if (!Aim.IsNearlyZero())
	{
		SetActorRotation(Aim.Rotation());
	}
	Combat->InputSkill();
}

void ACangHaiCharacter::InputPotion()
{
	if (Combat != nullptr)
	{
		Combat->InputPotion();
	}
}

void ACangHaiCharacter::InputBlock(bool bHeld)
{
	if (Combat != nullptr && !Combat->IsDead())
	{
		Combat->SetBlockHeld(bHeld);
	}
}

void ACangHaiCharacter::InputLockOn()
{
	if (Combat == nullptr)
	{
		return;
	}
	if (Combat->GetLockTarget() != nullptr)
	{
		Combat->SetLockTarget(nullptr);
		return;
	}
	if (GetWorld() == nullptr)
	{
		return;
	}
	// 选锁定目标：面向范围内最近的活敌人
	const FVector Fwd = GetActorForwardVector().GetSafeNormal2D();
	ACangHaiEnemy* Best = nullptr;
	float BestScore = 1e9f;
	for (TActorIterator<ACangHaiEnemy> It(GetWorld()); It; ++It)
	{
		ACangHaiEnemy* E = *It;
		if (E == nullptr || E->IsDead() || !E->IsActive())
		{
			continue;
		}
		const FVector To = E->GetActorLocation() - GetActorLocation();
		const float Dist = To.Size2D();
		if (Dist > 1400.f)
		{
			continue;
		}
		const float Dot = FVector::DotProduct(Fwd, To.GetSafeNormal2D());
		const float Score = Dist * (1.35f - 0.35f * FMath::Clamp(Dot, -1.f, 1.f));
		if (Score < BestScore)
		{
			BestScore = Score;
			Best = E;
		}
	}
	Combat->SetLockTarget(Best);
	if (Best == nullptr)
	{
		ShowHint(TEXT("msg.no_target"));
	}
}

void ACangHaiCharacter::InputInteract()
{
	if (Interaction != nullptr)
	{
		Interaction->Interact();
	}
}

// ---------------------------------------------------------------------
//  查询
// ---------------------------------------------------------------------
FVector ACangHaiCharacter::GetMoveInputWorldDir() const
{
	if (FMath::IsNearlyZero(InputForward) && FMath::IsNearlyZero(InputRight))
	{
		return FVector::ZeroVector;
	}
	if (Controller == nullptr)
	{
		return FVector::ZeroVector;
	}
	const FRotator YawRot(0.f, Controller->GetControlRotation().Yaw, 0.f);
	const FRotationMatrix M(YawRot);
	const FVector Dir = M.GetUnitAxis(EAxis::X) * InputForward + M.GetUnitAxis(EAxis::Y) * InputRight;
	return Dir.GetSafeNormal2D();
}

FVector ACangHaiCharacter::GetAimDirection() const
{
	if (Combat != nullptr)
	{
		if (ACangHaiEnemy* T = Combat->GetLockTarget())
		{
			FVector D = T->GetActorLocation() - GetActorLocation();
			D.Z = 0.f;
			if (!D.IsNearlyZero())
			{
				return D.GetSafeNormal();
			}
		}
	}
	if (Controller != nullptr)
	{
		const FRotator R(0.f, Controller->GetControlRotation().Yaw, 0.f);
		return FRotationMatrix(R).GetUnitAxis(EAxis::X);
	}
	return GetActorForwardVector();
}

bool ACangHaiCharacter::HasPotion() const
{
	return Inventory != nullptr && Inventory->GetCount(TEXT("jine_yao")) > 0;
}

bool ACangHaiCharacter::ConsumePotion()
{
	return Inventory != nullptr && Inventory->RemoveItem(TEXT("jine_yao"), 1);
}

// ---------------------------------------------------------------------
//  受击
// ---------------------------------------------------------------------
float ACangHaiCharacter::ReceiveEnemyHit(float Damage, AActor* Source)
{
	if (Combat == nullptr || Attributes == nullptr)
	{
		return 0.f;
	}
	if (Combat->IsDead() || Attributes->IsDead())
	{
		return 0.f;
	}
	if (Combat->IsInvulnerable())
	{
		return 0.f; // 闪步无敌帧
	}

	bool bBlocked = false;
	if (Combat->IsBlocking() && Source != nullptr)
	{
		FVector To = Source->GetActorLocation() - GetActorLocation();
		To.Z = 0.f;
		const float Dot = FVector::DotProduct(GetActorForwardVector().GetSafeNormal2D(), To.GetSafeNormal2D());
		bBlocked = Dot > 0.25f; // 正面约 150 度扇区
	}

	float Final = Damage;
	if (bBlocked)
	{
		Final = Damage * 0.3f;
		// 格挡消耗精力；精力被打空 -> 破防失衡
		if (!Attributes->ConsumeStamina(12.f))
		{
			Combat->NotifyStagger(0.9f);
			ShowHint(TEXT("msg.block_broken"), 1.5f);
		}
	}

	const float Real = Attributes->ApplyDamage(Final);
	Combat->NotifyDamaged();

	// 被击中时轻微后退（不打断正在进行的非用药动作）
	if (Source != nullptr)
	{
		FVector Away = GetActorLocation() - Source->GetActorLocation();
		Away.Z = 0.f;
		Away = Away.GetSafeNormal2D();
		LaunchCharacter(Away * 260.f, true, false);
	}

	if (Attributes->IsDead())
	{
		Combat->NotifyDead();
	}
	return Real;
}

void ACangHaiCharacter::ReviveAt(const FVector& Location, float Yaw)
{
	if (Attributes != nullptr)
	{
		Attributes->RestoreAll();
	}
	if (Combat != nullptr)
	{
		Combat->ResetState();
	}
	GetCharacterMovement()->StopMovementImmediately();
	SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
	SetActorRotation(FRotator(0.f, Yaw, 0.f));
	if (Controller != nullptr)
	{
		Controller->SetControlRotation(FRotator(-12.f, Yaw, 0.f));
	}
}

void ACangHaiCharacter::ShowHint(const FString& UITextKey, float Seconds)
{
	HintText = UITextKey;
	HintTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
}

FString ACangHaiCharacter::GetActiveHint() const
{
	if (HintText.IsEmpty())
	{
		return FString();
	}
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	if (Now - HintTime > 2.5f)
	{
		return FString();
	}
	return HintText;
}

// ---------------------------------------------------------------------
//  每帧
// ---------------------------------------------------------------------
void ACangHaiCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (Combat == nullptr || Combat->IsDead())
	{
		return;
	}

	UpdateLockTarget();
	UpdateMovement(DeltaSeconds);
	UpdateFacing(DeltaSeconds);
	UpdateWeaponVisual(DeltaSeconds);
}

void ACangHaiCharacter::UpdateLockTarget()
{
	if (Combat == nullptr)
	{
		return;
	}
	if (ACangHaiEnemy* T = Combat->GetLockTarget())
	{
		if (T->IsDead() || FVector::Dist2D(T->GetActorLocation(), GetActorLocation()) > 1900.f)
		{
			Combat->SetLockTarget(nullptr);
		}
	}
}

void ACangHaiCharacter::UpdateMovement(float Dt)
{
	UCharacterMovementComponent* Move = GetCharacterMovement();
	if (Move == nullptr || Controller == nullptr)
	{
		return;
	}
	if (Combat->IsBusy() && !Combat->IsBlocking())
	{
		return; // 出招 / 闪步 / 硬直 / 用药：不接受移动输入
	}

	const float F = InputForward;
	const float R = InputRight;
	const bool bHasInput = !FMath::IsNearlyZero(F) || !FMath::IsNearlyZero(R);

	float Speed = 420.f;
	if (Combat->IsBlocking())
	{
		Speed = 170.f;
	}
	else if (bSprinting)
	{
		Speed = 640.f;
	}
	Move->MaxWalkSpeed = Speed;

	if (bHasInput)
	{
		const FRotator YawRot(0.f, Controller->GetControlRotation().Yaw, 0.f);
		const FRotationMatrix M(YawRot);
		const FVector Dir = M.GetUnitAxis(EAxis::X) * F + M.GetUnitAxis(EAxis::Y) * R;
		AddMovementInput(Dir.GetSafeNormal2D(), 1.f);

		// 奔跑消耗精力
		if (bSprinting && Speed > 500.f && Attributes != nullptr)
		{
			if (!Attributes->ConsumeStamina(12.f * Dt))
			{
				bSprinting = false;
			}
		}
	}
}

void ACangHaiCharacter::UpdateFacing(float Dt)
{
	UCharacterMovementComponent* Move = GetCharacterMovement();
	if (Move == nullptr)
	{
		return;
	}

	// 攻击中：面向瞄准方向（锁定目标或相机前方）
	if (Combat->IsAttacking())
	{
		Move->bOrientRotationToMovement = false;
		const FVector Aim = GetAimDirection();
		if (!Aim.IsNearlyZero())
		{
			const FRotator Want(0.f, Aim.Rotation().Yaw, 0.f);
			SetActorRotation(FMath::RInterpTo(GetActorRotation(), Want, Dt, 22.f));
		}
		return;
	}

	if (ACangHaiEnemy* T = Combat->GetLockTarget())
	{
		// 锁定：角色永远面向目标，相机也转向目标
		Move->bOrientRotationToMovement = false;
		FVector To = T->GetActorLocation() - GetActorLocation();
		To.Z = 0.f;
		if (!To.IsNearlyZero())
		{
			const FRotator Want(0.f, To.Rotation().Yaw, 0.f);
			SetActorRotation(FMath::RInterpTo(GetActorRotation(), Want, Dt, 16.f));
			if (Controller != nullptr)
			{
				FRotator CR = Controller->GetControlRotation();
				FRotator Target(0.f, Want.Yaw, 0.f);
				CR = FMath::RInterpTo(CR, Target, Dt, 9.f);
				Controller->SetControlRotation(CR);
			}
		}
		return;
	}

	Move->bOrientRotationToMovement = true;
}

void ACangHaiCharacter::UpdateWeaponVisual(float Dt)
{
	if (WeaponPivot == nullptr)
	{
		return;
	}
	float TargetYaw = 0.f;
	if (Combat->IsAttacking())
	{
		const float T = Combat->GetStateTime();
		if (T < 0.16f)
		{
			TargetYaw = -55.f;
		}
		else if (T < 0.42f)
		{
			TargetYaw = FMath::Lerp(-55.f, 75.f, FMath::Clamp((T - 0.16f) / 0.26f, 0.f, 1.f));
		}
		else
		{
			TargetYaw = 0.f;
		}
	}
	else if (Combat->IsBlocking())
	{
		TargetYaw = 25.f;
	}
	WeaponSwingYaw = FMath::FInterpTo(WeaponSwingYaw, TargetYaw, Dt, 20.f);
	WeaponPivot->SetRelativeRotation(FRotator(0.f, WeaponSwingYaw, 0.f));
}
