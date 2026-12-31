#include "CangHaiAIController.h"
#include "GameFramework/Pawn.h"

ACangHaiAIController::ACangHaiAIController()
{
	bWantsPlayerState = false;
	bAttachToPawn = false;
}

void ACangHaiAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	// 朝向由 ACangHaiEnemy 自己控制（FaceTarget）
	if (InPawn != nullptr)
	{
		InPawn->bUseControllerRotationYaw = false;
	}
}
