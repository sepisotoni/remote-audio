# Download the release ZIP into an isolated temporary directory and install.
param([switch]$InstallVirtualDriver,[string]$Tag)
$ErrorActionPreference='Stop'
[Net.ServicePointManager]::SecurityProtocol='Tls12'
$headers=@{'User-Agent'='remote-audio'}
if($env:GH_TOKEN){$headers.Authorization="Bearer $env:GH_TOKEN"}
$endpoint=if($Tag){'tags/'+[Uri]::EscapeDataString($Tag)}else{'latest'}
$rel=Invoke-RestMethod -Headers $headers "https://api.github.com/repos/sepisotoni/remote-audio/releases/$endpoint"
$asset=$rel.assets|Where-Object name -eq 'remote-audio-windows-x64.zip'|Select-Object -First 1
if(!$asset){throw 'No Windows ZIP in the selected release.'}
$tmp=Join-Path $env:TEMP ("remote-audio-"+[Guid]::NewGuid().ToString('N'))
$null=New-Item -ItemType Directory $tmp
try{
    $url=if($env:GH_TOKEN){$asset.url}else{$asset.browser_download_url}
    Invoke-WebRequest -UseBasicParsing -Headers ($headers+@{Accept='application/octet-stream'}) -Uri $url -OutFile "$tmp\pkg.zip"
    if($asset.digest -and $asset.digest.StartsWith('sha256:')){
        if((Get-FileHash "$tmp\pkg.zip" -Algorithm SHA256).Hash -ne $asset.digest.Substring(7)){throw 'Release checksum mismatch.'}
    }
    Expand-Archive "$tmp\pkg.zip" "$tmp\pkg"
    & "$tmp\pkg\setup.ps1" -InstallVirtualDriver:$InstallVirtualDriver
}finally{
    if((Resolve-Path -LiteralPath $tmp).Path -eq $tmp -and (Split-Path $tmp -Parent) -eq $env:TEMP){Remove-Item -LiteralPath $tmp -Recurse -Force}
}
