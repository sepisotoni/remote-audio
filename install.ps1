# One command, the same role-aware setup executable as the release download.
param([string]$Tag,[ValidateSet('host','receiver','both')][string]$Role,[switch]$Silent,[switch]$NoDriver,[switch]$ResetConfig,[switch]$NoStart)
$ErrorActionPreference='Stop'
[Net.ServicePointManager]::SecurityProtocol='Tls12'
$headers=@{'User-Agent'='remote-audio'}
if($env:GH_TOKEN){$headers.Authorization="Bearer $env:GH_TOKEN"}
$endpoint=if($Tag){'tags/'+[Uri]::EscapeDataString($Tag)}else{'latest'}
try{$rel=Invoke-RestMethod -Headers $headers "https://api.github.com/repos/sepisotoni/remote-audio/releases/$endpoint"}catch{
    # GitHub hides draft releases from the tag endpoint, even for authenticated CI.
    if(!$Tag -or !$env:GH_TOKEN -or [int]$_.Exception.Response.StatusCode -ne 404){throw}
    $rel=Invoke-RestMethod -Headers $headers 'https://api.github.com/repos/sepisotoni/remote-audio/releases?per_page=100'|Where-Object {$_.draft -and $_.tag_name -eq $Tag}|Select-Object -First 1
    if(!$rel){throw 'Requested release was not found.'}
}
$asset=$rel.assets|Where-Object name -eq 'RemoteAudio-Setup.exe'|Select-Object -First 1
if(!$asset){throw 'No Windows Setup executable in the selected release.'}
$tmp=Join-Path $env:TEMP ("RemoteAudio-Setup-"+[Guid]::NewGuid().ToString('N')+".exe")
try{
    $url=if($env:GH_TOKEN){$asset.url}else{$asset.browser_download_url}
    Invoke-WebRequest -UseBasicParsing -Headers ($headers+@{Accept='application/octet-stream'}) -Uri $url -OutFile $tmp
    if($asset.digest -and $asset.digest.StartsWith('sha256:')){
        if((Get-FileHash $tmp -Algorithm SHA256).Hash -ne $asset.digest.Substring(7)){throw 'Release checksum mismatch.'}
    }
    $argsList=@()
    if($Role){$argsList+="/ROLE=$Role"}
    if($Silent){$argsList+=@('/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART')}
    if($NoDriver){$argsList+='/NODRIVER'}
    if($ResetConfig){$argsList+='/RESETCONFIG'}
    if($NoStart){$argsList+='/NOSTART'}
    if($argsList.Count){$p=Start-Process -FilePath $tmp -ArgumentList $argsList -Wait -PassThru}
    else{$p=Start-Process -FilePath $tmp -Wait -PassThru}
    if($p.ExitCode -ne 0){throw "Setup exited with code $($p.ExitCode)."}
}finally{
    if(Test-Path -LiteralPath $tmp){Remove-Item -LiteralPath $tmp -Force}
}
