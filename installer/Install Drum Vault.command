#!/bin/bash
# Installs Drum Vault for Logic. Double-click to run.
cd "$(dirname "$0")" || exit 1

DEST="$HOME/Library/Audio/Plug-Ins/Components"
mkdir -p "$DEST"

echo "Installing Drum Vault..."
rm -rf "$DEST/Drum Vault.component"
cp -R "Drum Vault.component" "$DEST/" || { echo "Couldn't copy the plugin."; read -r -p "Press Return to close."; exit 1; }
xattr -dr com.apple.quarantine "$DEST/Drum Vault.component" 2>/dev/null

if [ -d "Drum Vault.app" ]; then
  rm -rf "/Applications/Drum Vault.app"
  cp -R "Drum Vault.app" /Applications/ && xattr -dr com.apple.quarantine "/Applications/Drum Vault.app" 2>/dev/null
fi

# Make macOS notice the new plugin straight away.
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Done. Open Logic, make a Software Instrument track and pick:"
echo "  Instrument slot > AU Instruments > Phil French > Drum Vault"
echo ""
read -r -p "Press Return to close this window."
