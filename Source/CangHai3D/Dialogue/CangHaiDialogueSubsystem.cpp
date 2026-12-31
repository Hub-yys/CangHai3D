#include "CangHaiDialogueSubsystem.h"

#include "Data/CangHaiDataSubsystem.h"
#include "Engine/GameInstance.h"

void UCangHaiDialogueSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

const FDialogueDef* UCangHaiDialogueSubsystem::FindDef(const FString& Id) const
{
	const UGameInstance* GI = GetGameInstance();
	if (GI == nullptr)
	{
		return nullptr;
	}
	const UCangHaiDataSubsystem* Data = GI->GetSubsystem<UCangHaiDataSubsystem>();
	if (Data == nullptr)
	{
		return nullptr;
	}
	return Data->FindDialogue(Id);
}

bool UCangHaiDialogueSubsystem::StartDialogue(const FString& DialogueId)
{
	const FDialogueDef* Def = FindDef(DialogueId);
	if (Def == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Dialogue] unknown dialogue: %s"), *DialogueId);
		return false;
	}
	CurrentId = DialogueId;
	LineIndex = 0;
	bActive = true;
	if (Def->Lines.Num() == 0)
	{
		FinishCurrent();
	}
	return true;
}

int32 UCangHaiDialogueSubsystem::GetLineCount() const
{
	if (const FDialogueDef* Def = FindDef(CurrentId))
	{
		return Def->Lines.Num();
	}
	return 0;
}

FDialogueLine UCangHaiDialogueSubsystem::GetCurrentLine() const
{
	if (const FDialogueDef* Def = FindDef(CurrentId))
	{
		if (Def->Lines.IsValidIndex(LineIndex))
		{
			return Def->Lines[LineIndex];
		}
	}
	return FDialogueLine();
}

void UCangHaiDialogueSubsystem::Advance()
{
	if (!bActive)
	{
		return;
	}
	const FDialogueDef* Def = FindDef(CurrentId);
	if (Def == nullptr)
	{
		bActive = false;
		return;
	}
	++LineIndex;
	if (LineIndex >= Def->Lines.Num())
	{
		FinishCurrent();
	}
}

void UCangHaiDialogueSubsystem::StopDialogue()
{
	bActive = false;
	CurrentId.Reset();
	LineIndex = 0;
}

void UCangHaiDialogueSubsystem::FinishCurrent()
{
	// 先把本段数据拷出来：动作里可能会启动下一段对话，不能依赖 Def 指针跨调用
	const FString FinishedId = CurrentId;
	TArray<FString> Actions;
	FString NextId;
	if (const FDialogueDef* Def = FindDef(CurrentId))
	{
		Actions = Def->Actions;
		NextId = Def->Next;
	}
	bActive = false;
	CurrentId.Reset();
	LineIndex = 0;

	// 执行动作命令（宿主 Director 监听）
	for (const FString& Action : Actions)
	{
		if (!Action.IsEmpty())
		{
			OnDialogueAction.Broadcast(Action);
		}
	}

	// next 链式衔接：例如 ahe_greet -> ahe_tip
	if (!NextId.IsEmpty())
	{
		StartDialogue(NextId);
	}
	else
	{
		OnDialogueFinished.Broadcast(FinishedId);
	}
}
