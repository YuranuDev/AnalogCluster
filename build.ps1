<#
.SYNOPSIS
    AnalogCluster ビルドスクリプト (Windows)。CMake + Ninja でビルドし、並列ジョブ数は nproc。

.DESCRIPTION
    nproc が PATH にあればその値を、なければ同じ値 (論理プロセッサ数) を .NET から取得する。
    コンパイラは Qt の場所から判断する:
      ...\msvc2022_64 → Visual Studio の開発者環境 (vcvars64) を自動で読み込む
      ...\mingw_64    → Qt 付属の MinGW を PATH に追加する
    Qt 付属の Ninja (C:\Qt\Tools\Ninja) も、PATH に無ければ自動で使う。

.EXAMPLE
    .\build.ps1 -Qt C:\Qt\6.8.0\msvc2022_64
    .\build.ps1 -Debug -Clean
    .\build.ps1 -Run -AppArgs '--source','net'
    .\build.ps1 -Deploy           # windeployqt で実行に必要な Qt DLL をコピー
#>
[CmdletBinding()]
param(
    [string]$Qt = $env:QT_DIR,
    [switch]$Debug,
    [switch]$RelWithDebInfo,
    [switch]$Clean,
    [switch]$Run,
    [switch]$Deploy,
    [string[]]$AppArgs = @()
)

$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot

function Fail([string]$msg) { Write-Host "エラー: $msg" -ForegroundColor Red; exit 1 }
function Step([string]$msg) { Write-Host "==> $msg" -ForegroundColor Cyan }
function Has([string]$cmd) { [bool](Get-Command $cmd -ErrorAction SilentlyContinue) }

$buildType = if ($Debug) { 'Debug' } elseif ($RelWithDebInfo) { 'RelWithDebInfo' } else { 'Release' }
$buildDir = Join-Path 'build' $buildType.ToLower()

# ---- Qt の場所 ----
if (-not $Qt) {
    # C:\Qt\6.x.y\<kit> のうち最も新しいものを探す
    $candidates = Get-ChildItem 'C:\Qt' -Directory -ErrorAction SilentlyContinue |
        Where-Object { $_.Name -match '^6\.\d+(\.\d+)?$' } |
        Sort-Object { [version]$_.Name } -Descending |
        ForEach-Object { Get-ChildItem $_.FullName -Directory | Where-Object { $_.Name -match '^(msvc\d+_64|mingw_64|llvm-mingw_64)$' } }
    if ($candidates) { $Qt = $candidates[0].FullName }
}
if (-not $Qt -or -not (Test-Path (Join-Path $Qt 'lib\cmake\Qt6'))) {
    Fail "Qt 6 が見つかりません。-Qt C:\Qt\6.x.y\msvc2022_64 のように指定するか、環境変数 QT_DIR を設定してください。"
}
$qtRoot = Split-Path (Split-Path $Qt -Parent) -Parent   # 例: C:\Qt
$kit = Split-Path $Qt -Leaf

# ---- Ninja ----
if (-not (Has 'ninja')) {
    $qtNinja = Join-Path $qtRoot 'Tools\Ninja'
    if (Test-Path (Join-Path $qtNinja 'ninja.exe')) { $env:PATH = "$qtNinja;$env:PATH" }
    else { Fail "ninja が見つかりません。Qt Maintenance Tool で Ninja を入れるか、winget install Ninja-build.Ninja" }
}
if (-not (Has 'cmake')) {
    $qtCmake = Join-Path $qtRoot 'Tools\CMake_64\bin'
    if (Test-Path (Join-Path $qtCmake 'cmake.exe')) { $env:PATH = "$qtCmake;$env:PATH" }
    else { Fail "cmake が見つかりません。" }
}

# ---- コンパイラ環境 ----
if ($kit -like 'msvc*') {
    if (-not (Has 'cl')) {
        $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
        if (-not (Test-Path $vswhere)) { Fail "Visual Studio (C++ ワークロード) が見つかりません。" }
        $vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if (-not $vsPath) { Fail "Visual Studio の C++ ツールが見つかりません。" }
        $vcvars = Join-Path $vsPath 'VC\Auxiliary\Build\vcvars64.bat'
        Step "Visual Studio 環境を読み込み: $vcvars"
        # vcvars64.bat を実行した後の環境変数を取り込む
        cmd /c "`"$vcvars`" >nul 2>&1 && set" | ForEach-Object {
            if ($_ -match '^([^=]+)=(.*)$') { Set-Item -Path "Env:$($matches[1])" -Value $matches[2] }
        }
        if (-not (Has 'cl')) { Fail "vcvars64.bat の読み込みに失敗しました。" }
    }
} elseif ($kit -like '*mingw*') {
    if (-not (Has 'g++')) {
        $mingw = Get-ChildItem (Join-Path $qtRoot 'Tools') -Directory -ErrorAction SilentlyContinue |
            Where-Object { $_.Name -match 'mingw.*_64' } | Sort-Object Name -Descending | Select-Object -First 1
        if (-not $mingw) { Fail "MinGW が見つかりません (C:\Qt\Tools\mingw*_64)。" }
        $env:PATH = "$(Join-Path $mingw.FullName 'bin');$env:PATH"
    }
}
$env:PATH = "$(Join-Path $Qt 'bin');$env:PATH"

# ---- ジョブ数 = nproc ----
$jobs = $null
if (Has 'nproc') { $jobs = [int](& nproc) }
if (-not $jobs) { $jobs = [Environment]::ProcessorCount }

# ---- 構成 ----
if ($Clean -and (Test-Path $buildDir)) {
    Step "$buildDir を削除"
    Remove-Item -Recurse -Force $buildDir
}
$cache = Join-Path $buildDir 'CMakeCache.txt'
if ((Test-Path $cache) -and -not (Select-String -Path $cache -Pattern '^CMAKE_GENERATOR:INTERNAL=Ninja$' -Quiet)) {
    Step "既存のビルドディレクトリが Ninja 以外で構成されているため作り直します"
    Remove-Item -Recurse -Force $buildDir
}

Step "構成: $buildType  (Qt: $Qt, ninja, jobs=$jobs)"
& cmake -S . -B $buildDir -G Ninja "-DCMAKE_BUILD_TYPE=$buildType" "-DCMAKE_PREFIX_PATH=$Qt" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
if ($LASTEXITCODE -ne 0) { Fail "CMake の構成に失敗しました。" }

Step "ビルド"
& cmake --build $buildDir --parallel $jobs
if ($LASTEXITCODE -ne 0) { Fail "ビルドに失敗しました。" }

$exe = Join-Path $buildDir 'analog-cluster.exe'

if ($Deploy) {
    Step "windeployqt"
    $mode = if ($buildType -eq 'Debug') { '--debug' } else { '--release' }
    & (Join-Path $Qt 'bin\windeployqt.exe') $mode --qmldir qml $exe
    if ($LASTEXITCODE -ne 0) { Fail "windeployqt に失敗しました。" }
}

Step "完了: $exe"

if ($Run) {
    & $exe @AppArgs
}
