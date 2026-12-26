# Original desktop user only. Preserve saved pairing unless reset explicitly selected.
param([switch]$Reset,[switch]$Uninstall,[switch]$NoStart)
$ErrorActionPreference='Stop'
$state=Join-Path $env:LOCALAPPDATA 'RemoteAudio'
if($Uninstall -and (Test-Path "$PSScriptRoot\RemoteAudioSettings.exe")){
    Start-Process -FilePath "$PSScriptRoot\RemoteAudioSettings.exe" -ArgumentList '--cleanup' -Wait -WindowStyle Hidden
}
if($Reset -and (Test-Path -LiteralPath $state)){
    foreach($name in 'host.json','host.ini','receiver.ini','mic-host.ini','mic-receiver.ini','host.pid','mic-host.pid','sender.log','mic-sender.log','tray-status.log','mic-tray-status.log'){
        Remove-Item -LiteralPath (Join-Path $state $name) -ErrorAction SilentlyContinue
    }
    foreach($dir in 'pairing-host','pairing-client','pairing-mic-host','pairing-mic-client'){
        $path=Join-Path $state $dir
        foreach($name in 'paired-hosts','paired-clients','identity','last'){Remove-Item -LiteralPath (Join-Path $path $name) -ErrorAction SilentlyContinue}
        # Only remove empty directories; never delete unknown items recursively.
        if((Test-Path -LiteralPath $path) -and !(Get-ChildItem -LiteralPath $path -Force)){Remove-Item -LiteralPath $path}
    }
}
if($Uninstall){return}
$null=New-Item -ItemType Directory -Force $state
# v0.3.x used host.json; migrate known fields with explicit recording setting retained.
$legacy=Join-Path $state 'host.json'
$new=Join-Path $state 'host.ini'
if((Test-Path -LiteralPath $legacy) -and !(Test-Path -LiteralPath $new)){
    $c=Get-Content -LiteralPath $legacy -Raw|ConvertFrom-Json
    function SafeValue([string]$s){if($s -match '[\r\n"]'){throw 'Invalid legacy configuration value.'};$s}
    @('[host]','ready=1',"device=$(SafeValue $c.device)","input=$(SafeValue $c.input)","bind=$(SafeValue $c.bind)","capturePermission=$([int][bool]$c.input)","followVolume=$([int][bool]$c.followVolume)")|Set-Content -LiteralPath $new -Encoding Unicode
    # A successfully migrated file contains the same non-secret settings.
    Remove-Item -LiteralPath $legacy
}
# Clear stale PID pointers left by the previous installation after machine preflight.
Remove-Item -LiteralPath (Join-Path $state 'host.pid'),(Join-Path $state 'mic-host.pid') -ErrorAction SilentlyContinue
# --sync always updates role-aware sign-in links; optional launch suppressed in CI.
$arg=if($NoStart){'--sync-only'}else{'--sync'}
$p=Start-Process -FilePath "$PSScriptRoot\RemoteAudioSettings.exe" -ArgumentList $arg -Wait -PassThru -WindowStyle Hidden
if($p.ExitCode -ne 0){throw 'User configuration synchronization failed.'}
