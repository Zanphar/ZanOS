# Download the source code of the software in the ZanOS image.
# The list is tools\os-sources.tsv: SHA-256, size, path in os-sources, URL.
# Run from anywhere: powershell -File tools\get-os-sources.ps1
# It prints every file. A file already there with the right SHA-256 is kept.
# The first run downloads many GB from the Debian mirrors and GitHub.
param([string]$Dest = "")
$ErrorActionPreference = 'Stop'

$Here = Split-Path -Parent $PSScriptRoot
if (-not $Dest) { $Dest = Join-Path $Here 'os-sources' }
$List = Join-Path $Here 'tools\os-sources.tsv'
if (-not (Test-Path -LiteralPath $List)) {
  Write-Host "Missing $List"
  exit 1
}
$Curl = Join-Path $env:SystemRoot 'System32\curl.exe'
if (-not (Test-Path -LiteralPath $Curl)) {
  Write-Host 'curl.exe was not found. Use Windows 10 or newer.'
  exit 1
}

$total = 0; $have = 0; $fetch = 0; $fail = 0
foreach ($line in [IO.File]::ReadAllLines($List)) {
  if (-not $line.Trim()) { continue }
  $c = $line -split "`t"
  if ($c.Count -lt 4) { continue }
  $sha = $c[0]; $size = [int64]$c[1]; $rel = $c[2]; $url = $c[3]
  $total++
  $dst = Join-Path $Dest ($rel -replace '/', '\')
  $ok = $false
  if (Test-Path -LiteralPath $dst) {
    $f = Get-Item -LiteralPath $dst
    if ($f.Length -eq $size) {
      if ((Get-FileHash -Algorithm SHA256 -LiteralPath $dst).Hash.ToLower() -eq $sha) { $ok = $true }
    }
  }
  if ($ok) {
    Write-Host ("  have:   " + $rel + " (" + $size + " bytes)")
    $have++
    continue
  }
  Write-Host ("  get:    " + $rel + " (" + $size + " bytes)")
  Write-Host ("          " + $url)
  $dir = Split-Path -Parent $dst
  if (-not (Test-Path -LiteralPath $dir)) { New-Item -ItemType Directory -Force -Path $dir | Out-Null }
  $part = $dst + '.part'
  if (Test-Path -LiteralPath $part) { Remove-Item -Force -LiteralPath $part }
  & $Curl -fsSL --retry 3 --connect-timeout 20 -C - -o $part $url
  $ok = $false
  if ($LASTEXITCODE -eq 0 -and (Test-Path -LiteralPath $part)) {
    $pf = Get-Item -LiteralPath $part
    if ($pf.Length -eq $size) {
      if ((Get-FileHash -Algorithm SHA256 -LiteralPath $part).Hash.ToLower() -eq $sha) {
        Move-Item -Force -LiteralPath $part -Destination $dst
        $ok = $true
      }
    }
  }
  if ($ok) {
    Write-Host ("  saved:  " + $dst)
    $fetch++
  } else {
    if (Test-Path -LiteralPath $part) { Remove-Item -Force -LiteralPath $part }
    Write-Host ("  FAILED: " + $rel)
    $fail++
  }
}
Write-Host ("OS sources: " + $total + " files, " + $have + " present, " + $fetch + " downloaded, " + $fail + " failed.")
if ($fail -gt 0) { exit 1 }
exit 0
