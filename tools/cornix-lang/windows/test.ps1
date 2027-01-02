# For GitHub's Windows computers, which have no dongle: pretends to be OpenKey and UniKey.
$ErrorActionPreference = 'Stop'
$exe = "$env:LOCALAPPDATA\cornix-lang\cornix-lang.exe"
Add-Type -ReferencedAssemblies System.Windows.Forms, System.Drawing @'
using System; using System.Drawing; using System.Runtime.InteropServices; using System.Windows.Forms;
public static class Fake {
    delegate IntPtr Proc(IntPtr w, uint m, IntPtr a, IntPtr b);
    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
    struct Class { public uint Style; public IntPtr Proc; public int A, B; public IntPtr Instance, Icon, Cursor, Brush; public string Menu, Name; }
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern ushort RegisterClass(ref Class c);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)]
    static extern IntPtr CreateWindowEx(uint x, string c, string t, uint s, int a, int b, int w, int h, IntPtr p, IntPtr m, IntPtr i, IntPtr l);
    [DllImport("user32.dll")] public static extern bool DestroyWindow(IntPtr w);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern IntPtr DefWindowProc(IntPtr w, uint m, IntPtr a, IntPtr b);
    static readonly Proc proc = DefWindowProc;
    public static IntPtr Window(string name) {
        var c = new Class { Name = name, Proc = Marshal.GetFunctionPointerForDelegate(proc) };
        RegisterClass(ref c);
        return CreateWindowEx(0, name, "", 0, 0, 0, 0, 0, IntPtr.Zero, IntPtr.Zero, IntPtr.Zero, IntPtr.Zero);
    }

}
'@
function Expect($name, $wanted) {
    # FindWindow and the taskbar need this program to answer messages meanwhile.
    $job = Start-Process $exe '--status' -NoNewWindow -PassThru -RedirectStandardOutput status.txt
    while (-not $job.HasExited) { [System.Windows.Forms.Application]::DoEvents(); Start-Sleep -Milliseconds 20 }
    $text = Get-Content status.txt -Raw
    if ($text -notmatch $wanted) { Write-Host $text; throw "$name`: expected $wanted" }
    Write-Host "ok: $name"
}
Expect 'nothing running' 'Language: not (Vietnamese|known)'

$key = 'HKCU:\SOFTWARE\TuyenMai\OpenKey'
New-Item $key -Force | Out-Null
$window = [Fake]::Window('OpenKeyVietnameseInputMethod')
Set-ItemProperty $key vLanguage 1 -Type DWord; Expect 'OpenKey on' '(?s)OpenKey: Vietnamese.*Language: Vietnamese'
Set-ItemProperty $key vLanguage 0 -Type DWord; Expect 'OpenKey off' 'OpenKey: not Vietnamese'
[void][Fake]::DestroyWindow($window); Remove-Item $key

$window = [Fake]::Window('UniKey MainWnd')
Expect 'UniKey, icon hidden' 'UniKey: its icon is hidden'
[void][Fake]::DestroyWindow($window)

# Explorer can hide icons or retain stale labels in the overflow. Use a real
# Windows button in a separate process to exercise UI Automation and the
# installed helper's tray reader without depending on Explorer preferences.
$ready = Join-Path $env:TEMP ("cornix-" + [guid]::NewGuid())
$tray = Start-Job -ArgumentList $ready -ScriptBlock {
    param($path)
    Add-Type -AssemblyName System.Windows.Forms
    $form = New-Object System.Windows.Forms.Form
    $button = New-Object System.Windows.Forms.Button
    $form.Controls.Add($button)
    $form.Show()
    [System.IO.File]::WriteAllText($path, "$($form.Handle)")
    while ($true) {
        if (Test-Path "$path.next") {
            $button.Text = [System.IO.File]::ReadAllText("$path.next")
            Remove-Item "$path.next"
        }
        [System.Windows.Forms.Application]::DoEvents()
        Start-Sleep -Milliseconds 20
    }
}
try {
    $language = [Reflection.Assembly]::LoadFrom($exe).GetType('Language', $true)
    $reader = $language.GetMethod('ReadTray')
    $deadline = (Get-Date).AddSeconds(30)
    while (!(Test-Path $ready)) {
        if ((Get-Date) -gt $deadline) { Receive-Job $tray; throw 'Test tray did not start' }
        Start-Sleep -Milliseconds 100
    }
    $handle = [IntPtr]([long](Get-Content $ready -Raw))
    foreach ($case in @('Click to turn off Vietnamese mode', $true),
                      @('Click to turn on Vietnamese mode', $false),
                      @('Click to turn off Vietnamese mode', $true),
                      @('Unrelated icon', $null)) {
        [System.IO.File]::WriteAllText("$ready.tmp", $case[0])
        Move-Item "$ready.tmp" "$ready.next"
        $deadline = (Get-Date).AddSeconds(5)
        do {
            Start-Sleep -Milliseconds 100
            $actual = $reader.Invoke($null, @($handle))
        } until ($actual -eq $case[1] -or (Get-Date) -gt $deadline)
        if ($actual -ne $case[1]) { throw "Wrong mode for $($case[0]): '$actual'" }
        Write-Host "ok: $($case[0])"
    }
} finally {
    Stop-Job $tray
    Remove-Job $tray
    Remove-Item $ready, "$ready.tmp", "$ready.next" -ErrorAction SilentlyContinue
}
