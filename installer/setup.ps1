# Install files and launchers. Run as administrator.
param([switch]$InstallVirtualDriver)
$ErrorActionPreference='Stop'
if(-not ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)){throw 'Run this in administrator PowerShell.'}
$dest=Join-Path $env:ProgramFiles 'RemoteAudio'
$null=New-Item -ItemType Directory -Force $dest
if((Resolve-Path $PSScriptRoot).Path -ne (Resolve-Path $dest).Path){Copy-Item "$PSScriptRoot\*" $dest -Recurse -Force}
# LocalSubnet supports direct-LAN links marked Public, not arbitrary Internet hosts.
Get-NetFirewallRule -DisplayName 'RemoteAudio' -ErrorAction SilentlyContinue | Remove-NetFirewallRule
foreach($p in 'TCP','UDP'){
    $name="RemoteAudio-LAN-$p"
    Get-NetFirewallRule -Name $name -ErrorAction SilentlyContinue|Remove-NetFirewallRule
    New-NetFirewallRule -Name $name -DisplayName "RemoteAudio LAN $p" -Direction Inbound -Program "$dest\ra-sender.exe" -Protocol $p -LocalPort 47899 -RemoteAddress LocalSubnet -Action Allow -Profile Any | Out-Null
}
$menu=Join-Path $env:ProgramData 'Microsoft\Windows\Start Menu\Programs\RemoteAudio'
$null=New-Item -ItemType Directory -Force $menu
$shell=New-Object -ComObject WScript.Shell
$entries=@(
    @('Configure LAN Audio Host','host.ps1','-Configure',$false),
    @('Pair a new receiver','host.ps1','-Pair',$false),
    @('Repair LAN Audio Host','host.ps1','',$true),
    @('Stop LAN Audio Host','host.ps1','-Stop',$true),
    @('Configure LAN Audio Receiver','receiver.ps1','',$false)
)
foreach($entry in $entries){
    $lnk=$shell.CreateShortcut((Join-Path $menu ($entry[0]+'.lnk')))
    $lnk.TargetPath="$PSHOME\powershell.exe"
    $hidden=if($entry[3]){'-WindowStyle Hidden'}else{''}
    $lnk.Arguments=('-NoProfile {0} -ExecutionPolicy Bypass -File "{1}" {2}' -f $hidden,(Join-Path $dest $entry[1]),$entry[2])
    $lnk.WorkingDirectory=$dest
    $lnk.Save()
}
foreach($name in 'Repair LAN Audio Host','Configure LAN Audio Receiver'){
    Copy-Item (Join-Path $menu "$name.lnk") (Join-Path $env:Public 'Desktop') -Force
}
$lnk=$shell.CreateShortcut((Join-Path $menu 'LAN Audio Tray.lnk'))
$lnk.TargetPath="$dest\LANAudio.exe";$lnk.Save()
if($InstallVirtualDriver){
    if([Environment]::OSVersion.Version.Build -lt 22000){throw 'Bundled virtual driver requires Windows 11 or Server 2025.'}
    if((Get-AuthenticodeSignature "$dest\driver\virtualaudiodriver.cat").Status -ne 'Valid'){throw 'Driver signature is not valid.'}
    & "$dest\ra-driver.exe" install "$dest\driver\VirtualAudioDriver.inf"
    if($LASTEXITCODE -ne 0){throw 'Virtual driver install failed.'}
}else{
    Write-Host 'Existing Windows render endpoints are supported. The optional bundled virtual device was not installed.'
}
Write-Host 'Installed. Open Configure LAN Audio Host on the sending PC and Configure LAN Audio Receiver on the listening PC.'
