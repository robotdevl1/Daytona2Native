# Grabs an X11 window (by title prefix) every PERIOD seconds from START to END
# seconds after this script starts (start it with the emulator), as PPM files. Supermodel under XWayland: docs/DAYTONA2_TECH.md, Testing
# Usage: python3 tools/xgrab.py PREFIX START END PERIOD OUTDIR  (PPM files)
import ctypes, ctypes.util, sys, time, os

prefix, start, end, period, outdir = sys.argv[1], float(sys.argv[2]), float(sys.argv[3]), float(sys.argv[4]), sys.argv[5]
os.makedirs(outdir, exist_ok=True)
X = ctypes.cdll.LoadLibrary(ctypes.util.find_library('X11'))
X.XOpenDisplay.restype = ctypes.c_void_p
X.XDefaultRootWindow.restype = ctypes.c_ulong
X.XDefaultRootWindow.argtypes = [ctypes.c_void_p]
X.XQueryTree.argtypes = [ctypes.c_void_p, ctypes.c_ulong, ctypes.POINTER(ctypes.c_ulong), ctypes.POINTER(ctypes.c_ulong),
                         ctypes.POINTER(ctypes.POINTER(ctypes.c_ulong)), ctypes.POINTER(ctypes.c_uint)]
X.XFetchName.argtypes = [ctypes.c_void_p, ctypes.c_ulong, ctypes.POINTER(ctypes.c_char_p)]


class Attr(ctypes.Structure):
    _fields_ = [('x', ctypes.c_int), ('y', ctypes.c_int), ('width', ctypes.c_int), ('height', ctypes.c_int),
                ('pad', ctypes.c_byte * 256)]


X.XGetWindowAttributes.argtypes = [ctypes.c_void_p, ctypes.c_ulong, ctypes.POINTER(Attr)]


class XImage(ctypes.Structure):
    _fields_ = [('width', ctypes.c_int), ('height', ctypes.c_int), ('xoffset', ctypes.c_int), ('format', ctypes.c_int),
                ('data', ctypes.POINTER(ctypes.c_ubyte)), ('byte_order', ctypes.c_int), ('bitmap_unit', ctypes.c_int),
                ('bitmap_bit_order', ctypes.c_int), ('bitmap_pad', ctypes.c_int), ('depth', ctypes.c_int),
                ('bytes_per_line', ctypes.c_int), ('bits_per_pixel', ctypes.c_int)]


X.XGetImage.restype = ctypes.POINTER(XImage)
X.XGetImage.argtypes = [ctypes.c_void_p, ctypes.c_ulong, ctypes.c_int, ctypes.c_int, ctypes.c_uint, ctypes.c_uint,
                        ctypes.c_ulong, ctypes.c_int]
ERR = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_void_p, ctypes.c_void_p)(lambda a, b: 0)
X.XSetErrorHandler(ERR)
d = X.XOpenDisplay(None)
root = X.XDefaultRootWindow(d)


X.XInternAtom.restype = ctypes.c_ulong
X.XInternAtom.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int]
X.XGetWindowProperty.argtypes = [ctypes.c_void_p, ctypes.c_ulong, ctypes.c_ulong, ctypes.c_long, ctypes.c_long, ctypes.c_int,
                                 ctypes.c_ulong, ctypes.POINTER(ctypes.c_ulong), ctypes.POINTER(ctypes.c_int),
                                 ctypes.POINTER(ctypes.c_ulong), ctypes.POINTER(ctypes.c_ulong), ctypes.POINTER(ctypes.c_char_p)]
NET = X.XInternAtom(d, b'_NET_WM_NAME', 0)


def title(w):
    t, f, n, b, v = ctypes.c_ulong(), ctypes.c_int(), ctypes.c_ulong(), ctypes.c_ulong(), ctypes.c_char_p()
    X.XGetWindowProperty(d, w, NET, 0, 256, 0, 0, ctypes.byref(t), ctypes.byref(f), ctypes.byref(n), ctypes.byref(b), ctypes.byref(v))
    if v.value:
        return v.value.decode(errors='replace')
    name = ctypes.c_char_p()
    return name.value.decode(errors='replace') if X.XFetchName(d, w, ctypes.byref(name)) and name.value else ''


def find(w):
    if title(w).startswith(prefix):
        return w
    r, p, ch, n = ctypes.c_ulong(), ctypes.c_ulong(), ctypes.POINTER(ctypes.c_ulong)(), ctypes.c_uint()
    if X.XQueryTree(d, w, ctypes.byref(r), ctypes.byref(p), ctypes.byref(ch), ctypes.byref(n)):
        for i in range(n.value):
            f = find(ch[i])
            if f:
                return f
    return 0


t0 = time.time()
win = 0
while not win and time.time() - t0 < 20:
    win = find(root)
    time.sleep(0.05)
if not win:
    sys.exit('window not found')
print('window found after %.2f s' % (time.time() - t0))
k = 0
while time.time() - t0 < end:
    t = time.time() - t0
    if t >= start:
        a = Attr()
        X.XGetWindowAttributes(d, win, ctypes.byref(a))
        img = X.XGetImage(d, win, 0, 0, a.width, a.height, 0xFFFFFFFF, 2)
        if img:
            im = img.contents
            buf = ctypes.string_at(im.data, im.bytes_per_line * im.height)
            rgb = bytearray()
            for y in range(im.height):
                row = buf[y * im.bytes_per_line: y * im.bytes_per_line + im.width * 4]
                for x in range(0, len(row), 4):
                    rgb += bytes((row[x + 2], row[x + 1], row[x]))
            with open('%s/%03d_%05.2f.ppm' % (outdir, k, t), 'wb') as f:
                f.write(b'P6 %d %d 255\n' % (im.width, im.height) + bytes(rgb))
            k += 1
    time.sleep(period)
