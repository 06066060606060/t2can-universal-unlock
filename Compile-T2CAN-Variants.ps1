[CmdletBinding()]
param(
    [string]$ProjectPath = '',
    [string]$ArduinoCli = 'arduino-cli',
    [string]$Python = 'python',
    [string]$OutputRoot = '',
    [switch]$DryRun,
    [switch]$PrepareOnly
)

$ErrorActionPreference = 'Stop'
if ([string]::IsNullOrWhiteSpace($ProjectPath)) {
    if (@(Get-ChildItem -LiteralPath $PSScriptRoot -Filter '*.ino' -File).Count -eq 1) {
        $ProjectPath = $PSScriptRoot
    } else {
        $candidates = @(Get-ChildItem -LiteralPath $PSScriptRoot -Directory |
            Where-Object { $_.Name -like 'T2CAN*' -and
                @(Get-ChildItem -LiteralPath $_.FullName -Filter '*.ino' -File).Count -eq 1 })
        if ($candidates.Count -ne 1) {
            throw 'Specify -ProjectPath with the T2CAN project folder (one root .ino required).'
        }
        $ProjectPath = $candidates[0].FullName
    }
}
$sketch = (Resolve-Path -LiteralPath $ProjectPath).ProviderPath
$sketchFiles = @(Get-ChildItem -LiteralPath $sketch -Filter '*.ino' -File)
if ($sketchFiles.Count -ne 1) { throw 'Expected exactly one root .ino file.' }
$dashboardSources = @('dashboard_source.html', 'zh-CN/dashboard_source.zh-CN.html',
    'zh-TW/dashboard_source.zh-TW.html', 'tools/build_dashboard.py')
foreach ($required in $dashboardSources) {
    if (!(Test-Path -LiteralPath (Join-Path $sketch $required) -PathType Leaf)) {
        throw "Missing project file: $required"
    }
}
if ([string]::IsNullOrWhiteSpace($OutputRoot)) { $OutputRoot = Join-Path $sketch 'build_variants' }
$output = [System.IO.Path]::GetFullPath($OutputRoot).TrimEnd('\', '/')
$projectFull = [System.IO.Path]::GetFullPath($sketch).TrimEnd('\', '/')
$finalBuild = Join-Path $sketch 'Final-Build'
if ($projectFull -ieq $output -or $projectFull.StartsWith($output + '\', [System.StringComparison]::OrdinalIgnoreCase) -or
    $output -ieq $finalBuild -or $output.StartsWith($finalBuild + '\', [System.StringComparison]::OrdinalIgnoreCase)) {
    throw 'OutputRoot must not be the project, an ancestor of it, or Final-Build.'
}
$pythonExe = (Get-Command $Python -CommandType Application -ErrorAction Stop | Select-Object -First 1).Source
$cli = if (!$PrepareOnly) { (Get-Command $ArduinoCli -CommandType Application -ErrorAction Stop | Select-Object -First 1).Source } else { $ArduinoCli }
$sketchName = $sketchFiles[0].Name
$firmwareName = $sketchFiles[0].BaseName

# Exact menu settings from the ESP32S3 Dev Module screenshot. Unspecified
# options (CPU and flash mode) retain the installed board defaults.
# LilyGO T-2CAN MCN16R8 has 8 MB OPI PSRAM; do not build with PSRAM disabled.
$options = 'FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB,USBMode=hwcdc,CDCOnBoot=cdc,DFUOnBoot=default,MSCOnBoot=default,DebugLevel=none,EraseFlash=none,EventsCore=1,LoopCore=1,JTAGAdapter=default,UploadMode=default'
$fqbn = "esp32:esp32:esp32s3:$options"
$runRoot = Join-Path $output ((Get-Date -Format 'yyyyMMdd-HHmmss') + '-' + [guid]::NewGuid().ToString('N').Substring(0,8))

# Python receives paths as arguments, never as executable source substitutions.
# Stage one sketch and regenerate all three embedded dashboards there.
$prepareCode = @'
from pathlib import Path
import shutil, subprocess, sys
project, destination, output = map(lambda x: Path(x).resolve(), sys.argv[1:4])
sketches = list(project.glob('*.ino'))
if len(sketches) != 1:
    raise SystemExit('Expected exactly one root .ino file')
excluded = {output, (project / 'Final-Build').resolve()}
skip = {'.git', 'build', 'build_variants', 'Final-Build', '__pycache__', '.pio'}
def ignore(directory, names):
    return [n for n in names if n in skip or (Path(directory) / n).is_symlink()
            or (Path(directory) / n).resolve() in excluded]
staged = destination / sketches[0].stem
shutil.copytree(project, staged, ignore=ignore)
subprocess.run([sys.executable, str(staged / 'tools/build_dashboard.py')], check=True)
print(staged)
'@

Write-Host "Project: $sketch"
Write-Host "Board: $fqbn"
$buildPath = Join-Path $runRoot 'build'
$artifacts = Join-Path $runRoot 'firmware'
$log = Join-Path $runRoot 'compile.log'
$compileSketch = Join-Path (Join-Path $runRoot 'work') $firmwareName
$cliArgs = @('compile', '--fqbn', $fqbn, '--build-path', $buildPath, '--output-dir', $artifacts, $compileSketch)

Write-Host 'Dashboard languages: English, zh-CN, zh-TW'
Write-Host "Final OTA: $(Join-Path $finalBuild "$firmwareName.OTA.bin")"
Write-Host "Final fullflash: $(Join-Path $finalBuild "$firmwareName.FULLFLASH.merged.bin")"
if ($DryRun) {
    Write-Host 'Plan: prepare an isolated sketch with all three dashboards, then compile once.'
    Write-Host ('Command: "{0}" {1}' -f $cli, (($cliArgs | ForEach-Object { '"' + $_ + '"' }) -join ' '))
    exit 0
}
try {
    New-Item -ItemType Directory -Path $runRoot -Force | Out-Null
    $prepared = & $pythonExe -c $prepareCode $sketch (Join-Path $runRoot 'work') $output
    if ($LASTEXITCODE -ne 0) { throw "Dashboard preparation failed (exit $LASTEXITCODE)." }
    $prepared | ForEach-Object { Write-Host $_ }
    if ($PrepareOnly) {
        Write-Host "Multilingual sketch prepared without compiling: $compileSketch"
        exit 0
    }
    New-Item -ItemType Directory -Path $buildPath, $artifacts -Force | Out-Null
    $previousPreference = $ErrorActionPreference
    try {
        $ErrorActionPreference = 'Continue'
        & $cli @cliArgs 2>&1 | Tee-Object -FilePath $log
        $result = $LASTEXITCODE
    } finally { $ErrorActionPreference = $previousPreference }
    if ($result -ne 0) { throw "Compiler exit $result. Log: $log" }
    $publishFiles = @(
        @{ Source = "$sketchName.bin"; Target = "$firmwareName.OTA.bin" },
        @{ Source = "$sketchName.merged.bin"; Target = "$firmwareName.FULLFLASH.merged.bin" }
    )
    foreach ($file in $publishFiles) {
        $original = Join-Path $artifacts $file.Source
        if (!(Test-Path -LiteralPath $original -PathType Leaf) -or (Get-Item -LiteralPath $original).Length -eq 0) {
            throw "Missing or empty compiler output: $original"
        }
    }
    New-Item -ItemType Directory -Path $finalBuild -Force | Out-Null
    foreach ($file in $publishFiles) {
        Copy-Item -LiteralPath (Join-Path $artifacts $file.Source) -Destination (Join-Path $finalBuild $file.Target) -Force
    }
    Write-Host "Multilingual firmware compiled. Final binaries: $finalBuild. Logs and work files: $runRoot" -ForegroundColor Green
} catch {
    Write-Host "FAILED: $_" -ForegroundColor Red
    exit 1
}
exit 0
