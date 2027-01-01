# cornix-lang

Puts a nón lá on the dongle's cat while Vietnamese input is on, and shows the CPU
temperature. Install it on each computer; the dongle remembers the language of each
one separately.

| | Install | Detects |
|---|---|---|
| Linux | `linux/install.sh` | fcitx5, ibus, GNOME and KDE layouts |
| macOS | `mac/install.sh` | Apple's Vietnamese input sources, OpenKey |

- `cornix-lang --status` shows what it sees. `cornix-lang --set vi` and `--set us`
  try the hat by hand.
- EVKey and similar Mac apps keep their state to themselves and are not detected.
- It reads the name of the input method, never what you type. The language is sent
  through the keyboard's otherwise unused Kana light, over USB or Bluetooth.
- The CPU temperature comes from Linux only, and only while you type over USB.
- Super and Alt show as the symbols of the chosen system, with or without a helper:
  recognised on USB, or chosen with SYS + right knob.
- `uninstall.sh` in the same folder removes it.
