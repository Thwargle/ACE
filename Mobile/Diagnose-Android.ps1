#requires -Version 5.1
param(
    [Parameter(Mandatory)][string]$Serial,
    [string]$AdbPath = (Join-Path $PSScriptRoot '../Quest/AndroidSDK/platform-tools/adb.exe'),
    [string]$OutputDirectory = (Join-Path $PSScriptRoot 'Logs/Install'),
    [switch]$TryOpenGL
)
# The standalone player tool embeds the same PowerShell collector.
$source = [IO.File]::ReadAllText((Join-Path $PSScriptRoot 'Collect-Android-Logs.cmd'))
$body = ($source -split '(?m)^# POWERSHELL\r?$',2)[1]
& ([scriptblock]::Create($body)) -Serial $Serial -AdbPath $AdbPath -OutputDirectory $OutputDirectory -TryOpenGL:$TryOpenGL
