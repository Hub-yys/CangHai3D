# 《沧海行》梧桐村 3D Demo —— 灰盒工程（CangHai3D）

> **状态（2026-12-31）：暂停 / 未编译验证。** 本机（非独显环境）不适合做 3D，UE5 引擎已卸载、半成品已清。
> 本目录保留为后续有环境时的起点：C++ 骨架 31 个源文件 + JSON 数据表 + 方案/验收文档已写完，
> 但**从未编译过**（UE 下载到 4% 就停了），首次打开大概率还要修若干编译错误。
> 旧 Godot 2D 工程 `D:\GitHub Project\WuxiaQDemo` 未受影响。

依据 `Docs/Design/梧桐村3D-Demo设计方案.md`（GPT 提案 v1.0）从旧 Godot 2D 工程 `D:\GitHub Project\WuxiaQDemo` 重做的 **UE5 第三人称武侠动作 RPG 灰盒**。

> 现有 2D 精灵、瓦片、GDScript、`.tscn`、CMake 构建链不迁入；只沿用**内容与规则**：
> 沈青崖 / 断水剑 / 梧桐村 / 柳伯 / 阿禾 / 药婆 / 老铁 / 独眼豹，以及「破庙醒来 → 村中异事 → 山道调查 → 夜袭 → 获赠剑谱」的章节骨架。

---

## 一、环境

| 组件 | 版本 | 本机路径 |
|---|---|---|
| Unreal Engine | **5.9** | `D:\UE5\UE_5.9` |
| Visual Studio Build Tools | 2022 (MSVC) | 已装（见 `vswhere`） |
| 工程 | 纯 C++（无蓝图 / 无 UMG 资产依赖） | `D:\GitHub Project\CangHai3D` |

地图：不依赖 `.umap` 资产 —— 启动时由 C++ 在引擎自带空地图 `/Engine/Maps/Entry` 上**程序化生成灰盒世界**（`World/CangHaiGraybox.*`）。UI 用 `AHUD` 画布绘制（`UI/CangHaiHUD.*`），中文字体为 `Content/Fonts/simhei.ttf`。

> **字体需自备**：`Content/Fonts/*.ttf` 被 `.gitignore` 排除（Windows 系统字体有版权，不随仓库分发）。
> 首次运行前执行：`copy "C:\Windows\Fonts\simhei.ttf" "Content\Fonts\simhei.ttf"`（详见 `Content/Fonts/README.md`）。

---

## 二、编译与运行

```powershell
# 编译 Editor 目标（首次编译整模块，之后增量）
& "D:\UE5\UE_5.9\Engine\Build\BatchFiles\Build.bat" CangHai3DEditor Win64 Development `
    -Project="D:\GitHub Project\CangHai3D\CangHai3D.uproject" -WaitMutex -FromMsBuild

# 启动游戏（编辑器进程以 -game 方式跑）
& "D:\UE5\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" `
    "D:\GitHub Project\CangHai3D\CangHai3D.uproject" -game -windowed -ResX=1280 -ResY=720
```

也可以直接用 `scripts\build.ps1` / `scripts\run_game.ps1`。

---

## 三、操作（键鼠）

| 操作 | 键位 | 说明 |
|---|---|---|
| 移动 / 镜头 | `WASD` / 鼠标 | 第三人称自由镜头 |
| 轻攻击 | 鼠标左键 | 三段连击：0.20s 输入缓冲，Active 后半段起可衔接下一段 |
| 重攻击 | 鼠标右键 | 前摇 0.42s，高失衡（可打断敌人前摇），精力 22 |
| 格挡 | `Q` 按住 | 正面 150° 扇区减伤 70%，每挡一下耗精力 12；精力被打空 → 破防失衡 |
| 闪步 | `空格` | 0.34s 位移，0.02~0.24s 无敌帧，耗精力 18；可取消攻击收招 |
| 奔跑 | `Shift` | 640 cm/s，耗精力 |
| 锁定 / 解除 | 鼠标中键 | 1400cm 内最近 / 朝向加权最近的活敌人 |
| 流云斩 | `1` | 耗内力 15，短位移 + 180° 宽扇面 |
| 用药 | `R` | 金疮药：0.6s 使用动作，回复 35 气血；**受击会打断** |
| 交互 / 推进对话 | `E`（对话时 `E` / `空格` / `Enter`） | NPC、拾取、线索、床铺、木桩 |
| 任务 / 背包 | `Tab` / `I` | 任务日志 / 简背包 |
| 暂停 | `Esc` | 暂停页：`Esc` 继续、`Q` 回标题、`Enter` 退出 |
| 标题页 | `Enter` 新游戏 / `C` 继续（有存档）/ `Esc` 退出 | 检查点自动存档 |

资源条：气血 100 / 精力 100 / 内力 60（精力脱战 0.55s 后 24/s 回复，内力 2.5/s）。

---

## 四、章节流程（状态机）

```
Title → Prologue → VillageDay → ForestInvestigated → RaidReady → RaidActive → BossDefeated → ChapterEnd
```

| 状态 | 触发 | 内容 |
|---|---|---|
| `Prologue` 雨夜醒来 | 标题 `Enter` | 破庙起床 → 拾断水剑 → 走出破庙 |
| `VillageDay` 入村 | 走出破庙 | 遇阿禾 → 见柳伯接 `main_1`；可找老铁试剑（木桩×3）/ 药婆采药 `side_herb` / 老铁矿石 `side_ore` |
| `ForestInvestigated` | 完成 `main_1` 四项后向柳伯汇报 | 柳伯讲述夜袭 → 接 `main_2`（去客栈休息） |
| `RaidReady` | 客栈床铺休息 | 入夜 + `night_attack` 演出 → `RaidActive` |
| `RaidActive` | `night_attack` 结束 | 村口 2 喽啰 → 清完进广场 → `boss_before` → 独眼豹 |
| `BossDefeated` | 击败独眼豹 | `boss_after` 战后演出 |
| `ChapterEnd` | 与柳伯告别（`liubo_scroll` → `chapter_end`） | 获赠梧桐剑谱 → 结算画面（`Enter` 回标题） |

固定三阶段光照：序章冷蓝雨夜 / 调查阶段雨后白昼 / 夜袭冷月+火把（`ApplyLightingForState`）。

### 任务

| ID | 主线/支线 | 目标 |
|---|---|---|
| `main_1` 村中异事 | 主线 | reach `forest_entry` → kill `shanzei_zhencha`×1 → kill `shanzei_louluo`×2 → interact `clue_cargo` |
| `main_2` 夜袭·梧桐村 | 主线 | interact `inn_bed` → kill `shanzei_louluo`×2 → kill `shanzei_toumu`×1 → talk `liubo` |
| `side_herb` 药庐的委托 | 支线 | collect `zhixuecao`×3（先采后接也会在接取时同步背包） |
| `side_ore` 铁匠的矿石 | 支线 | collect `tiekuangshi`×2（路障货物旁捡） |

**不依赖支线也能通关**；主线完成才发奖，`CompleteQuest` 有一次性保护；重复对话不重复发奖。

---

## 五、工程结构

```
CangHai3D/
  CangHai3D.uproject
  Source/
    CangHai3D.Target.cs / CangHai3DEditor.Target.cs
    CangHai3D/
      CangHaiTypes.h              共享枚举/结构（EChapterState 等）
      Character/  CangHaiCharacter.*        玩家：移动/镜头/锁定/受击结算
                  CangHaiPlayerController.* 输入分发（标题/游玩/暂停/日志/背包）
      Combat/     CangHaiAttributeComponent.*  气血/精力/内力
                  CangHaiCombatComponent.*    轻击连段/重击/格挡/闪步/流云斩/用药 + 武器扫掠命中
      AI/         CangHaiEnemy.*             敌人状态机 + 独眼豹三套招式
                  CangHaiAIController.*      AI 控制器占位
      Interaction/CangHaiInteractionComponent.* + CangHaiInteractableActor.*
      Quest/      CangHaiQuestSubsystem.*    接取/目标计数/一次性发奖/序列化
      Dialogue/   CangHaiDialogueSubsystem.* 文本节点推进 + next 链 + 动作命令
      Inventory/  CangHaiInventoryComponent.*
      Save/       CangHaiSaveGame.*
      World/      VillageEventDirector.*      章节状态机/遭遇/交互/检查点/光照
                  CangHaiGraybox.*           程序化灰盒世界
                  CangHaiGameMode.*          启动自建游戏
                  CangHaiWorldLayout.h       布局常量（导演与建模器共用）
      UI/         CangHaiHUD.*               标题/HUD/对话/任务/背包/暂停/结局
      Data/       CangHaiDataSubsystem.*     JSON 数据加载
  Config/  DefaultEngine.ini / DefaultGame.ini / DefaultInput.ini
  Content/
    CangHai/Data/  items / enemies / quests / dialogues / ui_texts (.json)
    Fonts/         simhei.ttf / simkai.ttf
  Docs/    Design/（GPT 原方案）/ Acceptance/（验收）
  ArtSource/Blender/（下一阶段美术管线占位，见 README）
  scripts/ build.ps1 / run_game.ps1 / acceptance.ps1
```

**规则在 C++，数据在 JSON**：C++ 源码只出现 id / 英文 key；所有中文文案在 `Content/CangHai/Data/*.json`（避免 MSVC 源码编码问题，也便于改词）。
动作命令（对话 `actions`）：`accept_quest:` / `complete_quest:` / `report:kind:target:count` / `set_flag:` / `give_item:id:count` / `transition:<State>` / `spawn_boss` / `toast:<key>`。

---

## 六、灰盒范围说明（当前阶段的取舍）

按方案「完整章节灰盒（M1~M2）」目标实现：**玩法规则、关卡动线、任务闭环、首领战、存档检查点全部可跑**。

- 视觉是 BasicShapes 方块 / 圆柱占位（角色 = 胶囊 + 方块身体 + 方块剑，颜色区分敌我 / 首领更大更红）；**没有骨骼动画**，招式表现靠武器旋转 + 命中飘字 + 受击闪白。
- 无音效、无 UMG 美术、无正式美术资产（`ArtSource/Blender` 为空占位）。
- 地形为平面 + 边界墙，道路/广场/水岸用色块区分；没有高差、坡道与坡道可达性验证。
- 非目标（方案 §2 明确不做）：开放世界、联机、骑马、轻功、同伴战斗、随机装备、完整昼夜天气。
- 检查点：`VillageDay` 入口 / 汇报后 / 夜袭开始 / 击败首领后 / 章节结束；死亡回最近检查点，**恢复检查点时的药品数量**，重置未完成遭遇；首领战失败同样回检查点重试。
- 存档槽：`CangHai3D_Slot0`（`UGameplayStatics::SaveGameToSlot`），仅支持「继续游戏」读回检查点状态。

---

## 七、验收

见 `Docs/Acceptance/acceptance.md`。快速自检：`scripts\acceptance.ps1`。
