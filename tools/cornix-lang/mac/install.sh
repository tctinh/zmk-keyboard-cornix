#!/bin/sh
# Builds the helper and starts it at every login, for the current user.
set -e
cd "$(dirname "$0")"
if ! xcrun --find swiftc >/dev/null 2>&1; then
    echo "Apple's command line tools are needed. Run: xcode-select --install"
    exit 1
fi
bin="$HOME/Library/Application Support/cornix-lang/cornix-lang"
plist="$HOME/Library/LaunchAgents/local.cornix-lang.plist"
mkdir -p "$(dirname "$bin")" "$HOME/Library/LaunchAgents"
xcrun swiftc -O cornix-lang.swift -o "$bin"
cat > "$plist" <<EOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>Label</key><string>local.cornix-lang</string>
    <key>ProgramArguments</key><array><string>$bin</string></array>
    <key>RunAtLoad</key><true/>
    <key>KeepAlive</key><true/>
    <key>LimitLoadToSessionType</key><string>Aqua</string>
</dict>
</plist>
EOF
launchctl bootout "gui/$(id -u)/local.cornix-lang" 2>/dev/null || true
launchctl bootstrap "gui/$(id -u)" "$plist"
echo "Installed."
echo "If macOS asks, allow cornix-lang in System Settings > Privacy & Security >"
echo "Input Monitoring. If it is not in the list, add it with + from:"
echo "  $bin"
