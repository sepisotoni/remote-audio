# Run as administrator from the extracted release folder. -Role sender installs the virtual audio driver.
param([ValidateSet('sender','receiver')][string]$Role = 'receiver')
$ErrorActionPreference = 'Stop'
if (-not ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) { throw 'Run this in an administrator PowerShell.' }
$dest = Join-Path $env:ProgramFiles 'RemoteAudio'
New-Item -ItemType Directory -Force $dest | Out-Null
if ((Resolve-Path $PSScriptRoot).Path -ne (Resolve-Path $dest).Path) { Copy-Item "$PSScriptRoot\*" $dest -Recurse -Force }
if ($Role -eq 'sender') {
    if ([Environment]::OSVersion.Version.Build -lt 22000) { throw 'Sender setup needs Windows 11 (build 22000+): the signed driver does not support Windows 10.' }
    $sig = Get-AuthenticodeSignature "$dest\driver\virtualaudiodriver.cat"
    if ($sig.Status -ne 'Valid') { throw "Driver signature is not valid: $($sig.Status)" }
    & "$dest\ra-driver.exe" install "$dest\driver\VirtualAudioDriver.inf"
    if ($LASTEXITCODE -ne 0) { throw 'Driver install failed.' }
    if (-not (Get-NetFirewallRule -DisplayName 'RemoteAudio' -ErrorAction SilentlyContinue)) {
        foreach ($p in 'TCP','UDP') { New-NetFirewallRule -DisplayName 'RemoteAudio' -Direction Inbound -Program "$dest\ra-sender.exe" -Protocol $p -Action Allow -Profile Private,Domain | Out-Null }
    }
    Write-Host "Now pick 'Virtual Audio Driver by MTT' as your output in Sound settings, then run:"
    Write-Host "  & '$dest\ra-sender.exe' --key <passphrase> --device 'Virtual Audio'"
} else {
    Write-Host "Installed. Run:  & '$dest\ra-receiver.exe' <sender-ip> --key <passphrase>"
}
