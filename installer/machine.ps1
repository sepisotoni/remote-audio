# Machine-wide operations only. User state is handled by user-state.ps1.
param([ValidateSet('Preflight','Install','Uninstall')][string]$Mode,[Parameter(Mandatory)][string]$InstallDir,[ValidateSet('host','receiver','both')][string]$Role='both',[switch]$InstallDriver)
$ErrorActionPreference='Stop'
$dest=[IO.Path]::GetFullPath($InstallDir).TrimEnd('\')
if($dest -eq [IO.Path]::GetPathRoot($dest) -or [string]::IsNullOrWhiteSpace($dest)){throw 'Invalid installation directory'}
$reg='HKLM:\SOFTWARE\RemoteAudio'
function Stop-InstalledAudio {
    $paths=@('ra-sender.exe','ra-receiver.exe','LANAudio.exe','RemoteAudioSettings.exe')|ForEach-Object{Join-Path $dest $_}
    Get-Process -Name ra-sender,ra-receiver,LANAudio,RemoteAudioSettings -ErrorAction SilentlyContinue|Where-Object {$_.Path -and $_.Path -in $paths}|Stop-Process -Force -ErrorAction Stop
}
function Remove-AudioFirewall {
    Get-NetFirewallRule -Name 'RemoteAudio-LAN-TCP','RemoteAudio-LAN-UDP' -ErrorAction SilentlyContinue|Remove-NetFirewallRule
    Get-NetFirewallRule -DisplayName 'RemoteAudio' -ErrorAction SilentlyContinue|Where-Object {$f=$_|Get-NetFirewallApplicationFilter;$f.Program -eq (Join-Path $dest 'ra-sender.exe')}|Remove-NetFirewallRule
}
if($Mode -eq 'Preflight'){Stop-InstalledAudio;return}
if($Mode -eq 'Uninstall'){
    Stop-InstalledAudio; Remove-AudioFirewall
    if((Get-ItemProperty $reg -Name DriverOwned -ErrorAction SilentlyContinue).DriverOwned -eq 1 -and (Test-Path -LiteralPath "$dest\ra-driver.exe")){
        & "$dest\ra-driver.exe" remove
        if($LASTEXITCODE -ne 0){throw 'Could not remove the virtual driver installed by RemoteAudio.'}
    }
    return
}
if(!(Test-Path -LiteralPath $reg)){$null=New-Item -Path $reg}
Set-ItemProperty -Path $reg -Name Role -Value $Role
Remove-AudioFirewall
if($Role -ne 'receiver'){
    foreach($p in 'TCP','UDP'){
        New-NetFirewallRule -Name "RemoteAudio-LAN-$p" -DisplayName "RemoteAudio LAN $p" -Direction Inbound -Program "$dest\ra-sender.exe" -Protocol $p -LocalPort 47899,47900 -RemoteAddress LocalSubnet -Action Allow -Profile Any|Out-Null
    }
}
if($InstallDriver){
    if(![Environment]::Is64BitOperatingSystem -or [Environment]::OSVersion.Version.Build -lt 22000){throw 'Virtual driver only supported on x64 Windows 11 / Server 2025 or later.'}
    $cat=Join-Path $dest 'driver\virtualaudiodriver.cat'
    $sig=Get-AuthenticodeSignature -LiteralPath $cat
    if($sig.Status -ne 'Valid' -or !$sig.SignerCertificate -or $sig.SignerCertificate.GetNameInfo([Security.Cryptography.X509Certificates.X509NameType]::SimpleName,$false) -ne 'SignPath Foundation'){throw 'Bundled driver signer or signature did not validate; driver was not installed.'}
    $existing=Get-PnpDevice -PresentOnly -ErrorAction SilentlyContinue|Where-Object {$_.FriendlyName -eq 'Virtual Audio Driver by MTT' -and $_.Status -eq 'OK'}
    if(!$existing){
        & "$dest\ra-driver.exe" install "$dest\driver\VirtualAudioDriver.inf"
        if($LASTEXITCODE -ne 0){throw 'Signed virtual driver could not be installed. Retry Setup with driver option off to use existing endpoints.'}
        New-ItemProperty -Path $reg -Name DriverOwned -Value 1 -PropertyType DWord -Force|Out-Null
    }
}
