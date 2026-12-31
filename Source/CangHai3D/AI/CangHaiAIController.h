#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "CangHaiAIController.generated.h"

// =====================================================================
//  敌人 AI 控制器
//  首版用紧凑 C++ 状态机：决策逻辑在 ACangHaiEnemy::Tick 里，
//  控制器只负责占位（CharacterMovement 需要 Controller 才消费 AddMovementInput）。
// =====================================================================
UCLASS()
class CANGHAI3D_API ACangHaiAIController : public AAIController
{
	GENERATED_BODY()

public:
	ACangHaiAIController();

	virtual void OnPossess(APawn* InPawn) override;
};
