#include "CangHaiDataSubsystem.h"

#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
	bool LoadJsonArrayFile(const FString& Path, TArray<TSharedPtr<FJsonValue>>& OutArray)
	{
		FString Raw;
		if (!FFileHelper::LoadFileToString(Raw, *Path))
		{
			UE_LOG(LogTemp, Warning, TEXT("[CangHaiData] cannot read %s"), *Path);
			return false;
		}
		TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Raw);
		if (!FJsonSerializer::Deserialize(Reader, OutArray))
		{
			UE_LOG(LogTemp, Error, TEXT("[CangHaiData] json parse failed: %s"), *Path);
			return false;
		}
		return true;
	}

	float NumOr(const TSharedPtr<FJsonObject>& Obj, const TCHAR* Key, float Default)
	{
		if (!Obj.IsValid() || !Obj->HasField(Key))
		{
			return Default;
		}
		return (float)Obj->GetNumberField(Key);
	}

	int32 IntOr(const TSharedPtr<FJsonObject>& Obj, const TCHAR* Key, int32 Default)
	{
		if (!Obj.IsValid() || !Obj->HasField(Key))
		{
			return Default;
		}
		return (int32)Obj->GetNumberField(Key);
	}

	FString StrOr(const TSharedPtr<FJsonObject>& Obj, const TCHAR* Key, const FString& Default = FString())
	{
		if (!Obj.IsValid() || !Obj->HasField(Key))
		{
			return Default;
		}
		return Obj->GetStringField(Key);
	}
}

void UCangHaiDataSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Reload();
}

FString UCangHaiDataSubsystem::DataDir() const
{
	return FPaths::ProjectContentDir() / TEXT("CangHai/Data");
}

void UCangHaiDataSubsystem::Reload()
{
	Items.Reset();
	Enemies.Reset();
	Quests.Reset();
	QuestOrder.Reset();
	Dialogues.Reset();
	UITexts.Reset();

	const bool bItems = LoadItems();
	const bool bEnemies = LoadEnemies();
	const bool bQuests = LoadQuests();
	const bool bDialogues = LoadDialogues();
	const bool bUI = LoadUITexts();

	UE_LOG(LogTemp, Display,
		TEXT("[CangHaiData] loaded items=%d enemies=%d quests=%d dialogues=%d ui=%d (ok flags %d%d%d%d%d)"),
		Items.Num(), Enemies.Num(), Quests.Num(), Dialogues.Num(), UITexts.Num(),
		bItems ? 1 : 0, bEnemies ? 1 : 0, bQuests ? 1 : 0, bDialogues ? 1 : 0, bUI ? 1 : 0);
}

const FItemDef* UCangHaiDataSubsystem::FindItem(const FString& Id) const
{
	return Items.Find(Id);
}

const FEnemyDef* UCangHaiDataSubsystem::FindEnemy(const FString& Id) const
{
	return Enemies.Find(Id);
}

const FQuestDef* UCangHaiDataSubsystem::FindQuest(const FString& Id) const
{
	return Quests.Find(Id);
}

const FDialogueDef* UCangHaiDataSubsystem::FindDialogue(const FString& Id) const
{
	return Dialogues.Find(Id);
}

FString UCangHaiDataSubsystem::GetUIText(const FString& Key, const FString& Fallback) const
{
	if (const FString* Found = UITexts.Find(Key))
	{
		return *Found;
	}
	return Fallback.IsEmpty() ? Key : Fallback;
}

bool UCangHaiDataSubsystem::LoadItems()
{
	TArray<TSharedPtr<FJsonValue>> Arr;
	if (!LoadJsonArrayFile(DataDir() / TEXT("items.json"), Arr))
	{
		return false;
	}
	for (const TSharedPtr<FJsonValue>& V : Arr)
	{
		const TSharedPtr<FJsonObject> O = V->AsObject();
		if (!O.IsValid())
		{
			continue;
		}
		FItemDef D;
		D.Id = StrOr(O, TEXT("id"));
		if (D.Id.IsEmpty())
		{
			continue;
		}
		D.Name = StrOr(O, TEXT("name"), D.Id);
		D.Type = StrOr(O, TEXT("type"), TEXT("material"));
		D.Desc = StrOr(O, TEXT("desc"));
		D.HealHP = NumOr(O, TEXT("heal_hp"), 0.f);
		D.HealMP = NumOr(O, TEXT("heal_mp"), 0.f);
		Items.Add(D.Id, D);
	}
	return true;
}

bool UCangHaiDataSubsystem::LoadEnemies()
{
	TArray<TSharedPtr<FJsonValue>> Arr;
	if (!LoadJsonArrayFile(DataDir() / TEXT("enemies.json"), Arr))
	{
		return false;
	}
	for (const TSharedPtr<FJsonValue>& V : Arr)
	{
		const TSharedPtr<FJsonObject> O = V->AsObject();
		if (!O.IsValid())
		{
			continue;
		}
		FEnemyDef D;
		D.Id = StrOr(O, TEXT("id"));
		if (D.Id.IsEmpty())
		{
			continue;
		}
		D.Name = StrOr(O, TEXT("name"), D.Id);
		D.MaxHP = NumOr(O, TEXT("hp"), 60.f);
		D.Damage = NumOr(O, TEXT("damage"), 12.f);
		D.Windup = NumOr(O, TEXT("windup"), 0.65f);
		D.Active = NumOr(O, TEXT("active"), 0.15f);
		D.Recover = NumOr(O, TEXT("recover"), 0.8f);
		D.AttackRange = NumOr(O, TEXT("attack_range"), 240.f);
		D.MoveSpeed = NumOr(O, TEXT("move_speed"), 280.f);
		D.bBoss = O->HasField(TEXT("boss")) ? O->GetBoolField(TEXT("boss")) : false;
		Enemies.Add(D.Id, D);
	}
	return true;
}

bool UCangHaiDataSubsystem::LoadQuests()
{
	TArray<TSharedPtr<FJsonValue>> Arr;
	if (!LoadJsonArrayFile(DataDir() / TEXT("quests.json"), Arr))
	{
		return false;
	}
	for (const TSharedPtr<FJsonValue>& V : Arr)
	{
		const TSharedPtr<FJsonObject> O = V->AsObject();
		if (!O.IsValid())
		{
			continue;
		}
		FQuestDef D;
		D.Id = StrOr(O, TEXT("id"));
		if (D.Id.IsEmpty())
		{
			continue;
		}
		D.Name = StrOr(O, TEXT("name"), D.Id);
		D.Type = StrOr(O, TEXT("type"), TEXT("side"));
		D.Desc = StrOr(O, TEXT("desc"));
		D.RewardSilver = IntOr(O, TEXT("reward_silver"), 0);

		if (O->HasField(TEXT("objectives")))
		{
			const TArray<TSharedPtr<FJsonValue>> Objs = O->GetArrayField(TEXT("objectives"));
			for (const TSharedPtr<FJsonValue>& OV : Objs)
			{
				const TSharedPtr<FJsonObject> OO = OV->AsObject();
				if (!OO.IsValid())
				{
					continue;
				}
				FQuestObjectiveDef Obj;
				Obj.Kind = StrOr(OO, TEXT("kind"));
				Obj.Target = StrOr(OO, TEXT("target"));
				Obj.Count = IntOr(OO, TEXT("count"), 1);
				Obj.Desc = StrOr(OO, TEXT("desc"), Obj.Target);
				D.Objectives.Add(Obj);
			}
		}
		if (O->HasField(TEXT("rewards")))
		{
			const TSharedPtr<FJsonObject> R = O->GetObjectField(TEXT("rewards"));
			if (R.IsValid() && R->HasField(TEXT("items")))
			{
				const TArray<TSharedPtr<FJsonValue>> ItemsArr = R->GetArrayField(TEXT("items"));
				for (const TSharedPtr<FJsonValue>& IV : ItemsArr)
				{
					const TSharedPtr<FJsonObject> IO = IV->AsObject();
					if (!IO.IsValid())
					{
						continue;
					}
					FQuestRewardItem RI;
					RI.Id = StrOr(IO, TEXT("id"));
					RI.Count = IntOr(IO, TEXT("count"), 1);
					if (!RI.Id.IsEmpty())
					{
						D.RewardItems.Add(RI);
					}
				}
			}
		}
		Quests.Add(D.Id, D);
		QuestOrder.Add(D.Id);
	}
	return true;
}

bool UCangHaiDataSubsystem::LoadDialogues()
{
	TArray<TSharedPtr<FJsonValue>> Arr;
	if (!LoadJsonArrayFile(DataDir() / TEXT("dialogues.json"), Arr))
	{
		return false;
	}
	for (const TSharedPtr<FJsonValue>& V : Arr)
	{
		const TSharedPtr<FJsonObject> O = V->AsObject();
		if (!O.IsValid())
		{
			continue;
		}
		FDialogueDef D;
		D.Id = StrOr(O, TEXT("id"));
		if (D.Id.IsEmpty())
		{
			continue;
		}
		if (O->HasField(TEXT("lines")))
		{
			const TArray<TSharedPtr<FJsonValue>> Lines = O->GetArrayField(TEXT("lines"));
			for (const TSharedPtr<FJsonValue>& LV : Lines)
			{
				const TSharedPtr<FJsonObject> LO = LV->AsObject();
				if (!LO.IsValid())
				{
					continue;
				}
				FDialogueLine L;
				L.Speaker = StrOr(LO, TEXT("speaker"));
				L.Text = StrOr(LO, TEXT("text"));
				D.Lines.Add(L);
			}
		}
		D.Next = StrOr(O, TEXT("next"));
		if (O->HasField(TEXT("actions")))
		{
			const TArray<TSharedPtr<FJsonValue>> Acts = O->GetArrayField(TEXT("actions"));
			for (const TSharedPtr<FJsonValue>& AV : Acts)
			{
				D.Actions.Add(AV->AsString());
			}
		}
		Dialogues.Add(D.Id, D);
	}
	return true;
}

bool UCangHaiDataSubsystem::LoadUITexts()
{
	FString Raw;
	const FString Path = DataDir() / TEXT("ui_texts.json");
	if (!FFileHelper::LoadFileToString(Raw, *Path))
	{
		UE_LOG(LogTemp, Warning, TEXT("[CangHaiData] cannot read %s"), *Path);
		return false;
	}
	TSharedPtr<FJsonObject> Root;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Raw);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		UE_LOG(LogTemp, Error, TEXT("[CangHaiData] ui_texts parse failed"));
		return false;
	}
	for (const auto& Pair : Root->Values)
	{
		if (Pair.Value.IsValid() && Pair.Value->Type == EJson::String)
		{
			UITexts.Add(Pair.Key, Pair.Value->AsString());
		}
	}
	return true;
}
