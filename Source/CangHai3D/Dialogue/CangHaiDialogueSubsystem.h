#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CangHaiTypes.h"
#include "CangHaiDialogueSubsystem.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FCangHaiDialogueActionDelegate, const FString& /*Action*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FCangHaiDialogueFinishedDelegate, const FString& /*DialogueId*/);

// =====================================================================
//  对话子系统：文本节点 + 推进 + 播完执行动作命令 + next 链式衔接
//  命令示例：accept_quest:main_1  complete_quest:main_1  set_flag:xxx
//            report:talk:liubo:1  give_item:jine_yao:1  transition:RaidReady
// =====================================================================
UCLASS()
class CANGHAI3D_API UCangHaiDialogueSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	bool StartDialogue(const FString& DialogueId);
	void Advance();
	void StopDialogue();

	bool IsActive() const { return bActive; }
	FString GetCurrentDialogueId() const { return CurrentId; }
	int32 GetLineIndex() const { return LineIndex; }
	int32 GetLineCount() const;
	FDialogueLine GetCurrentLine() const;

	FCangHaiDialogueActionDelegate OnDialogueAction;
	FCangHaiDialogueFinishedDelegate OnDialogueFinished;

private:
	bool bActive = false;
	FString CurrentId;
	int32 LineIndex = 0;

	const FDialogueDef* FindDef(const FString& Id) const;
	void FinishCurrent();
};
