# PowerShell 7, from repository root, after CMake configure
param([string]$BuildDir = '../build')
$ErrorActionPreference = 'Stop'
function Write-TrialFixture($ScriptPath,$Mode,$FileName,$Count) {
    $rows = @(node --permission --allow-fs-read=. --allow-fs-read=../package/build/three.core.js $ScriptPath $Mode)
    if ($LASTEXITCODE -ne 0 -or $rows.Count -ne $Count) { throw "Fixture failed $FileName" }
    Set-Content -LiteralPath (Join-Path $BuildDir $FileName) -Value $rows -Encoding utf8NoBOM
}
Write-TrialFixture native/tests/reference.mjs --csv reference.csv 500
Write-TrialFixture native/tests/full.mjs --components parts.txt 55
Write-TrialFixture native/tests/full.mjs --csv full.csv 1000
Write-TrialFixture native/tests/full.mjs --trace steer.txt 8000
Write-TrialFixture native/tests/full.mjs --finite-shape finite.csv 1000
Write-TrialFixture native/tests/full.mjs --settle settle.txt 10400
Write-TrialFixture native/tests/full.mjs --isolated isolated.txt 8000
Write-TrialFixture native/tests/full.mjs --feedback feedback.txt 5200
Write-TrialFixture native/tests/full.mjs --resolution=16 res16.csv 1000
