#include "CangHaiInteractableActor.h"
#include "Components/StaticMeshComponent.h"

ACangHaiInteractableActor::ACangHaiInteractableActor()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ACangHaiInteractableActor::TriggerInteract()
{
	if (bEnabled)
	{
		OnInteracted.Broadcast(ActionId);
	}
}
