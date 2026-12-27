# Builds the portable Windows version: build/windows-vs2022/portable/K-MIDI-<version>-portable.zip
#
# Needs everything listed under Building in README.md.
#
# It configures, builds Release, runs the tests, puts the program and its DLLs in a K-MIDI-<version> folder and zips
# that folder. K-MIDI keeps no settings and writes nothing to the registry, so it runs from wherever it's unzipped
# (a USB drive, for example).

$ErrorActionPreference = 'Stop'
$root  = Split-Path -Parent $PSScriptRoot
$build = Join-Path $root 'build\windows-vs2022'
$out   = Join-Path $build 'portable'

function Invoke-Step([string]$what, [scriptblock]$command) {
    Write-Host "== $what"
    & $command
    if ($LASTEXITCODE -ne 0) { throw "$what failed (exit code $LASTEXITCODE)" }
}

$found = Select-String -Path (Join-Path $root 'CMakeLists.txt') -Pattern '^project\(KMidi VERSION ([0-9.]+)'
if (-not $found) { throw "Couldn't find the version in CMakeLists.txt" }
$version = $found.Matches[0].Groups[1].Value
$folder  = Join-Path $out "K-MIDI-$version"
$zip     = Join-Path $out "K-MIDI-$version-portable.zip"

Push-Location $root
try {
    Invoke-Step 'Configure' { cmake --preset windows-vs2022 }
    Invoke-Step 'Build'     { cmake --build --preset windows-release --parallel }
    Invoke-Step 'Test'      { ctest --test-dir $build -C Release --output-on-failure }

    if (Test-Path $out) { Remove-Item -Recurse -Force $out }
    Invoke-Step 'Collect the files' { cmake --install $build --config Release --prefix $folder }
    Write-Host '== Zip'
    Compress-Archive -Path $folder -DestinationPath $zip
}
finally {
    Pop-Location
}
Write-Host "Made $zip"
