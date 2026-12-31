#include "CangHaiQuestSubsystem.h"

#include "Data/CangHaiDataSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

void UCangHaiQuestSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void UCangHaiQuestSubsystem::ResetAll()
{
	Progress.Reset();
	LastMessage.Reset();
}

const FQuestDef* UCangHaiQuestSubsystem::FindDef(const FString& QuestId) const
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
	return Data->FindQuest(QuestId);
}

bool UCangHaiQuestSubsystem::AcceptQuest(const FString& QuestId)
{
	if (Progress.Contains(QuestId))
	{
		return false;
	}
	const FQuestDef* Def = FindDef(QuestId);
	if (Def == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Quest] unknown quest: %s"), *QuestId);
		return false;
	}
	FCangHaiQuestProgress P;
	P.State = TEXT("active");
	P.Counts.Init(0, Def->Objectives.Num());
	Progress.Add(QuestId, P);
	LastMessage = Def->Name;
	Refresh(QuestId, *Def);
	OnQuestChanged.Broadcast(QuestId);
	return true;
}

bool UCangHaiQuestSubsystem::CompleteQuest(const FString& QuestId)
{
	FCangHaiQuestProgress* P = Progress.Find(QuestId);
	if (P == nullptr)
	{
		return false;
	}
	if (P->State == TEXT("completed"))
	{
		return false; // 一次性发奖：已完成的不能再完成
	}
	const FQuestDef* Def = FindDef(QuestId);
	if (Def == nullptr)
	{
		return false;
	}
	P->State = TEXT("completed");
	P->bGoalMet = true;
	LastMessage = Def->Name;
	OnQuestChanged.Broadcast(QuestId);
	OnQuestCompleted.Broadcast(QuestId);
	return true;
}

void UCangHaiQuestSubsystem::ReportEvent(const FString& Kind, const FString& Target, int32 Count)
{
	if (Count <= 0)
	{
		return;
	}
	TArray<FString> Touched;
	for (auto& It : Progress)
	{
		const FString& Qid = It.Key;
		FCangHaiQuestProgress& P = It.Value;
		if (P.State != TEXT("active") && P.State != TEXT("ready"))
		{
			continue;
		}
		const FQuestDef* Def = FindDef(Qid);
		if (Def == nullptr)
		{
			continue;
		}
		bool bChanged = false;
		for (int32 j = 0; j < Def->Objectives.Num() && j < P.Counts.Num(); ++j)
		{
			const FQuestObjectiveDef& Obj = Def->Objectives[j];
			if (Obj.Kind != Kind || Obj.Target != Target)
			{
				continue;
			}
			const int32 Need = FMath::Max(1, Obj.Count);
			if (P.Counts[j] >= Need)
			{
				continue;
			}
			P.Counts[j] = FMath::Min(Need, P.Counts[j] + Count);
			bChanged = true;
		}
		if (bChanged)
		{
			Touched.AddUnique(Qid);
		}
	}
	for (const FString& Qid : Touched)
	{
		if (const FQuestDef* Def = FindDef(Qid))
		{
			Refresh(Qid, *Def);
		}
		OnQuestChanged.Broadcast(Qid);
	}
}

void UCangHaiQuestSubsystem::Refresh(const FString& QuestId, const FQuestDef& Def)
{
	FCangHaiQuestProgress* P = Progress.Find(QuestId);
	if (P == nullptr)
	{
		return;
	}
	if (P->State == TEXT("completed"))
	{
		return;
	}
	P->bGoalMet = CheckGoalMet(Def, *P);
	P->State = P->bGoalMet ? TEXT("ready") : TEXT("active");
}

bool UCangHaiQuestSubsystem::CheckGoalMet(const FQuestDef& Def, const FCangHaiQuestProgress& P) const
{
	if (Def.Objectives.Num() == 0)
	{
		return false;
	}
	for (int32 i = 0; i < Def.Objectives.Num(); ++i)
	{
		const int32 Need = FMath::Max(1, Def.Objectives[i].Count);
		const int32 Cur = (i < P.Counts.Num()) ? P.Counts[i] : 0;
		if (Cur < Need)
		{
			return false;
		}
	}
	return true;
}

FString UCangHaiQuestSubsystem::GetQuestState(const FString& QuestId) const
{
	if (const FCangHaiQuestProgress* P = Progress.Find(QuestId))
	{
		return P->State;
	}
	return TEXT("inactive");
}

bool UCangHaiQuestSubsystem::IsActiveOrReady(const FString& QuestId) const
{
	const FString S = GetQuestState(QuestId);
	return S == TEXT("active") || S == TEXT("ready");
}

bool UCangHaiQuestSubsystem::IsCompleted(const FString& QuestId) const
{
	return GetQuestState(QuestId) == TEXT("completed");
}

FQuestView UCangHaiQuestSubsystem::MakeView(const FQuestDef& Def, const FCangHaiQuestProgress& P) const
{
	FQuestView V;
	V.Id = Def.Id;
	V.Name = Def.Name;
	V.Desc = Def.Desc;
	V.State = P.State;
	for (int32 i = 0; i < Def.Objectives.Num(); ++i)
	{
		FObjectiveView OV;
		OV.Desc = Def.Objectives[i].Desc;
		OV.Need = FMath::Max(1, Def.Objectives[i].Count);
		OV.Current = FMath::Clamp(i < P.Counts.Num() ? P.Counts[i] : 0, 0, OV.Need);
		OV.bDone = OV.Current >= OV.Need;
		V.Objectives.Add(OV);
	}
	return V;
}

TArray<FQuestView> UCangHaiQuestSubsystem::GetActiveQuestViews() const
{
	TArray<FQuestView> Out;
	for (const auto& It : Progress)
	{
		if (It.Value.State == TEXT("completed"))
		{
			continue;
		}
		if (const FQuestDef* Def = FindDef(It.Key))
		{
			Out.Add(MakeView(*Def, It.Value));
		}
	}
	Out.Sort([](const FQuestView& A, const FQuestView& B)
	{
		const bool Am = A.Id.StartsWith(TEXT("main"));
		const bool Bm = B.Id.StartsWith(TEXT("main"));
		if (Am != Bm) return Am;
		return A.Id < B.Id;
	});
	return Out;
}

TArray<FQuestView> UCangHaiQuestSubsystem::GetAllQuestViews() const
{
	TArray<FQuestView> Out;
	for (const auto& It : Progress)
	{
		if (const FQuestDef* Def = FindDef(It.Key))
		{
			Out.Add(MakeView(*Def, It.Value));
		}
	}
	return Out;
}

FQuestView UCangHaiQuestSubsystem::GetTrackedQuestView() const
{
	const TArray<FQuestView> Active = GetActiveQuestViews();
	for (const FQuestView& V : Active)
	{
		if (V.Id.StartsWith(TEXT("main")))
		{
			return V;
		}
	}
	if (Active.Num() > 0)
	{
		return Active[0];
	}
	return FQuestView();
}

FString UCangHaiQuestSubsystem::SerializeBlock() const
{
	// 格式: QuestId|State|count,count;QuestId2|...
	TArray<FString> Parts;
	for (const auto& It : Progress)
	{
		TArray<FString> CountStrs;
		for (int32 C : It.Value.Counts)
		{
			CountStrs.Add(FString::FromInt(C));
		}
		Parts.Add(It.Key + TEXT("|") + It.Value.State + TEXT("|") + FString::Join(CountStrs, TEXT(",")));
	}
	return FString::Join(Parts, TEXT(";"));
}

void UCangHaiQuestSubsystem::DeserializeBlock(const FString& In)
{
	Progress.Reset();
	if (In.IsEmpty())
	{
		return;
	}
	TArray<FString> Parts;
	In.ParseIntoArray(Parts, TEXT(";"), true);
	for (const FString& Part : Parts)
	{
		TArray<FString> Fields;
		Part.ParseIntoArray(Fields, TEXT("|"), false);
		if (Fields.Num() < 2)
		{
			continue;
		}
		FCangHaiQuestProgress P;
		P.State = Fields[1];
		if (Fields.Num() >= 3 && !Fields[2].IsEmpty())
		{
			TArray<FString> Cs;
			Fields[2].ParseIntoArray(Cs, TEXT(","), true);
			for (const FString& C : Cs)
			{
				P.Counts.Add(FCString::Atoi(*C));
			}
		}
		Progress.Add(Fields[0], P);
		if (const FQuestDef* Def = FindDef(Fields[0]))
		{
			P.bGoalMet = CheckGoalMet(*Def, P);
			Refresh(Fields[0], *Def);
		}
	}
}
