#!/bin/sh
launchctl bootout "gui/$(id -u)/local.cornix-lang" 2>/dev/null
rm -f "$HOME/Library/LaunchAgents/local.cornix-lang.plist"
rm -rf "$HOME/Library/Application Support/cornix-lang"
echo "Removed. You can also delete cornix-lang from Input Monitoring in System Settings."
