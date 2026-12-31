#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CangHaiTypes.h"
#include "CangHaiDataSubsystem.generated.h"

// =====================================================================
//  数据子系统：加载 Content/CangHai/Data/*.json
//     items.json / enemies.json / quests.json / dialogues.json / ui_texts.json
//  所有中文文案都在 JSON 里，C++ 源码只出现 id 与英文 key。
// =====================================================================
UCLASS()
class CANGHAI3D_API UCangHaiDataSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** 重新读盘（改完 JSON 可调用） */
	void Reload();

	const FItemDef* FindItem(const FString& Id) const;
	const FEnemyDef* FindEnemy(const FString& Id) const;
	const FQuestDef* FindQuest(const FString& Id) const;
	const FDialogueDef* FindDialogue(const FString& Id) const;

	/** 取 UI 文案，缺失返回 Fallback（或 key 本身） */
	FString GetUIText(const FString& Key, const FString& Fallback = FString()) const;

	TMap<FString, FItemDef> Items;
	TMap<FString, FEnemyDef> Enemies;
	TMap<FString, FQuestDef> Quests;
	TArray<FString> QuestOrder;
	TMap<FString, FDialogueDef> Dialogues;
	TMap<FString, FString> UITexts;

private:
	FString DataDir() const;
	bool LoadItems();
	bool LoadEnemies();
	bool LoadQuests();
	bool LoadDialogues();
	bool LoadUITexts();
};
