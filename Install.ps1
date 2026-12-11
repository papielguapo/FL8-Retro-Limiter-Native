#Requires -RunAsAdministrator
$ErrorActionPreference = 'Stop'
$product = 'FL8 Retro Limiter Native.vst3'
$source = Join-Path $PSScriptRoot $product
$destination = Join-Path ${env:CommonProgramFiles} "VST3/$product"
$resultFile = Join-Path $PSScriptRoot 'install-result.json'
try {
    $manifest = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'manifest.json') -Raw | ConvertFrom-Json
    $binaryEntry = $manifest.files | Where-Object { $_.file -eq 'Contents/x86_64-win/FL8 Retro Limiter Native.vst3' }
    if (-not $binaryEntry) { throw 'El manifiesto no contiene el binario esperado.' }
    $sourceBinary = Join-Path $source $binaryEntry.file
    $digest = (Get-FileHash -LiteralPath $sourceBinary -Algorithm SHA256).Hash
    if ($digest -ne $binaryEntry.sha256) { throw 'El SHA-256 del binario no coincide con el manifiesto.' }
    $flatInstallation = Test-Path -LiteralPath $destination -PathType Leaf
    $installedBinary = Join-Path $destination $binaryEntry.file
    if (Test-Path -LiteralPath $destination) {
        $backup = Join-Path $PSScriptRoot ('Backups/' + (Get-Date -Format 'yyyyMMdd-HHmmss') + '/' + $product)
        New-Item -ItemType Directory -Path (Split-Path -Parent $backup) -Force | Out-Null
        Copy-Item -LiteralPath $destination -Destination $backup -Recurse -Force
        if ($flatInstallation) {
            Copy-Item -LiteralPath $sourceBinary -Destination $destination -Force
            $installedBinary = $destination
        } else {
            Copy-Item -LiteralPath (Join-Path $source 'Contents') -Destination $destination -Recurse -Force
        }
    } else {
        Copy-Item -LiteralPath $source -Destination $destination -Recurse -Force
    }
    $installedDigest = (Get-FileHash -LiteralPath $installedBinary -Algorithm SHA256).Hash
    if ($installedDigest -ne $digest) { throw 'El archivo instalado no coincide con el validado.' }
    @{ success = $true; product = $manifest.product; version = $manifest.version; destination = $destination; sha256 = $installedDigest } |
        ConvertTo-Json | Set-Content -LiteralPath $resultFile -Encoding utf8
} catch {
    @{ success = $false; destination = $destination; error = $_.Exception.Message } |
        ConvertTo-Json | Set-Content -LiteralPath $resultFile -Encoding utf8
    throw
}
