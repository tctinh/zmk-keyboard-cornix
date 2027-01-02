// USB temperature reporter for Cornix. Windows language detection is unsupported.
using System;
using System.Collections.Generic;
using System.Globalization;
using System.Management;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;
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
    [DllImport("hid.dll")] public static extern int HidP_GetCaps(IntPtr data, [Out] ushort[] caps);
}

static class Temperature {
    /// Degrees Celsius, or 0. Windows itself only knows the zones that the computer's maker
    /// reports. OpenHardwareMonitor and some versions of LibreHardwareMonitor know the CPU.
    public static int Read(out string source) {
        foreach (string monitor in new[] { "LibreHardwareMonitor", "OpenHardwareMonitor" }) {
            double cpu = Hottest(@"root\" + monitor,
                "SELECT Value FROM Sensor WHERE SensorType='Temperature' AND Identifier LIKE '%cpu%'", "Value", 0);
            if (cpu > 0) { source = monitor; return Rounded(cpu); }
        }
        source = "Windows thermal zone";
        return Rounded(Hottest(@"root\cimv2",
            "SELECT Temperature FROM Win32_PerfFormattedData_Counters_ThermalZoneInformation", "Temperature", 273.15));
    }

    public static int Rounded(double value) {
        return value >= 0.5 && value < 149.5 ? (int)Math.Round(value, MidpointRounding.AwayFromZero) : 0;
    }

    static double Hottest(string where, string query, string field, double zero) {
        double best = 0;
        try {
            using (var search = new ManagementObjectSearcher(where, query))
            using (var rows = search.Get())
                foreach (ManagementBaseObject row in rows)
                    using (row) {
                        double value = Convert.ToDouble(row[field], CultureInfo.InvariantCulture) - zero;
                        if (value > best && Rounded(value) > 0) best = value;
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

    public bool Send(string now, string line) {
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
    static string Port() {
        return Dongle.Find().Exists(d => d.Usb) ? Serial.Find() : null;
    }

    static int Status() {
        string source;
        int celsius = Temperature.Read(out source);
        Console.WriteLine("Language: unsupported on Windows");
        Console.WriteLine("Temperature: " + (celsius > 0 ? celsius + " C (from " + source + ")" : "no sensor found"));
        Console.WriteLine("USB serial port: " + (Port() ?? "not found"));
        return 0;
    }

    static void Watch() {
        var serial = new Serial();
        while (true) {
            try {
                string source;
                string port = Port();
                int celsius = port == null ? 0 : Temperature.Read(out source);
                if (celsius > 0) serial.Send(port, "cpu " + celsius);
                else serial.Close();
            } catch (Exception error) {
                serial.Close();
                Console.Error.WriteLine(error.Message);
            }
            Thread.Sleep(10000);
        }
    }

    [MTAThread]
    static int Main(string[] args) {
        string all = string.Join(" ", args);
        if (all == "--status") return Status();
        if (all != "") {
            Console.WriteLine("Usage: cornix-lang [--status]");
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
