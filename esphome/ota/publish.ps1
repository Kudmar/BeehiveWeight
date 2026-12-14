# Sestavi firmware.ota.bin + manifest.json do docs/ota/ (GitHub Pages).
# Pouziti:
#   .\esphome\ota\publish.ps1 -Device tbeam11 -Version 1.0.1
#   .\esphome\ota\publish.ps1 -Device oled -Version 1.0.1
# Pred spustenim zvedni project.version ve YAML na stejnou hodnotu jako -Version.
# Po publish: git add docs/ota/... && commit && push → Pages.

param(
    [Parameter(Mandatory = $true)]
    [ValidateSet("tbeam11", "oled")]
    [string]$Device,

    [Parameter(Mandatory = $true)]
    [string]$Version,

    # Absolutni https base (bez lomitka na konci). Prazdne = relativni path ve stejne slozce Pages.
    [string]$BaseUrl = "",

    [switch]$SkipCompile,

    [string]$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
)

$ErrorActionPreference = "Stop"

$map = @{
    tbeam11 = @{
        Yaml     = "esphome/beehive-lora-gateway.yaml"
        Name     = "tbeam11-gateway"
        OutDir   = "docs/ota/tbeam11-gateway"
        Friendly = "T-Beam1.1 Gateway"
        BuildDir = "tbeam11-gateway"
    }
    oled = @{
        Yaml     = "esphome/beehive-gateway-oled.yaml"
        Name     = "beehive-lora-gateway"
        OutDir   = "docs/ota/beehive-lora-gateway"
        Friendly = "Beehive Gateway OLED"
        BuildDir = "beehive-lora-gateway"
    }
}

$cfg = $map[$Device]
$yamlPath = Join-Path $RepoRoot $cfg.Yaml
$outDir = Join-Path $RepoRoot $cfg.OutDir

if (-not (Test-Path $yamlPath)) {
    throw "YAML nenalezen: $yamlPath"
}

$yamlText = Get-Content -Raw $yamlPath
if ($yamlText -notmatch ("version:\s*`"" + [regex]::Escape($Version) + "`"")) {
    Write-Warning "V $yamlPath neni project.version `"$Version`". Uprav YAML a znovu spust publish."
    throw "Version mismatch"
}

if (-not $SkipCompile) {
    Write-Host "Kompiluji $($cfg.Yaml) ..."
    Push-Location $RepoRoot
    try {
        python -m esphome compile $yamlPath
        if ($LASTEXITCODE -ne 0) { throw "esphome compile selhal ($LASTEXITCODE)" }
    } finally {
        Pop-Location
    }
}

$candidates = @(
    (Join-Path $RepoRoot "esphome\.esphome\build\$($cfg.BuildDir)\.pioenvs\$($cfg.BuildDir)\firmware.ota.bin"),
    (Join-Path "C:\esphome\config\.esphome\build\$($cfg.BuildDir)\.pioenvs\$($cfg.BuildDir)\firmware.ota.bin")
)
$binSrc = $candidates | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $binSrc) {
    throw "firmware.ota.bin nenalezen. Hledano:`n$($candidates -join "`n")"
}

New-Item -ItemType Directory -Force -Path $outDir | Out-Null
$binDst = Join-Path $outDir "firmware.ota.bin"
Copy-Item -Force $binSrc $binDst

$hash = (Get-FileHash -Path $binDst -Algorithm MD5).Hash.ToLowerInvariant()
$hash | Set-Content -Path (Join-Path $outDir "firmware.md5") -Encoding ascii -NoNewline

if ([string]::IsNullOrWhiteSpace($BaseUrl)) {
    $pathJson = "firmware.ota.bin"
    Write-Host "BaseUrl nezadan — v manifestu relativni path (OK pro GitHub Pages ve stejne slozce)."
} else {
    $pathJson = "$($BaseUrl.TrimEnd('/'))/firmware.ota.bin"
}

$manifest = [ordered]@{
    name    = $cfg.Friendly
    version = $Version
    builds  = @(
        [ordered]@{
            chipFamily = "ESP32"
            ota        = [ordered]@{
                md5  = $hash
                path = $pathJson
            }
        }
    )
}

$manifestPath = Join-Path $outDir "manifest.json"
($manifest | ConvertTo-Json -Depth 6) + "`n" | Set-Content -Path $manifestPath -Encoding utf8NoBOM

Write-Host ""
Write-Host "Hotovo: $outDir"
Write-Host "  firmware.ota.bin  MD5 $hash"
Write-Host "  manifest.json     version $Version"
Write-Host ""
Write-Host "Dal: git add docs/ota ; commit ; push → GitHub Pages"
Write-Host "Secret ota_manifest_url_* musi ukazovat na .../ota/$($cfg.Name)/manifest.json"
