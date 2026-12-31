#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CangHaiTypes.h"
#include "CangHaiQuestSubsystem.generated.h"

// 单个任务的运行时进度
struct FCangHaiQuestProgress
{
	FString State;            // active / ready / completed
	TArray<int32> Counts;     // 与 Def.Objectives 等长
	bool bGoalMet = false;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FCangHaiQuestChanged, const FString& /*QuestId*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FCangHaiQuestCompleted, const FString& /*QuestId*/);

// =====================================================================
//  任务子系统（GameInstance 作用域，跨地图常驻）
//    - 接取 / 目标计数 / 可交付 / 一次性发奖
//    - 事件来源：talk / kill / collect / interact / reach / flag
// =====================================================================
UCLASS()
class CANGHAI3D_API UCangHaiQuestSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	void ResetAll();

	bool AcceptQuest(const FString& QuestId);
	bool CompleteQuest(const FString& QuestId);

	/** 上报一个世界事件，推进所有 active / ready 任务里匹配的目标 */
	void ReportEvent(const FString& Kind, const FString& Target, int32 Count = 1);

	FString GetQuestState(const FString& QuestId) const;
	bool IsActiveOrReady(const FString& QuestId) const;
	bool IsCompleted(const FString& QuestId) const;

	/** 当前进行中（含可交付）的任务视图，供任务追踪 UI */
	TArray<FQuestView> GetActiveQuestViews() const;
	/** 全部任务视图（含已完成） */
	TArray<FQuestView> GetAllQuestViews() const;
	/** 当前推荐显示的一条主线目标（主线优先） */
	FQuestView GetTrackedQuestView() const;

	FString GetLastMessage() const { return LastMessage; }

	FString SerializeBlock() const;
	void DeserializeBlock(const FString& In);

	FCangHaiQuestChanged OnQuestChanged;
	FCangHaiQuestCompleted OnQuestCompleted;

private:
	TMap<FString, FCangHaiQuestProgress> Progress;
	FString LastMessage;

	const FQuestDef* FindDef(const FString& QuestId) const;
	void Refresh(const FString& QuestId, const FQuestDef& Def);
	bool CheckGoalMet(const FQuestDef& Def, const FCangHaiQuestProgress& P) const;
	FQuestView MakeView(const FQuestDef& Def, const FCangHaiQuestProgress& P) const;
};
