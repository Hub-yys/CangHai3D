#include "CangHaiInventoryComponent.h"

UCangHaiInventoryComponent::UCangHaiInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCangHaiInventoryComponent::AddItem(const FString& Id, int32 Count)
{
	if (Id.IsEmpty() || Count <= 0)
	{
		return;
	}
	int32& N = Items.FindOrAdd(Id);
	N += Count;
}

bool UCangHaiInventoryComponent::RemoveItem(const FString& Id, int32 Count)
{
	if (Count <= 0)
	{
		return false;
	}
	int32* Found = Items.Find(Id);
	if (Found == nullptr || *Found < Count)
	{
		return false;
	}
	*Found -= Count;
	if (*Found <= 0)
	{
		Items.Remove(Id);
	}
	return true;
}

int32 UCangHaiInventoryComponent::GetCount(const FString& Id) const
{
	if (const int32* Found = Items.Find(Id))
	{
		return *Found;
	}
	return 0;
}

void UCangHaiInventoryComponent::Clear()
{
	Items.Reset();
}

FString UCangHaiInventoryComponent::SerializeBlock() const
{
	TArray<FString> Parts;
	for (const auto& It : Items)
	{
		if (It.Value > 0)
		{
			Parts.Add(It.Key + TEXT(":") + FString::FromInt(It.Value));
		}
	}
	return FString::Join(Parts, TEXT(";"));
}

void UCangHaiInventoryComponent::DeserializeBlock(const FString& In)
{
	Items.Reset();
	if (In.IsEmpty())
	{
		return;
	}
	TArray<FString> Parts;
	In.ParseIntoArray(Parts, TEXT(";"), true);
	for (const FString& Part : Parts)
	{
		FString Id;
		FString CountStr;
		if (Part.Split(TEXT(":"), &Id, &CountStr))
		{
			const int32 C = FCString::Atoi(*CountStr);
			if (!Id.IsEmpty() && C > 0)
			{
				Items.Add(Id, C);
			}
		}
	}
}
