#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "CangHaiHUD.generated.h"

class AVillageEventDirector;
class ACangHaiCharacter;
class ACangHaiEnemy;

// UI 模式（HUD 根据它画哪一层）
enum class ECangHaiUIMode : uint8
{
	Title,
	Playing,
	Paused,
	QuestLog,
	Inventory
};

// =====================================================================
//  界面层（灰盒版，AHUD 画布绘制）
//    - 标题 / HUD（气血·精力·内力 / 招式 / 目标追踪 / 交互提示 / 对话）
//    - 任务日志 Tab / 简背包 I / 暂停 Esc
//    - 首领血条、敌人头顶血条、飘字提示
//  中文用 Content/Fonts/simhei.ttf（引擎默认字体没有中文）
// =====================================================================
UCLASS()
class CANGHAI3D_API ACangHaiHUD : public AHUD
{
	GENERATED_BODY()

public:
	ACangHaiHUD();

	virtual void BeginPlay() override;
	virtual void DrawHUD() override;

	ECangHaiUIMode GetMode() const { return Mode; }
	void SetMode(ECangHaiUIMode InMode) { Mode = InMode; }

private:
	ECangHaiUIMode Mode = ECangHaiUIMode::Title;

	// ---- 画布基础 ----
	float W = 0.f;
	float H = 0.f;
	void DrawRect(float X, float Y, float InW, float InH, const FLinearColor& Color);
	void DrawBar(float X, float Y, float InW, float InH, float Ratio, const FLinearColor& Fill, const FLinearColor& Back);
	float TextWidth(const FString& Str, float FontSize) const;
	TArray<FString> WrapText(const FString& Str, float MaxWidth, float FontSize) const;
	void Text(const FString& Str, float X, float Y, float FontSize, const FLinearColor& Color);
	void TextC(const FString& Str, float CenterX, float Y, float FontSize, const FLinearColor& Color);
	void TextR(const FString& Str, float RightX, float Y, float FontSize, const FLinearColor& Color);

	// ---- 各层 ----
	void DrawTitle(AVillageEventDirector* Dir);
	void DrawGameplayHUD(AVillageEventDirector* Dir);
	void DrawDialogue(AVillageEventDirector* Dir);
	void DrawPause(AVillageEventDirector* Dir);
	void DrawQuestLog(AVillageEventDirector* Dir);
	void DrawInventory(AVillageEventDirector* Dir);
	void DrawEnding(AVillageEventDirector* Dir);
	void DrawEnemyBars();

	ACangHaiCharacter* GetPlayer() const;
	ACangHaiEnemy* GetBoss() const;
};
