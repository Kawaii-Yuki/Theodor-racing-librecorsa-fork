$ErrorActionPreference='Stop'
node --permission --allow-fs-read=. native/tools/audit.mjs > ../build/inventory.json
if($LASTEXITCODE){throw 'inventory'}
$files=(Get-Content ../build/inventory.json -Raw|ConvertFrom-Json).files.file
$dir='../build/check-'+[Guid]::NewGuid().ToString('N')
$zip=[IO.Compression.ZipFile]::Open($ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath("$dir.zip"),'Create')
try {foreach($file in $files){[IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,(Resolve-Path $file).Path,$file)|Out-Null}} finally {$zip.Dispose()}
Expand-Archive -LiteralPath "$dir.zip" -DestinationPath $dir
node --permission --allow-fs-read=. --allow-fs-read=$dir native/tools/audit.mjs $dir > ../build/archive.json
if($LASTEXITCODE -or (Compare-Object (Get-Content ../build/inventory.json) (Get-Content ../build/archive.json))){throw 'archive mismatch'}
Write-Output "$dir.zip checked $($files.Count)"
