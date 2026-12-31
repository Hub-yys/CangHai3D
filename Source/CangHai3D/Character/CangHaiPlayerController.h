#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "CangHaiPlayerController.generated.h"

class ACangHaiHUD;
class ACangHaiCharacter;
class AVillageEventDirector;

// =====================================================================
//  玩家控制器：统一收键鼠输入，按当前 UI 模式分发
//    标题：Enter 新游戏 / C 继续 / Esc 退出
//    游玩：WASD 移动、鼠标镜头、左键轻击、右键重击、Q 格挡、空格闪步、
//          中键锁定、1 流云斩、R 用药、E 交互、Tab 任务、I 背包、Esc 暂停
// =====================================================================
UCLASS()
class CANGHAI3D_API ACangHaiPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ACangHaiPlayerController();

	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

private:
	ACangHaiHUD* GetCangHaiHUD() const;
	ACangHaiCharacter* GetCangHaiChar() const;
	AVillageEventDirector* GetDirector() const;
	bool IsDialogueActive() const;
	void AdvanceDialogue();

	void OnTurn(float V);
	void OnLookUp(float V);
	void OnMoveForwardInput(float V);
	void OnMoveRightInput(float V);
	void OnAttackLight();
	void OnAttackHeavy();
	void OnBlockPressed();
	void OnBlockReleased();
	void OnDodge();
	void OnLockOn();
	void OnSkill();
	void OnPotion();
	void OnInteract();
	void OnQuestLog();
	void OnInventoryKey();
	void OnPause();
	void OnConfirm();
	void OnContinueKey();
	void OnSprintPressed();
	void OnSprintReleased();
};
