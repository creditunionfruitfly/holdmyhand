$ErrorActionPreference = "Stop"
$version = if ($env:GITHUB_REF_TYPE -eq "tag") { $env:GITHUB_REF_NAME } else { $env:GITHUB_SHA }
if ($version -notmatch '^(v0\.\d+\.\d+|[0-9a-f]{40})$') { throw "Invalid build version" }
$player = "out/windows/player"
New-Item -ItemType Directory -Force $player, artifacts | Out-Null
foreach ($part in "holdmyhand.exe", "shaders", "licenses", "NOTICES.md", "CREDITS.md") {
    Copy-Item "out/windows/$part" $player -Recurse -Force
}
Get-ChildItem assets -Recurse -File | Where-Object {
    $_.Name -match '\.(pack|rig|hair\.bin|wav|m4a)$' -and $_.Name -notlike '*-full.pack'
} | ForEach-Object {
    $target = Join-Path $player (Resolve-Path $_.FullName -Relative)
    New-Item -ItemType Directory -Force (Split-Path $target) | Out-Null
    Copy-Item $_.FullName $target
}
Compress-Archive -Path "$player/*" -DestinationPath "artifacts/holdmyhand-windows-$version.zip" -Force
