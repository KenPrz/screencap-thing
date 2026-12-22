# screencap-thing

A minimal screen snipping tool for Linux (X11), in the spirit of the Windows
Snipping Tool. Press a shortcut, drag, paste. It waits in the background, has
no tray icon, and stays out of the way.

![Window mode: the screen dims and the window under the mouse stays bright](snip/docs/window.png)

## Why I made this

I wanted `Win+Shift+S` on Linux Mint.

My keyboard, an AULA F75, has no Print Screen key, and Mint's screenshot
shortcuts are all built on it. On Windows I never missed the key, because
`Win+Shift+S` does the job: the screen dims, you drag, and it's on your
clipboard.

I tried [Flameshot](https://github.com/flameshot-org/flameshot) first. It's
powerful, but it's more than I need:

- **I only want to capture.** Most of the time I select something and paste it.
  I don't need an editor to open around every selection.
- **I don't want to see it until I call it.** A permanent icon in the top bar
  was one more thing to look at.
- **I didn't like the look.** The violet interface stands out when I want
  something subtle.

So I forked it to make the version I wanted: small, neutral, and invisible until
the shortcut is pressed.

## What it does

| Action | Result |
|---|---|
| Drag | Copies the area, across monitors too |
| `W`, then click | Copies a window |
| `F` | Copies the whole monitor under the mouse |
| `Esc` or right click | Cancels |
| Click the preview | Also saves to `Pictures/Screenshots` |

<img src="snip/docs/drag.png" width="560" alt="Dragging out an area with a thin white outline">

After a capture, a small preview shows in the corner for a few seconds:

<img src="snip/docs/toast.png" width="290" alt="Preview reading: Copied to clipboard, click to save">

What it leaves out on purpose: drawing, blur, text, uploads, settings and a tray
icon. If you want those, use Flameshot. It's good at them.

**Limits:** X11 only, no Wayland. I use it on Linux Mint 27 with Cinnamon and
haven't tried other desktops.

## Install

There are no prebuilt packages yet. On Mint 27 or Ubuntu 26.04:

```sh
sudo apt install g++ cmake ninja-build pkg-config qt6-base-dev libxcb1-dev
git clone https://github.com/KenPrz/screencap-thing.git
cd screencap-thing/snip
cmake -S . -B build -G Ninja -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build
(cd build && cpack)
sudo apt install ./build/screencap-thing_*.deb
```

It starts at every login, and also on first use, so there's no need to log out.

### Set the shortcut

On Cinnamon:

1. Right-click the sound icon in the panel, open **Configure**, and clear its
   **Show menu** shortcut. It uses `Super+Shift+S` by default, and you'll get
   the audio menu instead of a capture if you skip this.
2. Go to **System Settings → Keyboard → Shortcuts → Custom Shortcuts** and add
   one with the command `screencap-thing` and the keys `Super+Shift+S`.

On other desktops, bind any key to `screencap-thing`.

### Remove

```sh
sudo apt remove screencap-thing
```

## How it works

`screencap-thing --daemon` waits in the background. Running `screencap-thing`
asks it over D-Bus to start a capture. It takes a still picture of every monitor,
shows that picture dimmed, and copies the part you select. The copied pixels come
from the picture, so the dimming and the outline are never in the result.

It's a separate program of about 830 lines of C++ and Qt 6 in [`snip/`](snip),
not a cut-down build of Flameshot. Flameshot's capture screen is built around its
editor, and a small new one was simpler than removing most of that. Flameshot's
own source is still here and unmodified, which keeps it easy to pull in upstream
changes.

### Tests

```sh
sudo apt install xvfb metacity x11-xserver-utils python3-xlib python3-pil python3-gi
snip/tests/run.sh
```

This drives the real program with mouse and keyboard events on a private virtual
display with two monitors, and compares the copied images pixel by pixel.

## Credits and license

Forked from [Flameshot](https://github.com/flameshot-org/flameshot) by Alejandro
Sirgo Rica and contributors. Its original readme is in
[README.flameshot.md](README.flameshot.md). This project isn't affiliated with
Flameshot or Microsoft.

Licensed under [GPL-3.0](LICENSE), the same as Flameshot.
