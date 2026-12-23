# One-line installer: downloads the latest release and runs setup.ps1.
# Private repo: set $env:GH_TOKEN (read-only token). Sender PC: set $env:RA_ROLE='sender'.
$ErrorActionPreference = 'Stop'
[Net.ServicePointManager]::SecurityProtocol = 'Tls12'
$h = @{ 'User-Agent' = 'remote-audio' }
if ($env:GH_TOKEN) { $h.Authorization = "Bearer $env:GH_TOKEN" }
$rel = Invoke-RestMethod -Headers $h https://api.github.com/repos/sepisotoni/remote-audio/releases/latest
$asset = $rel.assets | Where-Object name -like '*windows*.zip' | Select-Object -First 1
if (-not $asset) { throw 'No Windows zip in the latest release.' }
$tmp = Join-Path $env:TEMP "remote-audio-$($rel.tag_name)"
Remove-Item $tmp -Recurse -Force -ErrorAction SilentlyContinue
New-Item -ItemType Directory $tmp | Out-Null
Invoke-WebRequest -UseBasicParsing -Headers ($h + @{ Accept = 'application/octet-stream' }) $asset.url -OutFile "$tmp\pkg.zip"
Expand-Archive "$tmp\pkg.zip" "$tmp\pkg"
$role = if ($env:RA_ROLE) { $env:RA_ROLE } else { 'receiver' }
powershell -NoProfile -ExecutionPolicy Bypass -File "$tmp\pkg\setup.ps1" -Role $role
if ($LASTEXITCODE -ne 0) { throw "Setup failed (are you in an administrator PowerShell?)" }
