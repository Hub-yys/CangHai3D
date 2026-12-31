# CangHai3D - 以 -game 方式启动灰盒（编辑器二进制，无需打包）
#   .\scripts\run_game.ps1
#   .\scripts\run_game.ps1 -ResX 1600 -ResY 900
param(
    [string]$UE = "D:\UE5\UE_5.9",
    [int]$ResX = 1280,
    [int]$ResY = 720,
    [switch]$LogWindow
)
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$uproject = Join-Path $root "CangHai3D.uproject"
$editor = Join-Path $UE "Engine\Binaries\Win64\UnrealEditor.exe"
if (-not (Test-Path $editor)) { throw "找不到 UnrealEditor.exe: $editor" }

$args = @($uproject, "-game", "-windowed", "-ResX=$ResX", "-ResY=$ResY")
if ($LogWindow) { $args += "-log" } else { $args += "-log" }

Write-Host "==> Launch: $editor $($args -join ' ')" -ForegroundColor Cyan
& $editor @args
