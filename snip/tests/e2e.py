#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""End-to-end test. Run through tests/run.sh, never on a display in use:
it drives the real mouse and keyboard of $DISPLAY."""
import glob, os, subprocess, sys, time

import gi
gi.require_version("Gtk", "3.0")
gi.require_version("Gdk", "3.0")
from gi.repository import Gdk, Gtk
from PIL import Image
from Xlib import X, XK, display
from Xlib.ext import xtest

APP, OUT = sys.argv[1], sys.argv[2]
d = display.Display()
root = d.screen().root
W, H = root.get_geometry().width, root.get_geometry().height
failed = []


def check(name, ok, detail=""):
    print(("PASS " if ok else "FAIL ") + name, detail if not ok else "")
    if not ok:
        failed.append(name)


def shot(name=None):
    raw = root.get_image(0, 0, W, H, X.ZPixmap, 0xFFFFFFFF)
    im = Image.frombytes("RGB", (W, H), raw.data, "raw", "BGRX")
    if name:
        im.save(f"{OUT}/{name}.png")
    return im


def move(x, y):
    xtest.fake_input(d, X.MotionNotify, x=x, y=y); d.sync(); time.sleep(.04)


def button(down, b=1):
    xtest.fake_input(d, X.ButtonPress if down else X.ButtonRelease, b)
    d.sync(); time.sleep(.04)


def click(x, y, b=1):
    move(x, y); button(True, b); button(False, b); time.sleep(.2)


def key(name):
    code = d.keysym_to_keycode(XK.string_to_keysym(name))
    xtest.fake_input(d, X.KeyPress, code); xtest.fake_input(d, X.KeyRelease, code)
    d.sync(); time.sleep(.2)


def overlay_up():
    for w in root.query_tree().children:
        g, a = w.get_geometry(), w.get_attributes()
        if a.map_state == X.IsViewable and a.override_redirect and (g.width, g.height) == (W, H):
            return True
    return False


def snip():
    subprocess.run([APP], check=True, timeout=5); time.sleep(.4)


def clip():
    cb = Gtk.Clipboard.get(Gdk.SELECTION_CLIPBOARD)
    pb = cb.wait_for_image()
    if pb is None:
        return None
    mode = "RGBA" if pb.get_has_alpha() else "RGB"
    return Image.frombytes(mode, (pb.get_width(), pb.get_height()), pb.get_pixels(),
                           "raw", mode, pb.get_rowstride()).convert("RGB")


def same(a, b):
    return a is not None and a.size == b.size and a.tobytes() == b.tobytes()


# Two overlapping windows; the green one is on top.
def window(title, color, x, y, w, h):
    win = Gtk.Window(title=title); win.move(x, y); win.set_default_size(w, h)
    area = Gtk.DrawingArea(); area.connect("draw", lambda _, c: (c.set_source_rgb(*color), c.paint()))
    win.add(area); win.show_all()
    end = time.time() + .5
    while time.time() < end:
        Gtk.main_iteration_do(False); time.sleep(.005)
    return win


blue = window("blue", (.2, .4, .8), 200, 200, 600, 400)
green = window("green", (.3, .7, .4), 500, 350, 500, 400)
move(1200, 900)
clean = shot("1-desktop")

snip(); check("opens", overlay_up())
dimmed = shot("2-overlay")
check("dims the screen", sum(dimmed.getpixel((300, 300))) < sum(clean.getpixel((300, 300))) * .7)
move(150, 150); button(True); move(400, 300); move(700, 550)
shot("3-dragging"); button(False); time.sleep(.4)
check("closes after a drag", not overlay_up())
check("drag copies the exact undimmed pixels", same(clip(), clean.crop((150, 150, 701, 551))))
shot("4-toast")

snip(); move(700, 550); button(True); move(300, 400); move(150, 150); button(False); time.sleep(.3)
check("backwards drag gives the same area", same(clip(), clean.crop((150, 150, 701, 551))))

snip(); move(1700, 100); button(True); move(1900, 200); move(2200, 400); button(False); time.sleep(.3)
check("drag across monitors", same(clip(), clean.crop((1700, 100, 2201, 401))))

snip(); move(100, 800); button(True); move(50, 1000); move(0, H - 1); button(False); time.sleep(.3)
check("reaches the screen corner", same(clip(), clean.crop((0, 800, 101, H))))

before = clip()
snip(); click(900, 900); check("plain click keeps it open", overlay_up())
key("Escape"); check("Esc cancels", not overlay_up())
snip(); click(900, 900, 3); check("right click cancels", not overlay_up())
check("cancel leaves the clipboard alone", same(clip(), before))

snip(); key("w"); move(600, 450); time.sleep(.2); shot("5-window")
click(600, 450); time.sleep(.2); c = clip()
check("window mode takes the top window",
      c is not None and 500 <= c.width <= 520 and 400 <= c.height <= 450, c and c.size)

snip(); move(3000, 500); time.sleep(.2); shot("6-second-monitor"); key("f"); time.sleep(.3)
check("full screen takes the monitor under the mouse", same(clip(), clean.crop((1920, 0, 3840, 1080))),
      clip() and clip().size)

for _ in range(3):
    subprocess.Popen([APP])
time.sleep(.6); check("repeat presses open one overlay", overlay_up())
key("Escape"); check("and one Esc closes it", not overlay_up())

snip(); move(150, 150); button(True); move(300, 300); move(700, 550); button(False); time.sleep(.5)
click(1920 - 100, 1080 - 50); time.sleep(.3); shot("7-saved")
files = glob.glob(os.path.expanduser("~/Pictures/Screenshots/*.png"))
check("clicking the toast saves one file", len(files) == 1, files)
check("saved file matches", bool(files) and same(Image.open(files[0]).convert("RGB"), clean.crop((150, 150, 701, 551))))
move(1200, 900); time.sleep(4.2); check("toast goes away and nothing is left behind", same(shot(), clean))

print("\n%s" % (f"{len(failed)} FAILED" if failed else "all passed"))
sys.exit(bool(failed))
