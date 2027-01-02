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
    public static NotifyIcon Icon(string label) { return new NotifyIcon { Icon = SystemIcons.Application, Text = label, Visible = true }; }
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
if (Get-Process explorer -ErrorAction SilentlyContinue) {
    # Server 2025 puts new icons in the overflow. Expose it on the test
    # desktop so the helper can read the actual notification area.
    Add-Type -AssemblyName UIAutomationClient, UIAutomationTypes
    function Toggle-Overflow {
        $root = [System.Windows.Automation.AutomationElement]::RootElement
        $scope = [System.Windows.Automation.TreeScope]
        $element = [System.Windows.Automation.AutomationElement]
        $tray = $root.FindFirst($scope::Children, [System.Windows.Automation.PropertyCondition]::new($element::ClassNameProperty, 'Shell_TrayWnd'))
        if (!$tray) { return }
        foreach ($item in $tray.FindAll($scope::Descendants, [System.Windows.Automation.Condition]::TrueCondition)) {
            if ($item.Current.Name -match 'Show hidden icons|Hidden icons menu' -or $item.Current.AutomationId -match 'Chevron') {
                $pattern = $null
                if ($item.TryGetCurrentPattern([System.Windows.Automation.InvokePattern]::Pattern, [ref]$pattern)) {
                    Write-Host "Toggling $($item.Current.Name)"
                    $pattern.Invoke()
                    return
                }
            }
        }
    }
    # Like UniKey: one icon, whose label changes.
    $icon = [Fake]::Icon('Click to turn off Vietnamese mode')
    try {
        1..20 | ForEach-Object { [System.Windows.Forms.Application]::DoEvents(); Start-Sleep -Milliseconds 50 }
        $overflow = [int](Get-ItemPropertyValue 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion' CurrentBuild) -ge 22000
        foreach ($try in @('Click to turn off Vietnamese mode', 'UniKey: Vietnamese'),
                         @('Click to turn on Vietnamese mode', 'UniKey: not Vietnamese'),
                         @('Click to turn off Vietnamese mode', 'UniKey: Vietnamese')) {
            $icon.Text = $try[0]
            # UniKey switches the V/E image too. A text-only update can leave
            # the old accessibility name in the Windows 11 shell.
            $icon.Icon = if ($try[0] -match "turn on") { [System.Drawing.SystemIcons]::Information } else { [System.Drawing.SystemIcons]::Application }
            1..40 | ForEach-Object { [System.Windows.Forms.Application]::DoEvents(); Start-Sleep -Milliseconds 50 }
            # Explorer snapshots labels when the overflow opens. Reopen it
            # after each change so UI Automation sees the new label.
            if ($overflow) {
                Toggle-Overflow
                1..15 | ForEach-Object { [System.Windows.Forms.Application]::DoEvents(); Start-Sleep -Milliseconds 50 }
            }
            try { Expect "UniKey label '$($try[0])'" $try[1] }
            finally { if ($overflow) { Toggle-Overflow } }
        }
    } finally { $icon.Dispose() }
} else { Write-Host 'SKIPPED: UniKey icon, there is no taskbar here' }
[void][Fake]::DestroyWindow($window)
