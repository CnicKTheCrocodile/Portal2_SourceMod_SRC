# buildshaders.ps1 - portal2_src
# Perl-free replacement for buildshaders.bat + updateshaders.pl + fxc_prep.pl +
# copyshaderincfiles.pl + uniqifylist.pl + copyshaders.pl (PC / .fxc shaders only).
#
# For each .fxc listed in <ListName>.txt it:
#   1. parses the STATIC / DYNAMIC / SKIP / CENTROID combo declarations,
#   2. writes fxctmp9_tmp\<shader>.inc and publishes it to fxctmp9\,
#   3. writes the shadercompile work list (filelist.txt, uniquefilestocopy.txt),
# then runs shadercompile.exe once and copies the resulting .vcs files
# (with the source CRC patched in) to <GameDir>\shaders\fxc.
#
# Usage (from materialsystem\stdshaders):
#   powershell -ExecutionPolicy Bypass -File ..\..\devtools\bin\buildshaders.ps1 `
#       -ListName stdshader_dx9_20b -GameDir <mod dir> -SrcDir <src dir> -BinDir <dir of shadercompile.exe>

param(
    [Parameter(Mandatory=$true)][string]$ListName,
    [Parameter(Mandatory=$true)][string]$GameDir,
    [Parameter(Mandatory=$true)][string]$SrcDir,
    [Parameter(Mandatory=$true)][string]$BinDir,
    [switch]$IncOnly          # only generate the .inc files (no .vcs compilation)
)

$ErrorActionPreference = 'Stop'
$ShaderDir = (Get-Location).Path
$Utf8NoBom = New-Object System.Text.UTF8Encoding($false)
$Latin1    = [System.Text.Encoding]::GetEncoding(28591)

function Write-TextFile([string]$path, [string]$text) {
    [System.IO.File]::WriteAllText($path, $text, $Latin1)
}

# ---------------------------------------------------------------------------
# Shader list (same rules as valve_perl_helpers.pl LoadShaderListFile)
# ---------------------------------------------------------------------------
function Get-ShaderList([string]$listFile) {
    $result = New-Object System.Collections.Generic.List[string]
    foreach ($raw in [System.IO.File]::ReadAllLines($listFile)) {
        $line = ($raw -replace '//.*$', '').Trim()
        if ($line -eq '') { continue }
        if ($line -notmatch '\.(fxc|vsh|psh)') { continue }
        if ($line -match '-----(.*)$') { $base = $Matches[1] }
        else { $base = $line -replace '\.(fxc|vsh|psh)', '' }
        if ($base -match '_ps2x') {
            $result.Add("$line-----" + ($base -replace '_ps2x', '_ps20'))
            $result.Add("$line-----" + ($base -replace '_ps2x', '_ps20b'))
        }
        elseif ($base -match '_vsxx') {
            $result.Add("$line-----" + ($base -replace '_vsxx', '_vs20'))
        }
        else {
            $result.Add("$line-----$base")
        }
    }
    return $result
}

# ---------------------------------------------------------------------------
# File reading with #include expansion (fxc_prep.pl ReadInputFile)
# ---------------------------------------------------------------------------
function Read-WithIncludes([string]$file) {
    $out = New-Object System.Collections.Generic.List[string]
    $path = Join-Path $ShaderDir $file
    if (-not (Test-Path $path)) { return ,$out }   # like Perl: a missing include is ignored
    foreach ($line in [System.IO.File]::ReadAllLines($path, $Latin1)) {
        if ($line -match '#include\s+"(.*)"') {
            foreach ($l in (Read-WithIncludes $Matches[1])) { $out.Add($l) }
        } else {
            $out.Add($line)
        }
    }
    return ,$out
}

# Text used for the source CRC (copyshaders.pl ReadInputFileWithIncludes, LF line endings)
function Get-SourceTextForCrc([string]$file) {
    $sb = New-Object System.Text.StringBuilder
    $path = Join-Path $ShaderDir $file
    if (-not (Test-Path $path)) { return '' }
    foreach ($line in [System.IO.File]::ReadAllLines($path, $Latin1)) {
        if ($line -match '#include\s+"(.*)"') { [void]$sb.Append((Get-SourceTextForCrc $Matches[1])) }
        else { [void]$sb.Append($line).Append("`n") }
    }
    return $sb.ToString()
}

# Recursive list of included files (updateshaders.pl GetAsmShaderDependencies)
function Get-Dependencies([string]$file, [hashtable]$seen) {
    $path = Join-Path $ShaderDir $file
    if (-not (Test-Path $path)) { return }
    foreach ($line in [System.IO.File]::ReadAllLines($path, $Latin1)) {
        if ($line -match '^\s*#\s*include\s+"(.*)"') {
            $dep = $Matches[1]
            if (-not $seen.ContainsKey($dep)) {
                $seen[$dep] = $true
                Get-Dependencies $dep $seen
            }
        }
    }
}

# ---------------------------------------------------------------------------
# CRC32 (same as Perl String::CRC32 / zlib)
# ---------------------------------------------------------------------------
$script:CrcTable = $null
function Get-Crc32([byte[]]$bytes) {
    if ($null -eq $script:CrcTable) {
        $script:CrcTable = New-Object 'uint32[]' 256
        for ($n = 0; $n -lt 256; $n++) {
            [uint32]$c = $n
            for ($k = 0; $k -lt 8; $k++) {
                if ($c -band 1) { $c = [uint32](0xEDB88320 -bxor ($c -shr 1)) } else { $c = [uint32]($c -shr 1) }
            }
            $script:CrcTable[$n] = $c
        }
    }
    [uint32]$crc = 0xFFFFFFFF
    foreach ($b in $bytes) {
        $crc = [uint32]($script:CrcTable[($crc -bxor $b) -band 0xFF] -bxor ($crc -shr 8))
    }
    return [uint32]($crc -bxor 0xFFFFFFFF)
}

# ---------------------------------------------------------------------------
# Shader model from the target name (fxc_prep.pl GetShaderType)
# ---------------------------------------------------------------------------
function Get-ShaderModel([string]$base) {
    if ($base -match 'ps30')  { return 'ps_3_0' }
    if ($base -match 'ps20b') { return 'ps_2_b' }
    if ($base -match 'ps20')  { return 'ps_2_0' }
    if ($base -match 'ps14')  { return 'ps_1_4' }
    if ($base -match 'ps11')  { return 'ps_1_1' }
    if ($base -match 'vs30')  { return 'vs_3_0' }
    if ($base -match 'vs20')  { return 'vs_2_0' }
    if ($base -match 'vs14')  { return 'vs_1_1' }
    if ($base -match 'vs11')  { return 'vs_1_1' }
    throw "Unknown shader model for '$base'"
}

# ---------------------------------------------------------------------------
# fxc_prep.pl port: writes the .inc file and appends to filelistgen.txt
# ---------------------------------------------------------------------------
function Invoke-FxcPrep([string]$fxcFile, [string]$base, [bool]$produceVcs) {
    $lines = Read-WithIncludes $fxcFile

    $statics  = New-Object System.Collections.Generic.List[object]
    $dynamics = New-Object System.Collections.Generic.List[object]

    $psver = $null; $vsver = $null
    if ($base -match '_ps(\d+\w?)$') { $psver = $Matches[1] }
    if ($base -match '_vs(\d+\w?)$') { $vsver = $Matches[1] }

    # Pass 1: line filtering (modifies the lines, like the Perl foreach alias) + combos
    for ($i = 0; $i -lt $lines.Count; $i++) {
        $line = $lines[$i]
        if ($line -match '\[CONSOLE\]')  { $line = '' }
        if ($line -match '\[XBOX\]')     { $line = '' }
        if ($line -match '\[SONYPS3\]')  { $line = '' }
        if ($line -match '\[!SFM\]')     { $line = '' }   # Valve builds with $g_sfm = 1
        if ($psver -and ($line -match '(?i)\[ps\d+\w?\]') -and ($line -notmatch "(?i)\[ps$psver\]")) { $line = '' }
        if ($vsver -and ($line -match '(?i)\[vs\d+\w?\]') -and ($line -notmatch "(?i)\[vs$vsver\]")) { $line = '' }

        $init = ''
        if ($line -match '\[\s*=\s*([^\]]+)\]') { $init = $Matches[1] }

        # remove the first [...] group only (Perl s/// without /g)
        $line = ([regex]'\[[^\[\]]*\]').Replace($line, '', 1)
        $lines[$i] = $line
        if ($line -match '^\s*$') { continue }

        if ($line -match '^\s*//\s*STATIC\s*:\s*"(.*)"\s+"(\d+)\.\.(\d+)"') {
            $statics.Add([pscustomobject]@{ Name = $Matches[1]; Min = [long]$Matches[2]; Max = [long]$Matches[3]; Init = $init })
        }
        elseif ($line -match '^\s*//\s*DYNAMIC\s*:\s*"(.*)"\s+"(\d+)\.\.(\d+)"') {
            $dynamics.Add([pscustomobject]@{ Name = $Matches[1]; Min = [long]$Matches[2]; Max = [long]$Matches[3]; Init = $init })
        }
    }

    # Pass 2: SKIP statements
    $skips = New-Object System.Collections.Generic.List[string]
    $skipCode = ''
    foreach ($line in $lines) {
        if ($line -match '^\s*//\s*SKIP\s*:\s*(.*)$') {
            $s = $Matches[1].TrimEnd("`r")
            $skipCode += "(" + $s + ")||"
            $skips.Add($s)
        }
    }
    if ($skips.Count) { $skipCode = ($skipCode + "0") -replace "`n", '' } else { $skipCode = "0" }

    # Pass 3: CENTROID statements
    $centroidMask = 0
    $centroidSeen = @{}
    foreach ($line in $lines) {
        if ($line -match '^\s*//\s*CENTROID\s*:\s*TEXCOORD(\d+)\s*$') {
            $centroidSeen[[int]$Matches[1]] = $true
        }
    }
    foreach ($r in $centroidSeen.Keys) { $centroidMask += [long](1 -shl $r) }

    [long]$numDynamic = 1
    foreach ($d in $dynamics) { $numDynamic *= ($d.Max - $d.Min + 1) }
    [long]$numCombos = $numDynamic
    foreach ($s in $statics) { $numCombos *= ($s.Max - $s.Min + 1) }

    $model = Get-ShaderModel $base

    # ---- filelistgen.txt block ----
    if ($produceVcs) {
        $f = New-Object System.Text.StringBuilder
        [void]$f.Append("**** generated by fxc_prep.pl ****`n")
        [void]$f.Append("#BEGIN $base`n")
        [void]$f.Append("$fxcFile`n")
        [void]$f.Append("#DEFINES-D:`n")
        foreach ($d in $dynamics) { [void]$f.Append("$($d.Name)=$($d.Min)..$($d.Max)`n") }
        [void]$f.Append("#DEFINES-S:`n")
        foreach ($s in $statics) { [void]$f.Append("$($s.Name)=$($s.Min)..$($s.Max)`n") }
        [void]$f.Append("#SKIP:`n")
        [void]$f.Append("$skipCode`n")
        [void]$f.Append("#COMMAND:`n")
        [void]$f.Append("fxc.exe /DTOTALSHADERCOMBOS=$numCombos /DCENTROIDMASK=$centroidMask /DNUMDYNAMICCOMBOS=$numDynamic /DFLAGS=0x0 `n")
        [void]$f.Append("/Dmain=main /Emain /T$model /DSHADER_MODEL_$($model.ToUpper())=1 /nologo /Foshader.o $fxcFile>output.txt 2>&1`n")
        [void]$f.Append("#END`n")
        [void]$f.Append("**** end ****`n")
        [System.IO.File]::AppendAllText((Join-Path $ShaderDir 'filelistgen.txt'), ($f.ToString() -replace "`n", "`r`n"), $Latin1)
    }

    # ---- .inc file ----
    $lower  = $base.ToLower()
    $prefix = if ($model -match '^vs') { 'vsh_' } else { 'psh_' }
    $o = New-Object System.Text.StringBuilder

    [void]$o.Append("// ALL SKIP STATEMENTS THAT AFFECT THIS SHADER!!!`n")
    foreach ($s in $skips) { [void]$o.Append("// $s`n") }

    function Add-HelperVar($sb, $v) {
        $n = $v.Name
        [void]$sb.Append("private:`n`tint m_n$n;`n#ifdef _DEBUG`n`tbool m_b$n;`n#endif`npublic:`n")
        [void]$sb.Append("`tvoid Set$n( int i )`n`t{`n`t`tAssert( i >= $($v.Min) && i <= $($v.Max) );`n`t`tm_n$n = i;`n#ifdef _DEBUG`n`t`tm_b$n = true;`n#endif`n`t}`n")
        [void]$sb.Append("`tvoid Set$n( bool i )`n`t{`n`t`tAssert( ( i ? 1 : 0 ) >= $($v.Min) && ( i ? 1 : 0 ) <= $($v.Max) );`n`t`tm_n$n = i ? 1 : 0;`n#ifdef _DEBUG`n`t`tm_b$n = true;`n#endif`n`t}`n")
    }
    function Add-Ctor($sb, $vars) {
        foreach ($v in $vars) {
            if ($v.Init.Length) {
                [void]$sb.Append("#ifdef _DEBUG`n`t`tm_b$($v.Name) = true;`n#endif // _DEBUG`n`t`tm_n$($v.Name) = $($v.Init);`n")
            } else {
                [void]$sb.Append("#ifdef _DEBUG`n`t`tm_b$($v.Name) = false;`n#endif // _DEBUG`n`t`tm_n$($v.Name) = 0;`n")
            }
        }
    }

    # static class
    $cls = "${lower}_Static_Index"
    [void]$o.Append("#include `"shaderlib/cshader.h`"`n")
    [void]$o.Append("class $cls`n{`n")
    foreach ($v in $statics) { Add-HelperVar $o $v }
    [void]$o.Append("public:`n")
    [void]$o.Append("`t// CONSTRUCTOR`n`t$cls( IShaderShadow *pShaderShadow, IMaterialVar **params )`n`t{`n")
    Add-Ctor $o $statics
    [void]$o.Append("`t}`n`tint GetIndex()`n`t{`n")
    [void]$o.Append("`t`t// Asserts to make sure that we aren't using any skipped combinations.`n")
    [void]$o.Append("`t`t// Asserts to make sure that we are setting all of the combination vars.`n")
    [void]$o.Append("#ifdef _DEBUG`n")
    if ($statics.Count) {
        [void]$o.Append("`t`tbool bAllStaticVarsDefined = " + (($statics | ForEach-Object { "m_b$($_.Name)" }) -join ' && ') + ";`n")
        [void]$o.Append("`t`tAssert( bAllStaticVarsDefined );`n")
    }
    [void]$o.Append("#endif // _DEBUG`n")
    [void]$o.Append("`t`treturn ")
    [long]$scale = $numDynamic
    foreach ($v in $statics) {
        [void]$o.Append("( $scale * m_n$($v.Name) ) + ")
        $scale *= ($v.Max - $v.Min + 1)
    }
    [void]$o.Append("0;`n")
    $tooMany = ($scale -gt 0x7fffffff)
    [void]$o.Append("`t}`n};`n")
    [void]$o.Append("#define shaderStaticTest_$lower ")
    foreach ($v in $statics) { if (-not $v.Init.Length) { [void]$o.Append("${prefix}forgot_to_set_static_$($v.Name) + ") } }
    [void]$o.Append("0`n")

    # dynamic class
    $cls = "${lower}_Dynamic_Index"
    [void]$o.Append("class $cls`n{`n")
    foreach ($v in $dynamics) { Add-HelperVar $o $v }
    [void]$o.Append("public:`n")
    [void]$o.Append("`t// CONSTRUCTOR`n`t$cls( IShaderDynamicAPI *pShaderAPI )`n`t{`n")
    Add-Ctor $o $dynamics
    [void]$o.Append("`t}`n`tint GetIndex()`n`t{`n")
    [void]$o.Append("`t`t// Asserts to make sure that we aren't using any skipped combinations.`n")
    [void]$o.Append("`t`t// Asserts to make sure that we are setting all of the combination vars.`n")
    [void]$o.Append("#ifdef _DEBUG`n")
    if ($dynamics.Count) {
        [void]$o.Append("`t`tbool bAllDynamicVarsDefined = " + (($dynamics | ForEach-Object { "m_b$($_.Name)" }) -join ' && ') + ";`n")
        [void]$o.Append("`t`tAssert( bAllDynamicVarsDefined );`n")
    }
    [void]$o.Append("#endif // _DEBUG`n")
    [void]$o.Append("`t`treturn ")
    [long]$scale = 1
    foreach ($v in $dynamics) {
        [void]$o.Append("( $scale * m_n$($v.Name) ) + ")
        $scale *= ($v.Max - $v.Min + 1)
    }
    [void]$o.Append("0;`n`t}`n};`n")
    [void]$o.Append("#define shaderDynamicTest_$lower ")
    foreach ($v in $dynamics) { if (-not $v.Init.Length) { [void]$o.Append("${prefix}forgot_to_set_dynamic_$($v.Name) + ") } }
    [void]$o.Append("0`n")

    # combo information for skipped-combo diagnostics
    if ($dynamics.Count) {
        [void]$o.Append("`nstatic const ShaderComboInformation_t s_DynamicComboArray_$base[$($dynamics.Count)] = `n{`n")
        foreach ($v in $dynamics) { [void]$o.Append("`t{ `"$($v.Name)`", $($v.Min), $($v.Max) },`n") }
        [void]$o.Append("};`n")
    }
    if ($statics.Count) {
        [void]$o.Append("`nstatic const ShaderComboInformation_t s_StaticComboArray_$base[$($statics.Count)] = `n{`n")
        foreach ($v in $statics) { [void]$o.Append("`t{ `"$($v.Name)`", $($v.Min), $($v.Max) },`n") }
        [void]$o.Append("};`n")
    }
    [void]$o.Append("static const ShaderComboSemantics_t ${base}_combos =`n{`n`t`"$base`", ")
    if ($dynamics.Count) { [void]$o.Append("s_DynamicComboArray_$base, $($dynamics.Count), ") } else { [void]$o.Append("NULL, 0, ") }
    if ($statics.Count)  { [void]$o.Append("s_StaticComboArray_$base, $($statics.Count) ") }   else { [void]$o.Append("NULL, 0 ") }
    [void]$o.Append("`n};`n")
    [void]$o.Append("`nclass ConstructMe_$base`n{`npublic:`n`tConstructMe_$base()`n`t{`n")
    [void]$o.Append("`t`tGetShaderDLL()->AddShaderComboInformation( &${base}_combos );`n`t}`n};`n")
    [void]$o.Append("`nstatic ConstructMe_$base s_ConstructMe_$base;`n")

    $tmpDir = Join-Path $ShaderDir 'fxctmp9_tmp'
    $incTmp = Join-Path $tmpDir "$base.inc"
    if ($tooMany) {
        if (Test-Path $incTmp) { Remove-Item $incTmp -Force }
        Write-Host "ERROR: too many combos in $fxcFile ($scale > 2147483647)!" -ForegroundColor Red
        return
    }
    Write-TextFile $incTmp ($o.ToString() -replace "`n", "`r`n")

    # publish to fxctmp9 (copyshaderincfiles.pl) only when it changed
    $incDst = Join-Path (Join-Path $ShaderDir 'fxctmp9') "$base.inc"
    $newText = [System.IO.File]::ReadAllText($incTmp, $Latin1)
    if (-not (Test-Path $incDst) -or ([System.IO.File]::ReadAllText($incDst, $Latin1) -ne $newText)) {
        if (Test-Path $incDst) { Set-ItemProperty $incDst -Name IsReadOnly -Value $false }
        Copy-Item $incTmp $incDst -Force
    }
}

# ===========================================================================
# Main
# ===========================================================================
$listFile = Join-Path $ShaderDir "$ListName.txt"
if (-not (Test-Path $listFile)) { throw "List file not found: $listFile" }

foreach ($d in @('fxctmp9', 'fxctmp9_tmp', 'shaders', 'shaders\fxc')) {
    New-Item -ItemType Directory -Force -Path (Join-Path $ShaderDir $d) | Out-Null
}
foreach ($f in @('filelistgen.txt', 'filelist.txt', 'filestocopy.txt', 'uniquefilestocopy.txt')) {
    $p = Join-Path $ShaderDir $f
    if (Test-Path $p) { Remove-Item $p -Force }
}

$shaders = Get-ShaderList $listFile
$fxcShaders = @($shaders | Where-Object { $_ -match '\.fxc-----' })
$skipped = @($shaders | Where-Object { $_ -notmatch '\.fxc-----' })
if ($skipped.Count) {
    Write-Host "Skipping $($skipped.Count) assembly shader(s) (.vsh/.psh), not handled by this script:" -ForegroundColor Yellow
    $skipped | ForEach-Object { Write-Host "   $_" }
}

Write-Host "Preparing $($fxcShaders.Count) shader target(s) from $ListName.txt ..."
$filesToCopy = New-Object 'System.Collections.Generic.SortedSet[string]' ([System.StringComparer]::Ordinal)
$n = 0
foreach ($entry in $fxcShaders) {
    $n++
    $src  = $entry -replace '-----.*$', ''
    $base = $entry -replace '^.*-----', ''
    if (-not (Test-Path (Join-Path $ShaderDir $src))) {
        Write-Host "  missing source: $src" -ForegroundColor Red
        continue
    }
    Write-Progress -Activity "fxc_prep ($ListName)" -Status $base -PercentComplete (100 * $n / $fxcShaders.Count)
    Invoke-FxcPrep $src $base (-not $IncOnly)
    [void]$filesToCopy.Add($src)
    $deps = @{}
    Get-Dependencies $src $deps
    foreach ($k in $deps.Keys) { [void]$filesToCopy.Add($k) }
}
Write-Progress -Activity "fxc_prep ($ListName)" -Completed
Write-Host "Generated .inc files in fxctmp9"
if ($IncOnly) { exit 0 }

# ---- work list for shadercompile ----
$BinDir = (Resolve-Path $BinDir).Path
# shadercompile prepends -shaderpath to every entry: paths must be relative to the shader dir
function Get-RelativePath([string]$from, [string]$to) {
    $fromUri = New-Object System.Uri(($from.TrimEnd('\') + '\'))
    $toUri   = New-Object System.Uri($to)
    return [System.Uri]::UnescapeDataString($fromUri.MakeRelativeUri($toUri).ToString()).Replace('/', '\')
}
# Tools (shadercompile.exe, its dll, tier0, vstdlib, dx_proxy) are already in -BinDir:
# they are not listed, so shadercompile does not copy them to a temp folder.
Write-TextFile (Join-Path $ShaderDir 'uniquefilestocopy.txt') ((($filesToCopy) -join "`r`n") + "`r`n")
Copy-Item (Join-Path $ShaderDir 'filelistgen.txt') (Join-Path $ShaderDir 'filelist.txt') -Force

# ---- compile ----
Write-Host "Running shadercompile ..."
Push-Location $BinDir
try {
    & (Join-Path $BinDir 'shadercompile.exe') -nompi -allowdebug -shaderpath $ShaderDir
    if ($LASTEXITCODE -ne 0) {
        Write-Host "shadercompile failed (exit code $LASTEXITCODE)." -ForegroundColor Red
        exit 1
    }
}
finally { Pop-Location }

# ---- publish .vcs (copyshaders.pl) ----
$outDir = Join-Path $GameDir 'shaders\fxc'
New-Item -ItemType Directory -Force -Path $outDir | Out-Null
$copied = 0; $missing = 0
foreach ($entry in $fxcShaders) {
    $src  = $entry -replace '-----.*$', ''
    $base = $entry -replace '^.*-----', ''
    $vcs  = Join-Path $ShaderDir "shaders\fxc\$base.vcs"
    if (-not (Test-Path $vcs)) { $missing++; Write-Host "  not built: $base.vcs" -ForegroundColor Red; continue }

    # patch the CRC32 of the source (with includes) at offset 24
    $crc = Get-Crc32 ($Latin1.GetBytes((Get-SourceTextForCrc $src)))
    $bytes = [System.IO.File]::ReadAllBytes($vcs)
    [BitConverter]::GetBytes([uint32]$crc).CopyTo($bytes, 24)
    [System.IO.File]::WriteAllBytes($vcs, $bytes)

    $dst = Join-Path $outDir "$base.vcs"
    if (Test-Path $dst) { Set-ItemProperty $dst -Name IsReadOnly -Value $false }
    Copy-Item $vcs $dst -Force
    $copied++
}
Write-Host "$copied .vcs file(s) copied to $outDir ($missing missing)"
