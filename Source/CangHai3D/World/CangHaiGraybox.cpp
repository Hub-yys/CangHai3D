#include "CangHaiGraybox.h"
#include "CangHaiWorldLayout.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace
{
	UStaticMesh* GetCube()
	{
		static UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		return M;
	}

	UStaticMesh* GetCylinder()
	{
		static UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
		return M;
	}

	UMaterialInterface* GetBaseMat()
	{
		static UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		return M;
	}

	AStaticMeshActor* SpawnShape(UWorld* W, UStaticMesh* Mesh, const FVector& Center, const FVector& SizeCm,
		const FLinearColor& Color, bool bCollides, bool bCastShadow)
	{
		if (W == nullptr || Mesh == nullptr)
		{
			return nullptr;
		}
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		P.ObjectFlags |= RF_Transient;

		AStaticMeshActor* A = W->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), Center, FRotator::ZeroRotator, P);
		if (A == nullptr)
		{
			return nullptr;
		}
		UStaticMeshComponent* C = A->GetStaticMeshComponent();
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(Mesh);
		C->SetWorldScale3D(FVector(SizeCm.X / 100.f, SizeCm.Y / 100.f, SizeCm.Z / 100.f));
		if (bCollides)
		{
			C->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			C->SetCollisionResponseToAllChannels(ECR_Block);
		}
		else
		{
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		C->SetCastShadow(bCastShadow);
		if (UMaterialInterface* Base = GetBaseMat())
		{
			UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base, A);
			if (MID != nullptr)
			{
				MID->SetVectorParameterValue(TEXT("Color"), Color);
				C->SetMaterial(0, MID);
			}
		}
		return A;
	}

	struct FBoxDef
	{
		FVector Center;
		FVector Size;
		FLinearColor Color;
	};

	const FLinearColor CStone(0.46f, 0.44f, 0.40f);
	const FLinearColor CStoneDark(0.30f, 0.29f, 0.27f);
	const FLinearColor CDirt(0.40f, 0.33f, 0.24f);
	const FLinearColor CGrass(0.17f, 0.24f, 0.12f);
	const FLinearColor CWood(0.36f, 0.27f, 0.19f);
	const FLinearColor CWall(0.50f, 0.47f, 0.42f);
	const FLinearColor CRoof(0.16f, 0.15f, 0.15f);
	const FLinearColor CWater(0.12f, 0.27f, 0.38f);
	const FLinearColor CLeaf(0.14f, 0.26f, 0.12f);
	const FLinearColor CBandit(0.30f, 0.20f, 0.13f);
}

namespace CangHaiGraybox
{
	AStaticMeshActor* AddBox(UWorld* W, const FVector& Center, const FVector& SizeCm, const FLinearColor& Color, bool bCollides, bool bCastShadow)
	{
		return SpawnShape(W, GetCube(), Center, SizeCm, Color, bCollides, bCastShadow);
	}

	AStaticMeshActor* AddCylinder(UWorld* W, const FVector& Center, const FVector& SizeCm, const FLinearColor& Color, bool bCollides, bool bCastShadow)
	{
		return SpawnShape(W, GetCylinder(), Center, SizeCm, Color, bCollides, bCastShadow);
	}

	void BuildWorld(UWorld* W, AVillageEventDirector* Director)
	{
		(void)Director;
		if (W == nullptr)
		{
			return;
		}

		// ================= 地面 =================
		AddBox(W, FVector(2650.f, 1000.f, -20.f), FVector(7100.f, 8400.f, 40.f), CGrass, true, false);

		// ================= 边界墙（挡住玩家掉出地图）=================
		AddBox(W, FVector(2650.f, 5200.f, 150.f), FVector(7100.f, 40.f, 300.f), CStoneDark);
		AddBox(W, FVector(2650.f, -3200.f, 150.f), FVector(7100.f, 40.f, 300.f), CStoneDark);
		AddBox(W, FVector(-900.f, 1000.f, 150.f), FVector(40.f, 8400.f, 300.f), CStoneDark);
		AddBox(W, FVector(6200.f, 1000.f, 150.f), FVector(40.f, 8400.f, 300.f), CStoneDark);

		// ================= 路面 / 水岸 =================
		// 破庙 -> 村口 土路
		AddBox(W, FVector(1450.f, 0.f, 0.5f), FVector(1900.f, 400.f, 2.f), CDirt, false);
		// 溪流（视觉）
		AddBox(W, FVector(1650.f, 0.f, 0.2f), FVector(500.f, 2500.f, 2.f), CWater, false);
		// 石桥（跨溪）
		AddBox(W, FVector(1650.f, 0.f, 2.f), FVector(520.f, 380.f, 4.f), CStone, false);
		AddBox(W, FVector(1650.f, 196.f, 55.f), FVector(520.f, 16.f, 110.f), CWood, false);
		AddBox(W, FVector(1650.f, -196.f, 55.f), FVector(520.f, 16.f, 110.f), CWood, false);
		// 梧桐广场
		AddBox(W, FVector(3650.f, 0.f, 0.8f), FVector(2400.f, 2800.f, 2.5f), CStone, false);
		// 后山林道（主路）
		AddBox(W, FVector(4200.f, 2900.f, 0.5f), FVector(400.f, 3100.f, 2.f), CDirt, false);
		// 采药区空地
		AddBox(W, FVector(4200.f, 2850.f, 0.7f), FVector(1000.f, 900.f, 2.f), FLinearColor(0.20f, 0.28f, 0.14f), false);
		// 回村近路（营地西侧 -> 广场西北）
		AddBox(W, FVector(3500.f, 4150.f, 0.5f), FVector(1400.f, 400.f, 2.f), CDirt, false);
		AddBox(W, FVector(2800.f, 2850.f, 0.5f), FVector(400.f, 2600.f, 2.f), CDirt, false);

		// ================= 破庙 =================
		AddBox(W, FVector(0.f, 0.f, 2.f), FVector(1060.f, 1260.f, 4.f), CStoneDark, false);
		AddBox(W, FVector(0.f, 600.f, 150.f), FVector(1060.f, 30.f, 300.f), CWall);
		AddBox(W, FVector(0.f, -600.f, 150.f), FVector(1060.f, 30.f, 300.f), CWall);
		AddBox(W, FVector(-500.f, 0.f, 150.f), FVector(30.f, 1230.f, 300.f), CWall);
		AddBox(W, FVector(500.f, 410.f, 150.f), FVector(30.f, 410.f, 300.f), CWall);
		AddBox(W, FVector(500.f, -410.f, 150.f), FVector(30.f, 410.f, 300.f), CWall);
		AddBox(W, FVector(0.f, 430.f, 55.f), FVector(220.f, 90.f, 110.f), CWood);
		AddBox(W, FVector(0.f, 0.f, 5.f), FVector(300.f, 500.f, 2.f), FLinearColor(0.34f, 0.22f, 0.18f), false);

		// ================= 梧桐广场地标 =================
		// 大梧桐树
		AddCylinder(W, FVector(2750.f, -900.f, 230.f), FVector(150.f, 150.f, 460.f), FLinearColor(0.30f, 0.24f, 0.16f), true);
		AddBox(W, FVector(2750.f, -900.f, 560.f), FVector(620.f, 620.f, 280.f), CLeaf, false);
		AddBox(W, FVector(2750.f, -900.f, 730.f), FVector(420.f, 420.f, 180.f), CLeaf, false);
		// 水井
		AddCylinder(W, FVector(3150.f, 250.f, 55.f), FVector(140.f, 140.f, 110.f), CStoneDark, true);
		// 灯笼柱（夜里由 Director 点亮 —— 这里只摆柱体）
		const FVector TorchPos[] = {
			FVector(2600.f, -420.f, 0.f), FVector(2600.f, 420.f, 0.f),
			FVector(4650.f, -500.f, 0.f), FVector(4650.f, 500.f, 0.f),
			FVector(3650.f, -1250.f, 0.f), FVector(3650.f, 1250.f, 0.f),
			FVector(4200.f, 1750.f, 0.f), FVector(4200.f, 2550.f, 0.f),
		};
		for (const FVector& P : TorchPos)
		{
			AddBox(W, FVector(P.X, P.Y, 90.f), FVector(14.f, 14.f, 180.f), CWood, false);
		}

		// ================= 客栈（可进入，门在西墙）=================
		AddBox(W, FVector(5350.f, 1100.f, 2.f), FVector(1000.f, 1400.f, 4.f), FLinearColor(0.34f, 0.26f, 0.18f), false);
		AddBox(W, FVector(5350.f, 1800.f, 160.f), FVector(1000.f, 30.f, 320.f), CWall);
		AddBox(W, FVector(5350.f, 400.f, 160.f), FVector(1000.f, 30.f, 320.f), CWall);
		AddBox(W, FVector(5850.f, 1100.f, 160.f), FVector(30.f, 1400.f, 320.f), CWall);
		AddBox(W, FVector(4850.f, 1500.f, 160.f), FVector(30.f, 600.f, 320.f), CWall);
		AddBox(W, FVector(4850.f, 700.f, 160.f), FVector(30.f, 600.f, 320.f), CWall);
		// 屋顶板
		AddBox(W, FVector(5350.f, 1100.f, 350.f), FVector(1060.f, 1460.f, 40.f), CRoof);
		// 床铺（可交互）
		AddBox(W, FVector(5500.f, 1100.f, 35.f), FVector(260.f, 140.f, 70.f), FLinearColor(0.42f, 0.30f, 0.24f), false);

		// ================= 民居 / 药庐 / 铁匠棚 =================
		struct FHouseDef { float X; float Y; float W; float D; float H; };
		const FHouseDef Houses[] = {
			{ 3450.f, 1800.f, 800.f, 600.f, 340.f },   // 柳伯家
			{ 3100.f, -1650.f, 520.f, 420.f, 300.f },  // 药庐
			{ 5350.f, -1100.f, 700.f, 600.f, 320.f },  // 铁匠棚
			{ 2050.f, 1900.f, 600.f, 500.f, 300.f },
			{ 2050.f, -1900.f, 600.f, 500.f, 300.f },
			{ 4400.f, -1900.f, 500.f, 450.f, 280.f },
			{ 1200.f, 2300.f, 500.f, 450.f, 280.f },
			{ 1200.f, -2300.f, 500.f, 450.f, 280.f },
			{ 2300.f, 2700.f, 500.f, 450.f, 280.f },
			{ 5900.f, -300.f, 500.f, 500.f, 300.f },
			{ 5900.f, 2600.f, 500.f, 500.f, 300.f },
			{ 5000.f, 2900.f, 600.f, 500.f, 300.f },
		};
		for (const FHouseDef& H : Houses)
		{
			AddBox(W, FVector(H.X, H.Y, H.H * 0.5f), FVector(H.W, H.D, H.H),
				(H.Y < 0.f && H.X > 5000.f) ? FLinearColor(0.36f, 0.30f, 0.26f) : FLinearColor(0.44f, 0.39f, 0.33f));
			AddBox(W, FVector(H.X, H.Y, H.H + 22.f), FVector(H.W + 70.f, H.D + 70.f, 44.f), CRoof, false);
		}

		// 铁匠棚前的练剑木桩
		AddCylinder(W, FVector(5120.f, -1560.f, 70.f), FVector(46.f, 46.f, 140.f), FLinearColor(0.42f, 0.30f, 0.18f), true);

		// ================= 后山林道：树木 =================
		struct FTreeDef { float X; float Y; float H; };
		const FTreeDef Trees[] = {
			{ 3800.f, 1950.f, 560.f }, { 4600.f, 2050.f, 620.f },
			{ 3850.f, 2350.f, 520.f }, { 4560.f, 2480.f, 580.f },
			{ 3870.f, 3180.f, 600.f }, { 4560.f, 3090.f, 560.f },
			{ 3760.f, 3480.f, 540.f }, { 4620.f, 3560.f, 620.f },
			{ 3880.f, 4380.f, 600.f }, { 4560.f, 4320.f, 560.f },
			{ 3300.f, 2650.f, 540.f }, { 2450.f, 2350.f, 500.f },
			{ 2500.f, 3300.f, 560.f }, { 3300.f, 4550.f, 540.f },
			{ 3800.f, 2250.f, 500.f }, { 4600.f, 3720.f, 500.f },
			{ 4450.f, 1780.f, 480.f }, { 3880.f, 1800.f, 480.f },
		};
		for (const FTreeDef& T : Trees)
		{
			AddCylinder(W, FVector(T.X, T.Y, T.H * 0.5f), FVector(46.f, 46.f, T.H), FLinearColor(0.28f, 0.21f, 0.14f), false);
			AddBox(W, FVector(T.X, T.Y, T.H + 90.f), FVector(300.f, 300.f, 220.f), (FMath::Fmod(T.X, 2.f) > 0.5f) ? CLeaf : FLinearColor(0.20f, 0.28f, 0.10f), false);
		}

		// ================= 路障营地 =================
		AddBox(W, FVector(4280.f, 4270.f, 55.f), FVector(130.f, 130.f, 110.f), CWood);
		AddBox(W, FVector(4090.f, 4290.f, 50.f), FVector(110.f, 110.f, 100.f), CWood);
		AddBox(W, FVector(4320.f, 3820.f, 45.f), FVector(100.f, 100.f, 90.f), CWood);
		AddBox(W, FVector(4060.f, 3880.f, 45.f), FVector(100.f, 100.f, 90.f), CWood);
		// 木栅栏（留出中间过道）
		AddBox(W, FVector(4200.f, 4480.f, 60.f), FVector(700.f, 26.f, 120.f), FLinearColor(0.30f, 0.22f, 0.14f), false);
	}
}
