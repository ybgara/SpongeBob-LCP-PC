param([Parameter(Mandatory=$true)][string]$Versi)
$ErrorActionPreference = "Stop"
$p = $PSScriptRoot
$tuju = "$p\release\v$Versi"
if (Test-Path "$tuju\LCP_PC.zip") { throw "v$Versi sudah ada. Pakai nomor baru." }
Set-Location "$p\source"
$env:PATH += ";$env:ProgramFiles\7-Zip"
$tmp = "$env:TEMP\lcp_rilis"
if (Test-Path $tmp) { Remove-Item $tmp -Recurse -Force }
New-Item -ItemType Directory -Force $tmp, $tuju | Out-Null
$f = "$p\source\CMakeLists.txt"
Copy-Item $f "$tmp\CMakeLists.asli"
try {
  $mulai = Get-Date
  $t = [IO.File]::ReadAllText($f) -replace '(?s)# ikon_game.*?endforeach\(\)', ''
  [IO.File]::WriteAllText($f, $t)
  cmd /c build.bat
  if ((Get-Item out\build\release\SpongeBobLCP.exe).LastWriteTime -lt $mulai) {
    throw "Exe tidak ter-build ulang, rilis dibatalkan" }
  cmd /c release.bat
  if ($LASTEXITCODE -ne 0) { throw "release.bat gagal" }
  if (-not (Select-String release_files\BACA_DULU.txt -Pattern "BETA" -Quiet)) {
    Add-Content release_files\BACA_DULU.txt -Encoding UTF8 -Value (
      "`r`nCatatan: versi BETA, belum diuji di PC tanpa Visual Studio. " +
      "Port tidak resmi. Pakai salinan game milikmu sendiri.") }
  if (-not (Select-String release_files\README.md -Pattern "## Beta" -Quiet)) {
    Add-Content release_files\README.md -Encoding UTF8 -Value (
      "`r`n## Beta`r`nThis release has not been tested on a PC without Visual Studio. " +
      "The game, its name and characters belong to their respective owners.") }
  $csc = "C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
  & $csc /nologo /target:winexe "/out:$tmp\Launcher.exe" `
    /r:System.Windows.Forms.dll /r:System.Drawing.dll release_files\Launcher.cs
  if ($LASTEXITCODE -ne 0) { throw "Launcher rilis gagal compile" }
  Move-Item SpongeBobLCP.zip "$tmp\LCP_PC.zip"
  7z a "$tmp\LCP_PC.zip" "$tmp\Launcher.exe" "$p\source\release_files\BACA_DULU.txt" `
    "$p\source\release_files\README.md" "$p\source\release_files\LICENSE_SDK.txt"
  if ($LASTEXITCODE -ne 0) { throw "7-Zip gagal" }
  Move-Item "$tmp\LCP_PC.zip" "$tuju\LCP_PC.zip"
} finally {
  Copy-Item "$tmp\CMakeLists.asli" $f -Force
  (Get-Item $f).LastWriteTime = Get-Date
  cmd /c build.bat
  Set-Location $p
}
"SELESAI: $tuju\LCP_PC.zip"

