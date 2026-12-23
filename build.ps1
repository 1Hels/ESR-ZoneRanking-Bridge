param(
    [switch]$SkipTests
)
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$buildDir = Join-Path $root 'build'
$outDir = Join-Path $buildDir 'out'
$objDir = Join-Path $buildDir 'obj'
if (Test-Path $buildDir) { Remove-Item -Recurse -Force $buildDir }
New-Item -ItemType Directory -Force -Path $outDir, $objDir | Out-Null

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vcvars = $null
if (Test-Path $vswhere) {
    $inst = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath 2>$null
    if ($inst) {
        $candidate = Join-Path $inst 'VC\Auxiliary\Build\vcvars64.bat'
        if (Test-Path $candidate) { $vcvars = $candidate }
    }
}
if (-not $vcvars) {
    $fallbacks = @(
        (Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat'),
        (Join-Path ${env:ProgramFiles} 'Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat'),
        (Join-Path ${env:ProgramFiles} 'Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat')
    )
    foreach ($f in $fallbacks) { if (Test-Path $f) { $vcvars = $f; break } }
}
if (-not $vcvars) { throw 'Visual Studio x64 build tools (vcvars64.bat) not found' }
Write-Host "Using $vcvars"

$common = '/nologo /c /O2 /MT /std:c++17 /utf-8 /DUNICODE /D_UNICODE /EHsc /W4'
$script = @"
@echo off
call "$vcvars" >nul
if errorlevel 1 exit /b 1
cl $common /Fo:build\obj\esr_state.obj src\esr_state.cpp
if errorlevel 1 exit /b 1
cl $common /Fo:build\obj\bridge_core.obj src\bridge_core.cpp
if errorlevel 1 exit /b 1
cl $common /Fo:build\obj\asi_entry.obj src\asi_entry.cpp
if errorlevel 1 exit /b 1
link /nologo /DLL /MACHINE:X64 /OUT:build\out\ESRZoneRankingBridgeCore.dll /IMPLIB:build\out\ESRZoneRankingBridgeCore.lib /SUBSYSTEM:WINDOWS build\obj\esr_state.obj build\obj\bridge_core.obj kernel32.lib
if errorlevel 1 exit /b 1
link /nologo /DLL /MACHINE:X64 /OUT:build\out\ESRZoneRankingBridge.asi /SUBSYSTEM:WINDOWS build\obj\asi_entry.obj build\out\ESRZoneRankingBridgeCore.lib kernel32.lib
if errorlevel 1 exit /b 1
cl /nologo /O2 /MT /std:c++17 /utf-8 /DUNICODE /D_UNICODE /EHsc /W4 /Fo:build\obj\bridge_tests.obj /Fe:build\out\bridge_tests.exe tests\bridge_tests.cpp build\obj\esr_state.obj
if errorlevel 1 exit /b 1
cl /nologo /O2 /MT /std:c++17 /utf-8 /DUNICODE /D_UNICODE /EHsc /W4 /Fo:build\obj\hook_tests.obj /Fe:build\out\hook_tests.exe tests\hook_tests.cpp build\obj\esr_state.obj
if errorlevel 1 exit /b 1
"@
$batchPath = Join-Path $buildDir 'compile.cmd'
Set-Content -Path $batchPath -Value $script -Encoding ASCII
Push-Location $root
try {
    & cmd.exe /d /c "`"$batchPath`""
    if ($LASTEXITCODE -ne 0) { throw "Compilation failed with exit code $LASTEXITCODE" }
    if (-not $SkipTests) {
        & (Join-Path $outDir 'bridge_tests.exe')
        if ($LASTEXITCODE -ne 0) { throw "State unit tests failed with exit code $LASTEXITCODE" }
        & (Join-Path $outDir 'hook_tests.exe')
        if ($LASTEXITCODE -ne 0) { throw "Hook unit tests failed with exit code $LASTEXITCODE" }
    }
} finally {
    Pop-Location
}

Get-ChildItem $outDir -File | Where-Object { $_.Extension -in '.dll', '.asi', '.exe' } | ForEach-Object {
    $hash = Get-FileHash -Algorithm SHA256 $_.FullName
    [PSCustomObject]@{ Name = $_.Name; Bytes = $_.Length; SHA256 = $hash.Hash.ToLower() }
} | Format-Table -AutoSize
