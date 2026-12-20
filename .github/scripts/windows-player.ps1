$ErrorActionPreference = "Stop"
$version = if ($env:GITHUB_REF_TYPE -eq "tag") { $env:GITHUB_REF_NAME } else { $env:GITHUB_SHA }
if ($version -notmatch '^(v0\.\d+\.\d+|[0-9a-f]{40})$') { throw "Invalid build version" }
$player = node tools/assets.mjs --windows
if ($LASTEXITCODE -ne 0 -or !$player) { throw "Player staging failed" }
New-Item -ItemType Directory -Force artifacts | Out-Null
Compress-Archive -Path "$player/*" -DestinationPath "artifacts/holdmyhand-windows-$version.zip" -Force
