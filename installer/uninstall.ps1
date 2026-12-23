# Run as administrator. -KeepDriver leaves the virtual device (e.g. if another app uses it).
param([switch]$KeepDriver)
$dest = Join-Path $env:ProgramFiles 'RemoteAudio'
Get-Process ra-sender, ra-receiver -ErrorAction SilentlyContinue | Stop-Process -Force
if (-not $KeepDriver) { & "$dest\ra-driver.exe" remove }
Get-NetFirewallRule -DisplayName 'RemoteAudio' -ErrorAction SilentlyContinue | Remove-NetFirewallRule
Remove-Item (Join-Path $env:ProgramData 'Microsoft\Windows\Start Menu\Programs\RemoteAudio') -Recurse -Force -ErrorAction SilentlyContinue
Remove-Item "$env:Public\Desktop\Share this PC (host).lnk", "$env:Public\Desktop\Connect to a PC.lnk" -ErrorAction SilentlyContinue
Remove-Item $dest -Recurse -Force
