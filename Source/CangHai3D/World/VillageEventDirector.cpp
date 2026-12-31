#include "VillageEventDirector.h"

#include "CangHaiGraybox.h"
#include "CangHaiWorldLayout.h"

#include "AI/CangHaiEnemy.h"
#include "Character/CangHaiCharacter.h"
#include "Combat/CangHaiAttributeComponent.h"
#include "Combat/CangHaiCombatComponent.h"
#include "Data/CangHaiDataSubsystem.h"
#include "Dialogue/CangHaiDialogueSubsystem.h"
#include "Inventory/CangHaiInventoryComponent.h"
#include "Interaction/CangHaiInteractableActor.h"
#include "Quest/CangHaiQuestSubsystem.h"
#include "Save/CangHaiSaveGame.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PointLight.h"
#include "Engine/SkyAtmosphere.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

AVillageEventDirector::AVillageEventDirector()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AVillageEventDirector::BeginPlay()
{
	Super::BeginPlay();
}

// ---------------------------------------------------------------------
//  子系统访问
// ---------------------------------------------------------------------
UCangHaiDataSubsystem* AVillageEventDirector::Data() const
{
	UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetSubsystem<UCangHaiDataSubsystem>() : nullptr;
}

UCangHaiQuestSubsystem* AVillageEventDirector::Quests() const
{
	UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetSubsystem<UCangHaiQuestSubsystem>() : nullptr;
}

UCangHaiDialogueSubsystem* AVillageEventDirector::Dialogue() const
{
	UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetSubsystem<UCangHaiDialogueSubsystem>() : nullptr;
}

UCangHaiInventoryComponent* AVillageEventDirector::Inv() const
{
	ACangHaiCharacter* P = Player.Get();
	return P ? P->GetInventory() : nullptr;
}

FString AVillageEventDirector::T(const FString& Key) const
{
	if (const UCangHaiDataSubsystem* D = Data())
	{
		return D->GetUIText(Key);
	}
	return Key;
}

// ---------------------------------------------------------------------
//  初始化
// ---------------------------------------------------------------------
void AVillageEventDirector::InitializeWorld()
{
	if (bWorldBuilt)
	{
		return;
	}
	bWorldBuilt = true;

	CangHaiGraybox::BuildWorld(GetWorld(), this);
	SetupLighting();
	CreateInteractables();
	ApplyLightingForState();
	UpdateInteractableStates();

	if (UCangHaiDialogueSubsystem* D = Dialogue())
	{
		D->OnDialogueAction.AddUObject(this, &AVillageEventDirector::HandleDialogueAction);
		D->OnDialogueFinished.AddUObject(this, &AVillageEventDirector::OnDialogueFinished);
	}
	if (UCangHaiQuestSubsystem* Q = Quests())
	{
		Q->OnQuestCompleted.AddUObject(this, &AVillageEventDirector::OnQuestCompleted);
	}
}

void AVillageEventDirector::BindPlayer(ACangHaiCharacter* InPlayer)
{
	Player = InPlayer;
}

void AVillageEventDirector::SetupLighting()
{
	UWorld* W = GetWorld();
	if (W == nullptr)
	{
		return;
	}
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// 天空大气（给 SkyLight 提供可捕捉的环境）
	W->SpawnActor<ASkyAtmosphere>(ASkyAtmosphere::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, P);

	// 主方向光
	SunLight = W->SpawnActor<ADirectionalLight>(ADirectionalLight::StaticClass(), FVector(0.f, 0.f, 2500.f), FRotator(-42.f, 30.f, 0.f), P);
	if (SunLight != nullptr)
	{
		if (UDirectionalLightComponent* L = Cast<UDirectionalLightComponent>(SunLight->GetLightComponent()))
		{
			L->SetMobility(EComponentMobility::Movable);
			L->SetIntensity(6.5f);
			L->SetLightColor(FLinearColor(1.f, 0.95f, 0.86f));
			L->bAtmosphereSunLight = true;
			L->DynamicShadowDistanceMovableLight = 8000.f;
		}
	}

	// 天光（实时捕捉天空环境，给背光面基础亮度）
	SkyLight = W->SpawnActor<ASkyLight>(ASkyLight::StaticClass(), FVector(0.f, 0.f, 1500.f), FRotator::ZeroRotator, P);
	if (SkyLight != nullptr)
	{
		if (USkyLightComponent* SL = SkyLight->GetLightComponent())
		{
			SL->SetMobility(EComponentMobility::Movable);
			SL->bRealTimeCapture = true;
			SL->SetIntensity(1.0f);
		}
	}

	// 火把点光（夜里才亮）
	const FVector TorchPos[] = {
		FVector(2600.f, -420.f, 200.f), FVector(2600.f, 420.f, 200.f),
		FVector(4650.f, -500.f, 200.f), FVector(4650.f, 500.f, 200.f),
		FVector(3650.f, -1250.f, 200.f), FVector(3650.f, 1250.f, 200.f),
		FVector(4200.f, 1750.f, 200.f), FVector(4200.f, 2550.f, 200.f),
	};
	for (const FVector& TP : TorchPos)
	{
		APointLight* PL = W->SpawnActor<APointLight>(APointLight::StaticClass(), TP, FRotator::ZeroRotator, P);
		if (PL != nullptr)
		{
			if (UPointLightComponent* C = Cast<UPointLightComponent>(PL->GetLightComponent()))
			{
				C->SetMobility(EComponentMobility::Movable);
				C->SetIntensity(0.f);
				C->SetLightColor(FLinearColor(1.f, 0.55f, 0.22f));
				C->SetAttenuationRadius(1100.f);
				C->SetCastShadows(false);
			}
			TorchLights.Add(PL);
		}
	}
}

// ---------------------------------------------------------------------
//  光照（固定三阶段，不做连续天气）
// ---------------------------------------------------------------------
void AVillageEventDirector::ApplyLightingForState()
{
	float SunIntensity = 6.5f;
	FLinearColor SunColor(1.f, 0.95f, 0.86f);
	float SkyIntensity = 1.0f;
	float TorchIntensity = 0.f;

	switch (ChapterState)
	{
	case EChapterState::Prologue:
		// 序章雨夜：冷蓝、低照度
		SunIntensity = 1.2f;
		SunColor = FLinearColor(0.55f, 0.66f, 0.95f);
		SkyIntensity = 0.35f;
		TorchIntensity = 600.f;
		break;
	case EChapterState::VillageDay:
	case EChapterState::ForestInvestigated:
		// 雨后白昼
		SunIntensity = 6.5f;
		SunColor = FLinearColor(1.f, 0.95f, 0.86f);
		SkyIntensity = 1.0f;
		TorchIntensity = 0.f;
		break;
	case EChapterState::RaidReady:
	case EChapterState::RaidActive:
	case EChapterState::BossDefeated:
		// 夜袭：冷色月光 + 暖色火把
		SunIntensity = 0.55f;
		SunColor = FLinearColor(0.45f, 0.56f, 0.95f);
		SkyIntensity = 0.25f;
		TorchIntensity = 4500.f;
		break;
	case EChapterState::ChapterEnd:
		// 雨歇出村：晨光
		SunIntensity = 5.5f;
		SunColor = FLinearColor(1.f, 0.88f, 0.72f);
		SkyIntensity = 0.9f;
		TorchIntensity = 0.f;
		break;
	default:
		break;
	}

	if (SunLight != nullptr)
	{
		if (UDirectionalLightComponent* L = Cast<UDirectionalLightComponent>(SunLight->GetLightComponent()))
		{
			L->SetIntensity(SunIntensity);
			L->SetLightColor(SunColor);
		}
	}
	if (SkyLight != nullptr)
	{
		if (USkyLightComponent* SL = SkyLight->GetLightComponent())
		{
			SL->SetIntensity(SkyIntensity);
		}
	}
	for (APointLight* PL : TorchLights)
	{
		if (PL != nullptr)
		{
			if (UPointLightComponent* C = Cast<UPointLightComponent>(PL->GetLightComponent()))
			{
				C->SetIntensity(TorchIntensity);
				C->SetVisibility(TorchIntensity > 0.f);
			}
		}
	}
}

// ---------------------------------------------------------------------
//  交互物
// ---------------------------------------------------------------------
ACangHaiInteractableActor* AVillageEventDirector::AddInteractable(const FString& InActionId, const FString& PromptKey,
	const FVector& Loc, const FVector& SizeCm, const FLinearColor& Color, bool bCylinder, float InteractRadius)
{
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACangHaiInteractableActor* A = GetWorld()->SpawnActor<ACangHaiInteractableActor>(ACangHaiInteractableActor::StaticClass(), Loc, FRotator::ZeroRotator, P);
	if (A == nullptr)
	{
		return nullptr;
	}
	A->ActionId = InActionId;
	A->PromptText = T(PromptKey);
	A->InteractRadius = InteractRadius;

	if (UStaticMeshComponent* M = A->Mesh)
	{
		M->SetMobility(EComponentMobility::Movable);
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr,
			bCylinder ? TEXT("/Engine/BasicShapes/Cylinder.Cylinder") : TEXT("/Engine/BasicShapes/Cube.Cube"));
		M->SetStaticMesh(Mesh);
		M->SetRelativeScale3D(FVector(SizeCm.X / 100.f, SizeCm.Y / 100.f, SizeCm.Z / 100.f));
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
		{
			UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base, A);
			if (MID != nullptr)
			{
				MID->SetVectorParameterValue(TEXT("Color"), Color);
				M->SetMaterial(0, MID);
			}
		}
	}
	A->OnInteracted.AddUObject(this, &AVillageEventDirector::HandleInteract);
	Interactables.Add(InActionId, A);
	return A;
}

ACangHaiInteractableActor* AVillageEventDirector::FindInteractable(const FString& ActionId) const
{
	if (const TWeakObjectPtr<ACangHaiInteractableActor>* Found = Interactables.Find(ActionId))
	{
		return Found->Get();
	}
	return nullptr;
}

void AVillageEventDirector::SetInteractableEnabled(const FString& ActionId, bool bEnabled)
{
	if (ACangHaiInteractableActor* A = FindInteractable(ActionId))
	{
		A->SetEnabled(bEnabled);
	}
}

void AVillageEventDirector::CreateInteractables()
{
	// ---- 破庙 ----
	AddInteractable(TEXT("sword"), TEXT("prompt.sword"), CangHaiWorld::SwordPos, FVector(12.f, 12.f, 110.f), FLinearColor(0.72f, 0.78f, 0.86f), true);
	AddInteractable(TEXT("temple_exit"), TEXT("prompt.temple_exit"), CangHaiWorld::TempleDoorPos, FVector(16.f, 240.f, 230.f), FLinearColor(0.30f, 0.62f, 0.36f));

	// ---- 村民 ----
	AddInteractable(TEXT("talk_ahe"), TEXT("prompt.talk_ahe"), CangHaiWorld::AhePos, FVector(34.f, 34.f, 150.f), FLinearColor(0.85f, 0.55f, 0.22f), true);
	AddInteractable(TEXT("talk_liubo"), TEXT("prompt.talk_liubo"), CangHaiWorld::LiuboPos, FVector(38.f, 38.f, 155.f), FLinearColor(0.30f, 0.52f, 0.30f), true);
	AddInteractable(TEXT("talk_yaopo"), TEXT("prompt.talk_yaopo"), CangHaiWorld::YaopoPos, FVector(34.f, 34.f, 150.f), FLinearColor(0.62f, 0.44f, 0.66f), true);
	AddInteractable(TEXT("talk_laotie"), TEXT("prompt.talk_laotie"), CangHaiWorld::LaotiePos, FVector(36.f, 36.f, 155.f), FLinearColor(0.62f, 0.36f, 0.18f), true);
	AddInteractable(TEXT("talk_xiaoer"), TEXT("prompt.talk_xiaoer"), CangHaiWorld::XiaoerPos, FVector(34.f, 34.f, 150.f), FLinearColor(0.72f, 0.64f, 0.40f), true);

	// ---- 客栈床铺 ----
	AddInteractable(TEXT("inn_bed"), TEXT("prompt.inn_bed"), CangHaiWorld::InnBedPos, FVector(180.f, 100.f, 20.f), FLinearColor(0.80f, 0.62f, 0.50f), false, 260.f);

	// ---- 路障线索 ----
	AddInteractable(TEXT("clue_cargo"), TEXT("prompt.clue_cargo"), CangHaiWorld::ClueCargoPos, FVector(190.f, 130.f, 110.f), FLinearColor(0.52f, 0.40f, 0.24f));

	// ---- 练剑木桩 ----
	AddInteractable(TEXT("dummy"), TEXT("prompt.dummy"), CangHaiWorld::DummyPos + FVector(0, 0, 30.f), FVector(20.f, 20.f, 20.f), FLinearColor(0.85f, 0.75f, 0.35f), false, 230.f);

	// ---- 采药 / 矿石（可拾取） ----
	AddInteractable(TEXT("herb_1"), TEXT("prompt.herb"), CangHaiWorld::Herb1Pos, FVector(26.f, 26.f, 40.f), FLinearColor(0.34f, 0.70f, 0.34f), true, 220.f);
	AddInteractable(TEXT("herb_2"), TEXT("prompt.herb"), CangHaiWorld::Herb2Pos, FVector(26.f, 26.f, 40.f), FLinearColor(0.34f, 0.70f, 0.34f), true, 220.f);
	AddInteractable(TEXT("herb_3"), TEXT("prompt.herb"), CangHaiWorld::Herb3Pos, FVector(26.f, 26.f, 40.f), FLinearColor(0.34f, 0.70f, 0.34f), true, 220.f);
	AddInteractable(TEXT("ore_1"), TEXT("prompt.ore"), CangHaiWorld::Ore1Pos, FVector(32.f, 32.f, 30.f), FLinearColor(0.58f, 0.62f, 0.68f), false, 220.f);
	AddInteractable(TEXT("ore_2"), TEXT("prompt.ore"), CangHaiWorld::Ore2Pos, FVector(32.f, 32.f, 30.f), FLinearColor(0.58f, 0.62f, 0.68f), false, 220.f);
}

void AVillageEventDirector::UpdateInteractableStates()
{
	SetInteractableEnabled(TEXT("sword"), !GetFlag(TEXT("has_sword")) && ChapterState == EChapterState::Prologue);
	SetInteractableEnabled(TEXT("temple_exit"), ChapterState == EChapterState::Prologue);
	SetInteractableEnabled(TEXT("herb_1"), !GetFlag(TEXT("got_herb_1")));
	SetInteractableEnabled(TEXT("herb_2"), !GetFlag(TEXT("got_herb_2")));
	SetInteractableEnabled(TEXT("herb_3"), !GetFlag(TEXT("got_herb_3")));
	SetInteractableEnabled(TEXT("ore_1"), !GetFlag(TEXT("got_ore_1")));
	SetInteractableEnabled(TEXT("ore_2"), !GetFlag(TEXT("got_ore_2")));
}

// ---------------------------------------------------------------------
//  标记 / 提示
// ---------------------------------------------------------------------
void AVillageEventDirector::SetFlag(const FString& Flag, bool bValue)
{
	if (bValue)
	{
		Flags.Add(Flag);
	}
	else
	{
		Flags.Remove(Flag);
	}
}

FString AVillageEventDirector::SerializeFlags() const
{
	TArray<FString> Out;
	for (const FString& F : Flags)
	{
		Out.Add(F);
	}
	Out.Sort();
	return FString::Join(Out, TEXT(";"));
}

void AVillageEventDirector::DeserializeFlags(const FString& In)
{
	Flags.Reset();
	if (In.IsEmpty())
	{
		return;
	}
	TArray<FString> Parts;
	In.ParseIntoArray(Parts, TEXT(";"), true);
	for (const FString& P : Parts)
	{
		Flags.Add(P);
	}
}

void AVillageEventDirector::ShowToast(const FString& Text, float Seconds)
{
	ToastText = Text;
	ToastStartTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	ToastDuration = FMath::Max(0.3f, Seconds);
}

FString AVillageEventDirector::GetToastText() const
{
	if (ToastText.IsEmpty() || GetWorld() == nullptr)
	{
		return FString();
	}
	if (GetWorld()->GetTimeSeconds() - ToastStartTime > ToastDuration)
	{
		return FString();
	}
	return ToastText;
}

float AVillageEventDirector::GetToastAlpha() const
{
	if (GetWorld() == nullptr)
	{
		return 0.f;
	}
	const float Elapsed = GetWorld()->GetTimeSeconds() - ToastStartTime;
	if (Elapsed < 0.f || Elapsed > ToastDuration)
	{
		return 0.f;
	}
	const float Remain = ToastDuration - Elapsed;
	return FMath::Clamp(Remain / 0.5f, 0.f, 1.f);
}

// ---------------------------------------------------------------------
//  顶层流程
// ---------------------------------------------------------------------
void AVillageEventDirector::BeginTitle()
{
	ChapterState = EChapterState::Title;
	ApplyLightingForState();
	UpdateInteractableStates();
}

bool AVillageEventDirector::HasSave() const
{
	return UGameplayStatics::DoesSaveGameExist(FString(UCangHaiSaveGame::SlotName()), 0);
}

void AVillageEventDirector::ClearRuntimeForNewGame()
{
	if (UCangHaiQuestSubsystem* Q = Quests())
	{
		Q->ResetAll();
	}
	Flags.Reset();
	DummyHits = 0;
	DeathTimer = -1.f;
	ClearEnemies();
	if (UCangHaiDialogueSubsystem* D = Dialogue())
	{
		D->StopDialogue();
	}
	ACangHaiCharacter* P = Player.Get();
	if (P != nullptr)
	{
		P->GetInventory()->Clear();
		P->GetCombat()->ResetState();
		P->GetAttributes()->ResetDefaults();
	}
}

void AVillageEventDirector::StartNewGame()
{
	ClearRuntimeForNewGame();

	ChapterState = EChapterState::Prologue;
	CheckpointId = TEXT("prologue");
	CheckpointLoc = CangHaiWorld::TempleSpawn;
	CheckpointYaw = 0.f;
	CheckpointPotions = 2;

	ACangHaiCharacter* P = Player.Get();
	if (P != nullptr)
	{
		P->ReviveAt(CangHaiWorld::TempleSpawn, 0.f);
	}

	// 初始药品
	GiveItem(TEXT("jine_yao"), 2, false);

	ApplyLightingForState();
	UpdateInteractableStates();
	SaveCheckpoint();

	if (UCangHaiDialogueSubsystem* D = Dialogue())
	{
		D->StartDialogue(TEXT("intro_shrine"));
	}
}

bool AVillageEventDirector::LoadSaveToState()
{
	if (!HasSave())
	{
		return false;
	}
	UCangHaiSaveGame* S = Cast<UCangHaiSaveGame>(UGameplayStatics::LoadGameFromSlot(FString(UCangHaiSaveGame::SlotName()), 0));
	if (S == nullptr || !S->bValid)
	{
		return false;
	}

	ChapterState = ChapterStateFromStr(S->ChapterState);
	DeserializeFlags(S->FlagsBlock);
	if (UCangHaiQuestSubsystem* Q = Quests())
	{
		Q->DeserializeBlock(S->QuestBlock);
	}

	ACangHaiCharacter* P = Player.Get();
	if (P != nullptr)
	{
		P->GetInventory()->DeserializeBlock(S->InventoryBlock);
		P->GetAttributes()->ResetDefaults();
		P->GetAttributes()->HP = FMath::Clamp(S->HP, 1.f, P->GetAttributes()->MaxHP);
		P->GetAttributes()->Stamina = P->GetAttributes()->MaxStamina;
		P->GetAttributes()->MP = P->GetAttributes()->MaxMP;
		P->GetCombat()->ResetState();
		P->ReviveAt(S->PlayerLocation, S->PlayerYaw);
	}

	CheckpointId = S->CheckpointId;
	CheckpointLoc = S->PlayerLocation;
	CheckpointYaw = S->PlayerYaw;
	CheckpointPotions = S->PotionCount;
	DummyHits = 0;
	DeathTimer = -1.f;
	ClearEnemies();
	return true;
}

void AVillageEventDirector::RestoreAfterLoad()
{
	ApplyLightingForState();
	UpdateInteractableStates();

	// 按读档后的章节恢复遭遇 / 对话
	if (ChapterState == EChapterState::RaidReady)
	{
		if (UCangHaiDialogueSubsystem* D = Dialogue())
		{
			D->StartDialogue(TEXT("night_attack"));
		}
	}
	else if (ChapterState == EChapterState::RaidActive)
	{
		if (!GetFlag(TEXT("raid_entrance_done")))
		{
			SpawnRaidEntrance();
		}
	}
}

bool AVillageEventDirector::ContinueGame()
{
	if (!LoadSaveToState())
	{
		return false;
	}
	RestoreAfterLoad();
	return true;
}

void AVillageEventDirector::ReturnToTitle()
{
	ClearEnemies();
	if (UCangHaiDialogueSubsystem* D = Dialogue())
	{
		D->StopDialogue();
	}
	ChapterState = EChapterState::Title;
	ApplyLightingForState();
	UpdateInteractableStates();
}

// ---------------------------------------------------------------------
//  状态机
// ---------------------------------------------------------------------
void AVillageEventDirector::SetChapterState(EChapterState NewState)
{
	if (NewState == ChapterState)
	{
		return;
	}
	ChapterState = NewState;
	ApplyLightingForState();

	switch (NewState)
	{
	case EChapterState::VillageDay:
		SetCheckpoint(TEXT("village_entry"), CangHaiWorld::CheckpointVillage, 0.f);
		SaveCheckpoint();
		ShowToast(TEXT("toast.village_day"), 3.f);
		break;

	case EChapterState::ForestInvestigated:
		SetFlag(TEXT("enc_zhencha"), true);
		SetFlag(TEXT("enc_louluo"), true);
		SetCheckpoint(TEXT("reported"), CangHaiWorld::CheckpointReport, -90.f);
		SaveCheckpoint();
		ShowToast(TEXT("toast.investigated"), 3.f);
		break;

	case EChapterState::RaidReady:
		SetFlag(TEXT("night_started"), true);
		SetCheckpoint(TEXT("raid_ready"), CangHaiWorld::CheckpointRaid, 0.f);
		SaveCheckpoint();
		ShowToast(TEXT("toast.night_falls"), 2.5f);
		// 夜袭预告 -> 结束后由对话 action transition:RaidActive 进入夜袭
		if (UCangHaiDialogueSubsystem* D = Dialogue())
		{
			D->StartDialogue(TEXT("night_attack"));
		}
		break;

	case EChapterState::RaidActive:
		SetCheckpoint(TEXT("raid_active"), CangHaiWorld::CheckpointRaid, 0.f);
		SaveCheckpoint();
		SpawnRaidEntrance();
		ShowToast(TEXT("toast.raid_begins"), 3.f);
		break;

	case EChapterState::BossDefeated:
		SetFlag(TEXT("boss_defeated"), true);
		SetCheckpoint(TEXT("boss_defeated"), CangHaiWorld::CheckpointBoss, -90.f);
		SaveCheckpoint();
		ShowToast(TEXT("toast.boss_defeated"), 3.5f);
		// 战后演出：独眼豹倒下 -> 村人围拢；之后由玩家去找柳伯告别
		if (UCangHaiDialogueSubsystem* D = Dialogue())
		{
			D->StartDialogue(TEXT("boss_after"));
		}
		break;

	case EChapterState::ChapterEnd:
		SetFlag(TEXT("chapter1_complete"), true);
		SetCheckpoint(TEXT("chapter_end"), CangHaiWorld::CheckpointEnd, 0.f);
		SaveCheckpoint();
		break;

	default:
		break;
	}
}

void AVillageEventDirector::DebugSkipTo(EChapterState NewState)
{
	ChapterState = NewState;
	ApplyLightingForState();
	UpdateInteractableStates();
}

// ---------------------------------------------------------------------
//  检查点 / 存档
// ---------------------------------------------------------------------
void AVillageEventDirector::SetCheckpoint(const FString& Id, const FVector& Loc, float Yaw)
{
	CheckpointId = Id;
	CheckpointLoc = Loc;
	CheckpointYaw = Yaw;
	if (ACangHaiCharacter* P = Player.Get())
	{
		CheckpointPotions = P->GetInventory()->GetCount(TEXT("jine_yao"));
	}
}

void AVillageEventDirector::SaveCheckpoint()
{
	if (ChapterState == EChapterState::Title)
	{
		return;
	}
	ACangHaiCharacter* P = Player.Get();
	if (P == nullptr)
	{
		return;
	}
	UCangHaiSaveGame* S = Cast<UCangHaiSaveGame>(UGameplayStatics::CreateSaveGameObject(UCangHaiSaveGame::StaticClass()));
	if (S == nullptr)
	{
		return;
	}
	S->bValid = true;
	S->ChapterState = ChapterStateToStr(ChapterState);
	S->CheckpointId = CheckpointId;
	S->PlayerLocation = CheckpointLoc;
	S->PlayerYaw = CheckpointYaw;
	S->QuestBlock = Quests() ? Quests()->SerializeBlock() : FString();
	S->InventoryBlock = P->GetInventory()->SerializeBlock();
	S->FlagsBlock = SerializeFlags();
	S->HP = P->GetAttributes()->HP;
	S->Stamina = P->GetAttributes()->Stamina;
	S->MP = P->GetAttributes()->MP;
	S->PotionCount = CheckpointPotions;
	UGameplayStatics::SaveGameToSlot(S, FString(UCangHaiSaveGame::SlotName()), 0);
}

bool AVillageEventDirector::IsPlayerDead() const
{
	ACangHaiCharacter* P = Player.Get();
	return P != nullptr && P->GetAttributes() != nullptr && P->GetAttributes()->IsDead();
}

bool AVillageEventDirector::IsBossFightActive() const
{
	ACangHaiEnemy* B = BossEnemy.Get();
	return B != nullptr && !B->IsDead() && B->IsActive();
}

void AVillageEventDirector::RespawnAtCheckpoint()
{
	ACangHaiCharacter* P = Player.Get();
	if (P == nullptr)
	{
		return;
	}
	ClearEnemies();
	// 重置未完成的遭遇（让触发区可以再次触发）
	Flags.Remove(TEXT("enc_zhencha"));
	Flags.Remove(TEXT("enc_louluo"));
	Flags.Remove(TEXT("boss_encounter_started"));

	// 恢复检查点药品数量
	if (UCangHaiInventoryComponent* I = P->GetInventory())
	{
		I->Items.Remove(TEXT("jine_yao"));
		if (CheckpointPotions > 0)
		{
			I->Items.Add(TEXT("jine_yao"), CheckpointPotions);
		}
	}
	P->ReviveAt(CheckpointLoc, CheckpointYaw);
	ShowToast(TEXT("toast.respawn"), 2.5f);

	if (ChapterState == EChapterState::RaidActive && !GetFlag(TEXT("raid_entrance_done")))
	{
		SpawnRaidEntrance();
	}
}

// ---------------------------------------------------------------------
//  物品 / 任务
// ---------------------------------------------------------------------
void AVillageEventDirector::GiveItem(const FString& Id, int32 Count, bool bReportCollect)
{
	ACangHaiCharacter* P = Player.Get();
	if (P == nullptr || Count <= 0)
	{
		return;
	}
	P->GetInventory()->AddItem(Id, Count);
	if (bReportCollect)
	{
		if (UCangHaiQuestSubsystem* Q = Quests())
		{
			Q->ReportEvent(TEXT("collect"), Id, Count);
		}
	}
}

void AVillageEventDirector::SyncCollectObjectives(const FString& QuestId)
{
	const UCangHaiDataSubsystem* D = Data();
	UCangHaiQuestSubsystem* Q = Quests();
	ACangHaiCharacter* P = Player.Get();
	if (D == nullptr || Q == nullptr || P == nullptr)
	{
		return;
	}
	const FQuestDef* Def = D->FindQuest(QuestId);
	if (Def == nullptr)
	{
		return;
	}
	for (const FQuestObjectiveDef& Obj : Def->Objectives)
	{
		if (Obj.Kind == TEXT("collect"))
		{
			const int32 Have = P->GetInventory()->GetCount(Obj.Target);
			if (Have > 0)
			{
				Q->ReportEvent(TEXT("collect"), Obj.Target, Have);
			}
		}
	}
}

void AVillageEventDirector::OnQuestCompleted(const FString& QuestId)
{
	const UCangHaiDataSubsystem* D = Data();
	if (D == nullptr)
	{
		return;
	}
	const FQuestDef* Def = D->FindQuest(QuestId);
	if (Def == nullptr)
	{
		return;
	}
	for (const FQuestRewardItem& RI : Def->RewardItems)
	{
		GiveItem(RI.Id, RI.Count, true);
	}
	ShowToast(FString::Printf(TEXT("%s：%s"), *T(TEXT("toast.quest_done")), *Def->Name), 3.f);
}

// ---------------------------------------------------------------------
//  对话动作
// ---------------------------------------------------------------------
void AVillageEventDirector::HandleDialogueAction(const FString& Action)
{
	const TArray<FString> P = SplitCommand(Action);
	if (P.Num() == 0)
	{
		return;
	}
	const FString& Verb = P[0];

	if (Verb == TEXT("accept_quest") && P.Num() >= 2)
	{
		if (UCangHaiQuestSubsystem* Q = Quests())
		{
			if (Q->AcceptQuest(P[1]))
			{
				SyncCollectObjectives(P[1]);
				if (const UCangHaiDataSubsystem* D = Data())
				{
					if (const FQuestDef* Def = D->FindQuest(P[1]))
					{
						ShowToast(FString::Printf(TEXT("%s：%s"), *T(TEXT("toast.quest_accept")), *Def->Name), 2.8f);
					}
				}
			}
		}
	}
	else if (Verb == TEXT("complete_quest") && P.Num() >= 2)
	{
		if (UCangHaiQuestSubsystem* Q = Quests())
		{
			Q->CompleteQuest(P[1]);
		}
	}
	else if (Verb == TEXT("report") && P.Num() >= 3)
	{
		if (UCangHaiQuestSubsystem* Q = Quests())
		{
			const int32 N = (P.Num() >= 4) ? FCString::Atoi(*P[3]) : 1;
			Q->ReportEvent(P[1], P[2], N);
		}
	}
	else if (Verb == TEXT("set_flag") && P.Num() >= 2)
	{
		SetFlag(P[1], true);
	}
	else if (Verb == TEXT("give_item") && P.Num() >= 2)
	{
		const int32 N = (P.Num() >= 3) ? FCString::Atoi(*P[2]) : 1;
		GiveItem(P[1], N, true);
	}
	else if (Verb == TEXT("transition") && P.Num() >= 2)
	{
		SetChapterState(ChapterStateFromStr(P[1]));
	}
	else if (Verb == TEXT("spawn_boss"))
	{
		if (BossEnemy.Get() == nullptr || BossEnemy->IsDead())
		{
			SetFlag(TEXT("enc_boss"), true);
			SpawnEnemy(TEXT("shanzei_toumu"), CangHaiWorld::BossSpawnPos, 180.f);
		}
	}
	else if (Verb == TEXT("toast") && P.Num() >= 2)
	{
		ShowToast(T(P[1]), 2.8f);
	}
}

void AVillageEventDirector::OnDialogueFinished(const FString& DialogueId)
{
	// 对话结束钩子（保留给演出衔接使用）
}

// ---------------------------------------------------------------------
//  交互分发
// ---------------------------------------------------------------------
void AVillageEventDirector::HandleInteract(const FString& A)
{
	ACangHaiCharacter* P = Player.Get();
	UCangHaiDialogueSubsystem* D = Dialogue();
	if (P == nullptr || D == nullptr || D->IsActive())
	{
		return;
	}

	if (A == TEXT("sword"))
	{
		if (!GetFlag(TEXT("has_sword")))
		{
			D->StartDialogue(TEXT("shrine_sword"));
		}
		return;
	}
	if (A == TEXT("temple_exit"))
	{
		if (ChapterState == EChapterState::Prologue)
		{
			if (!GetFlag(TEXT("has_sword")))
			{
				ShowToast(T(TEXT("msg.need_sword")), 2.2f);
			}
			else
			{
				SetChapterState(EChapterState::VillageDay);
			}
		}
		return;
	}
	if (A == TEXT("talk_ahe"))
	{
		D->StartDialogue(GetFlag(TEXT("met_ahe")) ? TEXT("ahe_tip") : TEXT("ahe_greet"));
		return;
	}
	if (A == TEXT("talk_liubo"))
	{
		D->StartDialogue(PickLiuboDialogue());
		return;
	}
	if (A == TEXT("talk_yaopo"))
	{
		D->StartDialogue(PickYaopoDialogue());
		return;
	}
	if (A == TEXT("talk_laotie"))
	{
		D->StartDialogue(PickLaotieDialogue());
		return;
	}
	if (A == TEXT("talk_xiaoer"))
	{
		D->StartDialogue(PickXiaoerDialogue());
		return;
	}
	if (A == TEXT("inn_bed"))
	{
		if (ChapterState == EChapterState::ForestInvestigated)
		{
			D->StartDialogue(TEXT("inn_rest"));
		}
		else
		{
			ShowToast(T(TEXT("msg.rest_later")), 2.2f);
		}
		return;
	}
	if (A == TEXT("clue_cargo"))
	{
		if (GetFlag(TEXT("clue_read")))
		{
			ShowToast(T(TEXT("msg.clue_read_already")), 2.f);
		}
		else
		{
			D->StartDialogue(TEXT("clue_cargo"));
		}
		return;
	}
	if (A == TEXT("dummy"))
	{
		if (!GetFlag(TEXT("train_started")))
		{
			ShowToast(T(TEXT("msg.train_first")), 2.2f);
		}
		else if (GetFlag(TEXT("smith_trained")))
		{
			ShowToast(T(TEXT("toast.dummy_done")), 2.f);
		}
		else
		{
			++DummyHits;
			if (DummyHits >= 3)
			{
				SetFlag(TEXT("smith_trained"), true);
				ShowToast(T(TEXT("toast.smith_trained")), 2.6f);
				D->StartDialogue(TEXT("dummy_done"));
			}
			else if (DummyHits == 2)
			{
				D->StartDialogue(TEXT("dummy_hit2"));
			}
			else
			{
				D->StartDialogue(TEXT("dummy_hit1"));
			}
		}
		return;
	}

	// ---- 可拾取物 ----
	if (A.StartsWith(TEXT("herb_")) || A.StartsWith(TEXT("ore_")))
	{
		ACangHaiInteractableActor* Actor = FindInteractable(A);
		if (Actor == nullptr || !Actor->bEnabled)
		{
			return;
		}
		Actor->SetEnabled(false);
		if (A.StartsWith(TEXT("herb_")))
		{
			SetFlag(TEXT("got_") + A, true);
			GiveItem(TEXT("zhixuecao"), 1, true);
			ShowToast(T(TEXT("toast.got_herb")), 2.2f);
		}
		else
		{
			SetFlag(TEXT("got_") + A, true);
			GiveItem(TEXT("tiekuangshi"), 1, true);
			ShowToast(T(TEXT("toast.got_ore")), 2.2f);
		}
		return;
	}
}

FString AVillageEventDirector::PickLiuboDialogue() const
{
	if (GetFlag(TEXT("boss_defeated")) && !GetFlag(TEXT("chapter1_complete")))
	{
		return TEXT("liubo_scroll");
	}
	if (GetFlag(TEXT("chapter1_complete")))
	{
		return TEXT("liubo_end");
	}
	if (const UCangHaiQuestSubsystem* Q = Quests())
	{
		const FString S1 = Q->GetQuestState(TEXT("main_1"));
		if (S1 == TEXT("inactive"))
		{
			return TEXT("liubo_main1");
		}
		if (S1 == TEXT("active"))
		{
			return TEXT("liubo_progress");
		}
		if (S1 == TEXT("ready"))
		{
			return TEXT("liubo_report");
		}
	}
	return TEXT("liubo_rest_hint");
}

FString AVillageEventDirector::PickYaopoDialogue() const
{
	if (const UCangHaiQuestSubsystem* Q = Quests())
	{
		const FString S = Q->GetQuestState(TEXT("side_herb"));
		if (S == TEXT("inactive")) return TEXT("yaopo_herb");
		if (S == TEXT("ready")) return TEXT("yaopo_done");
		if (S == TEXT("completed")) return TEXT("yaopo_after");
		return TEXT("yaopo_wait");
	}
	return TEXT("yaopo_herb");
}

FString AVillageEventDirector::PickLaotieDialogue() const
{
	if (const UCangHaiQuestSubsystem* Q = Quests())
	{
		const FString S = Q->GetQuestState(TEXT("side_ore"));
		if (S == TEXT("inactive")) return TEXT("laotie_talk");
		if (S == TEXT("ready")) return TEXT("laotie_done");
		if (S == TEXT("completed"))
		{
			return GetFlag(TEXT("smith_trained")) ? TEXT("laotie_after") : TEXT("laotie_train_hint");
		}
		return GetFlag(TEXT("smith_trained")) ? TEXT("laotie_wait") : TEXT("laotie_train_hint");
	}
	return TEXT("laotie_talk");
}

FString AVillageEventDirector::PickXiaoerDialogue() const
{
	if (ChapterState == EChapterState::ForestInvestigated)
	{
		return TEXT("inn_rest_hint");
	}
	return TEXT("xiaoer_chat");
}

// ---------------------------------------------------------------------
//  刷怪
// ---------------------------------------------------------------------
ACangHaiEnemy* AVillageEventDirector::SpawnEnemy(const FString& EnemyId, const FVector& Loc, float Yaw)
{
	const UCangHaiDataSubsystem* D = Data();
	ACangHaiCharacter* P = Player.Get();
	if (D == nullptr || P == nullptr)
	{
		return nullptr;
	}
	const FEnemyDef* Def = D->FindEnemy(EnemyId);
	if (Def == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Director] unknown enemy id: %s"), *EnemyId);
		return nullptr;
	}
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACangHaiEnemy* E = GetWorld()->SpawnActor<ACangHaiEnemy>(ACangHaiEnemy::StaticClass(), Loc, FRotator(0.f, Yaw, 0.f), SP);
	if (E == nullptr)
	{
		return nullptr;
	}
	E->InitFromDef(*Def, P, this);
	E->Activate();
	LiveEnemies.Add(E);
	if (Def->bBoss)
	{
		BossEnemy = E;
	}
	return E;
}

void AVillageEventDirector::SpawnRaidEntrance()
{
	if (GetFlag(TEXT("raid_entrance_done")))
	{
		return;
	}
	SpawnEnemy(TEXT("shanzei_louluo"), CangHaiWorld::RaidSpawnA, 0.f);
	SpawnEnemy(TEXT("shanzei_louluo"), CangHaiWorld::RaidSpawnB, 0.f);
}

void AVillageEventDirector::ClearEnemies()
{
	for (const TWeakObjectPtr<ACangHaiEnemy>& W : LiveEnemies)
	{
		if (ACangHaiEnemy* E = W.Get())
		{
			E->Destroy();
		}
	}
	LiveEnemies.Reset();
	BossEnemy = nullptr;
}

// ---------------------------------------------------------------------
//  敌人死亡
// ---------------------------------------------------------------------
void AVillageEventDirector::NotifyEnemyDied(ACangHaiEnemy* Enemy)
{
	if (Enemy == nullptr)
	{
		return;
	}
	const FString Eid = Enemy->EnemyId;
	LiveEnemies.Remove(Enemy);

	if (UCangHaiQuestSubsystem* Q = Quests())
	{
		Q->ReportEvent(TEXT("kill"), Eid, 1);
	}

	if (Enemy->IsBoss())
	{
		BossEnemy = nullptr;
		if (ChapterState == EChapterState::RaidActive)
		{
			SetFlag(TEXT("boss_defeated"), true);
			SetChapterState(EChapterState::BossDefeated);
		}
		return;
	}

	// 夜袭村口：两只喽啰都倒下 -> 可进广场
	if (ChapterState == EChapterState::RaidActive && !GetFlag(TEXT("raid_entrance_done")))
	{
		bool bAnyAlive = false;
		for (const TWeakObjectPtr<ACangHaiEnemy>& W : LiveEnemies)
		{
			ACangHaiEnemy* E = W.Get();
			if (E != nullptr && !E->IsDead() && E->EnemyId == TEXT("shanzei_louluo"))
			{
				bAnyAlive = true;
				break;
			}
		}
		if (!bAnyAlive)
		{
			SetFlag(TEXT("raid_entrance_done"), true);
			ShowToast(T(TEXT("toast.raid_entrance_clear")), 2.8f);
		}
	}
}

// ---------------------------------------------------------------------
//  触发区
// ---------------------------------------------------------------------
void AVillageEventDirector::UpdateZoneTriggers()
{
	ACangHaiCharacter* P = Player.Get();
	UCangHaiDialogueSubsystem* D = Dialogue();
	UCangHaiQuestSubsystem* Q = Quests();
	if (P == nullptr || D == nullptr || Q == nullptr)
	{
		return;
	}
	if (D->IsActive())
	{
		return;
	}
	const FVector PP = P->GetActorLocation();

	if (ChapterState == EChapterState::VillageDay && Q->IsActiveOrReady(TEXT("main_1")))
	{
		// 到达森林入口：推进 reach 目标
		if (FVector::Dist2D(PP, CangHaiWorld::ForestEntry) < CangHaiWorld::ForestEntryRadius)
		{
			Q->ReportEvent(TEXT("reach"), TEXT("forest_entry"), 1);
		}
		// 山道斥候
		if (!GetFlag(TEXT("enc_zhencha")) && FVector::Dist2D(PP, FVector(4200.f, 2250.f, 0.f)) < CangHaiWorld::ScoutTriggerRadius)
		{
			SetFlag(TEXT("enc_zhencha"), true);
			SpawnEnemy(TEXT("shanzei_zhencha"), CangHaiWorld::ScoutSpawnPos, 180.f);
		}
		// 路障营地
		if (!GetFlag(TEXT("enc_louluo")) && FVector::Dist2D(PP, FVector(4200.f, 3900.f, 0.f)) < CangHaiWorld::LouluoTriggerRadius)
		{
			SetFlag(TEXT("enc_louluo"), true);
			SpawnEnemy(TEXT("shanzei_louluo"), CangHaiWorld::LouluoSpawnA, 180.f);
			SpawnEnemy(TEXT("shanzei_louluo"), CangHaiWorld::LouluoSpawnB, 180.f);
		}
	}

	if (ChapterState == EChapterState::RaidActive && GetFlag(TEXT("raid_entrance_done")) && !GetFlag(TEXT("boss_encounter_started")))
	{
		if (FVector::Dist2D(PP, CangHaiWorld::PlazaCenter) < CangHaiWorld::BossTriggerRadius)
		{
			SetFlag(TEXT("boss_encounter_started"), true);
			D->StartDialogue(TEXT("boss_before"));
		}
	}
}

// ---------------------------------------------------------------------
//  每帧
// ---------------------------------------------------------------------
void AVillageEventDirector::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (ChapterState == EChapterState::Title)
	{
		return;
	}
	ACangHaiCharacter* P = Player.Get();
	if (P == nullptr)
	{
		return;
	}

	if (DeathTimer > 0.f)
	{
		DeathTimer -= DeltaSeconds;
		if (DeathTimer <= 0.f)
		{
			DeathTimer = -1.f;
			RespawnAtCheckpoint();
		}
		return;
	}

	if (IsPlayerDead())
	{
		if (DeathTimer < 0.f)
		{
			DeathTimer = 1.6f;
			ShowToast(T(TEXT("msg.died")), 1.6f);
		}
		return;
	}

	if (UCangHaiDialogueSubsystem* D = Dialogue())
	{
		if (D->IsActive())
		{
			return;
		}
	}

	if (ChapterState == EChapterState::ChapterEnd)
	{
		return;
	}

	UpdateZoneTriggers();
}
