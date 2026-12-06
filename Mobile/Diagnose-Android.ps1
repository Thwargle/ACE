#requires -Version 7.0
param(
    [Parameter(Mandatory)][string]$Serial,
    [string]$AdbPath = (Join-Path $PSScriptRoot '../Quest/AndroidSDK/platform-tools/adb.exe'),
    [string]$OutputDirectory = (Join-Path $PSScriptRoot 'Logs/Install'),
    [switch]$TryOpenGL
)
$ErrorActionPreference = 'Stop'
$package = 'com.acecommunity.acunreal.mobile'
if ($Serial -notmatch '^[A-Za-z0-9._:-]+$') { throw 'Invalid ADB serial.' }
function Read-Device([string[]]$Arguments) {
    $lines = & $AdbPath -s $Serial shell @Arguments 2>&1
    if ($LASTEXITCODE -ne 0) { throw "ADB command failed: $lines" }
    $lines
}
$report = @(
    foreach ($property in @('ro.product.manufacturer','ro.product.model','ro.build.version.release',
            'ro.build.version.sdk','ro.soc.model','ro.product.cpu.abilist','ro.opengles.version')) {
        "$property=$(Read-Device @('getprop',$property))"
    }
    "page_size=$(Read-Device @('getconf','PAGE_SIZE'))"
    Read-Device @('dumpsys','SurfaceFlinger') | Select-String '^\s*GLES:' | Select-Object -First 1 | ForEach-Object Line
    Read-Device @('pm','list','features') | Select-String 'vulkan|reqGlEsVersion' | ForEach-Object Line
    Read-Device @('dumpsys','package',$package) | Select-String 'versionName=|versionCode=' | ForEach-Object Line
    if ([int](Read-Device @('getprop','ro.build.version.sdk')) -ge 30) {
        Read-Device @('dumpsys','activity','exit-info',$package) |
            Select-String 'ApplicationExitInfo|reason=|timestamp=|status=' | Select-Object -First 16 | ForEach-Object Line
    }
    $installed = Read-Device @('pm','list','packages','-U',$package)
    if (($installed -join ' ') -match "package:$([regex]::Escape($package))\s+uid:(\d+)") {
        $appUid = $Matches[1]
        Read-Device @('logcat','-b','main','-b','crash','-d',"--uid=$appUid",'-t','3000') |
            Select-String 'FATAL EXCEPTION|Fatal signal|stack corruption detected|UnsatisfiedLinkError|dlopen failed|LogRHI:|LogVulkanRHI:|OpenGL ES|Fatal error:|OutOfMemoryError' |
            Select-Object -Last 80 | ForEach-Object Line
    }
)
New-Item -ItemType Directory -Force -Path $OutputDirectory | Out-Null
$path = Join-Path $OutputDirectory ('Phone-Startup-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff') + '.txt')
$report | Set-Content -LiteralPath $path -Encoding utf8
Write-Output $path
if ($TryOpenGL) {
    # Keep the original failure report before force-stopping the app. The
    # launcher shortcut runs the same one-time OpenGL path on the device.
    Read-Device @('am','start','-S','-W','-n',"$package/com.epicgames.unreal.GameActivity",
        '-a',"$package.OPENGL") | Out-Host
    Start-Sleep -Seconds 15
    & $PSCommandPath -Serial $Serial -AdbPath $AdbPath -OutputDirectory $OutputDirectory
}
