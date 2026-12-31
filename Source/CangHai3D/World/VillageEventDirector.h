#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CangHaiTypes.h"
#include "VillageEventDirector.generated.h"

class ACangHaiCharacter;
class ACangHaiEnemy;
class ACangHaiInteractableActor;
class UCangHaiDataSubsystem;
class UCangHaiQuestSubsystem;
class UCangHaiDialogueSubsystem;
class UCangHaiInventoryComponent;
class ADirectionalLight;
class ASkyLight;
class APointLight;
class UMaterialInterface;

// =====================================================================
//  章节导演（AVillageEventDirector）
//    - 章节状态机：Prologue → VillageDay → ForestInvestigated → RaidReady
//                   → RaidActive → BossDefeated → ChapterEnd
//    - 灰盒世界初始化、遭遇刷怪、NPC/交互物
//    - 检查点、自动存档、死亡回检查点
//    - 固定三阶段光照（雨夜 / 雨后白昼 / 火把夜色）
// =====================================================================
UCLASS()
class CANGHAI3D_API AVillageEventDirector : public AActor
{
	GENERATED_BODY()

public:
	AVillageEventDirector();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** 由 GameMode 在 StartPlay 时调用：建灰盒、灯光、交互物、绑子系统 */
	void InitializeWorld();
	void BindPlayer(ACangHaiCharacter* InPlayer);

	// ---- 顶层流程 ----
	void BeginTitle();
	void StartNewGame();
	bool ContinueGame();
	void ReturnToTitle();
	bool HasSave() const;

	EChapterState GetChapterState() const { return ChapterState; }
	void SetChapterState(EChapterState NewState);

	// ---- 事件 ----
	void NotifyEnemyDied(ACangHaiEnemy* Enemy);
	void HandleInteract(const FString& ActionId);
	void HandleDialogueAction(const FString& Action);
	void OnDialogueFinished(const FString& DialogueId);
	void OnQuestCompleted(const FString& QuestId);

	// ---- 标记 ----
	bool GetFlag(const FString& Flag) const { return Flags.Contains(Flag); }
	void SetFlag(const FString& Flag, bool bValue = true);
	FString SerializeFlags() const;
	void DeserializeFlags(const FString& In);

	// ---- 文本 / 提示 ----
	FString T(const FString& Key) const;
	void ShowToast(const FString& Text, float Seconds = 2.5f);
	FString GetToastText() const;
	float GetToastAlpha() const;

	ACangHaiCharacter* GetPlayer() const { return Player.Get(); }
	ACangHaiEnemy* GetBoss() const { return BossEnemy.Get(); }
	bool IsPlayerDead() const;
	float GetDeathTimer() const { return DeathTimer; }

	/** 当前是否在 Boss 战（有存活的 Boss） */
	bool IsBossFightActive() const;

	/** 调试：强制推进状态（F1 调试用） */
	void DebugSkipTo(EChapterState NewState);

private:
	// ---- 世界 ----
	bool bWorldBuilt = false;

	UPROPERTY()
	ADirectionalLight* SunLight = nullptr;

	UPROPERTY()
	ASkyLight* SkyLight = nullptr;

	UPROPERTY()
	TArray<APointLight*> TorchLights;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> TorchMatBase;

	// ---- 运行时状态 ----
	EChapterState ChapterState = EChapterState::Title;
	TSet<FString> Flags;

	TWeakObjectPtr<ACangHaiCharacter> Player;
	TWeakObjectPtr<ACangHaiEnemy> BossEnemy;
	TArray<TWeakObjectPtr<ACangHaiEnemy>> LiveEnemies;
	TMap<FString, TWeakObjectPtr<ACangHaiInteractableActor>> Interactables;

	// ---- 检查点 / 存档 ----
	FString CheckpointId;
	FVector CheckpointLoc = FVector::ZeroVector;
	float CheckpointYaw = 0.f;
	int32 CheckpointPotions = 2;

	// ---- 杂项 ----
	float DeathTimer = -1.f;
	FString ToastText;
	float ToastStartTime = -100.f;
	float ToastDuration = 2.5f;
	int32 DummyHits = 0;
	bool bTitleStarted = false;

	// ---- 子系统访问 ----
	UCangHaiDataSubsystem* Data() const;
	UCangHaiQuestSubsystem* Quests() const;
	UCangHaiDialogueSubsystem* Dialogue() const;
	UCangHaiInventoryComponent* Inv() const;

	// ---- 初始化 ----
	void SetupLighting();
	void CreateInteractables();
	ACangHaiInteractableActor* AddInteractable(const FString& InActionId, const FString& PromptKey,
		const FVector& Loc, const FVector& SizeCm, const FLinearColor& Color, bool bCylinder = false,
		float InteractRadius = 280.f);
	ACangHaiInteractableActor* FindInteractable(const FString& ActionId) const;
	void SetInteractableEnabled(const FString& ActionId, bool bEnabled);
	void UpdateInteractableStates();

	// ---- 光照 ----
	void ApplyLightingForState();

	// ---- 战斗事件 ----
	ACangHaiEnemy* SpawnEnemy(const FString& EnemyId, const FVector& Loc, float Yaw);
	void SpawnRaidEntrance();
	void ClearEnemies();
	void UpdateZoneTriggers();
	void RespawnAtCheckpoint();

	// ---- 流程辅助 ----
	void GiveItem(const FString& Id, int32 Count, bool bReportCollect = true);
	void SyncCollectObjectives(const FString& QuestId);
	void SetCheckpoint(const FString& Id, const FVector& Loc, float Yaw);
	void SaveCheckpoint();
	void RestoreAfterLoad();
	bool LoadSaveToState();
	void ClearRuntimeForNewGame();

	FString PickLiuboDialogue() const;
	FString PickYaopoDialogue() const;
	FString PickLaotieDialogue() const;
	FString PickXiaoerDialogue() const;
};
