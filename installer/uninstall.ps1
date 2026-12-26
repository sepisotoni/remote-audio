# Run as administrator. User pairing/settings are preserved by default.
param([switch]$RemoveDriver)
$dest=Join-Path $env:ProgramFiles 'RemoteAudio'
Get-Process LANAudio,ra-sender,ra-receiver -ErrorAction SilentlyContinue|Where-Object {$_.Path -and (Split-Path $_.Path -Parent) -eq $dest}|Stop-Process -Force
if($RemoveDriver -and (Test-Path "$dest\ra-driver.exe")){& "$dest\ra-driver.exe" remove}
Get-NetFirewallRule -Name 'RemoteAudio-LAN-TCP','RemoteAudio-LAN-UDP' -ErrorAction SilentlyContinue|Remove-NetFirewallRule
$menu=Join-Path $env:ProgramData 'Microsoft\Windows\Start Menu\Programs\RemoteAudio'
if((Test-Path -LiteralPath $menu) -and (Split-Path (Resolve-Path -LiteralPath $menu).Path -Leaf) -eq 'RemoteAudio'){Remove-Item -LiteralPath $menu -Recurse -Force}
foreach($name in 'Share this PC (host)','Connect to a PC','Repair LAN Audio Host','Configure LAN Audio Receiver'){
    Remove-Item -LiteralPath (Join-Path $env:Public "Desktop\$name.lnk") -ErrorAction SilentlyContinue
}
foreach($name in 'RemoteAudio Host','RemoteAudio Receiver'){
    Remove-Item -LiteralPath (Join-Path ([Environment]::GetFolderPath('Startup')) "$name.lnk") -ErrorAction SilentlyContinue
}
if((Test-Path -LiteralPath $dest) -and (Resolve-Path -LiteralPath $dest).Path -eq (Join-Path $env:ProgramFiles 'RemoteAudio')){Remove-Item -LiteralPath $dest -Recurse -Force}
