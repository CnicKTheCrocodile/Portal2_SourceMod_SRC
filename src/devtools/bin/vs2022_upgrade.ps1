# vs2022_upgrade.ps1 - portal2_src lite
# Converts the VPC-generated solution (/2010) to Visual Studio 2022 (v143 toolset)
# and adds the build order (libraries before DLLs).
# Usage: powershell -ExecutionPolicy Bypass -File devtools\bin\vs2022_upgrade.ps1 games.sln
param([Parameter(Mandatory=$true)][string]$Sln)

$ErrorActionPreference = 'Stop'
$utf8Bom = New-Object System.Text.UTF8Encoding($true)
$slnPath = (Resolve-Path $Sln).Path
$slnDir  = Split-Path -Parent $slnPath
$sln     = [IO.File]::ReadAllText($slnPath)

# --- 1. Project list -----------------------------------------------------------
$projRegex = [regex]'Project\("\{[^}]+\}"\)\s*=\s*"([^"]+)",\s*"([^"]+\.vcxproj)",\s*"(\{[^}]+\})"'
$projects = @()
foreach ($m in $projRegex.Matches($sln)) {
    $projects += [pscustomobject]@{ Name = $m.Groups[1].Value; Path = $m.Groups[2].Value; Guid = $m.Groups[3].Value }
}
if ($projects.Count -eq 0) { throw "Aucun projet trouve dans $Sln" }

# --- 2. .vcxproj conversion --------------------------------------------------
foreach ($p in $projects) {
    $file = Join-Path $slnDir $p.Path
    if (-not (Test-Path $file)) { Write-Warning "Introuvable : $file"; continue }
    $x = [IO.File]::ReadAllText($file)

    # v143 toolset in every "Configuration" PropertyGroup
    $x = [regex]::Replace($x, '<PlatformToolset>[^<]*</PlatformToolset>\s*', '')
    $x = [regex]::Replace($x, '(<PropertyGroup[^>]*Label="Configuration"[^>]*>)', '$1' + "`r`n    <PlatformToolset>v143</PlatformToolset>")
    # portal2_src: no compiler warnings (/W0), including per-file settings
    $x = [regex]::Replace($x, '<WarningLevel>[^<]*</WarningLevel>', '<WarningLevel>TurnOffAllWarnings</WarningLevel>')

    # Latest installed Windows 10/11 SDK
    if ($x -notmatch '<WindowsTargetPlatformVersion>') {
        $x = [regex]::Replace($x, '(<PropertyGroup\s+Label="Globals"\s*>)', '$1' + "`r`n    <WindowsTargetPlatformVersion>10.0</WindowsTargetPlatformVersion>")
    }

    # Old third-party .libs (nvtc, S3TC...) without a SAFESEH table: /SAFESEH:NO
    if ($x -notmatch '<ImageHasSafeExceptionHandlers>') {
        $x = [regex]::Replace($x, '(<Link>)', '$1' + "`r`n      <ImageHasSafeExceptionHandlers>false</ImageHasSafeExceptionHandlers>")
    }

    # /Gm no longer exists
    $x = $x -replace '<MinimalRebuild>true</MinimalRebuild>', '<MinimalRebuild>false</MinimalRebuild>'

    $x = $x -replace 'ToolsVersion="4\.0"', 'ToolsVersion="Current"'
    [IO.File]::WriteAllText($file, $x, $utf8Bom)
    Write-Host "  converti : $($p.Path)"
}

# --- 3. Build order -----------------------------------------------------------
function Find-Proj([string]$pattern) { $projects | Where-Object { $_.Name -match $pattern } }

# "Static library" projects (detected from the .vcxproj files)
$libs = @()
$others = @()
foreach ($p in $projects) {
    $file = Join-Path $slnDir $p.Path
    if ((Test-Path $file) -and ((Get-Content $file -Raw) -match '<ConfigurationType>StaticLibrary</ConfigurationType>')) { $libs += $p } else { $others += $p }
}

$deps = @{}
# DLLs and EXEs (client, server, shaders, tools...): after all libraries
foreach ($d in $others) { $deps[$d.Guid] = @($libs | ForEach-Object { $_.Guid }) }
# Libraries that include other libraries
$particles = Find-Proj '^particles$'
if ($particles) { $deps[$particles.Guid] = @((Find-Proj '^bitmap$|^Blobulator$') | ForEach-Object { $_.Guid }) }
$mmbase = Find-Proj '^matchmakingbase$'
if ($mmbase) { $deps[$mmbase.Guid] = @((Find-Proj '^gcsdk$') | ForEach-Object { $_.Guid }) }

foreach ($guid in $deps.Keys) {
    $list = $deps[$guid] | Where-Object { $_ -and $_ -ne $guid }
    if (-not $list) { continue }
    $pattern = '(Project\("\{[^}]+\}"\)\s*=\s*"[^"]+",\s*"[^"]+",\s*"' + [regex]::Escape($guid) + '"\s*\r?\n)((?:(?!EndProject)[\s\S])*?)(EndProject)'
    $sln = [regex]::Replace($sln, $pattern, {
        param($m)
        $body = $m.Groups[2].Value
        $entries = ($list | ForEach-Object { "`t`t$_ = $_" }) -join "`r`n"
        if ($body -match 'ProjectSection\(ProjectDependencies\)') {
            $body = [regex]::Replace($body, '(ProjectSection\(ProjectDependencies\)\s*=\s*postProject\s*\r?\n)', '$1' + $entries + "`r`n")
        } else {
            $body += "`tProjectSection(ProjectDependencies) = postProject`r`n$entries`r`n`tEndProjectSection`r`n"
        }
        return $m.Groups[1].Value + $body + $m.Groups[3].Value
    })
}

# --- 4. VS2022 solution header -------------------------------------------------
$sln = [regex]::Replace($sln, 'Microsoft Visual Studio Solution File, Format Version [0-9.]+\r?\n(# Visual Studio[^\r\n]*\r?\n)?(VisualStudioVersion[^\r\n]*\r?\n)?(MinimumVisualStudioVersion[^\r\n]*\r?\n)?',
    "Microsoft Visual Studio Solution File, Format Version 12.00`r`n# Visual Studio Version 17`r`nVisualStudioVersion = 17.0.31903.59`r`nMinimumVisualStudioVersion = 10.0.40219.1`r`n")
[IO.File]::WriteAllText($slnPath, $sln, $utf8Bom)

Write-Host ""
Write-Host "Solution prete pour Visual Studio 2022 : $Sln ($($projects.Count) projets)"
