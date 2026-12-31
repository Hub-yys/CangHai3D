#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CangHaiInteractableActor.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FCangHaiInteractedDelegate, const FString& /*ActionId*/);

// =====================================================================
//  可交互物：NPC 对话点 / 拾取物 / 线索 / 门 / 客栈床铺 等
//  由 Director 生成并绑定 ActionId；交互时广播给 Director 处理。
// =====================================================================
UCLASS()
class CANGHAI3D_API ACangHaiInteractableActor : public AActor
{
	GENERATED_BODY()

public:
	ACangHaiInteractableActor();

	UPROPERTY(VisibleAnywhere)
	USceneComponent* Root;

	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* Mesh;

	/** Director 用来区分这是什么东西 */
	FString ActionId;

	/** 显示给玩家的提示（来自 ui_texts） */
	FString PromptText;

	/** 交互距离（cm） */
	float InteractRadius = 280.f;

	bool bEnabled = true;

	FCangHaiInteractedDelegate OnInteracted;

	bool CanInteract() const { return bEnabled; }
	void SetEnabled(bool bInEnabled) { bEnabled = bInEnabled; }
	void SetPrompt(const FString& InPrompt) { PromptText = InPrompt; }

	void TriggerInteract();
};
