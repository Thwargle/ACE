# Build a separate, player-started Windows host from trusted upstream checkouts.
# No registration, elevated install, client modifications or web listener.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$SourceRoot,
    [Parameter(Mandatory)][string]$OutputDirectory,
    [string[]]$OptionalPlugins = @('RynthVision', 'RynthSort')
)

$ErrorActionPreference = 'Stop'
$core = Join-Path $SourceRoot 'RynthCore'
$suite = Join-Path $SourceRoot 'RynthSuite'
$cli = Join-Path $core 'src/RynthCore.Adapter.Cli/RynthCore.Adapter.Cli.csproj'
$plugins = @('RynthNav', 'RynthAi') + $OptionalPlugins | Select-Object -Unique
if (-not (Test-Path -LiteralPath $cli -PathType Leaf)) {
    throw "Missing $cli. Use the rynthhost branches of RynthCore and RynthSuite."
}
$projects = [ordered]@{}
foreach ($name in $plugins) {
    if ($name -cnotmatch '^Rynth[A-Za-z0-9]+$') { throw "Invalid Rynth plugin name." }
    $project = Join-Path $suite "Plugins/RynthCore.Plugin.$name/RynthCore.Plugin.$name.csproj"
    if (-not (Test-Path -LiteralPath $project -PathType Leaf)) { throw "Missing $project" }
    $projects[$name] = $project
}

$dest = [IO.Path]::GetFullPath($ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputDirectory))
$hostDir = Join-Path $dest 'rynth-host'
dotnet publish $cli -c Release -o $hostDir --nologo
if ($LASTEXITCODE -ne 0) { throw 'RynthHost publish failed.' }
$x64 = @('-p:PublishAot=false', '-p:NativeLib=', '-p:SelfContained=false', '-p:PlatformTarget=x64',
         '-p:RuntimeIdentifier=win-x64', '-p:Platforms=x64', '-p:GenerateRuntimeConfigurationFiles=false')
$command = '"%~dp0rynth-host\rynth-host.exe" --no-web'
foreach ($name in $projects.Keys) {
    $folder = "rynth-plugins\$name"
    dotnet publish $projects[$name] -c Release @x64 -o (Join-Path $dest $folder) --nologo
    if ($LASTEXITCODE -ne 0) { throw "$name publish failed." }
    $option = if ($name -in 'RynthNav', 'RynthAi') { '--plugin' } else { '--optional-plugin' }
    $command += ' {0} "%~dp0{1}\RynthCore.Plugin.{2}.dll"' -f $option, $folder, $name
}
Copy-Item -LiteralPath (Join-Path $core 'LICENSE') -Destination (Join-Path $hostDir 'RynthCore-LICENSE.txt')
Copy-Item -LiteralPath (Join-Path $suite 'LICENSE') -Destination (Join-Path $dest 'rynth-plugins\RynthSuite-LICENSE.txt')
$launcher = Join-Path $dest 'Start-RynthHost.cmd'
@('@echo off', 'setlocal DisableDelayedExpansion', 'cd /d "%~dp0rynth-host" || exit /b 1',
  $command, 'if errorlevel 1 pause') | Set-Content -LiteralPath $launcher -Encoding ascii
Write-Output "Ready. Start $launcher before signing in to AC:Unreal."
