# CangHai3D - 灰盒数据自检（不启动引擎）
#   .\scripts\acceptance.ps1
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$dataDir = Join-Path $root "Content\CangHai\Data"
$script:pass = 0
$script:fail = 0
function Ok($m) { Write-Host "  [OK]   $m" -ForegroundColor Green; $script:pass++ }
function Bad($m) { Write-Host "  [FAIL] $m" -ForegroundColor Red; $script:fail++ }

Write-Host "`n========== 1. 工程文件 ==========" -ForegroundColor Cyan
$required = @(
    "CangHai3D.uproject",
    "Source\CangHai3D\CangHai3D.Build.cs",
    "Source\CangHai3D\CangHai3D.cpp",
    "Source\CangHai3D\Character\CangHaiCharacter.cpp",
    "Source\CangHai3D\Character\CangHaiPlayerController.cpp",
    "Source\CangHai3D\Combat\CangHaiAttributeComponent.cpp",
    "Source\CangHai3D\Combat\CangHaiCombatComponent.cpp",
    "Source\CangHai3D\AI\CangHaiEnemy.cpp",
    "Source\CangHai3D\AI\CangHaiAIController.cpp",
    "Source\CangHai3D\Interaction\CangHaiInteractionComponent.cpp",
    "Source\CangHai3D\Interaction\CangHaiInteractableActor.cpp",
    "Source\CangHai3D\Quest\CangHaiQuestSubsystem.cpp",
    "Source\CangHai3D\Dialogue\CangHaiDialogueSubsystem.cpp",
    "Source\CangHai3D\Inventory\CangHaiInventoryComponent.cpp",
    "Source\CangHai3D\Save\CangHaiSaveGame.h",
    "Source\CangHai3D\World\VillageEventDirector.cpp",
    "Source\CangHai3D\World\CangHaiGraybox.cpp",
    "Source\CangHai3D\World\CangHaiGameMode.cpp",
    "Source\CangHai3D\UI\CangHaiHUD.cpp",
    "Source\CangHai3D\Data\CangHaiDataSubsystem.cpp",
    "Config\DefaultEngine.ini",
    "Config\DefaultGame.ini",
    "Config\DefaultInput.ini",
    "Content\Fonts\simhei.ttf"
)
foreach ($f in $required) {
    if (Test-Path (Join-Path $root $f)) { Ok $f } else { Bad "missing $f" }
}

Write-Host "`n========== 2. 数据表 ==========" -ForegroundColor Cyan
$items = Get-Content (Join-Path $dataDir "items.json") -Raw -Encoding UTF8 | ConvertFrom-Json
$enemies = Get-Content (Join-Path $dataDir "enemies.json") -Raw -Encoding UTF8 | ConvertFrom-Json
$quests = Get-Content (Join-Path $dataDir "quests.json") -Raw -Encoding UTF8 | ConvertFrom-Json
$dialogues = Get-Content (Join-Path $dataDir "dialogues.json") -Raw -Encoding UTF8 | ConvertFrom-Json
$ui = Get-Content (Join-Path $dataDir "ui_texts.json") -Raw -Encoding UTF8 | ConvertFrom-Json
Ok "items=$($items.Count) enemies=$($enemies.Count) quests=$($quests.Count) dialogues=$($dialogues.Count) ui=$(@($ui.PSObject.Properties).Count)"

$itemIds = @{}; foreach ($x in $items) { $itemIds[$x.id] = $true }
$enemyIds = @{}; foreach ($x in $enemies) { $enemyIds[$x.id] = $true }
$questIds = @{}; foreach ($x in $quests) { $questIds[$x.id] = $true }
$dlgIds = @{}; foreach ($x in $dialogues) { $dlgIds[$x.id] = $true }

# 重复 id
foreach ($pair in @(@("items", $items), @("enemies", $enemies), @("quests", $quests), @("dialogues", $dialogues))) {
    $seen = @{}; $dup = 0
    foreach ($x in $pair[1]) { if ($seen[$x.id]) { $dup++ }; $seen[$x.id] = $true }
    if ($dup -eq 0) { Ok "$($pair[0]) ids unique" } else { Bad "$($pair[0]) duplicate ids: $dup" }
}

Write-Host "`n========== 3. 引用闭环 ==========" -ForegroundColor Cyan
# 任务目标
foreach ($q in $quests) {
    foreach ($o in $q.objectives) {
        $t = $o.target
        switch ($o.kind) {
            "kill"    { if ($enemyIds[$t]) { Ok "$($q.id): kill $t" } else { Bad "$($q.id): kill target '$t' not in enemies.json" } }
            "collect" { if ($itemIds[$t])  { Ok "$($q.id): collect $t" } else { Bad "$($q.id): collect target '$t' not in items.json" } }
            default   { if ($t) { Ok "$($q.id): $($o.kind) $t" } else { Bad "$($q.id): objective missing target" } }
        }
    }
}
# 对话 next 链
$nextErr = 0
foreach ($d in $dialogues) {
    if ($d.next -and -not $dlgIds[$d.next]) { Bad "$($d.id): next '$($d.next)' not found"; $nextErr++ }
    foreach ($a in $d.actions) {
        $p = $a -split ":"
        switch ($p[0]) {
            "accept_quest"   { if (-not $questIds[$p[1]]) { Bad "$($d.id): accept_quest '$($p[1])' unknown"; $nextErr++ } }
            "complete_quest" { if (-not $questIds[$p[1]]) { Bad "$($d.id): complete_quest '$($p[1])' unknown"; $nextErr++ } }
            "give_item"      { if (-not $itemIds[$p[1]]) { Bad "$($d.id): give_item '$($p[1])' unknown"; $nextErr++ } }
            "transition"     { if ($p[1] -notmatch '^(Prologue|VillageDay|ForestInvestigated|RaidReady|RaidActive|BossDefeated|ChapterEnd)$') { Bad "$($d.id): bad transition '$($p[1])'"; $nextErr++ } }
            "spawn_boss"     { Ok "$($d.id): spawn_boss" }
            "report"         { if ($p[1] -eq 'kill' -and -not $enemyIds[$p[2]]) { Bad "$($d.id): report kill '$($p[2])' unknown"; $nextErr++ } }
            default          { }
        }
    }
}
if ($nextErr -eq 0) { Ok "dialogue next/actions references resolve" }

Write-Host "`n========== 4. 关键 UI 文案 ==========" -ForegroundColor Cyan
$needKeys = @("title.name","title.start","title.continue","title.no_save","hud.hp","hud.stamina","hud.mp","hud.advance",
    "pause.title","questlog.title","inventory.title","ending.title","msg.died","msg.no_stamina","msg.no_mp",
    "prompt.sword","prompt.temple_exit","prompt.talk_liubo","prompt.inn_bed","toast.village_day","toast.quest_done")
$missingKeys = @()
foreach ($k in $needKeys) { if (-not $ui.$k) { $missingKeys += $k } }
if ($missingKeys.Count -eq 0) { Ok "required ui keys present ($($needKeys.Count))" } else { Bad "missing ui keys: $($missingKeys -join ', ')" }

Write-Host "`n========== 5. 源码卫生 ==========" -ForegroundColor Cyan
$srcFiles = Get-ChildItem (Join-Path $root "Source") -Recurse -File -Include *.h,*.cpp
$nonAscii = @()
foreach ($f in $srcFiles) {
    $txt = [System.IO.File]::ReadAllText($f.FullName, [System.Text.Encoding]::UTF8)
    if ($txt -match '[^\x00-\x7F]') { $nonAscii += $f.Name }
}
if ($nonAscii.Count -eq 0) { Ok "C++ sources are ASCII-only (中文文案在 JSON)" } else { Bad "non-ASCII found in: $($nonAscii -join ', ')" }

Write-Host "`n============================================"
if ($script:fail -eq 0) { Write-Host "  ACCEPTANCE PASSED (checks: $($script:pass))" -ForegroundColor Green; exit 0 }
else { Write-Host "  ACCEPTANCE FAILED (fail: $($script:fail), pass: $($script:pass))" -ForegroundColor Red; exit 1 }
