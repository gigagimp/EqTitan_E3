# Installs release defaults without overwriting any existing user settings.
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$defaults = Join-Path $root 'Defaults'
foreach ($file in Get-ChildItem -LiteralPath $defaults -Recurse -File) {
    $relative = $file.FullName.Substring($defaults.Length + 1)
    $target = Join-Path $root $relative
    if (Test-Path -LiteralPath $target) { Write-Host "Keeping $relative"; continue }
    New-Item -ItemType Directory -Path (Split-Path $target) -Force | Out-Null
    Copy-Item -LiteralPath $file.FullName -Destination $target
    Write-Host "Installed $relative"
}
New-Item -ItemType Directory -Path (Join-Path $root 'Macros/e3 Bot Inis') -Force | Out-Null
New-Item -ItemType Directory -Path (Join-Path $root 'Logs') -Force | Out-Null