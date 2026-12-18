# PowerShell 7. Run from checkout root with CMake, Ninja, clang++ and Node 24 on PATH.
param([string]$BuildRoot='../matrix')
$ErrorActionPreference='Stop'
$failed=@()
$fixtures=$null
foreach ($variant in 'Release','Debug') {
    foreach ($profile in 'original','refined') {
        $dir=Join-Path $BuildRoot "$variant-$profile"
        $refine=if ($profile -eq 'refined') {'ON'} else {'OFF'}
        $flags='-Wall -Wextra -Wpedantic'
        if ($variant -eq 'Debug') {$flags+=' -ffp-contract=off -fno-fast-math'}
        cmake -S native -B $dir -G Ninja -DCMAKE_CXX_COMPILER=clang++ "-DCMAKE_BUILD_TYPE=$variant" "-DCMAKE_CXX_FLAGS=$flags" "-DTAW_REFINED=$refine"
        if ($LASTEXITCODE) {throw "configure $dir"}
        if (!$fixtures) {
            & ./native/tests/fixtures.ps1 $dir
            $fixtures=$dir
        } else {
            foreach ($name in 'reference.csv','parts.txt','full.csv','finite.csv','res16.csv','steer.txt','feedback.txt'){
                Copy-Item -LiteralPath (Join-Path $fixtures $name) -Destination (Join-Path $dir $name)
            }
        }
        cmake --build $dir -j 4
        if ($LASTEXITCODE) {throw "build $dir"}
        & "$dir/stability.exe" | Tee-Object "$dir/stability.log"
        if ($LASTEXITCODE) {$failed+="stability $dir"}
        if ($profile -eq 'original'){
            & "$dir/feedback.exe" "$dir/feedback.txt" "$dir/comparison.csv" > "$dir/branches.log"
            if ($LASTEXITCODE) {$failed+="feedback $dir"}
        }
        ctest --test-dir $dir -V --no-tests=error > "$dir/tests.log"
        if ($LASTEXITCODE) {$failed+="ctest $dir"}
        Write-Output "$variant $profile"
        Get-Content "$dir/tests.log" | Select-String 'tests passed|4: max p|\*\*\*Failed'
    }
}
if ($failed.Count) {throw "Outstanding failures: $($failed -join ', ')"}
