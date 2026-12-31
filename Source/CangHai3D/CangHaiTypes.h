#pragma once

#include "CoreMinimal.h"

// =====================================================================
//  《沧海行》梧桐村 3D 灰盒 —— 共享数据类型
//  （纯 C++ 结构，不走 UHT 反射；文本一律放在 Content/CangHai/Data/*.json）
// =====================================================================

enum class EChapterState : uint8
{
	Title = 0,
	Prologue,            // 雨夜醒来 · 破庙
	VillageDay,          // 入村 · 调查任务
	ForestInvestigated,  // 山道调查完成 · 回村汇报
	RaidReady,           // 客栈休息 · 入夜
	RaidActive,          // 夜袭 · 村口与广场
	BossDefeated,        // 击败独眼豹
	ChapterEnd           // 章节结束
};

inline const TCHAR* ChapterStateToStr(EChapterState S)
{
	switch (S)
	{
	case EChapterState::Title: return TEXT("Title");
	case EChapterState::Prologue: return TEXT("Prologue");
	case EChapterState::VillageDay: return TEXT("VillageDay");
	case EChapterState::ForestInvestigated: return TEXT("ForestInvestigated");
	case EChapterState::RaidReady: return TEXT("RaidReady");
	case EChapterState::RaidActive: return TEXT("RaidActive");
	case EChapterState::BossDefeated: return TEXT("BossDefeated");
	case EChapterState::ChapterEnd: return TEXT("ChapterEnd");
	default: return TEXT("Title");
	}
}

inline EChapterState ChapterStateFromStr(const FString& S)
{
	if (S == TEXT("Prologue")) return EChapterState::Prologue;
	if (S == TEXT("VillageDay")) return EChapterState::VillageDay;
	if (S == TEXT("ForestInvestigated")) return EChapterState::ForestInvestigated;
	if (S == TEXT("RaidReady")) return EChapterState::RaidReady;
	if (S == TEXT("RaidActive")) return EChapterState::RaidActive;
	if (S == TEXT("BossDefeated")) return EChapterState::BossDefeated;
	if (S == TEXT("ChapterEnd")) return EChapterState::ChapterEnd;
	return EChapterState::Title;
}

// ---------------- 物品 ----------------
struct FItemDef
{
	FString Id;
	FString Name;
	FString Type;      // weapon / consumable / material / quest
	FString Desc;
	float HealHP = 0.f;
	float HealMP = 0.f;
};

// ---------------- 敌人 ----------------
struct FEnemyDef
{
	FString Id;
	FString Name;
	float MaxHP = 60.f;
	float Damage = 12.f;
	float Windup = 0.65f;
	float Active = 0.15f;
	float Recover = 0.8f;
	float AttackRange = 240.f;   // cm
	float MoveSpeed = 280.f;     // cm/s
	bool bBoss = false;
};

// ---------------- 任务 ----------------
struct FQuestObjectiveDef
{
	FString Kind;    // talk / kill / collect / interact / reach / flag
	FString Target;
	int32 Count = 1;
	FString Desc;
};

struct FQuestRewardItem
{
	FString Id;
	int32 Count = 1;
};

struct FQuestDef
{
	FString Id;
	FString Name;
	FString Type;    // main / side
	FString Desc;
	TArray<FQuestObjectiveDef> Objectives;
	int32 RewardSilver = 0;
	TArray<FQuestRewardItem> RewardItems;
};

// ---------------- 对话 ----------------
struct FDialogueLine
{
	FString Speaker;
	FString Text;
};

struct FDialogueDef
{
	FString Id;
	TArray<FDialogueLine> Lines;
	FString Next;            // 播完自动接下一段对话
	TArray<FString> Actions; // 播完执行的动作命令
};

// ---------------- 给 UI 的只读视图 ----------------
struct FObjectiveView
{
	FString Desc;
	int32 Current = 0;
	int32 Need = 1;
	bool bDone = false;
};

struct FQuestView
{
	FString Id;
	FString Name;
	FString Desc;
	FString State;   // active / ready / completed
	TArray<FObjectiveView> Objectives;
};

// ---------------- 动作命令用的工具 ----------------
inline TArray<FString> SplitCommand(const FString& In)
{
	TArray<FString> Out;
	In.ParseIntoArray(Out, TEXT(":"), true);
	return Out;
}
