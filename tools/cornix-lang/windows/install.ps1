# Builds the helper with the compiler that comes with Windows, and starts it at every
# login, for the current user. It needs no administrator rights.
$ErrorActionPreference = 'Stop'
$net = @("$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319", "$env:WINDIR\Microsoft.NET\Framework\v4.0.30319") |
    Where-Object { Test-Path "$_\csc.exe" } | Select-Object -First 1
if (-not $net) { throw 'The .NET Framework 4 compiler (csc.exe) is missing on this computer.' }

$folder = "$env:LOCALAPPDATA\cornix-lang"
$hidden = "$folder\cornix-lang-hidden.exe"
Get-Process cornix-lang, cornix-lang-hidden -ErrorAction SilentlyContinue | Stop-Process -Force -PassThru | Wait-Process
New-Item -ItemType Directory -Force $folder | Out-Null

# The same program twice: one to ask questions, one that runs without a window.
foreach ($build in @(@('exe', "$folder\cornix-lang.exe"), @('winexe', $hidden))) {
    & "$net\csc.exe" /nologo /optimize /warnaserror /target:$($build[0]) "/out:$($build[1])" "/lib:$net\WPF" `
        /r:System.Management.dll /r:UIAutomationClient.dll /r:UIAutomationTypes.dll /r:WindowsBase.dll `
        "$PSScriptRoot\cornix-lang.cs"
    if ($LASTEXITCODE) { throw 'The helper could not be built.' }
}
$run = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'
if (-not (Test-Path $run)) { New-Item $run -Force | Out-Null } # a new user has none yet
Set-ItemProperty $run 'cornix-lang' "`"$hidden`""
Start-Process $hidden
Write-Host 'Installed. Current state:'
& "$folder\cornix-lang.exe" --status
exit 0
