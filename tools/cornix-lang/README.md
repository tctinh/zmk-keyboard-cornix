# cornix-lang

Puts a nón lá on the dongle's cat while Vietnamese input is on, and shows the
temperature. Install it on each computer; the dongle remembers the language of each
one separately.

| | Install | Language it sees | Temperature |
|---|---|---|---|
| Linux | `linux/install.sh` | fcitx5, ibus, GNOME and KDE layouts | CPU |
| Windows | `windows/install.cmd` | Unsupported | see below |
| macOS | `mac/install.sh` | Apple's Vietnamese input sources, OpenKey | no |

- `cornix-lang --status` shows what it sees. On Linux and macOS, `cornix-lang --set vi` and `--set us`
  try the hat by hand. On Windows the program is in `%LOCALAPPDATA%\cornix-lang`.
- On Linux and macOS it reads which input method is on, never what you type.
- EVKey keeps its state to itself and is not detected.
- The language is sent through the keyboard's otherwise unused Kana light, over USB or
  Bluetooth. The temperature goes over USB only.
- The uninstall file in the same folder removes it.

## Windows

- Double-click `install.cmd`. It builds the helper with the compiler that comes with
  Windows and needs no administrator rights.
- Windows language detection is unsupported. This helper only sends temperature over USB.
- For CPU temperature, run LibreHardwareMonitor or OpenHardwareMonitor with WMI sensors enabled.
  The helper reports the hottest available CPU sensor from the first provider with data.
  Otherwise it uses the hottest Windows thermal zone, which may measure another component.
- In Command Prompt, run `"%LOCALAPPDATA%\cornix-lang\cornix-lang.exe" --status`
  to check the source and USB port. Without a sensor the thermometer stays blank.
  The helper checks every 10 seconds. The dongle clears stale readings after 30 seconds.
