# cornix-lang

Puts a nón lá on the dongle's cat while Vietnamese input is on, and shows the
temperature. Install it on each computer; the dongle remembers the language of each
one separately.

| | Install | Language it sees | Temperature |
|---|---|---|---|
| Linux | `linux/install.sh` | fcitx5, ibus, GNOME and KDE layouts | CPU |
| Windows | `windows/install.cmd` | Windows' own keyboards, OpenKey, UniKey | see below |
| macOS | `mac/install.sh` | Apple's Vietnamese input sources, OpenKey | no |

- `cornix-lang --status` shows what it sees. `cornix-lang --set vi` and `--set us`
  try the hat by hand. On Windows the program is in `%LOCALAPPDATA%\cornix-lang`.
- It reads which input method is on, never what you type.
- EVKey keeps its state to itself and is not detected.
- The language is sent through the keyboard's otherwise unused Kana light, over USB or
  Bluetooth. The temperature goes over USB only.
- The uninstall file in the same folder removes it.

## Windows

- Double-click `install.cmd`. It builds the helper with the compiler that comes with
  Windows and needs no administrator rights.
- UniKey shows its mode only on its icon, so drag that icon from the `^` menu onto the
  taskbar. Windows can keep a stale label in the overflow menu, so the helper
  ignores icons there. Check both modes with `cornix-lang --status`.
- The temperature is what the computer's maker reports to Windows, which some computers
  do not. With OpenHardwareMonitor running it is the CPU's.
- Windows guards keyboards, so over USB the language also goes through the dongle's
  serial port. Over Bluetooth there is only the light, and `--status` tells whether
  Windows accepted it.
