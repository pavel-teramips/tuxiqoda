#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DESKTOP_FILE="$HOME/.local/share/applications/tuxiqoda.desktop"
ICON_NAME="input-keyboard"

die() {
    printf 'error: %s\n' "$*" >&2
    exit 1
}

need_cmd() {
    command -v "$1" >/dev/null 2>&1 || die "missing required command: $1"
}

printf 'Preparing tuxiqoda and KDE launcher...\n'

need_cmd mkdir
need_cmd install

"$ROOT_DIR/build-and-prepare-everything.sh"

mkdir -p "$(dirname "$DESKTOP_FILE")"

cat >"$DESKTOP_FILE" <<EOF
[Desktop Entry]
Type=Application
Version=1.0
Name=tuxiqoda
Comment=Search Unicode characters and copy the selected character
Exec=$HOME/.local/bin/tuxiqoda
Icon=$ICON_NAME
Terminal=false
Categories=Utility;
Keywords=unicode;characters;clipboard;
StartupNotify=false
EOF

printf '\nCreated KDE launcher:\n'
printf '  %s\n' "$DESKTOP_FILE"
printf '\nTo bind Alt+Ins in KDE Plasma:\n'
printf '1. Open System Settings -> Keyboard -> Shortcuts.\n'
printf '2. Add a new shortcut for a Command or URL.\n'
printf '3. Use this command:\n'
printf '   %s/.local/bin/tuxiqoda\n' "$HOME"
printf '4. Assign the shortcut you want, for example Alt+Ins.\n'
