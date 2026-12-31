"""Timeline Tweaks for developers, in Python (64-bit, no packages needed). The same as timeline_tweaks.h, on one page.

    python timeline_tweaks.py                      what is on now
    python timeline_tweaks.py smooth               only the smooth timeline
    python timeline_tweaks.py wheel_zoom pan       only these two
    python timeline_tweaks.py off                  everything off

https://github.com/mechugo/timeline-tweaks  (MIT)
"""
import ctypes as C, os, subprocess, sys, time
from ctypes import wintypes as W

FUNCTIONS = {"wheel_zoom": 1, "click_playhead": 2, "pan": 4, "ruler_in_out": 8, "monitors": 16, "effect_controls": 32, "smooth": 64}
AT_MAGIC, AT_MODE, AT_HOOKED, AT_NAV, MAGIC = 0, 4, 8, 912240, 0x50505243   # the fields other programs may use, see timeline_tweaks.h

k = C.WinDLL("kernel32", use_last_error=True)
v = C.WinDLL("version")
for lib, name, result, *args in [
    (k, "OpenFileMappingW", C.c_void_p, W.DWORD, W.BOOL, W.LPCWSTR), (k, "MapViewOfFile", C.c_void_p, C.c_void_p, W.DWORD, W.DWORD, W.DWORD, C.c_size_t),
    (k, "UnmapViewOfFile", W.BOOL, C.c_void_p), (k, "CloseHandle", W.BOOL, C.c_void_p), (k, "CreateMutexW", C.c_void_p, C.c_void_p, W.BOOL, W.LPCWSTR),
    (k, "WaitForSingleObject", W.DWORD, C.c_void_p, W.DWORD), (k, "ReleaseMutex", W.BOOL, C.c_void_p), (k, "OpenProcess", C.c_void_p, W.DWORD, W.BOOL, W.DWORD),
    (k, "QueryFullProcessImageNameW", W.BOOL, C.c_void_p, W.DWORD, W.LPWSTR, C.POINTER(W.DWORD)),
    (k, "VirtualAllocEx", C.c_void_p, C.c_void_p, C.c_void_p, C.c_size_t, W.DWORD, W.DWORD), (k, "VirtualFreeEx", W.BOOL, C.c_void_p, C.c_void_p, C.c_size_t, W.DWORD),
    (k, "WriteProcessMemory", W.BOOL, C.c_void_p, C.c_void_p, C.c_wchar_p, C.c_size_t, C.c_void_p), (k, "GetModuleHandleW", C.c_void_p, W.LPCWSTR),
    (k, "GetProcAddress", C.c_void_p, C.c_void_p, C.c_char_p), (k, "CreateRemoteThread", C.c_void_p, C.c_void_p, C.c_void_p, C.c_size_t, C.c_void_p, C.c_void_p, W.DWORD, C.c_void_p),
    (v, "GetFileVersionInfoSizeW", W.DWORD, W.LPCWSTR, C.c_void_p), (v, "GetFileVersionInfoW", W.BOOL, W.LPCWSTR, W.DWORD, W.DWORD, C.c_void_p),
    (v, "VerQueryValueW", W.BOOL, C.c_void_p, W.LPCWSTR, C.POINTER(C.c_void_p), C.POINTER(W.UINT)),
]:
    f = getattr(lib, name); f.restype = result; f.argtypes = args


class _Block:
    """The memory the DLL shares, once it works. Empty (false) when the DLL is not in that Premiere Pro."""
    def __init__(self, pid, tries=0):
        self.at = None
        h = k.OpenFileMappingW(0xF001F, False, f"Local\\TimelineMods1_{pid}")
        self.denied = not h and C.get_last_error() == 5
        if not h: return
        p = k.MapViewOfFile(h, 0xF001F, 0, 0, 0); k.CloseHandle(h)
        for i in range(tries + 1):
            if p and self._n(p, AT_MAGIC) == MAGIC and self._n(p, AT_HOOKED) > 0: self.at = p; return
            if i < tries: time.sleep(.02)
        if p: k.UnmapViewOfFile(p)
    @staticmethod
    def _n(p, o): return C.c_long.from_address(p + o).value
    def get(self): return (self._n(self.at, AT_NAV) & 63 | (64 if self._n(self.at, AT_MODE) == 4 else 0)) if self._n(self.at, AT_MODE) else 0
    def set(self, f): C.c_long.from_address(self.at + AT_NAV).value = f & 63; C.c_long.from_address(self.at + AT_MODE).value = 4 if f & 64 else 2 if f & 63 else 0


def premiere():
    """The process number of the open Premiere Pro, 0 = closed."""
    o = subprocess.run(["tasklist", "/FI", "IMAGENAME eq Adobe Premiere Pro.exe", "/FO", "CSV", "/NH"], capture_output=True, text=True, errors="replace").stdout
    return next((int(l.split('","')[1]) for l in o.splitlines() if l.startswith('"Adobe Premiere Pro.exe"')), 0)

def get_functions(pid):
    """What is on right now, as the sum of the numbers in FUNCTIONS."""
    b = _Block(pid)
    if not b.at: return 0
    try: return b.get()
    finally: k.UnmapViewOfFile(b.at)

def _major(exe):
    n = v.GetFileVersionInfoSizeW(exe, None); d = C.create_string_buffer(n or 1); p, l = C.c_void_p(), W.UINT()
    if not n or not v.GetFileVersionInfoW(exe, 0, n, d) or not v.VerQueryValueW(d, "\\", C.byref(p), C.byref(l)): return 0
    return C.cast(p, C.POINTER(W.DWORD))[2] >> 16

def _load(pid, dll):
    p = k.OpenProcess(0x43A, False, pid)   # create thread, query, read, write, memory
    if not p: raise PermissionError("no access to Premiere Pro: is it open, and not as administrator?")
    try:
        x, n = C.create_unicode_buffer(600), W.DWORD(600)
        if not k.QueryFullProcessImageNameW(p, 0, x, C.byref(n)) or _major(x.value) not in range(22, 28): raise RuntimeError("only for Premiere Pro 2022 to 2027 (22.x to 27.x)")
        size = len(dll.encode("utf-16-le")) + 2; m = k.VirtualAllocEx(p, None, size, 0x3000, 4)
        if not m or not k.WriteProcessMemory(p, m, dll, size, None): raise RuntimeError("could not write to Premiere Pro")
        t = k.CreateRemoteThread(p, None, 0, k.GetProcAddress(k.GetModuleHandleW("kernel32"), b"LoadLibraryW"), m, 0, None)
        if t:
            if k.WaitForSingleObject(t, 15000) == 0: k.VirtualFreeEx(p, m, 0, 0x8000)
            k.CloseHandle(t)
    finally: k.CloseHandle(p)

def set_functions(pid, functions, dll=None):
    """Choose what is on: a sum of the numbers in FUNCTIONS, 0 = everything off. It replaces what was on. Loads the DLL the first time (some seconds)."""
    dll = os.path.abspath(dll or os.path.join(os.path.dirname(os.path.abspath(__file__)), "timeline_tweaks.dll"))
    turn = k.CreateMutexW(None, False, "Local\\TimelineModsSwitch"); got = k.WaitForSingleObject(turn, 20000) in (0, 0x80)   # one program at a time
    try:
        b = _Block(pid, 50)
        if not b.at:
            if b.denied: raise PermissionError("no access to Premiere Pro: it runs as administrator and this program does not")
            if not functions: return
            if not os.path.isfile(dll): raise FileNotFoundError(dll)
            _load(pid, dll); b = _Block(pid, 50)
            if not b.at: raise RuntimeError("the DLL did not start: close Premiere Pro, open it again and try once more")
        b.set(functions); k.UnmapViewOfFile(b.at)
    finally:
        if got: k.ReleaseMutex(turn)
        k.CloseHandle(turn)

if __name__ == "__main__":
    names = sys.argv[1:]; pid = premiere(); bad = [n for n in names if n not in FUNCTIONS and n != "off"]
    if bad: sys.exit(f"unknown: {', '.join(bad)}. Choose from: {', '.join(FUNCTIONS)}, off")
    if not pid: sys.exit("Open Premiere Pro and a project first.")
    if names: set_functions(pid, sum(FUNCTIONS[n] for n in set(names) if n != "off"))
    f = get_functions(pid); print("on:", ", ".join(n for n, b in FUNCTIONS.items() if f & b) or "nothing")
