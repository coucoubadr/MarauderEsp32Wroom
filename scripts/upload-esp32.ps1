param(
    [Parameter(Mandatory = $true)]
    [string]$Port,
    [string]$Fqbn = "esp32:esp32:esp32",
    [string]$BoardTargetDefine = "ESP32_WROOM32_OLED_SSD1306",
    [switch]$SkipCompile
)

$ErrorActionPreference = "Stop"

$WorkspaceRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$CliExe = Join-Path $WorkspaceRoot ".tools\arduino-cli\arduino-cli.exe"
$ConfigPath = Join-Path $WorkspaceRoot ".arduino-cli.yaml"
$SketchPath = Join-Path $WorkspaceRoot "esp32_marauder"
$CompileScript = Join-Path $PSScriptRoot "compile-esp32.ps1"

if (-not (Test-Path $CliExe)) {
    throw "arduino-cli introuvable. Lance d'abord .\\scripts\\setup-arduino-cli.ps1"
}
if (-not (Test-Path $ConfigPath)) {
    throw "Config arduino-cli introuvable. Lance d'abord .\\scripts\\setup-arduino-cli.ps1"
}

if (-not $SkipCompile) {
    & $CompileScript -Fqbn $Fqbn -BoardTargetDefine $BoardTargetDefine
}

& $CliExe upload --fqbn $Fqbn --port $Port --build-property "build.extra_flags=-D$BoardTargetDefine" --config-file $ConfigPath $SketchPath

Write-Host "Upload termine sur $Port"

