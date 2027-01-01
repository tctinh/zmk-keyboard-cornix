#!/usr/bin/env python3
"""Tells the Cornix dongle when Vietnamese input is on, so its cat wears a non la,
and how warm the CPU is.

The language goes through the keyboard's Kana light, which the dongle has but
nothing else uses, and the temperature through its USB serial port. Nothing you
type is read: only the name of the input method.

  cornix-lang.py            keep watching (the installed service runs this)
  cornix-lang.py --status   show what is detected, once
  cornix-lang.py --set vi   switch the hat on (or "us": off) once, to test
"""
import glob
import os
import re
import shutil
import subprocess
import sys
import time
import tty

POLL_SECONDS = 0.5
TEMPERATURE_SECONDS = 5  # the dongle hides it after 30 seconds without news
VIETNAMESE = re.compile(
    r"unikey|bamboo|lotus|viet|telex|vni|(?<![a-z])(vn|vi|vie)(?![a-z])", re.IGNORECASE)


def run(*cmd):
    """Output of a command, or None if it is missing or fails."""
    if not shutil.which(cmd[0]):
        return None
    try:
        done = subprocess.run(cmd, capture_output=True, text=True, timeout=3)
    except (OSError, subprocess.TimeoutExpired):
        return None
    return done.stdout.strip() or None if done.returncode == 0 else None


def busctl(*args):
    return run("busctl", "--user", "--auto-start=no", "call", *args)


def fcitx5():
    out = busctl("org.fcitx.Fcitx5", "/controller", "org.fcitx.Fcitx.Controller1",
                 "CurrentInputMethod")
    found = re.search(r'"([^"]+)"', out or "")
    return found and found[1]


def ibus():
    return run("ibus", "engine")


def kde():
    at = ("org.kde.keyboard", "/Layouts", "org.kde.KeyboardLayouts")
    index = busctl(*at, "getLayout")
    layouts = re.findall(r'"([^"]*)" "[^"]*" "[^"]*"', busctl(*at, "getLayoutsList") or "")
    try:
        return layouts[int(index.split()[-1])]
    except (AttributeError, IndexError, ValueError):
        return None


def gnome():
    if "GNOME" not in os.environ.get("XDG_CURRENT_DESKTOP", ""):
        return None
    out = run("gsettings", "get", "org.gnome.desktop.input-sources", "mru-sources")
    found = re.search(r"\('[^']*', '([^']+)'\)", out or "")
    return found and found[1]


def input_method():
    """(where it came from, name), or None when nothing answers."""
    for source in (fcitx5, ibus, gnome, kde):
        name = source()
        if name:
            return source.__name__, name
    return None


def read(path):
    try:
        with open(path) as f:
            return f.read().strip()
    except OSError:
        return ""


def lights():
    return [led for led in glob.glob("/sys/class/leds/input*::kana")
            if "cornix" in read(led + "/device/name").lower()]


def set_light(led, on):
    """Writes only when needed, so the dongle is not sent repeats."""
    path = led + "/brightness"
    if (read(path) not in ("", "0")) == on:
        return
    with open(path, "w") as f:
        f.write("1" if on else "0")


def cpu_temperature():
    """Degrees Celsius, or None."""
    best = None
    for path in glob.glob("/sys/class/hwmon/hwmon*/temp*_input"):
        chip = read(os.path.join(os.path.dirname(path), "name"))
        label = read(path.replace("_input", "_label"))
        rank = {"Tdie": 5, "Tctl": 4, "Package id 0": 4}.get(label, 0)
        if not rank and chip in ("coretemp", "k10temp", "zenpower", "cpu_thermal"):
            rank = 2
        elif not rank and chip == "acpitz":
            rank = 1
        value = read(path)
        if rank and value.isdigit() and 0 < int(value) < 150000:
            best = max(best or (0, 0), (rank, int(value)))
    return best and round(best[1] / 1000)


def serial_ports():
    """The dongle's serial port, only there over USB."""
    found = []
    for tty_path in glob.glob("/sys/class/tty/ttyACM*"):
        usb = os.path.join(os.path.realpath(tty_path + "/device"), "..")
        if (read(usb + "/idVendor"), read(usb + "/idProduct")) == ("1d50", "615e") \
                and "cornix" in read(usb + "/product").lower():
            found.append("/dev/" + os.path.basename(tty_path))
    return found


class Thermometer:
    """Sends the temperature now and then, and keeps the port open in between."""

    def __init__(self):
        self.path = self.port = None
        self.due = 0
        self.warned = False

    def close(self):
        if self.port is not None:
            os.close(self.port)
        self.path = self.port = None

    def update(self):
        if time.monotonic() < self.due:
            return
        self.due = time.monotonic() + TEMPERATURE_SECONDS
        celsius = cpu_temperature()
        ports = serial_ports()
        try:
            if self.path not in ports:
                self.close()
            if not ports or celsius is None:
                return
            if self.port is None:
                self.port = os.open(ports[0], os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
                self.path = ports[0]
                tty.setraw(self.port)
            os.write(self.port, b"cpu %d\n" % celsius)
            self.warned = False
        except BlockingIOError:
            pass
        except (OSError, tty.error) as error:  # unplugged, or no permission yet
            self.close()
            if not self.warned:
                print(f"Cannot send the temperature: {error}", file=sys.stderr, flush=True)
                self.warned = True


def status():
    found = input_method()
    if found:
        language = "Vietnamese" if VIETNAMESE.search(found[1]) else "not Vietnamese"
        print(f"Input method: {found[1]} (from {found[0]}): {language}")
    else:
        print("Input method: none found (looked for fcitx5, ibus, GNOME and KDE)")
    leds = lights()
    if not leds:
        print("Dongle: not found. Is it connected to this computer?")
    for led in leds:
        allowed = "ready" if os.access(led + "/brightness", os.W_OK) else \
            "NO PERMISSION, run install.sh and plug the dongle in again"
        print(f"Dongle: {read(led + '/device/name')}: {allowed}")
    celsius = cpu_temperature()
    print("CPU temperature:", "not found" if celsius is None else f"{celsius} C")
    ports = serial_ports()
    for port in ports:
        allowed = "ready" if os.access(port, os.W_OK) else \
            "NO PERMISSION, run install.sh and plug the dongle in again"
        print(f"Temperature goes to {port}: {allowed}")
    if not ports:
        print("Temperature: not sent, the dongle is not on USB")
    return 0 if found and leds else 1


def watch():
    on = False
    warned = False
    thermometer = Thermometer()
    while True:
        found = input_method()
        if found:  # when nothing answers, keep the last state
            on = bool(VIETNAMESE.search(found[1]))
        for led in lights():
            try:
                set_light(led, on)
                warned = False
            except OSError as error:  # unplugged, or no permission yet
                if not warned:
                    print(f"Cannot set the light: {error}", file=sys.stderr, flush=True)
                    warned = True
        thermometer.update()
        time.sleep(POLL_SECONDS)


def main(args):
    if args == ["--status"]:
        return status()
    if len(args) == 2 and args[0] == "--set" and args[1] in ("vi", "us"):
        leds = lights()
        for led in leds:
            set_light(led, args[1] == "vi")
        print("Done." if leds else "Dongle not found.")
        return 0 if leds else 1
    if args:
        print(__doc__)
        return 2
    watch()


if __name__ == "__main__":
    try:
        sys.exit(main(sys.argv[1:]))
    except KeyboardInterrupt:
        pass
