![Timeline Tweaks: smooth timeline, zoom with the wheel, one program](assets/banner.png)

<p align="center">
  <img src="assets/launcher.gif" width="100%" alt="The Timeline Tweaks window in use: each function has a switch and a before and after picture. Then a click on Start mods">
</p>

<h1 align="center">Timeline Tweaks</h1>

<p align="center">
  <b>Small mods for Adobe Premiere Pro 2022 to 2027 on Windows, in one program.</b><br>
  Open it, choose what you want, click <b>Start mods</b>. Free, open source and unofficial.
</p>

<h3 align="center"><a href="https://github.com/mechugo/timeline-tweaks/releases/download/v2.0.1/Timeline-Tweaks-v2.0.1.zip">Download Timeline Tweaks</a></h3>

> [!IMPORTANT]
> **Smooth Timeline and Mouse Scroll Zoom are now Timeline Tweaks.** The two mods became one program with a new name. Everything is in it, and you choose what is on.

## See what it does

### Smooth timeline

Scrolling, zooming and dragging the playhead glide. [About the numbers](#good-to-know-about-the-functions)

<p align="center">
  <img src="assets/smooth.gif" width="100%" alt="First Before, then After. Scrolling: 49 FPS, then 223 FPS. Zooming: 33 FPS, then 192 FPS">
</p>

### Scroll to zoom

Just scroll. No Alt key.

<p align="center">
  <img src="assets/zoom.gif" width="100%" alt="Before: scrolling the wheel does not zoom. After: it zooms at the pointer, and back out to the whole timeline">
</p>

### Click to move the playhead

Click a clip or an empty spot, and the playhead jumps there.

<p align="center">
  <img src="assets/click.gif" width="100%" alt="Before: clicking a clip leaves the playhead where it was. After: the playhead follows">
</p>

### Drag with the middle button

Hold it and move the timeline with your hand.

<p align="center">
  <img src="assets/pan.gif" width="100%" alt="Before: dragging with the middle button does nothing. After: it moves the timeline">
</p>

### Frame by frame on the monitors

Shift + scroll on the picture.

<p align="center">
  <img src="assets/monitors.gif" width="100%" alt="Before: Shift and scroll over the picture stays on the same frame. After: it goes frame by frame">
</p>

### Frame by frame on keyframes

Shift + scroll in Effect Controls.

<p align="center">
  <img src="assets/keyframes.gif" width="100%" alt="Before: Shift and scroll over the keyframes stays on the same frame. After: it goes frame by frame">
</p>

### Mark In and Out on the ruler

Drag on the upper half of the ruler. Off until you switch it on.

<p align="center">
  <img src="assets/inout.gif" width="100%" alt="Before: dragging on the ruler marks nothing. After: it marks In and Out">
</p>

## Which file do I download?

| You want to... | Download |
|---|---|
| **Use it in Premiere Pro** | **[`Timeline-Tweaks-v2.0.1.zip`](https://github.com/mechugo/timeline-tweaks/releases/download/v2.0.1/Timeline-Tweaks-v2.0.1.zip)**. It is the only file you need. |
| Add a function to a program you are making | [`Timeline-Tweaks-for-developers-v2.0.1.zip`](https://github.com/mechugo/timeline-tweaks/releases/download/v2.0.1/Timeline-Tweaks-for-developers-v2.0.1.zip). See [For developers](#for-developers). |

> [!WARNING]
> **Experimental. Work on a copy of your project.**
> This program loads a DLL into Premiere Pro while it runs. It was tested on one PC only, with Windows 10 and [these versions](#tested-versions): every function, turning it on and off, and random gestures, after which no clip had moved. Cutting, undo, long sessions, Windows 11 and other PCs have not been tested yet.
> It is not made, supported or endorsed by Adobe, and changing how Premiere Pro behaves may go against [Adobe's terms](https://www.adobe.com/legal/terms.html). Using it is your own decision and risk.

## Install

1. Download [`Timeline-Tweaks-v2.0.1.zip`](https://github.com/mechugo/timeline-tweaks/releases/download/v2.0.1/Timeline-Tweaks-v2.0.1.zip) and extract the **whole** folder. Keep the files together.
2. Open Premiere Pro and a **copy** of a project.
3. Open `Timeline Tweaks.exe`, choose the functions and click **Start mods**.

**The mods stop when Premiere Pro closes.** Start them again the next time, or open the settings (the gear) and switch on **Start with Premiere Pro**. You can close the window after starting them, and open it again at any time to change something: it takes effect right away.

While the program runs, its icon is next to the clock: in colour when the mods are on, grey when they are off. The X only hides the window: click the icon to open it again, or right-click it and choose **Quit**. You can change that in the settings.

The settings also have **Open with Windows**, which starts it as just that icon, and **Update automatically**. The button with the sun or the moon switches between the light and the dark theme.

Everything is free. If you want to support the project, the orange button at the top opens a [Ko-fi](https://ko-fi.com/hugo671260) page in your browser.

The files are not signed, so Windows or your antivirus may warn about them. If you would rather not trust a download, [build it yourself](#build-it-from-the-source).

**Coming from Smooth Timeline or Mouse Scroll Zoom 1.0.0?** Close Premiere Pro, delete the old folders and use this one instead.

**Something does not work?** Open the settings and click **Report a problem**. It writes down what went wrong and your versions, without names of people, folders or projects. It does list your PC, your antivirus and the files of other programs loaded in Premiere Pro. Nothing is sent by itself: read it, copy it and paste it in an [issue](https://github.com/mechugo/timeline-tweaks/issues).

## Tested versions

| Premiere Pro | Versions tested |
|---|---|
| 2027 | 27.0.1 |
| 2026 | 26.0.0, 26.5.2 (with Timeline Tweaks 2.0.0) |
| 2025 | 25.6.4 |
| 2024 | 24.6.1 |
| 2023 | 23.6.0 |
| 2022 | 22.6.2 |

Other versions between 22 and 27 should work too, but were not tested.

## Good to know about the functions

- **The FPS numbers** are how often the timeline changed on screen, measured on one PC with a 240 Hz monitor. Yours will differ. The moving pictures on this page are illustrations.
- **Playback does not change.** The smooth timeline is about moving around: scrolling, zooming, the scrollbars and the playhead. Playback and the picture in the program monitor keep Premiere's own speed.
- **Click to move the playhead** works with the Selection tool (V), without Shift, Ctrl or Alt.
- **Mark In and Out on the ruler** changes what the ruler does, so it is off at first. It only works with Premiere Pro in English.

<details>
<summary><b>Every mouse gesture</b></summary>

| Function | Where | Gesture | Result |
|---|---|---|---|
| Scroll to zoom | Tracks | Wheel, or Alt + wheel | Zoom at the pointer |
| | Tracks | Shift + wheel | Scroll the video or audio tracks up and down |
| | Tracks | Ctrl + wheel, tilt wheel | Scroll sideways |
| | Tracks | Ctrl + Shift + wheel | Height of all tracks in that half |
| | Track names | Wheel | Scroll the tracks |
| | Track names | Alt + wheel | Height of that track only |
| Click to move the playhead | Tracks | Click | Moves the playhead and selects the clip |
| Drag with the middle button | Tracks | Middle button | Drags the timeline in any direction |
| Frame by frame on the monitors | Picture | Shift + wheel | Frame by frame |
| | Picture | Ctrl + wheel | Move the zoomed picture sideways |
| Frame by frame on keyframes | Effect Controls | Shift + wheel | Frame by frame |
| Mark In and Out on the ruler | Ruler, upper half | Drag | Marks In and Out |
| | Ruler, upper half | Double click | Clears In and Out |
| | Ruler, near In or Out | Drag | Adjusts only that point |
| | Ruler, lower half | Drag | Moves the playhead |

</details>

## Requirements

- Windows 10 or 11, 64-bit
- Adobe Premiere Pro 2022 to 2027 (version 22 to 27), your own licensed copy. Other versions are refused. If more than one is open, **Start mods** works in all of them. See the [tested versions](#tested-versions).
- Microsoft Edge WebView2 for the window. Windows 11 has it, and most Windows 10 PCs do too. Without it, the program turns on and off with a message instead, using `settings.ini`.

There is no Mac or Linux version: the mod is built on parts of Windows.

## Updates

When the window opens, and once an hour while it is open, it asks GitHub whether there is a newer version. A notice on the first page tells you when there is one. An update is downloaded, its SHA-256 is compared with the one GitHub gives, and the program opens again in the new version. Your choices stay.

With **Update automatically** on, this happens by itself when the window opens. With it off, nothing is installed until you click **Update** in the notice. The question to GitHub is the only connection that Timeline Tweaks itself makes, besides the download. The window is drawn by Microsoft Edge WebView2, a part of Windows made by Microsoft, which may contact Microsoft on its own.

## For developers

Want the smooth timeline, or any single function, in your own program? **Go ahead.** The license is MIT: use it, change it and ship it, also in paid programs. The only condition is to keep the copyright notice from [LICENSE](LICENSE).

`Timeline-Tweaks-for-developers-v2.0.1.zip` has:

- `timeline_tweaks.dll`, which does the work inside Premiere Pro
- `timeline_tweaks.h` for C and C++, and `timeline_tweaks.py` for Python
- a small example, and a guide that also covers other languages
- `LICENSE.txt`, the text to ship with your program

One line turns on what you want. Your program has to be 64-bit:

```cpp
ttw_set(pid, L"C:\\full\\path\\timeline_tweaks.dll", TTW_SMOOTH);                       // only the smooth timeline
ttw_set(pid, L"C:\\full\\path\\timeline_tweaks.dll", TTW_WHEEL_ZOOM | TTW_MIDDLE_PAN);  // only these two gestures
ttw_set(pid, L"C:\\full\\path\\timeline_tweaks.dll", ttw_get(pid) | TTW_SMOOTH);           // add one, and keep what the user already has on
```

**Why one DLL and not one per function?** They all need the same hooks inside Premiere Pro, and several DLLs doing that at once would get in each other's way. With one DLL, a function that is off does nothing, and your program and Timeline Tweaks can run at the same time.

The full guide is in [sdk/README.md](sdk/README.md).

## Build it from the source

This way you can see exactly what runs. You need Visual Studio 2022, or the free [Build Tools for Visual Studio 2022](https://visualstudio.microsoft.com/downloads/), with **Desktop development with C++**.

```bat
git clone https://github.com/mechugo/timeline-tweaks.git
cd timeline-tweaks
build.bat
```

The program is now in the `dist` folder. Start with step 2 of [Install](#install).

**Switch off Update automatically in the settings.** Otherwise the next release will replace the program you built.

### Install with an AI assistant

If you use a coding assistant that can run commands on your PC, paste this:

```text
Help me install https://github.com/mechugo/timeline-tweaks on this Windows PC.
Read README.md and AGENTS.md first. Before running anything, tell me in plain words
what the program does and its risks, and check that I have Premiere Pro 2022 to 2027 and the
Visual Studio 2022 C++ tools. Ask me before installing anything or changing any
security setting. Then build it with build.bat and show me how to start and stop it.
```

[AGENTS.md](AGENTS.md) holds the steps and limits for the assistant.

## Uninstall

Switch off **Start with Premiere Pro** and **Open with Windows** if you used them, close Premiere Pro and delete the folder. The program changes no Premiere Pro file. It keeps everything in its own folder; only if that folder cannot be written to, the window keeps its data in `%TEMP%\TimelineTweaks`.

## How it works

`Timeline Tweaks.exe` finds the running Premiere Pro and loads `timeline_tweaks.dll` into it with `CreateRemoteThread` and `LoadLibraryW`. The DLL redirects a few Windows functions (such as `DispatchMessage` and `InvalidateRect`) **in memory**, in Premiere's import tables: that of the program itself, or in older versions those of its interface files, such as `dvaui.dll`. That is how it knows when the timeline was drawn, and how it turns your gestures into ones Premiere already understands. A DirectComposition layer over the timeline shows the smooth motion.

- No Adobe file is changed, and none is included here. The program only reads the version number of Premiere Pro.
- **Start with Premiere Pro** and **Open with Windows** are off until you switch them on. The first one starts a small helper with Windows, without a window, that waits for Premiere Pro to open. The second one starts this program as an icon next to the clock, or with its window if you switch off **Open minimized**. They are the entries `Timeline Tweaks` and `Timeline Tweaks launcher` in `HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Run`, and switching them off removes them.
- No telemetry and no administrator rights. The only connection the program makes is the [update check](#updates).
- It does not touch licensing, activation or any protection in Premiere Pro.

**Antivirus.** Loading a DLL into another program is also something malware does, so an antivirus may warn about it. If yours does, read the source and decide for yourself. Do not turn your protection off for this program.

## Known limits

- Tested with 100% display scaling and the dark theme. With other settings, vertical scrolling and the scrollbars may move in Premiere's normal steps.
- The playhead still snaps to edits when Snap is on.
- The round handles of the vertical scrollbars (track height) move in Premiere's normal steps.
- Without the smooth timeline, the timeline settles on Premiere's next scroll step after you let go of the middle button.

## Source

| Folder | Contents |
|---|---|
| `src` | The DLL: hooks and redraws (`main.cpp`), smooth motion (`smooth.cpp`, `vert.inl`, `head.inl`), gestures (`nav.inl`, `panels.inl`, `cursor.inl`) |
| `app` | The program: window (`window.cpp`, `corners.h`, `ui`), choices (`engine.h`), updates (`update.h`), starting with Premiere Pro or Windows (`wait.h`), the report (`report.h`) |
| `sdk` | The files for developers. The program itself uses the same header |

## License and trademarks

[MIT](LICENSE). The window uses the [Inter](app/ui/Inter-LICENSE.txt) font and Microsoft's [WebView2 loader](app/webview2/LICENSE.txt), each under its own license. Bug reports are welcome in Issues; for security problems see [SECURITY.md](SECURITY.md).

Adobe and Premiere Pro are either registered trademarks or trademarks of Adobe in the United States and/or other countries. This project is independent and is not affiliated with, sponsored by or endorsed by Adobe.
