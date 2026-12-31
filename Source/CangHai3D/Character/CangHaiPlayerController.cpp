#include "CangHaiPlayerController.h"

#include "CangHaiCharacter.h"
#include "CangHaiHUD.h"
#include "CangHaiTypes.h"
#include "Dialogue/CangHaiDialogueSubsystem.h"
#include "World/CangHaiGameMode.h"
#include "World/VillageEventDirector.h"

#include "Components/InputComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Kismet/KismetSystemLibrary.h"

ACangHaiPlayerController::ACangHaiPlayerController()
{
	PrimaryActorTick.bCanEverTick = true;
	bShowMouseCursor = false;
	bEnableClickEvents = false;
	bEnableMouseOverEvents = false;
}

void ACangHaiPlayerController::BeginPlay()
{
	Super::BeginPlay();
	bShowMouseCursor = false;
	FInputModeGameOnly InputMode;
	SetInputMode(InputMode);
}

ACangHaiHUD* ACangHaiPlayerController::GetCangHaiHUD() const
{
	return Cast<ACangHaiHUD>(GetHUD());
}

ACangHaiCharacter* ACangHaiPlayerController::GetCangHaiChar() const
{
	return Cast<ACangHaiCharacter>(GetPawn());
}

AVillageEventDirector* ACangHaiPlayerController::GetDirector() const
{
	UWorld* W = GetWorld();
	if (W == nullptr)
	{
		return nullptr;
	}
	ACangHaiGameMode* GM = W->GetAuthGameMode<ACangHaiGameMode>();
	return GM ? GM->GetDirector() : nullptr;
}

bool ACangHaiPlayerController::IsDialogueActive() const
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UCangHaiDialogueSubsystem* D = GI->GetSubsystem<UCangHaiDialogueSubsystem>())
		{
			return D->IsActive();
		}
	}
	return false;
}

void ACangHaiPlayerController::AdvanceDialogue()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UCangHaiDialogueSubsystem* D = GI->GetSubsystem<UCangHaiDialogueSubsystem>())
		{
			D->Advance();
		}
	}
}

void ACangHaiPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	if (InputComponent == nullptr)
	{
		return;
	}

	// ---- 轴 ----
	InputComponent->BindAxis(TEXT("Turn"), this, &ACangHaiPlayerController::OnTurn);
	InputComponent->BindAxis(TEXT("LookUp"), this, &ACangHaiPlayerController::OnLookUp);
	InputComponent->BindAxis(TEXT("MoveForward"), this, &ACangHaiPlayerController::OnMoveForwardInput);
	InputComponent->BindAxis(TEXT("MoveRight"), this, &ACangHaiPlayerController::OnMoveRightInput);

	// ---- 动作 ----
	InputComponent->BindAction(TEXT("AttackLight"), IE_Pressed, this, &ACangHaiPlayerController::OnAttackLight);
	InputComponent->BindAction(TEXT("AttackHeavy"), IE_Pressed, this, &ACangHaiPlayerController::OnAttackHeavy);
	InputComponent->BindAction(TEXT("Block"), IE_Pressed, this, &ACangHaiPlayerController::OnBlockPressed);
	InputComponent->BindAction(TEXT("Block"), IE_Released, this, &ACangHaiPlayerController::OnBlockReleased);
	InputComponent->BindAction(TEXT("Dodge"), IE_Pressed, this, &ACangHaiPlayerController::OnDodge);
	InputComponent->BindAction(TEXT("Sprint"), IE_Pressed, this, &ACangHaiPlayerController::OnSprintPressed);
	InputComponent->BindAction(TEXT("Sprint"), IE_Released, this, &ACangHaiPlayerController::OnSprintReleased);
	InputComponent->BindAction(TEXT("LockOn"), IE_Pressed, this, &ACangHaiPlayerController::OnLockOn);
	InputComponent->BindAction(TEXT("Skill1"), IE_Pressed, this, &ACangHaiPlayerController::OnSkill);
	InputComponent->BindAction(TEXT("UsePotion"), IE_Pressed, this, &ACangHaiPlayerController::OnPotion);
	InputComponent->BindAction(TEXT("Interact"), IE_Pressed, this, &ACangHaiPlayerController::OnInteract);
	InputComponent->BindAction(TEXT("QuestLog"), IE_Pressed, this, &ACangHaiPlayerController::OnQuestLog);
	InputComponent->BindAction(TEXT("InventoryKey"), IE_Pressed, this, &ACangHaiPlayerController::OnInventoryKey);
	InputComponent->BindAction(TEXT("Pause"), IE_Pressed, this, &ACangHaiPlayerController::OnPause);
	InputComponent->BindAction(TEXT("Confirm"), IE_Pressed, this, &ACangHaiPlayerController::OnConfirm);
	InputComponent->BindAction(TEXT("ContinueKey"), IE_Pressed, this, &ACangHaiPlayerController::OnContinueKey);
}

// ---------------------------------------------------------------------
//  轴
// ---------------------------------------------------------------------
void ACangHaiPlayerController::OnTurn(float V)
{
	ACangHaiHUD* H = GetCangHaiHUD();
	if (H != nullptr && H->GetMode() == ECangHaiUIMode::Playing)
	{
		AddControllerYawInput(V);
	}
}

void ACangHaiPlayerController::OnLookUp(float V)
{
	ACangHaiHUD* H = GetCangHaiHUD();
	if (H != nullptr && H->GetMode() == ECangHaiUIMode::Playing)
	{
		AddControllerPitchInput(V);
	}
}

void ACangHaiPlayerController::OnMoveForwardInput(float V)
{
	ACangHaiHUD* H = GetCangHaiHUD();
	if (H == nullptr || H->GetMode() != ECangHaiUIMode::Playing)
	{
		if (ACangHaiCharacter* C = GetCangHaiChar()) C->MoveForward(0.f);
		return;
	}
	if (ACangHaiCharacter* C = GetCangHaiChar()) C->MoveForward(V);
}

void ACangHaiPlayerController::OnMoveRightInput(float V)
{
	ACangHaiHUD* H = GetCangHaiHUD();
	if (H == nullptr || H->GetMode() != ECangHaiUIMode::Playing)
	{
		if (ACangHaiCharacter* C = GetCangHaiChar()) C->MoveRight(0.f);
		return;
	}
	if (ACangHaiCharacter* C = GetCangHaiChar()) C->MoveRight(V);
}

// ---------------------------------------------------------------------
//  战斗输入
// ---------------------------------------------------------------------
void ACangHaiPlayerController::OnAttackLight()
{
	ACangHaiHUD* H = GetCangHaiHUD();
	if (H == nullptr || H->GetMode() != ECangHaiUIMode::Playing || IsDialogueActive()) return;
	if (ACangHaiCharacter* C = GetCangHaiChar()) C->InputAttackLight();
}

void ACangHaiPlayerController::OnAttackHeavy()
{
	ACangHaiHUD* H = GetCangHaiHUD();
	if (H == nullptr || H->GetMode() != ECangHaiUIMode::Playing || IsDialogueActive()) return;
	if (ACangHaiCharacter* C = GetCangHaiChar()) C->InputAttackHeavy();
}

void ACangHaiPlayerController::OnBlockPressed()
{
	ACangHaiHUD* H = GetCangHaiHUD();
	if (H == nullptr) return;
	// 暂停页里 Q = 回到标题
	if (H->GetMode() == ECangHaiUIMode::Paused)
	{
		if (AVillageEventDirector* D = GetDirector()) { D->ReturnToTitle(); H->SetMode(ECangHaiUIMode::Title); }
		return;
	}
	if (H->GetMode() != ECangHaiUIMode::Playing || IsDialogueActive()) return;
	if (ACangHaiCharacter* C = GetCangHaiChar()) C->InputBlock(true);
}

void ACangHaiPlayerController::OnBlockReleased()
{
	if (ACangHaiCharacter* C = GetCangHaiChar()) C->InputBlock(false);
}

void ACangHaiPlayerController::OnDodge()
{
	if (IsDialogueActive()) { AdvanceDialogue(); return; }
	ACangHaiHUD* H = GetCangHaiHUD();
	if (H == nullptr || H->GetMode() != ECangHaiUIMode::Playing) return;
	if (ACangHaiCharacter* C = GetCangHaiChar()) C->InputDodge();
}

void ACangHaiPlayerController::OnLockOn()
{
	ACangHaiHUD* H = GetCangHaiHUD();
	if (H == nullptr || H->GetMode() != ECangHaiUIMode::Playing || IsDialogueActive()) return;
	if (ACangHaiCharacter* C = GetCangHaiChar()) C->InputLockOn();
}

void ACangHaiPlayerController::OnSkill()
{
	ACangHaiHUD* H = GetCangHaiHUD();
	if (H == nullptr || H->GetMode() != ECangHaiUIMode::Playing || IsDialogueActive()) return;
	if (ACangHaiCharacter* C = GetCangHaiChar()) C->InputSkill();
}

void ACangHaiPlayerController::OnPotion()
{
	ACangHaiHUD* H = GetCangHaiHUD();
	if (H == nullptr || H->GetMode() != ECangHaiUIMode::Playing || IsDialogueActive()) return;
	if (ACangHaiCharacter* C = GetCangHaiChar()) C->InputPotion();
}

void ACangHaiPlayerController::OnSprintPressed()
{
	if (ACangHaiCharacter* C = GetCangHaiChar()) C->SetSprint(true);
}

void ACangHaiPlayerController::OnSprintReleased()
{
	if (ACangHaiCharacter* C = GetCangHaiChar()) C->SetSprint(false);
}

// ---------------------------------------------------------------------
//  交互 / 对话
// ---------------------------------------------------------------------
void ACangHaiPlayerController::OnInteract()
{
	if (IsDialogueActive()) { AdvanceDialogue(); return; }
	ACangHaiHUD* H = GetCangHaiHUD();
	if (H == nullptr || H->GetMode() != ECangHaiUIMode::Playing) return;
	if (ACangHaiCharacter* C = GetCangHaiChar()) C->InputInteract();
}

// ---------------------------------------------------------------------
//  UI 键
// ---------------------------------------------------------------------
void ACangHaiPlayerController::OnQuestLog()
{
	ACangHaiHUD* H = GetCangHaiHUD();
	if (H == nullptr) return;
	if (H->GetMode() == ECangHaiUIMode::Playing) H->SetMode(ECangHaiUIMode::QuestLog);
	else if (H->GetMode() == ECangHaiUIMode::QuestLog) H->SetMode(ECangHaiUIMode::Playing);
}

void ACangHaiPlayerController::OnInventoryKey()
{
	ACangHaiHUD* H = GetCangHaiHUD();
	if (H == nullptr) return;
	if (H->GetMode() == ECangHaiUIMode::Playing) H->SetMode(ECangHaiUIMode::Inventory);
	else if (H->GetMode() == ECangHaiUIMode::Inventory) H->SetMode(ECangHaiUIMode::Playing);
}

void ACangHaiPlayerController::OnPause()
{
	ACangHaiHUD* H = GetCangHaiHUD();
	if (H == nullptr) return;
	switch (H->GetMode())
	{
	case ECangHaiUIMode::Title:
		UKismetSystemLibrary::QuitGame(GetWorld(), this, EQuitPreference::Quit, false);
		break;
	case ECangHaiUIMode::Playing:
		H->SetMode(ECangHaiUIMode::Paused);
		if (ACangHaiCharacter* C = GetCangHaiChar()) C->InputBlock(false);
		break;
	case ECangHaiUIMode::Paused:
		H->SetMode(ECangHaiUIMode::Playing);
		break;
	case ECangHaiUIMode::QuestLog:
	case ECangHaiUIMode::Inventory:
		H->SetMode(ECangHaiUIMode::Playing);
		break;
	}
}

void ACangHaiPlayerController::OnConfirm()
{
	ACangHaiHUD* H = GetCangHaiHUD();
	if (H == nullptr) return;
	switch (H->GetMode())
	{
	case ECangHaiUIMode::Title:
	{
		if (AVillageEventDirector* D = GetDirector())
		{
			D->StartNewGame();
			H->SetMode(ECangHaiUIMode::Playing);
		}
		break;
	}
	case ECangHaiUIMode::Paused:
		UKismetSystemLibrary::QuitGame(GetWorld(), this, EQuitPreference::Quit, false);
		break;
	case ECangHaiUIMode::Playing:
	{
		if (IsDialogueActive()) { AdvanceDialogue(); break; }
		AVillageEventDirector* D = GetDirector();
		if (D != nullptr && D->GetChapterState() == EChapterState::ChapterEnd)
		{
			D->ReturnToTitle();
			H->SetMode(ECangHaiUIMode::Title);
		}
		break;
	}
	default:
		break;
	}
}

void ACangHaiPlayerController::OnContinueKey()
{
	ACangHaiHUD* H = GetCangHaiHUD();
	if (H == nullptr || H->GetMode() != ECangHaiUIMode::Title) return;
	if (AVillageEventDirector* D = GetDirector())
	{
		if (D->HasSave() && D->ContinueGame())
		{
			H->SetMode(ECangHaiUIMode::Playing);
		}
	}
}
