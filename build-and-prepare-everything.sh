#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

die() {
    printf 'error: %s\n' "$*" >&2
    exit 1
}

need_cmd() {
    command -v "$1" >/dev/null 2>&1 || die "missing required command: $1"
}

need_pkg() {
    pkg-config --exists "$1" || die "missing required pkg-config package: $1"
}

printf 'Preparing tuxiqoda from %s\n' "$ROOT_DIR"

need_cmd make
need_cmd gcc
need_cmd pkg-config
need_cmd python3
need_cmd wl-copy

need_pkg gtk4

cd "$ROOT_DIR"

printf 'Building binary...\n'
make

printf 'Generating Unicode database...\n'
make db

printf 'Installing binary to %s/.local/bin/tuxiqoda...\n' "$HOME"
make install

printf '\nDone.\n'
printf 'Binary: %s/.local/bin/tuxiqoda\n' "$HOME"
printf 'Database: %s/.local/share/tuxiqoda/unicode.db\n' "$HOME"
