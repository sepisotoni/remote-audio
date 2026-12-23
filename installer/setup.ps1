# Run as administrator. Installs both programs, shortcuts, firewall rule and (Windows 11) the virtual audio driver.
$ErrorActionPreference = 'Stop'
if (-not ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) { throw 'Run this in an administrator PowerShell.' }
$dest = Join-Path $env:ProgramFiles 'RemoteAudio'
New-Item -ItemType Directory -Force $dest | Out-Null
if ((Resolve-Path $PSScriptRoot).Path -ne (Resolve-Path $dest).Path) { Copy-Item "$PSScriptRoot\*" $dest -Recurse -Force }

if (-not (Get-NetFirewallRule -DisplayName 'RemoteAudio' -ErrorAction SilentlyContinue)) {
    foreach ($p in 'TCP','UDP') { New-NetFirewallRule -DisplayName 'RemoteAudio' -Direction Inbound -Program "$dest\ra-sender.exe" -Protocol $p -Action Allow -Profile Private,Domain | Out-Null }
}

$menu = Join-Path $env:ProgramData 'Microsoft\Windows\Start Menu\Programs\RemoteAudio'
New-Item -ItemType Directory -Force $menu | Out-Null
$shell = New-Object -ComObject WScript.Shell
foreach ($s in @(@('Share this PC (host)','ra-sender.exe'), @('Connect to a PC','ra-receiver.exe'))) {
    $l = $shell.CreateShortcut("$menu\$($s[0]).lnk"); $l.TargetPath = "$dest\$($s[1])"; $l.Save()
    Copy-Item "$menu\$($s[0]).lnk" (Join-Path $env:Public 'Desktop') -Force
}

if ([Environment]::OSVersion.Version.Build -ge 22000) {
    if ((Get-AuthenticodeSignature "$dest\driver\virtualaudiodriver.cat").Status -ne 'Valid') { throw 'Driver signature is not valid.' }
    & "$dest\ra-driver.exe" install "$dest\driver\VirtualAudioDriver.inf"
    if ($LASTEXITCODE -ne 0) { Write-Warning 'Driver install failed. Sharing still works with your normal sound output.' }
    else { Write-Host "Optional: choose 'Virtual Audio Driver by MTT' as your output to silence this PC while sharing." }
} else {
    Write-Host 'This Windows version cannot use the virtual audio driver (needs Windows 11). Sharing uses your normal sound output.'
}
Write-Host "Done. Use 'Share this PC (host)' on one PC and 'Connect to a PC' on the other."
