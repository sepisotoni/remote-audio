param([Parameter(Mandatory)][string]$Setup)
$ErrorActionPreference='Stop'
$dest=Join-Path $env:ProgramFiles 'RemoteAudio'
$state=Join-Path $env:LOCALAPPDATA 'RemoteAudio'
$reg='HKLM:\Software\RemoteAudio'
$startup=[Environment]::GetFolderPath('Startup')
function Assert([bool]$Value,[string]$Message){if(!$Value){throw $Message}}
function RunSetup([string]$role,[string[]]$extra=@()){
    $p=Start-Process -FilePath $Setup -ArgumentList (@('/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART','/NOSTART',"/ROLE=$role")+$extra) -Wait -PassThru
    Assert ($p.ExitCode -eq 0) "Setup $role failed: $($p.ExitCode)"
    Assert ((Get-ItemProperty $reg).Role -eq $role) 'Role registry mismatch'
    Assert (Test-Path "$dest\RemoteAudioSettings.exe") 'Settings missing'
}
$null=New-Item -ItemType Directory -Force $dest,$state,"$state\pairing-host"
'old obsolete launcher'|Set-Content "$dest\host.ps1"
'old obsolete installer'|Set-Content "$dest\setup.ps1"
'{"device":"","input":"","bind":"","followVolume":false}'|Set-Content "$state\host.json"
'test-id test-token'|Set-Content "$state\pairing-host\paired-clients"
@('[receiver]','host=localhost','port=47899','device=')|Set-Content "$state\receiver.ini" -Encoding Unicode
RunSetup host
Assert (Test-Path "$dest\ra-sender.exe") 'Host binary missing'
Assert (!(Test-Path "$dest\ra-receiver.exe")) 'Receiver installed in host-only role'
Assert (!(Test-Path "$dest\host.ps1") -and !(Test-Path "$dest\setup.ps1")) 'Obsolete installer files left'
Assert (Test-Path "$state\host.ini") 'Legacy host settings not migrated'
Assert ((Get-Content "$state\pairing-host\paired-clients" -Raw) -match 'test-token') 'Saved pairing not preserved'
Assert (Test-Path (Join-Path $startup 'RemoteAudio Host.lnk')) 'Host sign-in link missing'
Assert (!(Test-Path (Join-Path $startup 'RemoteAudio Microphone.lnk'))) 'Microphone must not autostart'
Assert ((Get-PnpDevice -PresentOnly|Where-Object FriendlyName -eq 'Virtual Audio Driver by MTT') -ne $null) 'Default bundled driver missing'
$rules=Get-NetFirewallRule -Name RemoteAudio-LAN-TCP,RemoteAudio-LAN-UDP
Assert ($rules.Count -eq 2) 'LAN firewall missing'
foreach($rule in $rules){Assert ((($rule|Get-NetFirewallAddressFilter).RemoteAddress) -contains 'LocalSubnet') 'Firewall scope too broad'}
Write-Host 'host-only install and legacy settings migration passed'
RunSetup receiver
Assert (!(Test-Path "$dest\ra-sender.exe")) 'Old sender left after role switch'
Assert ((Test-Path "$dest\ra-receiver.exe") -and (Test-Path "$dest\LANAudio.exe")) 'Receiver missing'
Assert (!(Get-NetFirewallRule -Name RemoteAudio-LAN-TCP -ErrorAction SilentlyContinue)) 'Host firewall left in receiver role'
Assert (!(Test-Path (Join-Path $startup 'RemoteAudio Host.lnk'))) 'Old host startup still present'
Assert (Test-Path (Join-Path $startup 'RemoteAudio Receiver.lnk')) 'Receiver startup missing'
Assert (Test-Path "$state\pairing-host\paired-clients") 'Host pairing lost on role switch'
Write-Host 'receiver role switch and data preservation passed'
RunSetup both @('/NODRIVER')
Assert ((Test-Path "$dest\ra-sender.exe") -and (Test-Path "$dest\ra-receiver.exe")) 'Both role missing binaries'
Assert (Test-Path "$state\pairing-host\paired-clients") 'Pairing lost on upgrade'
$ui=Start-Process -FilePath "$dest\RemoteAudioSettings.exe" -PassThru
Start-Sleep 2
Assert (!$ui.HasExited) 'Settings process exited early'
$ui.CloseMainWindow()|Out-Null
if(!$ui.WaitForExit(3000)){Stop-Process -Id $ui.Id}
RunSetup both @('/NODRIVER','/RESETCONFIG')
Assert (!(Test-Path "$state\pairing-host\paired-clients")) 'Explicit reset did not remove pairing'
Assert (!(Test-Path "$state\host.ini") -and !(Test-Path "$state\receiver.ini")) 'Explicit reset left settings'
Assert (!(Test-Path (Join-Path $startup 'RemoteAudio Host.lnk'))) 'Host startup left after reset'
Assert (!(Test-Path (Join-Path $startup 'RemoteAudio Receiver.lnk'))) 'Receiver startup left after reset'
$unins=Get-ChildItem -LiteralPath $dest -Filter 'unins*.exe'|Select-Object -First 1
$p=Start-Process -FilePath $unins.FullName -ArgumentList '/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART','/RESETCONFIG' -Wait -PassThru
Assert ($p.ExitCode -eq 0) 'Uninstall failed'
Assert (!(Test-Path "$dest\RemoteAudioSettings.exe")) 'Settings left after uninstall'
Assert (!(Get-NetFirewallRule -Name RemoteAudio-LAN-TCP -ErrorAction SilentlyContinue)) 'Firewall left after uninstall'
Assert (!(Test-Path $reg)) 'Role registry key left after uninstall'
Write-Host 'both-role upgrade, explicit reset, settings launch and clean uninstall passed'
