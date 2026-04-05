# Future Ideas

## Character injection on Wayland (replace clipboard)

Currently tuxiqoda copies the selected character to the clipboard via `wl-copy`.
The user then pastes manually with Ctrl+V. Two approaches to make it inject directly:

### Option A: ydotool (quick system setup, no code changes)

`ydotool` injects input via `/dev/uinput`. Requires one-time setup:

```bash
sudo usermod -aG input $USER
# Create udev rule:
echo 'KERNEL=="uinput", GROUP="input", MODE="0660"' | sudo tee /etc/udev/rules.d/60-uinput.rules
sudo udevadm control --reload && sudo udevadm trigger
# Log out and back in, then start the daemon:
ydotoold &
```

After that, replace `wl-copy` in `commitSelection()` with:
```c
// close window first so focus returns to target, then inject
// (spawn: sleep 0.15 && ydotool type --next-delay 0 "CHAR")
```

### Option B: zwp_input_method_v2 (correct, complex)

The architecturally right approach for Wayland. Requires:

1. **Daemon mode** — tuxiqoda runs as a background process at login.
2. **IM registration** — daemon connects to `zwp_input_method_manager_v2` and gets a
   `zwp_input_method_v2` object. Compositor sends `activate`/`deactivate` events as
   text fields gain/lose focus.
3. **Layer-shell popup** — the picker UI uses `gtk-layer-shell` with keyboard grab so
   it appears over other windows without changing which text field holds IM focus.
4. **commit_string** — on character selection, daemon calls `zwp_input_method_v2.commit_string()`
   then `.commit()` on the saved IM context.

Protocols needed: `wayland-protocols` (text-input-unstable-v3, input-method-unstable-v2).
KDE Plasma Wayland supports both.

Note: `wtype` (uses `zwp_virtual_keyboard_v1`) doesn't work — KDE Plasma does not
expose that protocol to unprivileged clients.
