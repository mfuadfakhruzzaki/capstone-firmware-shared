<#
.SYNOPSIS
  Swiftlead Firmware Flash Helper
.DESCRIPTION
  Gateway source only; archived peer images are not deployable.
.EXAMPLE
  .\flash.ps1 gateway COM4        # Build + flash gateway
  .\flash.ps1 gateway COM4 -mon   # Build + flash + monitor
  .\flash.ps1 list                # List available COM ports
#>

param(
    [Parameter(Position=0)]
    [ValidateSet("gateway","nest","pump","lmb","list")]
    [string]$Node,

    [Parameter(Position=1)]
    [string]$Port,

    [Parameter(Position=2)]
    [switch]$mon
)

$ErrorActionPreference = "Stop"
$BaudRate = 115200

# ── Helpers ──────────────────────────────────────────────────────────
function Find-Pio {
    # Try common locations
    $candidates = @(
        (Get-Command "pio" -ErrorAction SilentlyContinue).Source,
        "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe",
        "$env:LOCALAPPDATA\Programs\Python\Python*\Scripts\platformio.exe"
    )
    foreach ($c in $candidates) {
        if ($c -and (Test-Path $c)) { return $c }
    }
    Write-Host "`n[ERROR] PlatformIO not found!" -ForegroundColor Red
    Write-Host "Install: pip install platformio" -ForegroundColor Yellow
    exit 1
}

function List-Ports {
    Write-Host "`n=== Available COM Ports ===" -ForegroundColor Cyan
    Get-WmiObject Win32_SerialPort 2>$null | ForEach-Object {
        Write-Host "  $($_.DeviceID)  -  $($_.Description)" -ForegroundColor White
    }
    Get-PnpDevice -Class Ports -ErrorAction SilentlyContinue | Where-Object {$_.Status -eq "OK"} | ForEach-Object {
        Write-Host "  $($_.FriendlyName)" -ForegroundColor Gray
    }
    Write-Host ""
}

# ── Main ─────────────────────────────────────────────────────────────
if (-not $Node) {
    Write-Host @"

  ╔══════════════════════════════════════════════╗
  ║      Swiftlead Firmware Flash Helper         ║
  ╠══════════════════════════════════════════════╣
  ║                                              ║
  ║  Usage:                                      ║
  ║    .\flash.ps1 <node> <COM_PORT> [-mon]      ║
  ║                                              ║
  ║  Nodes:                                      ║
  ║    gateway  - Build from source + flash      ║
  ║    list     - Show available COM ports       ║
  ║                                              ║
  ║  Options:                                    ║
  ║    -mon     - Open serial monitor after      ║
  ║                                              ║
  ║  Examples:                                   ║
  ║    .\flash.ps1 gateway COM4                  ║
  ║    .\flash.ps1 list                          ║
  ║                                              ║
  ╚══════════════════════════════════════════════╝
"@ -ForegroundColor Cyan
    exit 0
}

if ($Node -eq "list") {
    List-Ports
    exit 0
}

# Archived node images contain obsolete shared keys. Fail before touching a port.
if ($Node -ne "gateway") {
    throw "Archived node images are not deployable. See firmware_bins/README.md."
}
$configPath = Join-Path $PSScriptRoot "include/wifi_config.h"
if (!(Test-Path $configPath) -or (Select-String -Path $configPath -Pattern 'SIMULATION-ONLY|YOUR_SSID|broker\.invalid|PASTE_YOUR_CA_CERT_HERE|ESPNOW_[PL]MK\s+\{0\}' -Quiet)) {
    throw "A provisioned gateway configuration is required. Never upload a simulation build."
}

if (-not $Port) {
    Write-Host "`n[ERROR] Port required! Example: .\flash.ps1 $Node COM4" -ForegroundColor Red
    Write-Host "Run '.\flash.ps1 list' to see available ports.`n" -ForegroundColor Yellow
    exit 1
}

# ── Gateway: build from source, then flash ───────────────────────────
if ($Node -eq "gateway") {
    $pio = Find-Pio
    Write-Host "`n[1/2] Building gateway from source..." -ForegroundColor Cyan
    & $pio run -d $PSScriptRoot -e gateway
    if ($LASTEXITCODE -ne 0) {
        Write-Host "[ERROR] Build failed!" -ForegroundColor Red
        exit 1
    }

    Write-Host "`n[2/2] Flashing gateway to $Port..." -ForegroundColor Cyan
    & $pio run -d $PSScriptRoot -e gateway -t upload --upload-port $Port
    if ($LASTEXITCODE -ne 0) {
        Write-Host "[ERROR] Flash failed!" -ForegroundColor Red
        exit 1
    }

    Write-Host "`n[OK] Gateway flashed successfully!" -ForegroundColor Green
}
# ── Optional: open serial monitor ────────────────────────────────────
if ($mon) {
    Write-Host "`n[MONITOR] Opening serial monitor on $Port @ $BaudRate baud..." -ForegroundColor Cyan
    Write-Host "          Press Ctrl+C to exit.`n" -ForegroundColor Gray
    $pio = Find-Pio
    & $pio device monitor -p $Port -b $BaudRate
}
