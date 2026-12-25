# Larus Build & Automatic VST3 Installer
# Derler ve Larus.vst3 paketini otomatik olarak C:\Program Files\Common Files\VST3 klasorune kopyalar.

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $MyInvocation.MyCommand.Path

if (-not (Test-Path "$Root\build\CMakeCache.txt")) {
    cmake -S $Root -B "$Root\build" -G "Visual Studio 16 2019" -A x64 `
        -DCMAKE_GENERATOR_INSTANCE="C:/Program Files (x86)/Microsoft Visual Studio/2019/BuildTools,version=16.11.0.0"
}

$env:CL = "/MP"
cmake --build "$Root\build" --config Release --target Larus_VST3 Larus_VST Larus_Standalone -- /m:1 /v:minimal

$SrcVst3 = "$Root\dist\VST3\Larus.vst3"
$SysVst3 = "C:\Program Files\Common Files\VST3\Larus.vst3"

$isAdmin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole(
    [Security.Principal.WindowsBuiltInRole]::Administrator
)

if ($isAdmin) {
    if (Test-Path $SysVst3) { Remove-Item -Recurse -Force $SysVst3 }
    Copy-Item -Recurse -Force $SrcVst3 $SysVst3
    Write-Host "Larus.vst3 basariyla kopyalandi -> $SysVst3" -ForegroundColor Green
} else {
    Write-Host "C:\Program Files\Common Files\VST3 icin yonetici izni isteniyor..." -ForegroundColor Cyan
    $cmd = "if (Test-Path '$SysVst3') { Remove-Item -Recurse -Force '$SysVst3' }; Copy-Item -Recurse -Force '$SrcVst3' '$SysVst3'"
    Start-Process powershell -Verb RunAs -Wait -ArgumentList "-NoProfile", "-Command", $cmd
    if (Test-Path $SysVst3) {
        Write-Host "Larus.vst3 basariyla kopyalandi -> $SysVst3" -ForegroundColor Green
    }
}
