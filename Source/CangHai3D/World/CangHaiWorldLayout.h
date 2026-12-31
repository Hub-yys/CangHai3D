#pragma once

#include "CoreMinimal.h"

// =====================================================================
//  梧桐村灰盒布局（单位 cm；X 向东，Y 向北）
//  Director 与 Graybox 共用这些坐标，保证 NPC / 交互物 / 触发点对齐。
//  尺度参考：主角胶囊 175cm 高；村庄核心约 60m x 50m（灰盒缩小版）。
// =====================================================================
namespace CangHaiWorld
{
	// ---- 破庙（西侧起点）----
	inline const FVector TempleCenter(0.f, 0.f, 0.f);
	inline const FVector TempleSpawn(-40.f, -180.f, 96.f);
	inline const FVector SwordAltarPos(0.f, 430.f, 0.f);
	inline const FVector SwordPos(0.f, 430.f, 140.f);
	inline const FVector TempleDoorPos(540.f, 0.f, 120.f);

	// ---- 石桥 / 村口 ----
	inline const FVector BridgeCenter(1650.f, 0.f, 0.f);
	inline const FVector VillageEntrance(2450.f, 0.f, 96.f);
	inline const FVector AhePos(2450.f, 480.f, 96.f);

	// ---- 梧桐广场 ----
	inline const FVector PlazaCenter(3650.f, 0.f, 0.f);
	inline const FVector LiuboPos(3450.f, 1000.f, 96.f);
	inline const FVector YaopoPos(3100.f, -1200.f, 96.f);
	inline const FVector LaotiePos(4950.f, -1100.f, 96.f);
	inline const FVector DummyPos(5120.f, -1560.f, 96.f);
	inline const FVector XiaoerPos(4750.f, 1100.f, 96.f);
	inline const FVector InnBedPos(5500.f, 1100.f, 96.f);

	// ---- 村后山道 ----
	inline const FVector ForestEntry(4100.f, 1600.f, 96.f);
	inline const FVector HerbAreaCenter(4200.f, 2850.f, 0.f);
	inline const FVector Herb1Pos(3980.f, 2750.f, 96.f);
	inline const FVector Herb2Pos(4380.f, 2900.f, 96.f);
	inline const FVector Herb3Pos(4150.f, 3080.f, 96.f);
	inline const FVector BarricadeCenter(4200.f, 4150.f, 0.f);
	inline const FVector ClueCargoPos(4200.f, 4190.f, 100.f);
	inline const FVector Ore1Pos(4370.f, 3960.f, 96.f);
	inline const FVector Ore2Pos(4020.f, 3980.f, 96.f);

	// ---- 遭遇敌人生成点 ----
	inline const FVector ScoutSpawnPos(4200.f, 2500.f, 96.f);
	inline const FVector LouluoSpawnA(4080.f, 3980.f, 96.f);
	inline const FVector LouluoSpawnB(4320.f, 4000.f, 96.f);
	inline const FVector RaidSpawnA(2720.f, -170.f, 96.f);
	inline const FVector RaidSpawnB(2720.f, 170.f, 96.f);
	inline const FVector BossSpawnPos(3650.f, 60.f, 96.f);

	// ---- 检查点 ----
	inline const FVector CheckpointVillage(2450.f, 0.f, 96.f);
	inline const FVector CheckpointReport(3450.f, 760.f, 96.f);
	inline const FVector CheckpointRaid(2800.f, 0.f, 96.f);
	inline const FVector CheckpointBoss(3650.f, 900.f, 96.f);
	inline const FVector CheckpointEnd(3650.f, 500.f, 96.f);

	// ---- 触发范围 ----
	constexpr float ForestEntryRadius = 320.f;
	constexpr float ScoutTriggerRadius = 560.f;
	constexpr float LouluoTriggerRadius = 620.f;
	constexpr float BossTriggerRadius = 900.f;
	constexpr float TempleExitRadius = 140.f;
}
