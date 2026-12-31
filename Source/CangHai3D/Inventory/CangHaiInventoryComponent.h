#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CangHaiInventoryComponent.generated.h"

// =====================================================================
//  背包组件：剑 / 药品 / 任务道具的简单数量管理
// =====================================================================
UCLASS(ClassGroup = (CangHai), meta = (BlueprintSpawnableComponent))
class CANGHAI3D_API UCangHaiInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCangHaiInventoryComponent();

	void AddItem(const FString& Id, int32 Count = 1);
	bool RemoveItem(const FString& Id, int32 Count = 1);
	int32 GetCount(const FString& Id) const;
	bool HasItem(const FString& Id) const { return GetCount(Id) > 0; }
	void Clear();

	FString SerializeBlock() const;
	void DeserializeBlock(const FString& In);

	TMap<FString, int32> Items;
};
