![Smooth Timeline: before 49 FPS, after 223 FPS while scrolling](assets/banner.png)

<p align="center">
  <img src="assets/before-after.gif" width="100%" alt="First Before, then After. Scrolling: 49 FPS, then 223 FPS. Zooming: 33 FPS, then 192 FPS">
</p>

# Smooth Timeline

**An unofficial, open-source mod that makes the timeline of Adobe Premiere Pro 2027 move smoothly on Windows.** Your mouse and keyboard keep working exactly as before. Only the motion changes.

> [!TIP]
> **From the same creator: [Mouse Scroll Zoom](https://github.com/mechugo/mouse-scroll-zoom).** Zoom the timeline with just the scroll wheel, no Alt key. The two mods work together.

> [!WARNING]
> **Experimental. Work on a copy of your project.**
> This mod loads a DLL into Premiere Pro while it runs. Version 1.0.0 was tested on one PC only: each mod alone, both together, turning them on and off, and hundreds of random gestures. Cutting, undo, long sessions and other PCs have not been tested yet.
> It is not made, supported or endorsed by Adobe, and changing how Premiere Pro behaves may go against [Adobe's terms](https://www.adobe.com/legal/terms.html). Using it is your own decision and risk.

## What it does

Premiere Pro moves its timeline in jumps: one per wheel click. With this mod the timeline glides at the refresh rate of the monitor it is on (60, 144, 240 Hz...).

- Scrolling and zooming with the wheel
- Dragging the horizontal and vertical scrollbars
- Dragging the playhead, also when it scrolls at the edge

Premiere still redraws at its own pace. The mod slides the pictures it has already drawn.

The numbers above are how often the timeline changed on screen, measured on one PC with a 240 Hz monitor. Yours will differ. The moving pictures are illustrations.

**What it does not change:** playback and the picture in the program monitor keep Premiere's own speed.

## Requirements

- Windows 10 or 11, 64-bit
- Adobe Premiere Pro 2027 (version 27), your own licensed copy. Other versions are refused.
- To build it: Visual Studio 2022, or the free [Build Tools for Visual Studio 2022](https://visualstudio.microsoft.com/downloads/), with **Desktop development with C++**

## Install

1. Download `Smooth-Timeline-v1.0.0.zip` from the [latest release](https://github.com/mechugo/smooth-timeline/releases/latest) and extract the **whole** folder. Keep the files together.
2. Open Premiere Pro and a **copy** of a project.
3. Run `Smooth Timeline.exe`. Run it again to turn the mod off.

The mod stays on until you close Premiere Pro. Repeat steps 2 and 3 the next time you open it.

The files are not signed, so Windows or your antivirus may warn about them. If you would rather not trust a download, build it yourself.

### Build it from the source

This way you can see exactly what runs.

```bat
git clone https://github.com/mechugo/smooth-timeline.git
cd smooth-timeline
build.bat
```

The program is now in the `dist` folder. Use it as in steps 2 and 3 above.

### Install with an AI assistant

If you use a coding assistant that can run commands on your PC, paste this:

```text
Help me install https://github.com/mechugo/smooth-timeline on this Windows PC.
Read README.md and AGENTS.md first. Before running anything, tell me in plain words
what the mod does and its risks, and check that I have Premiere Pro 2027 and the
Visual Studio 2022 C++ tools. Ask me before installing anything or changing any
security setting. Then build it with build.bat and show me how to turn it on and off.
```

[AGENTS.md](AGENTS.md) holds the steps and limits for the assistant.

## Using both mods

**Smooth Timeline** and **[Mouse Scroll Zoom](https://github.com/mechugo/mouse-scroll-zoom)** are separate. Install only the one you want, or both.

With both, start each program once, in any order. The second one finds the first already running in Premiere Pro and only adds its own part. Turning one off leaves the other on. If you update one, update the other too.

## Uninstall

Close Premiere Pro and delete the folder. The mod installs nothing, changes no Premiere Pro file, does not start with Windows and writes nothing outside its own folder.

## How it works

`Smooth Timeline.exe` finds the running Premiere Pro and loads `smooth_timeline.dll` into it with `CreateRemoteThread` and `LoadLibraryW`. The DLL redirects a few Windows functions (such as `DispatchMessage` and `InvalidateRect`) **in memory**, in Premiere's import table, to know when the timeline was drawn. A DirectComposition layer over the timeline shows the smooth motion.

- No Adobe file is changed, and none is included here. The loader only reads the version number of Premiere Pro.
- No network access, no telemetry, no administrator rights.
- It does not touch licensing, activation or any protection in Premiere Pro.

**Antivirus.** Loading a DLL into another program is also something malware does, so an antivirus may warn about it. If yours does, read the source and decide for yourself. Do not turn your protection off for this mod.

## Known limits

- Tested with 100% display scaling and the dark theme. With other settings, vertical scrolling and the scrollbars may move in Premiere's normal steps.
- The playhead still snaps to edits when Snap is on.
- The round handles of the vertical scrollbars (track height) move in Premiere's normal steps.


## Source

Both mods share one engine, so the `src` folder is the same in both repositories. Each `build.bat` builds only its own program.

| File | Contents |
|---|---|
| `src/main.cpp` | Hooks, redraw merging, message handling |
| `src/smooth.cpp`, `vert.inl`, `head.inl` | Smooth motion: sideways, up and down, playhead |
| `src/nav.inl`, `panels.inl` | Gestures, and finding the parts of the timeline |
| `src/cursor.inl` | The In/Out pointer |
| `src/switch.cpp` | The program that turns a mod on and off |

## License and trademarks

[MIT](LICENSE). Bug reports are welcome in Issues; for security problems see [SECURITY.md](SECURITY.md).

Adobe and Premiere Pro are either registered trademarks or trademarks of Adobe in the United States and/or other countries. This project is independent and is not affiliated with, sponsored by or endorsed by Adobe.
