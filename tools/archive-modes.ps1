# Fix the file modes inside a source archive made on Windows.
# Windows tar.exe stores every regular file as 0666. This script sets 0755
# for folders and for program files (scripts that start with #! and .efi
# files) and 0644 for the other files, so an unpack on Linux keeps the right
# permissions and ./build.sh still runs.
# It reads and writes the archive as a stream, so a large archive needs no
# large memory.
param(
  [Parameter(Mandatory=$true)][string]$Archive,
  [Parameter(Mandatory=$true)][string]$Root
)
$ErrorActionPreference = 'Stop'

# Find the program files in the staged source tree.
$exec = @{}
$rootFull = (Resolve-Path -LiteralPath $Root).Path.TrimEnd('\', '/')
Get-ChildItem -LiteralPath $Root -Recurse -File -Force | ForEach-Object {
  $rel = $_.FullName.Substring($rootFull.Length + 1).Replace('\', '/')
  $ext = $_.Extension.ToLower()
  if ($ext -eq '.efi' -or $ext -eq '.bat' -or $ext -eq '.cmd') {
    $exec[$rel] = $true
    return
  }
  $fh = [IO.File]::OpenRead($_.FullName)
  try {
    $buf = New-Object byte[] 2
    $n = $fh.Read($buf, 0, 2)
  } finally {
    $fh.Close()
  }
  if ($n -eq 2 -and $buf[0] -eq 0x23 -and $buf[1] -eq 0x21) { $exec[$rel] = $true }
}

function Read-Exact($stream, [byte[]]$buf, [int]$count) {
  $off = 0
  while ($off -lt $count) {
    $n = $stream.Read($buf, $off, $count - $off)
    if ($n -le 0) { break }
    $off += $n
  }
  return $off
}

function Copy-StreamBytes($inStream, $outStream, [int64]$count) {
  $buf = New-Object byte[] 65536
  $left = $count
  while ($left -gt 0) {
    $want = [int][Math]::Min([int64]65536, $left)
    $n = $inStream.Read($buf, 0, $want)
    if ($n -le 0) { break }
    $outStream.Write($buf, 0, $n)
    $left -= $n
  }
}

$nulls = [char[]]@([char]0)
$hi = [Text.Encoding]::GetEncoding(28591)
$header = New-Object byte[] 512
$changed = 0

$src = [IO.File]::OpenRead($Archive)
$gzIn = New-Object IO.Compression.GZipStream($src, [IO.Compression.CompressionMode]::Decompress)
$tmpOut = $Archive + '.tmp'
$dst = [IO.File]::Create($tmpOut)
$gzOut = New-Object IO.Compression.GZipStream($dst, [IO.Compression.CompressionLevel]::Fastest)
try {
  while ($true) {
    $got = Read-Exact $gzIn $header 512
    if ($got -lt 512) { break }
    $allZero = $true
    for ($i = 0; $i -lt 512; $i++) {
      if ($header[$i] -ne 0) { $allZero = $false; break }
    }
    if ($allZero) {
      $gzOut.Write($header, 0, 512)
      Copy-StreamBytes $gzIn $gzOut ([int64]::MaxValue)
      break
    }
    $tfv = [int]$header[156]
    $sizeText = $hi.GetString($header, 124, 12).Trim([char[]]@([char]0, [char]32))
    $size = [int64]0
    if ($sizeText.Length -gt 0) { $size = [Convert]::ToInt64($sizeText, 8) }
    if ($tfv -eq 0 -or $tfv -eq 48 -or $tfv -eq 53) {
      $name = $hi.GetString($header, 0, 100).TrimEnd($nulls)
      $prefix = $hi.GetString($header, 345, 155).TrimEnd($nulls)
      $path = $name
      if ($prefix.Length -gt 0) { $path = $prefix + '/' + $name }
      $base = $path -replace '^ZanOS-1\.\d+-source/', ''
      $mode = '0000644'
      if ($tfv -eq 53 -or $exec.ContainsKey($base)) { $mode = '0000755' }
      [Array]::Copy([Text.Encoding]::ASCII.GetBytes($mode + [char]0), 0, $header, 100, 8)
      for ($i = 148; $i -lt 156; $i++) { $header[$i] = 0x20 }
      $sum = 0
      for ($i = 0; $i -lt 512; $i++) { $sum += $header[$i] }
      $cs = ([Convert]::ToString($sum, 8)).PadLeft(6, '0') + [char]0 + ' '
      [Array]::Copy([Text.Encoding]::ASCII.GetBytes($cs), 0, $header, 148, 8)
      $changed++
    }
    $gzOut.Write($header, 0, 512)
    $dataLen = [int64]([Math]::Floor(($size + 511) / 512) * 512)
    if ($dataLen -gt 0) { Copy-StreamBytes $gzIn $gzOut $dataLen }
  }
} finally {
  $gzOut.Dispose()
  $dst.Dispose()
  $gzIn.Dispose()
  $src.Dispose()
}
Move-Item -Force -LiteralPath $tmpOut -Destination $Archive
Write-Host ("Set file modes in " + $changed + " archive entries.")
