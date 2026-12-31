#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CangHaiInteractionComponent.generated.h"

class ACangHaiInteractableActor;

// =====================================================================
//  玩家交互组件：每帧找最近的可交互物（距离 + 大致朝向），
//  HUD 显示提示，按 E 触发。
// =====================================================================
UCLASS(ClassGroup = (CangHai), meta = (BlueprintSpawnableComponent))
class CANGHAI3D_API UCangHaiInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCangHaiInteractionComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	ACangHaiInteractableActor* GetFocused() const { return Focused.Get(); }
	FString GetPrompt() const;

	/** 触发当前聚焦交互物的交互；返回是否触发成功 */
	bool Interact();

	void ClearFocus();

private:
	TWeakObjectPtr<ACangHaiInteractableActor> Focused;
};
