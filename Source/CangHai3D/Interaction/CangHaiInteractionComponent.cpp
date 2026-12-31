#include "CangHaiInteractionComponent.h"
#include "CangHaiInteractableActor.h"

#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

UCangHaiInteractionComponent::UCangHaiInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UCangHaiInteractionComponent::ClearFocus()
{
	Focused = nullptr;
}

void UCangHaiInteractionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	AActor* Owner = GetOwner();
	UWorld* W = GetWorld();
	if (Owner == nullptr || W == nullptr)
	{
		return;
	}

	ACangHaiInteractableActor* Best = nullptr;
	float BestDist = 1e9f;

	for (TActorIterator<ACangHaiInteractableActor> It(W); It; ++It)
	{
		ACangHaiInteractableActor* A = *It;
		if (A == nullptr || !A->CanInteract())
		{
			continue;
		}
		const float D = FVector::Dist2D(A->GetActorLocation(), Owner->GetActorLocation());
		if (D <= A->InteractRadius && D < BestDist)
		{
			BestDist = D;
			Best = A;
		}
	}
	Focused = Best;
}

FString UCangHaiInteractionComponent::GetPrompt() const
{
	if (const ACangHaiInteractableActor* A = Focused.Get())
	{
		return A->PromptText;
	}
	return FString();
}

bool UCangHaiInteractionComponent::Interact()
{
	ACangHaiInteractableActor* A = Focused.Get();
	if (A == nullptr || !A->CanInteract())
	{
		return false;
	}
	A->TriggerInteract();
	return true;
}
