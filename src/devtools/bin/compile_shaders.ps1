# compile_shaders.ps1 - portal2_src
# Builds the shaders of a stdshaders list file with SCell555's ShaderCompile:
#   - .inc files  -> materialsystem\stdshaders\fxctmp9   (buildshaders.ps1 -IncOnly)
#   - .vcs files  -> <GameDir>\shaders\fxc
#
# Usage: compile_shaders.ps1 -ListName stdshader_dx9_20b -Ver 20b -GameDir <mod dir>
param(
    [Parameter(Mandatory=$true)][string]$ListName,
    [Parameter(Mandatory=$true)][ValidateSet('20b','30')][string]$Ver,
    [Parameter(Mandatory=$true)][string]$GameDir,
    [int]$Threads = 0
)
$ErrorActionPreference = 'Stop'
$BinDir    = $PSScriptRoot
$SrcDir    = (Resolve-Path (Join-Path $BinDir '..\..')).Path
$ShaderDir = Join-Path $SrcDir 'materialsystem\stdshaders'
$Exe       = Join-Path $BinDir 'ShaderCompile235.exe'   # SCell555 build 235 (CRC32 c7dfeb7b)

if (-not (Test-Path $Exe)) {
    & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $BinDir 'setup_shadercompile.ps1')
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path $Exe)) { throw "ShaderCompile.exe could not be installed." }
}

Push-Location $ShaderDir
try {
    # 1. .inc files (same format as Valve's fxc_prep.pl)
    & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $BinDir 'buildshaders.ps1') `
        -ListName $ListName -GameDir $GameDir -SrcDir $SrcDir -BinDir $BinDir -IncOnly
    if ($LASTEXITCODE -ne 0) { throw "Generating .inc files failed." }

    # 2. unique .fxc sources of the list
    $sources = New-Object System.Collections.Generic.List[string]
    foreach ($raw in [System.IO.File]::ReadAllLines((Join-Path $ShaderDir "$ListName.txt"))) {
        $line = ($raw -replace '//.*$', '').Trim()
        if ($line -notmatch '\.fxc') { continue }
        $src = $line -replace '-----.*$', ''
        if (-not $sources.Contains($src)) { $sources.Add($src) }
    }

    # 3. compile each source with ShaderCompile (-ver 20b: ps2x->ps20b, vsxx->vs20 ; -ver 30: ps30/vs30)
    $failed = New-Object System.Collections.Generic.List[string]
    $n = 0
    foreach ($src in $sources) {
        $n++
        Write-Host "[$n/$($sources.Count)] $src"
        $cmdArgs = @('-ver', $Ver, '-shaderpath', $ShaderDir)
        if ($Threads -gt 0) { $cmdArgs += @('-threads', "$Threads") }
        $cmdArgs += $src
        & $Exe @cmdArgs 2>&1 | ForEach-Object { Write-Host $_ }
        if ($LASTEXITCODE -ne 0) { $failed.Add($src) }
    }

    # 4. publish the .vcs files
    $outDir = Join-Path $GameDir 'shaders\fxc'
    New-Item -ItemType Directory -Force -Path $outDir | Out-Null
    $built = Join-Path $ShaderDir 'shaders\fxc'
    $copied = 0
    if (Test-Path $built) {
        foreach ($vcs in Get-ChildItem $built -Filter '*.vcs') {
            Copy-Item $vcs.FullName (Join-Path $outDir $vcs.Name) -Force
            $copied++
        }
    }
    Write-Host "$copied .vcs file(s) copied to $outDir"
    if ($failed.Count) {
        Write-Host "$($failed.Count) shader(s) failed:" -ForegroundColor Red
        $failed | ForEach-Object { Write-Host "   $_" -ForegroundColor Red }
        exit 1
    }
}
finally { Pop-Location }
