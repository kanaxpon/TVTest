# SPDX-License-Identifier: GPL-2.0-or-later
# Collect a native reference candidate. Unavailable GUI is explicit, never
# evidence of Phase 2 completion; normal build/tests remain separate required steps.
$ErrorActionPreference = 'Stop'
$root = Join-Path $PWD 'build-style/gui-reference'
New-Item -ItemType Directory -Force -Path $root | Out-Null
$report = [ordered]@{ status='unavailable'; reason='not attempted'; revision=$env:GITHUB_SHA; mode='nodriver-nodshow-noview'; requestedWidth=800; requestedHeight=450 }
$process = $null
try {
  Add-Type -AssemblyName System.Drawing
  Add-Type @'
using System;
using System.Runtime.InteropServices;
using System.Text;
public static class TVTestGuiCapture {
  [StructLayout(LayoutKind.Sequential)] public struct Rect { public int Left, Top, Right, Bottom; }
  [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr hwnd, out Rect rect);
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr hwnd, IntPtr dc, uint flags);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetClassName(IntPtr hwnd, StringBuilder name, int count);
  [DllImport("user32.dll")] public static extern uint GetDpiForWindow(IntPtr hwnd);
}
'@
  $exe = Join-Path $PWD 'src/x64/Release/TVTest.exe'
  if (!(Test-Path $exe)) { throw 'Built TVTest.exe not found' }
  $ini = Join-Path $root 'reference.ini'
  @'
[Settings]
EnablePlay=no
[Status]
Font=Arial,-16,400,0
Font.PointSize=12
DPI=96
'@ | Set-Content -Path $ini -Encoding ascii
  $argsList = @('/ini', ('"' + $ini + '"'), '/nodriver', '/nodshow', '/noview', '/noplugin', '/noepg', '/silent', '/posx', '0', '/posy', '0', '/width', '800', '/height', '450')
  $process = Start-Process -FilePath $exe -ArgumentList $argsList -PassThru
  if (!$process.WaitForInputIdle(10000)) { throw 'No input-idle window within 10 seconds' }
  Start-Sleep -Milliseconds 1000
  $process.Refresh()
  if ($process.HasExited) { throw "TVTest exited before capture: $($process.ExitCode)" }
  $hwnd = $process.MainWindowHandle
  $name = New-Object System.Text.StringBuilder 256
  [void][TVTestGuiCapture]::GetClassName($hwnd, $name, 256)
  $report.windowClass = $name.ToString()
  if ($report.windowClass -ne 'TVTest Window') { throw "Unexpected window class: $($report.windowClass)" }
  $rect = New-Object TVTestGuiCapture+Rect
  if (![TVTestGuiCapture]::GetClientRect($hwnd, [ref]$rect)) { throw 'GetClientRect failed' }
  $width = $rect.Right - $rect.Left; $height = $rect.Bottom - $rect.Top
  if ($width -lt 1 -or $height -lt 1 -or $width -gt 4096 -or $height -gt 4096) { throw 'Invalid client dimensions' }
  $report.clientWidth = $width; $report.clientHeight = $height
  $report.dpi = [TVTestGuiCapture]::GetDpiForWindow($hwnd)
  $bitmap = [System.Drawing.Bitmap]::new($width, $height, [System.Drawing.Imaging.PixelFormat]::Format24bppRgb)
  try {
    $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
    try {
      $dc = $graphics.GetHdc()
      try { $captured = [TVTestGuiCapture]::PrintWindow($hwnd, $dc, 3) }
      finally { $graphics.ReleaseHdc($dc) }
    } finally { $graphics.Dispose() }
    if (!$captured) { throw 'PrintWindow failed' }
    $bitmap.Save((Join-Path $root 'client.png'), [System.Drawing.Imaging.ImageFormat]::Png)
    $report.status = 'captured-candidate'
    $report.reason = 'Requires visual inspection; not a GUI parity pass'
  } finally { $bitmap.Dispose() }
} catch {
  $report.reason = $_.Exception.Message
  Write-Warning "GUI reference unavailable: $($report.reason)"
} finally {
  if ($process -and !$process.HasExited) {
    [void]$process.CloseMainWindow()
    if (!$process.WaitForExit(3000)) { Stop-Process -Id $process.Id -Force }
  }
  $report | ConvertTo-Json | Set-Content -Path (Join-Path $root 'capture.json') -Encoding utf8
}
