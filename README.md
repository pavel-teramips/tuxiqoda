# tuxiqoda

Small GTK app for searching Unicode characters and copying the selected character to the clipboard.

## System Packages

On Debian/Ubuntu:

```bash
sudo apt install build-essential pkg-config libgtk-4-dev wl-clipboard python3
```

## Build And Install

Run:

```bash
./build-and-prepare-everything.sh
```

That will:

- build the binary
- generate the Unicode search database
- install the binary to `~/.local/bin/tuxiqoda`

## KDE Plasma Shortcut Setup

If you are on KDE Plasma, run:

```bash
./install-for-kde.sh
```

That will:

- run the normal build and install script
- create `~/.local/share/applications/tuxiqoda.desktop`
- print the final manual steps for binding a global shortcut such as `Alt+Ins`

## What It Needs At Runtime

- `wl-copy`
- the generated database at `~/.local/share/tuxiqoda/unicode.db`

## Current Behavior

When you select a character, tuxiqoda copies it to the clipboard and closes.

It does not try to inject the character into another application window.
