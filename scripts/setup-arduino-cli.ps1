param(
    [string]$CliVersion = "latest"
)

$ErrorActionPreference = "Stop"

$WorkspaceRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$ToolsDir = Join-Path $WorkspaceRoot ".tools"
$CliDir = Join-Path $ToolsDir "arduino-cli"
$CliExe = Join-Path $CliDir "arduino-cli.exe"
$ConfigPath = Join-Path $WorkspaceRoot ".arduino-cli.yaml"
$DataDir = Join-Path $WorkspaceRoot ".arduino15"
$DownloadsDir = Join-Path $WorkspaceRoot ".arduino-cache"
$UserDir = $WorkspaceRoot

New-Item -ItemType Directory -Path $ToolsDir -Force | Out-Null
New-Item -ItemType Directory -Path $CliDir -Force | Out-Null
New-Item -ItemType Directory -Path $DataDir -Force | Out-Null
New-Item -ItemType Directory -Path $DownloadsDir -Force | Out-Null

if (-not (Test-Path $CliExe)) {
    $ArchivePath = Join-Path $CliDir "arduino-cli.zip"
    if ($CliVersion -eq "latest") {
        $DownloadUrl = "https://downloads.arduino.cc/arduino-cli/arduino-cli_latest_Windows_64bit.zip"
    }
    else {
        $DownloadUrl = "https://downloads.arduino.cc/arduino-cli/arduino-cli_$CliVersion`_Windows_64bit.zip"
    }

    Write-Host "Telechargement de arduino-cli depuis $DownloadUrl"
    Invoke-WebRequest -Uri $DownloadUrl -OutFile $ArchivePath
    Expand-Archive -Path $ArchivePath -DestinationPath $CliDir -Force
    Remove-Item $ArchivePath -Force
}

@"
board_manager:
  additional_urls:
    - https://espressif.github.io/arduino-esp32/package_esp32_index.json
directories:
  data: $($DataDir -replace '\\','/')
  downloads: $($DownloadsDir -replace '\\','/')
  user: $($UserDir -replace '\\','/')
"@ | Set-Content -Path $ConfigPath -Encoding ascii

Write-Host "Mise a jour de l'index des boards..."
& $CliExe core update-index --config-file $ConfigPath

Write-Host "Installation du core ESP32..."
& $CliExe core install esp32:esp32 --config-file $ConfigPath

Write-Host "Mise a jour de l'index des librairies..."
& $CliExe lib update-index --config-file $ConfigPath

Write-Host "Installation des librairies pour OLED SSD1306..."
& $CliExe lib install "Adafruit SSD1306" --config-file $ConfigPath
& $CliExe lib install "Adafruit GFX Library" --config-file $ConfigPath
& $CliExe lib install "Adafruit BusIO" --config-file $ConfigPath

Write-Host "Setup termine."
Write-Host "Utilise ensuite :"
Write-Host "  .\\scripts\\compile-esp32.ps1"
Write-Host "  .\\scripts\\list-ports.ps1"
Write-Host "  .\\scripts\\upload-esp32.ps1 -Port COMx"

