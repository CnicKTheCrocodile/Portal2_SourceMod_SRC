# Replaces texttoarray.pl (no Perl needed)
# Usage: texttoarray.ps1 <input file> <array name> <output .h file>
param([string]$InFile, [string]$Name, [string]$OutFile)
$data = [System.IO.File]::ReadAllBytes($InFile)
$sb = New-Object System.Text.StringBuilder
[void]$sb.Append("static unsigned char $Name[] = {`n    ")
for ($i = 0; $i -lt $data.Length; $i++) {
    [void]$sb.Append(('0x{0:x2},' -f $data[$i]))
    if (($i % 20) -eq 19) { [void]$sb.Append("`n    ") }
}
[void]$sb.Append("0x00`n};`n")
$dir = Split-Path -Parent $OutFile
if ($dir -and -not (Test-Path $dir)) { New-Item -ItemType Directory -Path $dir | Out-Null }
[System.IO.File]::WriteAllText($OutFile, $sb.ToString())
