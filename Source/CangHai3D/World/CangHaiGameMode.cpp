#include "CangHaiGameMode.h"

#include "CangHaiWorldLayout.h"
#include "VillageEventDirector.h"
#include "Character/CangHaiCharacter.h"
#include "Character/CangHaiPlayerController.h"
#include "UI/CangHaiHUD.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

ACangHaiGameMode::ACangHaiGameMode()
{
	PrimaryActorTick.bCanEverTick = true;

	PlayerControllerClass = ACangHaiPlayerController::StaticClass();
	HUDClass = ACangHaiHUD::StaticClass();
	DefaultPawnClass = nullptr;
}

void ACangHaiGameMode::StartPlay()
{
	Super::StartPlay();
	TryInitializeWorld();
}

void ACangHaiGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bInitialized)
	{
		TryInitializeWorld();
	}
}

void ACangHaiGameMode::RestartPlayer(AController* NewPlayer)
{
	// 不使用默认的 PlayerStart 生成；玩家由 TryInitializeWorld 统一创建
}

void ACangHaiGameMode::TryInitializeWorld()
{
	if (bInitialized)
	{
		return;
	}
	UWorld* W = GetWorld();
	if (W == nullptr)
	{
		return;
	}
	ACangHaiPlayerController* PC = Cast<ACangHaiPlayerController>(W->GetFirstPlayerController());
	if (PC == nullptr)
	{
		return; // 等 PlayerController 就绪后的下一帧再试
	}

	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AVillageEventDirector* D = W->SpawnActor<AVillageEventDirector>(AVillageEventDirector::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, P);
	Director = D;
	if (D != nullptr)
	{
		D->InitializeWorld();
	}

	ACangHaiCharacter* Chr = W->SpawnActor<ACangHaiCharacter>(ACangHaiCharacter::StaticClass(), CangHaiWorld::TempleSpawn, FRotator::ZeroRotator, P);
	if (Chr != nullptr && PC != nullptr)
	{
		PC->Possess(Chr);
		PC->SetControlRotation(FRotator(-12.f, 0.f, 0.f));
	}

	if (D != nullptr)
	{
		D->BindPlayer(Chr);
		D->BeginTitle();
	}

	ACangHaiHUD* HUD = Cast<ACangHaiHUD>(PC->GetHUD());
	if (HUD == nullptr)
	{
		PC->ClientSetHUD(ACangHaiHUD::StaticClass());
		HUD = Cast<ACangHaiHUD>(PC->GetHUD());
	}
	if (HUD != nullptr)
	{
		HUD->SetMode(ECangHaiUIMode::Title);
	}

	bInitialized = true;
}
