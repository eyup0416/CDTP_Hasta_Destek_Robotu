# CDTP robotu kablosuz guncelleme (Bluetooth seri port ya da USB).
# Kullanim: robot_guncelle.bat'a cift tikla. Farkli port icin: robot_guncelle.bat COM7
# Once Arduino IDE'de: Sketch -> Export Compiled Binary (Partition Scheme: Minimal SPIFFS ... with OTA)
param([string]$Port = "COM6", [string]$Bin = "")
$ErrorActionPreference = "Stop"

$robotKlasor = Split-Path -Parent $PSScriptRoot
if (-not $Bin) {
  $aday = Get-ChildItem -Path (Join-Path $robotKlasor "denge_robotu\build") -Recurse -Filter "denge_robotu.ino.bin" -ErrorAction SilentlyContinue |
          Sort-Object LastWriteTime -Descending | Select-Object -First 1
  if (-not $aday) {
    Write-Host "Yazilim dosyasi bulunamadi."
    Write-Host "Arduino IDE'de denge_robotu.ino acikken: Sketch -> Export Compiled Binary, sonra tekrar calistir."
    exit 1
  }
  $Bin = $aday.FullName
}
$veri = [IO.File]::ReadAllBytes($Bin)
$md5 = (Get-FileHash -Algorithm MD5 $Bin).Hash.ToLower()
Write-Host ("Dosya : {0}" -f $Bin)
Write-Host ("Tarih : {0}" -f (Get-Item $Bin).LastWriteTime)
Write-Host ("Boyut : {0:N0} bayt   MD5: {1}" -f $veri.Length, $md5)
Write-Host ("Port  : {0}" -f $Port)
Write-Host ""
Write-Host "Robot DURMUS olmali (motorlar kapali). Arduino IDE seri ekrani bu portta aciksa KAPAT."
Write-Host ""

$sp = New-Object System.IO.Ports.SerialPort $Port, 115200, 'None', 8, 'One'
$sp.ReadTimeout = 20000
$sp.WriteTimeout = 20000
$sp.NewLine = "`n"
$sp.Encoding = [Text.Encoding]::ASCII

function SatirBekle([string]$onEk) {
  while ($true) {
    $s = $sp.ReadLine().Trim()
    if ($s.StartsWith("OTA HATA")) { throw $s }
    if ($s.StartsWith($onEk)) { return $s }
  }
}

try {
  Write-Host "Baglaniliyor..."
  $sp.Open()
  Start-Sleep -Milliseconds 2000
  $sp.DiscardInBuffer()
  $sp.Write("tel 0`n")
  Start-Sleep -Milliseconds 500
  $sp.DiscardInBuffer()
  $sp.Write(("guncelle {0} {1}`n" -f $veri.Length, $md5))
  $hazir = SatirBekle "OTA HAZIR"
  $blok = [int]($hazir.Split(' ')[2])
  Write-Host ("Robot hazir, {0} baytlik bloklarla gonderiliyor..." -f $blok)

  $gonderilen = 0
  $sure = [Diagnostics.Stopwatch]::StartNew()
  $sonYazdirma = 0
  while ($gonderilen -lt $veri.Length) {
    $n = [Math]::Min($blok, $veri.Length - $gonderilen)
    $sp.Write($veri, $gonderilen, $n)
    $gonderilen += $n
    $ok = SatirBekle "OTA OK"
    if ([int64]($ok.Split(' ')[2]) -ne $gonderilen) { throw ("Sira hatasi: {0}" -f $ok) }
    if ($sure.ElapsedMilliseconds - $sonYazdirma -gt 1000 -or $gonderilen -eq $veri.Length) {
      $sonYazdirma = $sure.ElapsedMilliseconds
      $yuzde = [int](100 * $gonderilen / $veri.Length)
      $hiz = $gonderilen / 1024 / [Math]::Max(0.1, $sure.Elapsed.TotalSeconds)
      Write-Progress -Activity "Robot guncelleniyor" -Status ("%{0}  ({1:N1} KB/s)" -f $yuzde, $hiz) -PercentComplete $yuzde
    }
  }
  Write-Progress -Activity "Robot guncelleniyor" -Completed
  Write-Host "Veri bitti, robot dogruluyor (MD5)..."
  $son = SatirBekle "OTA BITTI"
  Write-Host ""
  Write-Host ("BASARILI. {0} saniye. {1}" -f [int]$sure.Elapsed.TotalSeconds, $son)
  Write-Host "Robot yeniden basliyor; acilista robotu yatik ve hareketsiz tut (gyro kalibrasyonu)."
}
catch {
  Write-Host ""
  Write-Host ("GUNCELLEME YAPILMADI: {0}" -f $_.Exception.Message)
  Write-Host "Robot eski yazilimla calismaya devam ediyor."
  if ($sp.IsOpen) { try { $sp.Write("`n") } catch {} }
}
finally {
  if ($sp.IsOpen) { $sp.Close() }
}
