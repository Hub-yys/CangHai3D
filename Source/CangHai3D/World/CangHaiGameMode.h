#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CangHaiGameMode.generated.h"

class AVillageEventDirector;

// =====================================================================
//  GameMode：启动时自建一切（引擎空地图 Entry 上）
//    1) 生成 AVillageEventDirector 并 InitializeWorld（灰盒/灯光/交互物）
//    2) 生成 ACangHaiCharacter，交给 PlayerController Possess
//    3) 进入标题状态
//  地图里没有 PlayerStart，所以 RestartPlayer 被覆写为空；
//  玩家由 TryInitializeWorld 自己生成。
// =====================================================================
UCLASS()
class CANGHAI3D_API ACangHaiGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACangHaiGameMode();

	virtual void StartPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void RestartPlayer(AController* NewPlayer) override;

	AVillageEventDirector* GetDirector() const { return Director.Get(); }

private:
	TWeakObjectPtr<AVillageEventDirector> Director;
	bool bInitialized = false;

	void TryInitializeWorld();
};
