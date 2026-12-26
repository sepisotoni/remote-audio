# First-time pairing and receiver setup. No code is stored in the INI.
param([switch]$Configure)
$ErrorActionPreference='Stop'
$state=Join-Path $env:LOCALAPPDATA 'RemoteAudio'
$pairing=Join-Path $state 'pairing-client'
$cfg=Join-Path $state 'receiver.ini'
$null=New-Item -ItemType Directory -Force $state,$pairing
$receiver=Join-Path $PSScriptRoot 'ra-receiver.exe'
$tray=Join-Path $PSScriptRoot 'LANAudio.exe'
$hostAddress=Read-Host 'Host PC address (IPv4 or DNS name)'
if($hostAddress -notmatch '^[A-Za-z0-9][A-Za-z0-9.-]{0,252}$'){throw 'Invalid host address.'}
& (Join-Path $PSScriptRoot 'ra-sender.exe') --list
$device=Read-Host 'Playback device (Enter follows the current Windows default)'
if($device -match '["\r\n]'){throw 'Invalid playback device.'}
$session=(Get-Process -Id $PID).SessionId
Get-Process LANAudio -ErrorAction SilentlyContinue|Where-Object {$_.SessionId -eq $session -and $_.Path -eq $tray}|Stop-Process
$env:RA_CONFIG=$pairing
$argsList=@($hostAddress,'--port','47899','--quality','high','--buffer','80','--safe-local','--seconds','3')
if($device){$argsList+=@('--device',$device)}
if((Read-Host 'Force new pairing? (y/N; leave blank for normal reconnect)') -eq 'y'){$argsList+='--prompt-code'}
& $receiver @argsList
if($LASTEXITCODE -eq 1 -or $LASTEXITCODE -eq 3){throw 'Connection or playback failed. Check host pairing and audio routing.'}
# Exit 2 means the authenticated handshake succeeded but no audio packets arrived.
if($LASTEXITCODE -eq 2){Write-Warning 'Connected, but no audio packets yet. Check host playback routing.'}
@('[receiver]',"host=$hostAddress",'port=47899',"device=$device")|Set-Content -LiteralPath $cfg -Encoding Unicode
$lnk=(New-Object -ComObject WScript.Shell).CreateShortcut((Join-Path ([Environment]::GetFolderPath('Startup')) 'RemoteAudio Receiver.lnk'))
$lnk.TargetPath=$tray
$lnk.Save()
Start-Process -FilePath $tray
