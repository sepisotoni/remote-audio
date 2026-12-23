# Run as administrator. -KeepDriver leaves the virtual device (e.g. if another app uses it).
param([switch]$KeepDriver)
$dest = Join-Path $env:ProgramFiles 'RemoteAudio'
Get-Process ra-sender, ra-receiver -ErrorAction SilentlyContinue | Stop-Process -Force
if (-not $KeepDriver) { & "$dest\ra-driver.exe" remove }
Get-NetFirewallRule -DisplayName 'RemoteAudio' -ErrorAction SilentlyContinue | Remove-NetFirewallRule
Remove-Item $dest -Recurse -Force
