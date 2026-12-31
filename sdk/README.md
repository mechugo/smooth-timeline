# Timeline Tweaks for developers

Put the smooth timeline, or any other function of [Timeline Tweaks](https://github.com/mechugo/timeline-tweaks), in your own program. For Adobe Premiere Pro 2022 to 2027 (22.x to 27.x) on Windows. **Your program has to be 64-bit**, also in Python.

**Only want to use the mods in Premiere Pro? You do not need this.** Download `Timeline-Tweaks-v2.0.1.zip` instead.

## Files

| File | For |
|---|---|
| `timeline_tweaks.dll` | Does the work inside Premiere Pro. Ship it with your program |
| `timeline_tweaks.h` | C and C++, one header, nothing to link |
| `timeline_tweaks.py` | Python, one file, no packages. Also works from the command line |
| `example.cpp` | The smallest complete program |
| `LICENSE.txt` | Ship this text with your program |

In the repository, the DLL is not included: `build.bat` makes it in the `dist` folder.

## Functions

| C and C++ | Python | Number | What it does |
|---|---|---|---|
| `TTW_SMOOTH` | `smooth` | 64 | Smooth motion of the timeline |
| `TTW_WHEEL_ZOOM` | `wheel_zoom` | 1 | The wheel zooms at the pointer; Shift, Ctrl and Ctrl + Shift scroll and change the track height |
| `TTW_CLICK_HEAD` | `click_playhead` | 2 | A click on the tracks also moves the playhead (Selection tool, no Shift, Ctrl or Alt) |
| `TTW_MIDDLE_PAN` | `pan` | 4 | The middle button drags the timeline |
| `TTW_MONITORS` | `monitors` | 16 | Shift + wheel on a monitor's picture: frame by frame |
| `TTW_EFFECTS` | `effect_controls` | 32 | Shift + wheel on the keyframes of Effect Controls: frame by frame |
| `TTW_RULER_IN_OUT` | `ruler_in_out` | 8 | Dragging the upper half of the ruler marks In and Out. Premiere Pro in English only |

Add the numbers of the functions you want. A function that is off does nothing.

## C and C++

```cpp
#include "timeline_tweaks.h"

const wchar_t* dll = L"C:\\full\\path\\timeline_tweaks.dll";

int result = ttw_set(pid, dll, TTW_SMOOTH);              // only this one
ttw_set(pid, dll, ttw_get(pid) | TTW_SMOOTH);            // add it, and keep what is already on
ttw_set(pid, dll, ttw_get(pid) & ~TTW_SMOOTH);           // take it away, and keep the rest
ttw_set(pid, dll, 0);                                    // everything off
```

**`ttw_set` replaces everything that is on.** The user may have functions on in Timeline Tweaks, so adding and taking away, as above, is the polite way. `ttw_get` returns what is on, 0 = nothing.

`pid` is the process number of `Adobe Premiere Pro.exe`; `example.cpp` shows how to find it. `ttw_set` returns `TTW_OK` (0) or the reason it did not work:

| Result | Meaning |
|---|---|
| `TTW_NO_ACCESS` | Premiere Pro is closed, or runs as administrator and your program does not |
| `TTW_BAD_VERSION` | Not Premiere Pro 2022 to 2027 |
| `TTW_NO_DLL` | No file at that path |
| `TTW_FAILED` | The DLL did not start. In C and C++, `ttw_why` says how far it came. Premiere Pro has to be opened again |

## Python

```python
from timeline_tweaks import FUNCTIONS as F, premiere, set_functions, get_functions

pid = premiere()                                          # 0 when Premiere Pro is closed
set_functions(pid, F["smooth"])                           # only this one
set_functions(pid, F["wheel_zoom"] + F["pan"])            # only these two
set_functions(pid, get_functions(pid) | F["smooth"])      # add one, and keep what is already on
```

The DLL is expected next to `timeline_tweaks.py`; pass another place as `dll=`.

Or from the command line: `python timeline_tweaks.py smooth`, `python timeline_tweaks.py off`.

## Other languages

`timeline_tweaks.py` shows all of this with plain Windows calls:

1. **Check the version.** The file version of `Adobe Premiere Pro.exe` has to start with a number from 22 to 27. The DLL does not check this itself, and it was made only for those.
2. **Look for the memory the DLL shares**, `Local\TimelineMods1_<pid>`. If it is there, the DLL is already loaded: skip step 3.
3. **Load the DLL into Premiere Pro** with `OpenProcess`, `VirtualAllocEx`, `WriteProcessMemory` and `CreateRemoteThread` on `LoadLibraryW`. The path has to be a full one.
4. **Choose the functions** in the shared memory. These are 32-bit numbers:

| Byte | Field | |
|---|---|---|
| 0 | magic | `0x50505243` once the memory is ready |
| 4 | mode | write `4` with the smooth timeline, `2` with gestures only, `0` for everything off |
| 8 | hooked | above 0 once the DLL works. Wait for this |
| 912240 | functions | write the sum of the numbers above, without 64 |

Hold the mutex `Local\TimelineModsSwitch` from step 2 to 4.

## Good to know

- **The user has to do it again every time Premiere Pro opens.** Nothing stays behind when it closes.
- **Loading can take some seconds** the first time. Do not do it in the thread of your window.
- **Only one copy of the DLL works at a time.** If Timeline Tweaks or another program loaded it first, yours uses that copy, and both change the same functions.
- **Do not unload the DLL.** Write 0 instead: it goes quiet, and can be turned on again.
- Your users should know that your program loads a DLL into Premiere Pro, that this is unofficial, and that an antivirus may warn about it.
- The byte numbers belong to this shared memory name. If they ever change, the name changes too, so an old program finds nothing instead of writing in the wrong place.

## License

MIT. You may use, change and ship this, also in paid programs. The one condition: keep the copyright notice from `LICENSE.txt` (`LICENSE` in the repository). A link to the repository is welcome, but not required.
