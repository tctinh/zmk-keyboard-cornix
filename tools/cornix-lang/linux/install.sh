#!/bin/sh
# Installs the helper for the current user. Asks for sudo once, for the udev rule.
set -e
cd "$(dirname "$0")"
if [ "$(id -u)" = 0 ]; then
    echo "Run this as yourself, not as root."
    exit 1
fi
install -Dm755 cornix-lang.py "$HOME/.local/bin/cornix-lang"
install -Dm644 cornix-lang.service "$HOME/.config/systemd/user/cornix-lang.service"
sudo install -Dm644 70-cornix-lang.rules /etc/udev/rules.d/70-cornix-lang.rules
sudo udevadm control --reload
sudo udevadm trigger --action=change --subsystem-match=leds --subsystem-match=tty
sudo udevadm settle
systemctl --user daemon-reload
systemctl --user enable cornix-lang.service
systemctl --user restart cornix-lang.service
echo "Installed. Current state:"
"$HOME/.local/bin/cornix-lang" --status || true
