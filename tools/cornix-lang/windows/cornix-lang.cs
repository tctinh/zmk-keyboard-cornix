// Tells the Cornix dongle when Vietnamese input is on, so its cat wears a non la, and
// how warm the computer is.
//
// The language goes through the keyboard's Kana light, which the dongle has but nothing
// else uses. Over USB both also go through the dongle's serial port. Nothing you type is
// read: only which keyboard is on, OpenKey's setting, and the label of UniKey's icon.
//
//   cornix-lang            keep watching (runs hidden after you log in)
//   cornix-lang --status   show what is detected, once
//   cornix-lang --set vi   switch the hat on (or "us": off) once, to test
//
// Written for the compiler that comes with Windows, so it stays with C# 5.

using System;
using System.Collections.Generic;
using System.Globalization;
using System.Management;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;
using System.Windows.Automation;
using Microsoft.Win32;
using Microsoft.Win32.SafeHandles;

static class Native {
    public const uint GenericRead = 0x80000000, GenericWrite = 0x40000000;
    public static readonly IntPtr Invalid = new IntPtr(-1);

    [StructLayout(LayoutKind.Sequential)]
    public struct InterfaceData { public int Size; public Guid Class; public int Flags; public IntPtr Reserved; }
    [StructLayout(LayoutKind.Sequential)]
    public struct Attributes { public int Size; public ushort Vendor, Product, Version; }
    [StructLayout(LayoutKind.Sequential)]
    public struct Timeouts { public uint ReadInterval, ReadMultiplier, ReadConstant, WriteMultiplier, WriteConstant; }

    [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr window, IntPtr process);
    [DllImport("user32.dll")] public static extern IntPtr GetKeyboardLayout(uint thread);
    [DllImport("user32.dll")] public static extern short GetKeyState(int key);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)]
    public static extern IntPtr FindWindow(string windowClass, string title);

    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    public static extern SafeFileHandle CreateFile(string path, uint access, uint share, IntPtr security,
                                                   uint creation, uint flags, IntPtr template);
    [DllImport("kernel32.dll", SetLastError = true)]
    public static extern bool WriteFile(SafeFileHandle file, byte[] data, int length, out int written, IntPtr overlapped);
    [DllImport("kernel32.dll")] public static extern bool SetCommTimeouts(SafeFileHandle port, ref Timeouts timeouts);
    [DllImport("kernel32.dll")] public static extern bool EscapeCommFunction(SafeFileHandle port, uint function);

    [DllImport("setupapi.dll", CharSet = CharSet.Unicode)]
    public static extern IntPtr SetupDiGetClassDevs(ref Guid kind, string filter, IntPtr parent, uint flags);
    [DllImport("setupapi.dll")]
    public static extern bool SetupDiEnumDeviceInterfaces(IntPtr set, IntPtr device, ref Guid kind, uint index,
                                                          ref InterfaceData data);
    [DllImport("setupapi.dll", CharSet = CharSet.Unicode)]
    public static extern bool SetupDiGetDeviceInterfaceDetail(IntPtr set, ref InterfaceData data, IntPtr detail,
                                                              int size, out int needed, IntPtr device);
    [DllImport("setupapi.dll")] public static extern bool SetupDiDestroyDeviceInfoList(IntPtr set);

    [DllImport("hid.dll")] public static extern void HidD_GetHidGuid(out Guid kind);
    [DllImport("hid.dll")] public static extern bool HidD_GetAttributes(SafeFileHandle device, ref Attributes data);
    [DllImport("hid.dll")] public static extern bool HidD_GetProductString(SafeFileHandle device, byte[] text, int size);
    [DllImport("hid.dll")] public static extern bool HidD_GetPreparsedData(SafeFileHandle device, out IntPtr data);
    [DllImport("hid.dll")] public static extern bool HidD_FreePreparsedData(IntPtr data);
    [DllImport("hid.dll", SetLastError = true)]
    public static extern bool HidD_SetOutputReport(SafeFileHandle device, byte[] report, int size);
    [DllImport("hid.dll")] public static extern int HidP_GetCaps(IntPtr data, [Out] ushort[] caps);
    [DllImport("hid.dll")]
    public static extern int HidP_SetUsages(int type, ushort page, ushort collection, ushort[] usages,
                                            ref int count, IntPtr data, byte[] report, int size);
    [DllImport("hid.dll")]
    public static extern int HidP_UnsetUsages(int type, ushort page, ushort collection, ushort[] usages,
                                              ref int count, IntPtr data, byte[] report, int size);
}

/// Where the input language can be read. Each answers null when it is not in use.
static class Language {
    const string OpenKeyWindow = "OpenKeyVietnameseInputMethod";
    const string UniKeyWindow = "UniKey MainWnd";

    /// The keyboard of the window in front: Windows keeps one for each.
    public static string Keyboard() {
        uint thread = Native.GetWindowThreadProcessId(Native.GetForegroundWindow(), IntPtr.Zero);
        int id = (int)(Native.GetKeyboardLayout(thread).ToInt64() & 0xffff);
        if (thread == 0 || id == 0) return null;
        try { return new CultureInfo(id).Name; }
        catch (ArgumentException) { return "0x" + id.ToString("x4"); }
    }

    public static bool? Windows() {
        string name = Keyboard();
        return name == null ? (bool?)null : name.StartsWith("vi", StringComparison.OrdinalIgnoreCase);
    }

    public static bool? OpenKey() {
        if (Native.FindWindow(OpenKeyWindow, null) == IntPtr.Zero) return null;
        object value = Registry.GetValue(@"HKEY_CURRENT_USER\SOFTWARE\TuyenMai\OpenKey", "vLanguage", 1);
        return value is int && (int)value == 1;
    }

    public static bool UniKeyRuns() { return Native.FindWindow(UniKeyWindow, null) != IntPtr.Zero; }

    static AutomationElement icon;
    static DateTime lookAgain;

    /// UniKey tells its mode only on its icon: "Click to turn off Vietnamese mode".
    public static bool? UniKey() {
        if (!UniKeyRuns()) { icon = null; return null; }
        try {
            bool? known = icon == null ? null : FromLabel(icon.Current.Name);
            if (known != null) return known;
        } catch (Exception) { } // the icon was drawn anew
        icon = null;
        if (DateTime.UtcNow < lookAgain) return null;
        lookAgain = DateTime.UtcNow.AddSeconds(2);
        foreach (string bar in new[] { "Shell_TrayWnd", "NotifyIconOverflowWindow",
                                       "TopLevelWindowForOverflowXamlIsland" }) {
            IntPtr window = Native.FindWindow(bar, null);
            if (window == IntPtr.Zero) continue;
            try {
                var buttons = AutomationElement.FromHandle(window).FindAll(TreeScope.Descendants,
                    new PropertyCondition(AutomationElement.ControlTypeProperty, ControlType.Button));
                foreach (AutomationElement button in buttons) {
                    bool? mode = FromLabel(button.Current.Name);
                    if (mode != null) { icon = button; return mode; }
                }
            } catch (Exception) { } // the taskbar changed meanwhile
        }
        return null;
    }

    public static bool? FromLabel(string label) {
        string text = (label ?? "").Normalize().ToLowerInvariant();
        if (text.Contains("turn off vietnamese") || text.Contains("ch\u1ebf \u0111\u1ed9 g\u00f5 ti\u1ebfng vi\u1ec7t")) return true;
        if (text.Contains("turn on vietnamese") || text.Contains("ch\u1ebf \u0111\u1ed9 g\u00f5 ti\u1ebfng anh")) return false;
        return null;
    }

    /// Vietnamese when any of them says so, null when none answers.
    public static bool? Vietnamese() {
        bool? found = null;
        foreach (bool? one in new[] { OpenKey(), UniKey(), Windows() }) {
            if (one == true) return true;
            found = found ?? one;
        }
        return found;
    }
}

static class Temperature {
    /// Degrees Celsius, or 0. Windows itself only knows the zones that the computer's maker
    /// reports. OpenHardwareMonitor and some versions of LibreHardwareMonitor know the CPU.
    public static int Read(out string source) {
        foreach (string monitor in new[] { "LibreHardwareMonitor", "OpenHardwareMonitor" }) {
            double cpu = Hottest(@"root\" + monitor,
                "SELECT Value FROM Sensor WHERE SensorType='Temperature' AND Identifier LIKE '%cpu%'", "Value", 0);
            if (cpu > 0) { source = monitor; return (int)Math.Round(cpu); }
        }
        source = "Windows";
        return (int)Math.Round(Hottest(@"root\cimv2",
            "SELECT Temperature FROM Win32_PerfFormattedData_Counters_ThermalZoneInformation", "Temperature", 273.15));
    }

    static double Hottest(string where, string query, string field, double zero) {
        double best = 0;
        try {
            using (var search = new ManagementObjectSearcher(where, query))
            using (var rows = search.Get())
                foreach (ManagementBaseObject row in rows)
                    using (row) {
                        double value = Convert.ToDouble(row[field], CultureInfo.InvariantCulture) - zero;
                        if (value > best && value < 150) best = value;
                    }
        } catch (Exception) { return 0; } // not installed, or not on this computer
        return best;
    }
}

class Dongle {
    const ushort Vendor = 0x1D50, Product = 0x615E; // shared by all ZMK keyboards
    const ushort LightPage = 8, NumLock = 1, CapsLock = 2, ScrollLock = 3, Kana = 5;
    const int Output = 1, Good = 0x00110000;

    public string Path, Name;
    public bool Usb { get { return Path.ToLowerInvariant().Contains("vid_1d50&pid_615e"); } }

    static SafeFileHandle Open(string path) {
        // Windows keeps keyboards to itself, but allows a handle without reading or writing.
        return Native.CreateFile(path, 0, 3, IntPtr.Zero, 3, 0, IntPtr.Zero);
    }

    static IEnumerable<string> HidPaths() {
        Guid kind;
        Native.HidD_GetHidGuid(out kind);
        IntPtr set = Native.SetupDiGetClassDevs(ref kind, null, IntPtr.Zero, 0x12); // present, interfaces
        if (set == Native.Invalid) yield break;
        try {
            var data = new Native.InterfaceData();
            data.Size = Marshal.SizeOf(typeof(Native.InterfaceData));
            for (uint i = 0; Native.SetupDiEnumDeviceInterfaces(set, IntPtr.Zero, ref kind, i, ref data); i++) {
                int size;
                Native.SetupDiGetDeviceInterfaceDetail(set, ref data, IntPtr.Zero, 0, out size, IntPtr.Zero);
                if (size <= 0) continue;
                IntPtr detail = Marshal.AllocHGlobal(size);
                try {
                    Marshal.WriteInt32(detail, IntPtr.Size == 8 ? 8 : 6);
                    if (Native.SetupDiGetDeviceInterfaceDetail(set, ref data, detail, size, out size, IntPtr.Zero))
                        yield return Marshal.PtrToStringUni(IntPtr.Add(detail, 4));
                } finally { Marshal.FreeHGlobal(detail); }
            }
        } finally { Native.SetupDiDestroyDeviceInfoList(set); }
    }

    public static List<Dongle> Find() {
        var found = new List<Dongle>();
        foreach (string path in HidPaths())
            using (SafeFileHandle device = Open(path)) {
                if (device.IsInvalid) continue;
                var id = new Native.Attributes();
                id.Size = Marshal.SizeOf(typeof(Native.Attributes));
                if (!Native.HidD_GetAttributes(device, ref id) || id.Vendor != Vendor || id.Product != Product) continue;
                ushort[] caps = Caps(device);
                if (caps == null || caps[1] != 1 || caps[0] != 6) continue; // the keyboard part
                var text = new byte[254];
                string name = Native.HidD_GetProductString(device, text, text.Length)
                    ? Encoding.Unicode.GetString(text).Split('\0')[0] : "";
                // Bluetooth does not always give a name.
                if (name != "" && name.IndexOf("cornix", StringComparison.OrdinalIgnoreCase) < 0) continue;
                found.Add(new Dongle { Path = path, Name = name == "" ? "ZMK keyboard without a name" : name });
            }
        return found;
    }

    /// Usage, usage page, and the lengths of the input, output and feature reports.
    static ushort[] Caps(SafeFileHandle device) {
        IntPtr data;
        if (!Native.HidD_GetPreparsedData(device, out data)) return null;
        try {
            var caps = new ushort[32];
            return Native.HidP_GetCaps(data, caps) == Good ? caps : null;
        } finally { Native.HidD_FreePreparsedData(data); }
    }

    public static int Locks() {
        return (Native.GetKeyState(0x90) & 1) | (Native.GetKeyState(0x14) & 1) << 1 | (Native.GetKeyState(0x91) & 1) << 2;
    }

    /// All lights go in one message, so the lock lights are sent along as they are.
    public bool SetLights(bool vietnamese, int locks) {
        using (SafeFileHandle device = Open(Path)) {
            if (device.IsInvalid) return false;
            ushort[] caps = Caps(device);
            IntPtr data;
            if (caps == null || caps[3] == 0 || !Native.HidD_GetPreparsedData(device, out data)) return false;
            try {
                var report = new byte[caps[3]];
                // Set first even when it goes off again: this also fills in the report's number.
                if (!Light(true, Kana, data, report)) return false;
                if (!vietnamese) Light(false, Kana, data, report);
                if ((locks & 1) != 0) Light(true, NumLock, data, report);
                if ((locks & 2) != 0) Light(true, CapsLock, data, report);
                if ((locks & 4) != 0) Light(true, ScrollLock, data, report);
                return Native.HidD_SetOutputReport(device, report, report.Length);
            } finally { Native.HidD_FreePreparsedData(data); }
        }
    }

    static bool Light(bool on, ushort light, IntPtr data, byte[] report) {
        int count = 1;
        var usages = new[] { light };
        return Good == (on
            ? Native.HidP_SetUsages(Output, LightPage, 0, usages, ref count, data, report, report.Length)
            : Native.HidP_UnsetUsages(Output, LightPage, 0, usages, ref count, data, report, report.Length));
    }
}

/// The dongle's serial port, only there over USB.
class Serial {
    SafeFileHandle port;
    string name;

    public static string Find() {
        var here = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        using (RegistryKey map = Registry.LocalMachine.OpenSubKey(@"HARDWARE\DEVICEMAP\SERIALCOMM"))
            if (map != null)
                foreach (string value in map.GetValueNames()) here.Add(map.GetValue(value) as string ?? "");
        using (RegistryKey usb = Registry.LocalMachine.OpenSubKey(@"SYSTEM\CurrentControlSet\Enum\USB")) {
            if (usb == null) return null;
            foreach (string device in usb.GetSubKeyNames()) {
                if (!device.StartsWith("VID_1D50&PID_615E", StringComparison.OrdinalIgnoreCase)) continue;
                using (RegistryKey copies = usb.OpenSubKey(device))
                    foreach (string copy in copies.GetSubKeyNames()) {
                        string path = @"HKEY_LOCAL_MACHINE\SYSTEM\CurrentControlSet\Enum\USB\" + device + @"\" + copy;
                        var found = Registry.GetValue(path + @"\Device Parameters", "PortName", null) as string;
                        if (found != null && here.Contains(found)) return found;
                    }
            }
        }
        return null;
    }

    public void Close() {
        if (port != null) port.Dispose();
        port = null;
    }

    public bool Send(string line) {
        string now = Find();
        if (now == null || now != name) Close();
        name = now;
        if (now == null) return false;
        if (port == null) {
            SafeFileHandle opened = Native.CreateFile(@"\\.\" + now, Native.GenericRead | Native.GenericWrite, 0,
                                                      IntPtr.Zero, 3, 0, IntPtr.Zero);
            if (opened.IsInvalid) return false; // another program has it
            var wait = new Native.Timeouts { WriteConstant = 500 };
            Native.SetCommTimeouts(opened, ref wait);
            Native.EscapeCommFunction(opened, 5); // "a program is listening"
            port = opened;
        }
        byte[] data = Encoding.ASCII.GetBytes(line + "\n");
        int written;
        if (Native.WriteFile(port, data, data.Length, out written, IntPtr.Zero) && written == data.Length) return true;
        Close();
        return false;
    }
}

static class Program {
    static string Say(bool? vietnamese) {
        return vietnamese == null ? "not known" : vietnamese.Value ? "Vietnamese" : "not Vietnamese";
    }

    static string LanguageLine(bool vietnamese) { return vietnamese ? "lang vi" : "lang us"; }

    static int Status() {
        Console.WriteLine("Windows keyboard: " + (Language.Keyboard() ?? "not known"));
        bool? openKey = Language.OpenKey(), uniKey = Language.UniKey(), language = Language.Vietnamese();
        if (openKey != null) Console.WriteLine("OpenKey: " + Say(openKey));
        if (Language.UniKeyRuns())
            Console.WriteLine("UniKey: " + (uniKey != null ? Say(uniKey)
                : "its icon is hidden. Drag it from the ^ menu onto the taskbar."));
        Console.WriteLine("Language: " + Say(language));

        List<Dongle> found = Dongle.Find();
        bool usb = false;
        if (found.Count == 0) Console.WriteLine("Dongle: not found. Is it connected to this computer?");
        foreach (Dongle dongle in found) {
            usb |= dongle.Usb;
            bool lit = dongle.SetLights(language == true, Dongle.Locks());
            Console.WriteLine("Dongle: {0} over {1}: {2}", dongle.Name, dongle.Usb ? "USB" : "Bluetooth",
                lit ? "ready" : dongle.Usb ? "Windows refused the light, the serial port is used"
                                           : "Windows refused the light, so there is no hat over Bluetooth");
        }
        string source;
        int celsius = Temperature.Read(out source);
        Console.WriteLine("Temperature: " + (celsius > 0 ? celsius + " C (from " + source + ")" : "not found"));
        Console.WriteLine("Serial port: " + (usb ? Serial.Find() ?? "not found" : "not used, the dongle is not on USB"));
        return found.Count > 0 ? 0 : 1;
    }

    static int SetOnce(bool vietnamese) {
        bool done = false, usb = false;
        foreach (Dongle dongle in Dongle.Find()) {
            usb |= dongle.Usb;
            done |= dongle.SetLights(vietnamese, Dongle.Locks());
        }
        var serial = new Serial();
        if (usb) done |= serial.Send(LanguageLine(vietnamese));
        serial.Close();
        Console.WriteLine(done ? "Done." : "Dongle not found, or Windows refused.");
        return done ? 0 : 1;
    }

    /// Sends changes at once. Repeats now and then: Windows switches the Kana light off when
    /// a lock light changes, and the dongle forgets what came over serial after 30 seconds.
    static void Watch() {
        var serial = new Serial();
        var dongles = new List<Dongle>();
        bool on = false;
        int shown = -1;
        DateTime repeat = DateTime.MinValue;
        for (;; Thread.Sleep(500)) {
            try {
                on = Language.Vietnamese() ?? on; // when nothing answers, keep the last one
                int locks = Dongle.Locks(), state = locks | (on ? 8 : 0);
                bool due = DateTime.UtcNow >= repeat;
                if (state == shown && !due) continue;
                if (due) {
                    dongles = Dongle.Find();
                    repeat = DateTime.UtcNow.AddSeconds(10);
                }
                shown = state;
                bool usb = false;
                foreach (Dongle dongle in dongles) {
                    usb |= dongle.Usb;
                    dongle.SetLights(on, locks);
                }
                if (!usb) { serial.Close(); continue; }
                serial.Send(LanguageLine(on));
                if (due) {
                    string source;
                    int celsius = Temperature.Read(out source);
                    if (celsius > 0) serial.Send("cpu " + celsius);
                }
            } catch (Exception error) { // unplugged, or Windows is going to sleep
                Console.Error.WriteLine(error.Message);
            }
        }
    }

    [MTAThread]
    static int Main(string[] args) {
        string all = string.Join(" ", args);
        if (all == "--status") return Status();
        if (all == "--set vi" || all == "--set us") return SetOnce(all == "--set vi");
        if (all != "") {
            Console.WriteLine("Usage: cornix-lang [--status | --set vi | --set us]");
            return 2;
        }
        bool first;
        using (new Mutex(true, @"Local\cornix-lang", out first)) {
            if (first) Watch();
            Console.WriteLine("It is already running.");
            return 1;
        }
    }
}
