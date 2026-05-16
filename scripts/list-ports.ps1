$ErrorActionPreference = "Stop"

$WorkspaceRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$CliExe = Join-Path $WorkspaceRoot ".tools\arduino-cli\arduino-cli.exe"
$ConfigPath = Join-Path $WorkspaceRoot ".arduino-cli.yaml"

if ((Test-Path $CliExe) -and (Test-Path $ConfigPath)) {
    & $CliExe board list --config-file $ConfigPath
    exit 0
}

# Fallback utile avant l'installation de arduino-cli.
Get-CimInstance Win32_SerialPort | Select-Object DeviceID, Description

