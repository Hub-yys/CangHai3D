#include "CangHaiHUD.h"

#include "AI/CangHaiEnemy.h"
#include "Character/CangHaiCharacter.h"
#include "Combat/CangHaiAttributeComponent.h"
#include "Combat/CangHaiCombatComponent.h"
#include "Data/CangHaiDataSubsystem.h"
#include "Dialogue/CangHaiDialogueSubsystem.h"
#include "Inventory/CangHaiInventoryComponent.h"
#include "Interaction/CangHaiInteractionComponent.h"
#include "Quest/CangHaiQuestSubsystem.h"
#include "World/CangHaiGameMode.h"
#include "World/VillageEventDirector.h"

#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Misc/Paths.h"

namespace
{
	const FLinearColor ColWhite(0.94f, 0.92f, 0.86f, 1.f);
	const FLinearColor ColGold(0.95f, 0.82f, 0.45f, 1.f);
	const FLinearColor ColDim(0.62f, 0.60f, 0.54f, 1.f);
	const FLinearColor ColRed(0.80f, 0.22f, 0.20f, 1.f);
	const FLinearColor ColGreen(0.32f, 0.74f, 0.40f, 1.f);
	const FLinearColor ColBlue(0.26f, 0.52f, 0.88f, 1.f);
	const FLinearColor ColBack(0.08f, 0.08f, 0.09f, 0.82f);

	FSlateFontInfo MakeFont(float Size)
	{
		static FString FontPath;
		if (FontPath.IsEmpty())
		{
			FontPath = FPaths::ProjectContentDir() / TEXT("Fonts/simhei.ttf");
		}
		return FSlateFontInfo(FontPath, Size);
	}
}

ACangHaiHUD::ACangHaiHUD()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ACangHaiHUD::BeginPlay()
{
	Super::BeginPlay();
}

ACangHaiCharacter* ACangHaiHUD::GetPlayer() const
{
	APlayerController* PC = GetOwningPlayerController();
	if (PC == nullptr)
	{
		return nullptr;
	}
	return Cast<ACangHaiCharacter>(PC->GetPawn());
}

ACangHaiEnemy* ACangHaiHUD::GetBoss() const
{
	AVillageEventDirector* Dir = nullptr;
	if (UWorld* W = GetWorld())
	{
		if (ACangHaiGameMode* GM = W->GetAuthGameMode<ACangHaiGameMode>())
		{
			Dir = GM->GetDirector();
		}
	}
	return Dir ? Dir->GetBoss() : nullptr;
}

// ---------------------------------------------------------------------
//  画布基础
// ---------------------------------------------------------------------
void ACangHaiHUD::DrawRect(float X, float Y, float InW, float InH, const FLinearColor& Color)
{
	if (Canvas == nullptr || InW <= 0.f || InH <= 0.f)
	{
		return;
	}
	FCanvasTileItem Tile(FVector2D(X, Y), FVector2D(InW, InH), Color);
	Tile.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Tile);
}

void ACangHaiHUD::DrawBar(float X, float Y, float InW, float InH, float Ratio, const FLinearColor& Fill, const FLinearColor& Back)
{
	DrawRect(X, Y, InW, InH, Back);
	DrawRect(X, Y, InW * FMath::Clamp(Ratio, 0.f, 1.f), InH, Fill);
}

float ACangHaiHUD::TextWidth(const FString& Str, float FontSize) const
{
	float Total = 0.f;
	for (int32 i = 0; i < Str.Len(); ++i)
	{
		const TCHAR C = Str[i];
		Total += (C >= 0x2E80) ? FontSize : FontSize * 0.56f;
	}
	return Total;
}

void ACangHaiHUD::Text(const FString& Str, float X, float Y, float FontSize, const FLinearColor& Color)
{
	if (Canvas == nullptr || Str.IsEmpty())
	{
		return;
	}
	FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(Str), MakeFont(FontSize), Color);
	Item.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Item);
}

void ACangHaiHUD::TextC(const FString& Str, float CenterX, float Y, float FontSize, const FLinearColor& Color)
{
	Text(Str, CenterX - TextWidth(Str, FontSize) * 0.5f, Y, FontSize, Color);
}

void ACangHaiHUD::TextR(const FString& Str, float RightX, float Y, float FontSize, const FLinearColor& Color)
{
	Text(Str, RightX - TextWidth(Str, FontSize), Y, FontSize, Color);
}

TArray<FString> ACangHaiHUD::WrapText(const FString& Str, float MaxWidth, float FontSize) const
{
	TArray<FString> Lines;
	FString Cur;
	float CurW = 0.f;
	for (int32 i = 0; i < Str.Len(); ++i)
	{
		const TCHAR C = Str[i];
		if (C == TEXT('\n'))
		{
			Lines.Add(Cur);
			Cur.Reset();
			CurW = 0.f;
			continue;
		}
		const float CW = (C >= 0x2E80) ? FontSize : FontSize * 0.56f;
		if (CurW + CW > MaxWidth && Cur.Len() > 0)
		{
			Lines.Add(Cur);
			Cur.Reset();
			CurW = 0.f;
		}
		Cur.AppendChar(C);
		CurW += CW;
	}
	if (Cur.Len() > 0)
	{
		Lines.Add(Cur);
	}
	if (Lines.Num() == 0)
	{
		Lines.Add(FString());
	}
	return Lines;
}

// ---------------------------------------------------------------------
//  主入口
// ---------------------------------------------------------------------
void ACangHaiHUD::DrawHUD()
{
	Super::DrawHUD();
	if (Canvas == nullptr)
	{
		return;
	}
	W = Canvas->SizeX;
	H = Canvas->SizeY;
	if (W <= 0.f || H <= 0.f)
	{
		return;
	}

	UWorld* World = GetWorld();
	ACangHaiGameMode* GM = World ? World->GetAuthGameMode<ACangHaiGameMode>() : nullptr;
	AVillageEventDirector* Dir = GM ? GM->GetDirector() : nullptr;
	if (Dir == nullptr)
	{
		return;
	}

	if (Mode == ECangHaiUIMode::Title)
	{
		DrawTitle(Dir);
		return;
	}

	DrawGameplayHUD(Dir);

	switch (Mode)
	{
	case ECangHaiUIMode::Paused:
		DrawPause(Dir);
		break;
	case ECangHaiUIMode::QuestLog:
		DrawQuestLog(Dir);
		break;
	case ECangHaiUIMode::Inventory:
		DrawInventory(Dir);
		break;
	default:
		break;
	}

	// 对话（普通游玩态）
	if (Mode == ECangHaiUIMode::Playing)
	{
		DrawDialogue(Dir);

		UCangHaiDialogueSubsystem* Dl = GetGameInstance() ? GetGameInstance()->GetSubsystem<UCangHaiDialogueSubsystem>() : nullptr;
		const bool bDialogue = Dl != nullptr && Dl->IsActive();
		if (!bDialogue && Dir->GetChapterState() == EChapterState::ChapterEnd)
		{
			DrawEnding(Dir);
		}
	}
}

// ---------------------------------------------------------------------
//  标题
// ---------------------------------------------------------------------
void ACangHaiHUD::DrawTitle(AVillageEventDirector* Dir)
{
	const float S = H / 720.f;
	DrawRect(0.f, 0.f, W, H, FLinearColor(0.02f, 0.02f, 0.03f, 0.80f));

	const float CX = W * 0.5f;
	TextC(Dir->T(TEXT("title.name")), CX, H * 0.22f, 92.f * S, ColGold);
	TextC(Dir->T(TEXT("title.subtitle")), CX, H * 0.22f + 112.f * S, 24.f * S, ColDim);

	float Y = H * 0.50f;
	TextC(Dir->T(TEXT("title.start")), CX, Y, 30.f * S, ColWhite);
	const bool bSave = Dir->HasSave();
	TextC(Dir->T(bSave ? TEXT("title.continue") : TEXT("title.no_save")), CX, Y + 56.f * S, 26.f * S, bSave ? ColWhite : ColDim);
	TextC(Dir->T(TEXT("title.quit")), CX, Y + 112.f * S, 26.f * S, ColDim);

	TextC(Dir->T(TEXT("title.controls1")), CX, H - 84.f * S, 16.f * S, ColDim);
	TextC(Dir->T(TEXT("title.controls2")), CX, H - 58.f * S, 16.f * S, ColDim);
}

// ---------------------------------------------------------------------
//  游玩 HUD
// ---------------------------------------------------------------------
void ACangHaiHUD::DrawGameplayHUD(AVillageEventDirector* Dir)
{
	const float S = H / 720.f;
	ACangHaiCharacter* P = GetPlayer();
	if (P == nullptr)
	{
		return;
	}
	UCangHaiAttributeComponent* A = P->GetAttributes();
	UCangHaiCombatComponent* Cb = P->GetCombat();
	UCangHaiInventoryComponent* Inv = P->GetInventory();

	// ---- 左上：气血 / 精力 / 内力 ----
	const float X = 28.f * S;
	float Y = 22.f * S;
	if (A != nullptr)
	{
		DrawBar(X, Y, 300.f * S, 18.f * S, A->GetHPRatio(), ColRed, ColBack);
		Text(FString::Printf(TEXT("%s  %d / %d"), *Dir->T(TEXT("hud.hp")),
			FMath::CeilToInt(A->HP), FMath::CeilToInt(A->MaxHP)), X + 8.f * S, Y + 1.f * S, 14.f * S, ColWhite);

		Y += 24.f * S;
		DrawBar(X, Y, 300.f * S, 12.f * S, A->GetStaminaRatio(), ColGreen, ColBack);
		Text(FString::Printf(TEXT("%s %d"), *Dir->T(TEXT("hud.stamina")), FMath::CeilToInt(A->Stamina)), X + 8.f * S, Y - 2.f * S, 12.f * S, ColWhite);

		Y += 18.f * S;
		DrawBar(X, Y, 300.f * S, 12.f * S, A->GetMPRatio(), ColBlue, ColBack);
		Text(FString::Printf(TEXT("%s %d"), *Dir->T(TEXT("hud.mp")), FMath::CeilToInt(A->MP)), X + 8.f * S, Y - 2.f * S, 12.f * S, ColWhite);
	}

	Y += 26.f * S;
	if (Inv != nullptr)
	{
		const int32 Potions = Inv->GetCount(TEXT("jine_yao"));
		Text(FString::Printf(TEXT("%s ×%d   [R]"), *Dir->T(TEXT("hud.potion")), Potions), X, Y, 15.f * S, ColGold);
	}

	// ---- 右上：当前任务追踪 ----
	UCangHaiQuestSubsystem* Q = GetGameInstance() ? GetGameInstance()->GetSubsystem<UCangHaiQuestSubsystem>() : nullptr;
	if (Q != nullptr)
	{
		const FQuestView V = Q->GetTrackedQuestView();
		if (!V.Name.IsEmpty())
		{
			const float RX = W - 28.f * S;
			float RY = 22.f * S;
			TextR(V.Name, RX, RY, 20.f * S, ColGold);
			RY += 28.f * S;
			for (const FObjectiveView& O : V.Objectives)
			{
				const FString Line = FString::Printf(TEXT("%s %s  %d/%d"), O.bDone ? TEXT("[x]") : TEXT("[ ]"), *O.Desc, O.Current, O.Need);
				TextR(Line, RX, RY, 14.f * S, O.bDone ? ColDim : ColWhite);
				RY += 21.f * S;
			}
		}
		else if (Dir->GetChapterState() == EChapterState::Prologue)
		{
			TextR(Dir->T(TEXT("hud.prologue_hint")), W - 28.f * S, 22.f * S, 16.f * S, ColGold);
		}
	}

	// ---- 首领血条 ----
	if (ACangHaiEnemy* B = GetBoss())
	{
		if (B->IsActive() && !B->IsDead())
		{
			const float BW = W * 0.44f;
			const float BX = (W - BW) * 0.5f;
			const float BY = 42.f * S;
			TextC(B->GetDisplayName(), W * 0.5f, BY - 30.f * S, 22.f * S, ColGold);
			DrawBar(BX, BY, BW, 16.f * S, B->GetHPRatio(), FLinearColor(0.72f, 0.14f, 0.12f, 1.f), ColBack);
		}
	}

	// ---- 敌人头顶血条 ----
	DrawEnemyBars();

	// ---- 交互提示 ----
	UCangHaiDialogueSubsystem* Dl = GetGameInstance() ? GetGameInstance()->GetSubsystem<UCangHaiDialogueSubsystem>() : nullptr;
	const bool bDialogue = Dl != nullptr && Dl->IsActive();
	if (!bDialogue && P->GetInteraction() != nullptr)
	{
		const FString Prompt = P->GetInteraction()->GetPrompt();
		if (!Prompt.IsEmpty())
		{
			TextC(FString::Printf(TEXT("[E]  %s"), *Prompt), W * 0.5f, H * 0.64f, 22.f * S, ColGold);
		}
	}

	// ---- 失败提示 / 角色提示 ----
	if (Cb != nullptr)
	{
		const FString Fail = Cb->GetLastFailText();
		if (!Fail.IsEmpty())
		{
			TextC(Dir->T(Fail), W * 0.5f, H * 0.58f, 18.f * S, FLinearColor(0.96f, 0.56f, 0.46f, 1.f));
		}
	}
	const FString HintKey = P->GetActiveHint();
	if (!HintKey.IsEmpty())
	{
		TextC(Dir->T(HintKey), W * 0.5f, H * 0.54f, 18.f * S, ColGold);
	}

	// ---- 顶部飘字 ----
	const FString Toast = Dir->GetToastText();
	if (!Toast.IsEmpty())
	{
		FLinearColor C = ColWhite;
		C.A = Dir->GetToastAlpha();
		TextC(Toast, W * 0.5f, H * 0.15f, 26.f * S, C);
	}

	// ---- 死亡遮罩 ----
	if (Dir->IsPlayerDead() || Dir->GetDeathTimer() > 0.f)
	{
		DrawRect(0.f, 0.f, W, H, FLinearColor(0.f, 0.f, 0.f, 0.62f));
		TextC(Dir->T(TEXT("msg.died")), W * 0.5f, H * 0.44f, 44.f * S, ColRed);
		TextC(Dir->T(TEXT("msg.respawn_hint")), W * 0.5f, H * 0.54f, 20.f * S, ColDim);
	}
}

void ACangHaiHUD::DrawEnemyBars()
{
	APlayerController* PC = GetOwningPlayerController();
	if (PC == nullptr || GetWorld() == nullptr)
	{
		return;
	}
	const float S = H / 720.f;
	for (TActorIterator<ACangHaiEnemy> It(GetWorld()); It; ++It)
	{
		ACangHaiEnemy* E = *It;
		if (E == nullptr || E->IsDead() || !E->IsActive() || E->IsBoss())
		{
			continue;
		}
		FVector Head = E->GetActorLocation() + FVector(0.f, 0.f, 120.f);
		FVector2D SP;
		if (!PC->ProjectWorldLocationToScreen(Head, SP, true))
		{
			continue;
		}
		const float BW = 84.f * S;
		DrawBar(SP.X - BW * 0.5f, SP.Y, BW, 8.f * S, E->GetHPRatio(), ColRed, ColBack);
		TextC(FString::Printf(TEXT("%s %d"), *E->GetDisplayName(), FMath::CeilToInt(E->HP)), SP.X, SP.Y - 22.f * S, 13.f * S, ColWhite);
	}
}

// ---------------------------------------------------------------------
//  对话
// ---------------------------------------------------------------------
void ACangHaiHUD::DrawDialogue(AVillageEventDirector* Dir)
{
	UCangHaiDialogueSubsystem* Dl = GetGameInstance() ? GetGameInstance()->GetSubsystem<UCangHaiDialogueSubsystem>() : nullptr;
	if (Dl == nullptr || !Dl->IsActive())
	{
		return;
	}
	const float S = H / 720.f;
	const FDialogueLine Line = Dl->GetCurrentLine();

	const float BW = W * 0.68f;
	const float BX = (W - BW) * 0.5f;
	const float BH = 168.f * S;
	const float BY = H - BH - 34.f * S;

	DrawRect(BX - 3.f * S, BY - 3.f * S, BW + 6.f * S, BH + 6.f * S, FLinearColor(0.70f, 0.58f, 0.28f, 0.9f));
	DrawRect(BX, BY, BW, BH, FLinearColor(0.03f, 0.03f, 0.04f, 0.88f));

	if (!Line.Speaker.IsEmpty())
	{
		Text(Line.Speaker, BX + 26.f * S, BY + 14.f * S, 22.f * S, ColGold);
	}
	else
	{
		Text(Dir->T(TEXT("hud.narration")), BX + 26.f * S, BY + 14.f * S, 18.f * S, ColDim);
	}

	// 正文自动换行（最多 3 行）
	const TArray<FString> Wrapped = WrapText(Line.Text, BW - 52.f * S, 22.f * S);
	for (int32 i = 0; i < Wrapped.Num() && i < 3; ++i)
	{
		Text(Wrapped[i], BX + 26.f * S, BY + 48.f * S + i * 30.f * S, 22.f * S, ColWhite);
	}

	TextC(Dir->T(TEXT("hud.advance")), W * 0.5f, BY + BH - 30.f * S, 15.f * S, ColDim);
	TextR(FString::Printf(TEXT("%d / %d"), Dl->GetLineIndex() + 1, Dl->GetLineCount()), BX + BW - 22.f * S, BY + 16.f * S, 14.f * S, ColDim);
}

// ---------------------------------------------------------------------
//  暂停
// ---------------------------------------------------------------------
void ACangHaiHUD::DrawPause(AVillageEventDirector* Dir)
{
	const float S = H / 720.f;
	DrawRect(0.f, 0.f, W, H, FLinearColor(0.f, 0.f, 0.f, 0.66f));
	const float CX = W * 0.5f;
	TextC(Dir->T(TEXT("pause.title")), CX, H * 0.26f, 56.f * S, ColGold);
	float Y = H * 0.42f;
	TextC(Dir->T(TEXT("pause.resume")), CX, Y, 26.f * S, ColWhite);
	TextC(Dir->T(TEXT("pause.to_title")), CX, Y + 56.f * S, 26.f * S, ColWhite);
	TextC(Dir->T(TEXT("pause.quit")), CX, Y + 112.f * S, 26.f * S, ColWhite);
	TextC(Dir->T(TEXT("pause.controls")), CX, H * 0.80f, 16.f * S, ColDim);
}

// ---------------------------------------------------------------------
//  任务日志
// ---------------------------------------------------------------------
void ACangHaiHUD::DrawQuestLog(AVillageEventDirector* Dir)
{
	const float S = H / 720.f;
	DrawRect(0.f, 0.f, W, H, FLinearColor(0.f, 0.f, 0.f, 0.72f));
	const float CX = W * 0.5f;
	TextC(Dir->T(TEXT("questlog.title")), CX, 46.f * S, 44.f * S, ColGold);

	UCangHaiQuestSubsystem* Q = GetGameInstance() ? GetGameInstance()->GetSubsystem<UCangHaiQuestSubsystem>() : nullptr;
	if (Q == nullptr)
	{
		return;
	}
	const TArray<FQuestView> Views = Q->GetActiveQuestViews();
	if (Views.Num() == 0)
	{
		TextC(Dir->T(TEXT("questlog.empty")), CX, H * 0.44f, 22.f * S, ColDim);
	}
	else
	{
		float Y = 130.f * S;
		const float X = W * 0.18f;
		for (const FQuestView& V : Views)
		{
			Text(FString::Printf(TEXT("%s%s"), *V.Name, V.State == TEXT("ready") ? TEXT("  [可交付]") : TEXT("")), X, Y, 26.f * S, ColGold);
			Y += 34.f * S;
			for (const FObjectiveView& O : V.Objectives)
			{
				Text(FString::Printf(TEXT("    %s %s  %d/%d"), O.bDone ? TEXT("[x]") : TEXT("[ ]"), *O.Desc, O.Current, O.Need),
					X, Y, 19.f * S, O.bDone ? ColDim : ColWhite);
				Y += 27.f * S;
			}
			Y += 18.f * S;
			if (Y > H - 110.f * S)
			{
				break;
			}
		}
	}
	TextC(Dir->T(TEXT("questlog.close")), CX, H - 64.f * S, 18.f * S, ColDim);
}

// ---------------------------------------------------------------------
//  简背包
// ---------------------------------------------------------------------
void ACangHaiHUD::DrawInventory(AVillageEventDirector* Dir)
{
	const float S = H / 720.f;
	DrawRect(0.f, 0.f, W, H, FLinearColor(0.f, 0.f, 0.f, 0.72f));
	const float CX = W * 0.5f;
	TextC(Dir->T(TEXT("inventory.title")), CX, 46.f * S, 44.f * S, ColGold);

	ACangHaiCharacter* P = GetPlayer();
	UCangHaiInventoryComponent* Inv = P ? P->GetInventory() : nullptr;
	UCangHaiDataSubsystem* Data = GetGameInstance() ? GetGameInstance()->GetSubsystem<UCangHaiDataSubsystem>() : nullptr;
	if (Inv == nullptr)
	{
		return;
	}
	if (Inv->Items.Num() == 0)
	{
		TextC(Dir->T(TEXT("inventory.empty")), CX, H * 0.44f, 22.f * S, ColDim);
	}
	else
	{
		float Y = 130.f * S;
		const float X = W * 0.20f;
		for (const auto& It : Inv->Items)
		{
			FString Nm = It.Key;
			FString Ds;
			if (Data != nullptr)
			{
				if (const FItemDef* Def = Data->FindItem(It.Key))
				{
					Nm = Def->Name;
					Ds = Def->Desc;
				}
			}
			Text(FString::Printf(TEXT("%s  ×%d"), *Nm, It.Value), X, Y, 23.f * S, ColWhite);
			if (!Ds.IsEmpty())
			{
				Text(Ds, X + 230.f * S, Y + 4.f * S, 16.f * S, ColDim);
			}
			Y += 34.f * S;
			if (Y > H - 110.f * S)
			{
				break;
			}
		}
	}
	TextC(Dir->T(TEXT("inventory.close")), CX, H - 64.f * S, 18.f * S, ColDim);
}

// ---------------------------------------------------------------------
//  章节结算
// ---------------------------------------------------------------------
void ACangHaiHUD::DrawEnding(AVillageEventDirector* Dir)
{
	const float S = H / 720.f;
	DrawRect(0.f, 0.f, W, H, FLinearColor(0.02f, 0.03f, 0.05f, 0.88f));
	const float CX = W * 0.5f;
	TextC(Dir->T(TEXT("ending.title")), CX, H * 0.30f, 68.f * S, ColGold);
	TextC(Dir->T(TEXT("ending.line1")), CX, H * 0.48f, 24.f * S, ColWhite);
	TextC(Dir->T(TEXT("ending.line2")), CX, H * 0.53f, 24.f * S, ColWhite);
	TextC(Dir->T(TEXT("ending.hint")), CX, H * 0.74f, 20.f * S, ColDim);
}
