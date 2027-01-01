#!/bin/sh
systemctl --user disable --now cornix-lang.service
rm -f "$HOME/.local/bin/cornix-lang" "$HOME/.config/systemd/user/cornix-lang.service"
sudo rm -f /etc/udev/rules.d/70-cornix-lang.rules
systemctl --user daemon-reload
echo "Removed."
