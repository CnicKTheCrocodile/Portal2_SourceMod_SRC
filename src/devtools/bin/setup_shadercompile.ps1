# setup_shadercompile.ps1 - portal2_src
# Downloads SCell555's standalone ShaderCompile (https://github.com/SCell555/ShaderCompile)
# into src\devtools\bin, once. No Perl, no DirectX SDK, no Valve shadercompile needed.
$ErrorActionPreference = 'Stop'
$BinDir = $PSScriptRoot
$Exe = Join-Path $BinDir 'ShaderCompile235.exe'
if (Test-Path $Exe) { Write-Host "ShaderCompile already present: $Exe"; exit 0 }

$Tag = 'build_235_20231013.2'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
$ProgressPreference = 'SilentlyContinue'
$Release = Invoke-RestMethod -Uri "https://api.github.com/repos/SCell555/ShaderCompile/releases/tags/$Tag" -Headers @{ 'User-Agent' = 'portal2_src' }
$Asset = $Release.assets | Where-Object { $_.name -match '\.(zip|7z)$' } | Select-Object -First 1
if (-not $Asset) { throw "No archive found in ShaderCompile release $Tag" }

$Tmp = Join-Path $env:TEMP ('shadercompile_dl_' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force -Path $Tmp | Out-Null
$Archive = Join-Path $Tmp $Asset.name
Write-Host "Downloading $($Asset.name) ..."
Invoke-WebRequest -Uri $Asset.browser_download_url -OutFile $Archive -Headers @{ 'User-Agent' = 'portal2_src' }

Write-Host "Extracting ..."
$Out = Join-Path $Tmp 'x'
New-Item -ItemType Directory -Force -Path $Out | Out-Null
# tar.exe (Windows 10+) reads both .zip and .7z
& tar.exe -xf $Archive -C $Out
if ($LASTEXITCODE -ne 0) { throw "Extraction failed: $Archive" }

$Found = Get-ChildItem -Path $Out -Recurse -Filter 'ShaderCompile.exe' | Select-Object -First 1
if (-not $Found) { throw "ShaderCompile.exe not found in $($Asset.name)" }
Copy-Item $Found.FullName $Exe -Force
Remove-Item $Tmp -Recurse -Force
Write-Host "ShaderCompile installed: $Exe"
