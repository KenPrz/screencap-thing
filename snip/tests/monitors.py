# SPDX-License-Identifier: GPL-3.0-or-later
"""Split $DISPLAY into two side-by-side RandR monitors. Uses libXrandr, as
python-xlib cannot encode the request."""
from ctypes import CDLL, POINTER, Structure, byref, c_char_p, c_int, c_ulong, c_void_p


class Monitor(Structure):
    _fields_ = [("name", c_ulong), ("primary", c_int), ("automatic", c_int),
                ("noutput", c_int), ("x", c_int), ("y", c_int),
                ("width", c_int), ("height", c_int),
                ("mwidth", c_int), ("mheight", c_int),
                ("outputs", POINTER(c_ulong))]


x11, xrr = CDLL("libX11.so.6"), CDLL("libXrandr.so.2")
x11.XOpenDisplay.restype = c_void_p
x11.XDefaultRootWindow.argtypes = [c_void_p]
x11.XDefaultRootWindow.restype = c_ulong
x11.XInternAtom.argtypes = [c_void_p, c_char_p, c_int]
x11.XInternAtom.restype = c_ulong
x11.XSync.argtypes = [c_void_p, c_int]
xrr.XRRSetMonitor.argtypes = [c_void_p, c_ulong, POINTER(Monitor)]
xrr.XRRGetMonitors.argtypes = [c_void_p, c_ulong, c_int, POINTER(c_int)]
xrr.XRRGetMonitors.restype = POINTER(Monitor)

d = x11.XOpenDisplay(None)
root = x11.XDefaultRootWindow(d)
n = c_int()
output = xrr.XRRGetMonitors(d, root, 1, byref(n))[0].outputs[0]
# "left" takes over the only output, which removes the automatic monitor.
for name, x, outs in ((b"left", 0, [output]), (b"right", 1920, [])):
    m = Monitor(x11.XInternAtom(d, name, 0), x == 0, 0, len(outs), x, 0,
                1920, 1080, 508, 286, (c_ulong * 1)(*outs))
    xrr.XRRSetMonitor(d, root, byref(m))
x11.XSync(d, 0)
xrr.XRRGetMonitors(d, root, 1, byref(n))
assert n.value == 2, f"expected 2 monitors, got {n.value}"
