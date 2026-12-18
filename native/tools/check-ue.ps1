# Explicit local engine path. Run in PowerShell 7. No deployment.
param([string]$EngineRoot=$env:UE_ROOT,[switch]$Package)
$ErrorActionPreference='Stop'
if(!$EngineRoot){throw 'UE_ROOT missing. UE build, automation and cook not run.'}
$engine=Join-Path (Resolve-Path $EngineRoot) 'Engine'
$build=Join-Path $engine 'Build/BatchFiles/Build.bat'
$editor=Join-Path $engine 'Binaries/Win64/UnrealEditor-Cmd.exe'
$uat=Join-Path $engine 'Build/BatchFiles/RunUAT.bat'
$project=(Resolve-Path "$PSScriptRoot/../../unreal/TAWSandbox.uproject").Path
$version=Get-Content (Join-Path $engine 'Build/Build.version') -Raw|ConvertFrom-Json
if($version.MajorVersion -ne 5){throw 'Requires UE5'}
foreach($tool in $build,$editor,$uat){if(!(Test-Path -LiteralPath $tool -PathType Leaf)){throw "Missing $tool"}}
$run=Join-Path (Split-Path $project) ('Saved/Verification/'+[guid]::NewGuid().ToString('N'))
New-Item -Type Directory -Path $run | Out-Null
& $build TAWSandboxEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReload
if($LASTEXITCODE){throw 'Editor compilation failed'}
& $editor $project -unattended -nop4 -nosplash -nullrhi -nosound -NoAnalytics -NoCrashDialog -language=en '-ExecCmds=Automation RunTests TAW.Simulation' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$run"
if($LASTEXITCODE){throw 'UE automation process failed'}
$report=Get-Content (Join-Path $run 'index.json') -Raw|ConvertFrom-Json
$passed=@($report.tests | Where-Object {$_.state -eq 'Success'})
if('TAW.Simulation.Core' -notin $passed.fullTestPath -or 'TAW.Simulation.ResetBindings' -notin $passed.fullTestPath -or $report.failed -ne 0){throw 'Automation test missing or failed'}
if($Package){
 $stage=Join-Path $run 'archive'
 & $uat BuildCookRun "-project=$project" -nop4 -unattended -NoAnalytics -platform=Win64 -clientconfig=Development -build -cook -map=/Engine/Maps/Entry -stage -pak -archive "-archivedirectory=$stage" -utf8output
 if($LASTEXITCODE){throw 'UAT failed'}
 if(!(Get-ChildItem -LiteralPath $stage -Recurse -Filter TAWSandbox.exe)){throw 'No game executable'}
 if(!(Get-ChildItem -LiteralPath $stage -Recurse -Filter *.pak)){throw 'No cooked pak'}
 Write-Output "Local package at $stage. Binary, asset, notice and runtime review pending."
}