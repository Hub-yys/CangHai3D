#pragma once

#include "CoreMinimal.h"

class UWorld;
class AStaticMeshActor;
class AVillageEventDirector;

// =====================================================================
//  灰盒关卡：全程序化生成（不依赖 .umap 资产）
//  以 BasicShapes 的方块/圆柱拼出：破庙、石桥、梧桐广场、客栈、民居、
//  林道、采药区、路障营地。只用于灰盒玩法验收，不代表最终美术。
// =====================================================================
namespace CangHaiGraybox
{
	void BuildWorld(UWorld* World, AVillageEventDirector* Director);

	AStaticMeshActor* AddBox(UWorld* World, const FVector& Center, const FVector& SizeCm,
		const FLinearColor& Color, bool bCollides = true, bool bCastShadow = true);

	AStaticMeshActor* AddCylinder(UWorld* World, const FVector& Center, const FVector& SizeCm,
		const FLinearColor& Color, bool bCollides = true, bool bCastShadow = true);
}
