param(
    [string]$Fqbn = "esp32:esp32:esp32",
    [string]$BoardTargetDefine = "ESP32_WROOM32_OLED_SSD1306",
    [switch]$VerboseBuild
)

$ErrorActionPreference = "Stop"

$WorkspaceRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$CliExe = Join-Path $WorkspaceRoot ".tools\arduino-cli\arduino-cli.exe"
$ConfigPath = Join-Path $WorkspaceRoot ".arduino-cli.yaml"
$SketchPath = Join-Path $WorkspaceRoot "esp32_marauder"
$BuildPath = Join-Path $WorkspaceRoot ".arduino-build"
$LocalLibA = Join-Path $WorkspaceRoot "libraries"
$LocalLibB = Join-Path $SketchPath "libraries"

if (-not (Test-Path $CliExe)) {
    throw "arduino-cli introuvable. Lance d'abord .\\scripts\\setup-arduino-cli.ps1"
}
if (-not (Test-Path $ConfigPath)) {
    throw "Config arduino-cli introuvable. Lance d'abord .\\scripts\\setup-arduino-cli.ps1"
}

$Args = @(
    "compile",
    "--fqbn", $Fqbn,
    "--build-path", $BuildPath,
    "--libraries", $LocalLibA,
    "--libraries", $LocalLibB,
    "--build-property", "build.extra_flags=-D$BoardTargetDefine",
    "--warnings", "all",
    "--export-binaries",
    "--config-file", $ConfigPath,
    $SketchPath
)

if ($VerboseBuild) {
    $Args += "--verbose"
}

& $CliExe @Args

Write-Host "Compilation OK. Binaries dans $BuildPath"

