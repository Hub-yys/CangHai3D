#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "CangHaiSaveGame.generated.h"

// =====================================================================
//  存档：章节、检查点、任务/背包/标记（JSON 化字符串）、玩家状态
//  3D 工程独立版本号与存档路径，不承诺兼容旧 2D 存档
// =====================================================================
UCLASS()
class CANGHAI3D_API UCangHaiSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	int32 Version = 1;

	UPROPERTY()
	bool bValid = false;

	UPROPERTY()
	FString ChapterState;

	UPROPERTY()
	FString CheckpointId;

	UPROPERTY()
	FVector PlayerLocation = FVector::ZeroVector;

	UPROPERTY()
	float PlayerYaw = 0.f;

	UPROPERTY()
	FString QuestBlock;

	UPROPERTY()
	FString InventoryBlock;

	UPROPERTY()
	FString FlagsBlock;

	UPROPERTY()
	float HP = 100.f;

	UPROPERTY()
	float Stamina = 100.f;

	UPROPERTY()
	float MP = 60.f;

	UPROPERTY()
	int32 PotionCount = 2;

	static const TCHAR* SlotName() { return TEXT("CangHai3D_Slot0"); }
};
