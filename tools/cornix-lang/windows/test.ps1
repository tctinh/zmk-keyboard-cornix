$ErrorActionPreference = 'Stop'
$exe = "$env:LOCALAPPDATA\cornix-lang\cornix-lang.exe"
$status = & $exe --status
$status
if ($LASTEXITCODE -ne 0 -or !($status -contains 'Language: unsupported on Windows') -or
    !($status -match '^Temperature: (no sensor found|[0-9]+ C )')) { throw 'Unexpected status' }
$reader = [Reflection.Assembly]::LoadFrom($exe).GetType('Temperature', $true).GetMethod('Rounded')
foreach ($case in @(-1,0), @(0,0), @(52.5,53), @(149,149), @(149.9,0), @(150,0)) {
    $actual = $reader.Invoke($null, @([double]$case[0]))
    if ($actual -ne $case[1]) { throw "Unexpected temperature for $($case[0])" }
}
