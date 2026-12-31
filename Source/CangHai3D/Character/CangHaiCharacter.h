#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "CangHaiCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class UCangHaiAttributeComponent;
class UCangHaiCombatComponent;
class UCangHaiInventoryComponent;
class UCangHaiInteractionComponent;
class ACangHaiEnemy;

// =====================================================================
//  玩家角色（第三人称）
//    - WASD 相机相对移动 / 鼠标自由镜头 / 中键锁定
//    - 属性组件 + 战斗组件 + 背包 + 交互组件
//    - 灰盒视觉：胶囊里一根方块身体 + 右手一把方块长剑
// =====================================================================
UCLASS()
class CANGHAI3D_API ACangHaiCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ACangHaiCharacter();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, Category = "CangHai")
	USpringArmComponent* CameraBoom;

	UPROPERTY(VisibleAnywhere, Category = "CangHai")
	UCameraComponent* FollowCamera;

	UPROPERTY(VisibleAnywhere, Category = "CangHai")
	UCangHaiAttributeComponent* Attributes;

	UPROPERTY(VisibleAnywhere, Category = "CangHai")
	UCangHaiCombatComponent* Combat;

	UPROPERTY(VisibleAnywhere, Category = "CangHai")
	UCangHaiInventoryComponent* Inventory;

	UPROPERTY(VisibleAnywhere, Category = "CangHai")
	UCangHaiInteractionComponent* Interaction;

	UPROPERTY()
	UStaticMeshComponent* BodyMesh;

	UPROPERTY()
	USceneComponent* WeaponPivot;

	UPROPERTY()
	UStaticMeshComponent* SwordMesh;

	// ---- 输入转发（PlayerController 调用） ----
	void MoveForward(float Value);
	void MoveRight(float Value);
	void InputAttackLight();
	void InputAttackHeavy();
	void InputDodge();
	void InputSkill();
	void InputPotion();
	void InputBlock(bool bHeld);
	void InputLockOn();
	void InputInteract();
	void SetSprint(bool bOn) { bSprinting = bOn; }

	// ---- 查询 ----
	FVector GetMoveInputWorldDir() const;
	FVector GetAimDirection() const;
	bool HasPotion() const;
	bool ConsumePotion();
	float GetPotionHealAmount() const { return 35.f; }

	// ---- 战斗结算 ----
	/** 敌人命中玩家：处理闪避无敌帧 / 正面格挡减伤 / 精力破防失衡。返回实际伤害 */
	float ReceiveEnemyHit(float Damage, AActor* Source);

	// ---- 检查点复活 ----
	void ReviveAt(const FVector& Location, float Yaw);

	// ---- 交给 HUD 的一次性提示 ----
	void ShowHint(const FString& UITextKey, float Seconds = 2.5f);
	FString GetActiveHint() const;

	UPROPERTY()
	UActorComponent* UnusedFiller = nullptr; // reserved

	// ---- 组件访问器 ----
	UCangHaiAttributeComponent* GetAttributes() const { return Attributes; }
	UCangHaiCombatComponent* GetCombat() const { return Combat; }
	UCangHaiInventoryComponent* GetInventory() const { return Inventory; }
	UCangHaiInteractionComponent* GetInteraction() const { return Interaction; }

private:
	float InputForward = 0.f;
	float InputRight = 0.f;
	bool bSprinting = false;
	float WeaponSwingYaw = 0.f;
	FString HintText;
	float HintTime = -100.f;

	void UpdateMovement(float Dt);
	void UpdateFacing(float Dt);
	void UpdateWeaponVisual(float Dt);
	void UpdateLockTarget();
	void ApplyGrayboxLook();
};
