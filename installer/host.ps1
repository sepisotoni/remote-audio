# Run in the audio user's desktop session, not session 0.
param([switch]$Configure,[switch]$Pair,[switch]$Stop)
$ErrorActionPreference='Stop'
$state=Join-Path $env:LOCALAPPDATA 'RemoteAudio'
$cfg=Join-Path $state 'host.json'
$pairing=Join-Path $state 'pairing-host'
$null=New-Item -ItemType Directory -Force $state,$pairing
$sender=Join-Path $PSScriptRoot 'ra-sender.exe'
$session=(Get-Process -Id $PID).SessionId
function Stop-HostAudio {
    Get-Process ra-sender -ErrorAction SilentlyContinue | Where-Object {$_.SessionId -eq $session -and $_.Path -eq $sender} | Stop-Process
}
if($Stop){Stop-HostAudio;return}
if($Configure -or !(Test-Path -LiteralPath $cfg)){
    & $sender --list
    $dev=Read-Host 'Capture device (exact name or unique substring; Enter uses Windows default)'
    & $sender --list-inputs
    $capture=Read-Host 'Optional recording endpoint (for a virtual cable output; Enter uses render loopback)'
    if($capture -match '["\r\n]'){throw 'Invalid capture device name.'}
    if($capture){Write-Host 'Recording endpoint access must be permitted in Windows Privacy settings. Only select an intended virtual cable; microphones are not configured automatically.'}
    $bind=Read-Host 'Local IPv4 to bind (Enter listens on all local interfaces, LAN firewall still applies)'
    if($bind -and $bind -notmatch '^\d{1,3}(\.\d{1,3}){3}$'){throw 'Enter an IPv4 address.'}
    $follow=(Read-Host 'Follow endpoint hardware volume? Only enable on a verified supporting virtual device (y/N)') -eq 'y'
    if($dev -match '["\r\n]'){throw 'Invalid device name.'}
    @{device=$dev;input=$capture;bind=$bind;followVolume=$follow}|ConvertTo-Json|Set-Content -LiteralPath $cfg -Encoding UTF8
    $startup=[Environment]::GetFolderPath('Startup')
    $lnk=(New-Object -ComObject WScript.Shell).CreateShortcut((Join-Path $startup 'RemoteAudio Host.lnk'))
    $lnk.TargetPath="$PSHOME\powershell.exe"
    $lnk.Arguments=('-NoProfile -WindowStyle Hidden -ExecutionPolicy Bypass -File "{0}"' -f $PSCommandPath)
    $lnk.Save()
    $Pair=$true
}
$c=Get-Content -LiteralPath $cfg -Raw|ConvertFrom-Json
Stop-HostAudio
$env:RA_CONFIG=$pairing
$argsList=@('--port','47899')
if($c.device){$argsList+=@('--device',[string]$c.device)}
if($c.input){$argsList+=@('--input',[string]$c.input)}
if($c.bind){$argsList+=@('--bind',[string]$c.bind)}
if($c.followVolume){$argsList+='--follow-volume'}
if($Pair){
    Write-Host 'Share the displayed six-digit code only with the receiver. After pairing, close this window and use Repair LAN Audio Host to start hidden.'
    & $sender @argsList --pair
}else{
    $argsList+=@('--log',(Join-Path $state 'sender.log'))
    # Start-Process joins arguments, so quote argument values with spaces.
    $argline=($argsList|ForEach-Object {if($_ -match '["\r\n]'){throw 'Invalid argument.'}; '"'+$_+'"'}) -join ' '
    Start-Process -FilePath $sender -ArgumentList $argline -WindowStyle Hidden
}
