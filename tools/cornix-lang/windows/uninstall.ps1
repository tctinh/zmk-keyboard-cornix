Get-Process cornix-lang, cornix-lang-hidden -ErrorAction SilentlyContinue | Stop-Process -Force -PassThru | Wait-Process
Remove-ItemProperty 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run' 'cornix-lang' -ErrorAction SilentlyContinue
foreach ($file in 'cornix-lang.exe', 'cornix-lang-hidden.exe') {
    Remove-Item "$env:LOCALAPPDATA\cornix-lang\$file" -ErrorAction SilentlyContinue
}
Remove-Item "$env:LOCALAPPDATA\cornix-lang" -ErrorAction SilentlyContinue
Write-Host 'Removed.'
