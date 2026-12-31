# CangHai3D - 编译 Editor 目标
#   .\scripts\build.ps1                 # 默认 UE 路径 D:\UE5\UE_5.9
#   .\scripts\build.ps1 -UE "D:\UE5\UE_5.9" -Config Development
param(
    [string]$UE = "D:\UE5\UE_5.9",
    [string]$Config = "Development"
)
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$uproject = Join-Path $root "CangHai3D.uproject"
$buildBat = Join-Path $UE "Engine\Build\BatchFiles\Build.bat"
if (-not (Test-Path $buildBat)) { throw "找不到 Build.bat: $buildBat" }
if (-not (Test-Path $uproject)) { throw "找不到工程: $uproject" }

Write-Host "==> Building CangHai3DEditor Win64 $Config ..." -ForegroundColor Cyan
& $buildBat CangHai3DEditor Win64 $Config "-Project=$uproject" -WaitMutex -FromMsBuild
if ($LASTEXITCODE -ne 0) { throw "编译失败 (exit $LASTEXITCODE)" }
Write-Host "==> Build OK" -ForegroundColor Green
