# Instructions for AI assistants

You are helping a person install, change or build on **Timeline Tweaks**, an unofficial program that loads a DLL into Adobe Premiere Pro 2022 to 2027 on Windows. The person decides; you explain first and act after they agree.

## Before anything runs

1. Tell the person, in plain words, that the program runs code inside Premiere Pro, is experimental, was tested on one PC, looks for updates on GitHub by default, and may go against Adobe's terms.
2. Read `sdk/timeline_tweaks.h` (the loader), `app/update.h` (the updates) and `src/main.cpp` (the hooks), and answer any question about them honestly.
3. Check the requirements:
   - Windows 10 or 11, 64-bit
   - Premiere Pro 2022 to 2027, version 22.x to 27.x: `(Get-Item "$env:ProgramFiles\Adobe\Adobe Premiere Pro *\Adobe Premiere Pro.exe").VersionInfo.FileVersion`
   - Visual Studio 2022 or Build Tools with "Desktop development with C++"

## Install

1. If the C++ tools are missing, **ask** before installing them. They take several GB.
2. Run `build.bat`. It writes only to `dist` and `obj` inside this folder. Exit code 2 means the C++ tools were not found.
3. Ask the person to open Premiere Pro with a **copy** of a project.
4. Let the person open `dist\Timeline Tweaks.exe`, choose the functions and click **Start mods**. It has to be done again every time Premiere Pro opens, unless the person switches on **Start with Premiere Pro** in the settings.
5. Explain that **Update automatically** replaces a program built from the source when a newer version is released, and that it can be switched off in the settings.

## Using a function in another program

Read `sdk/README.md`. Use `sdk/timeline_tweaks.h` or `sdk/timeline_tweaks.py` as they are, ship `timeline_tweaks.dll` and keep the copyright notice from `LICENSE`. Do not write other fields of the shared memory than the ones named there.

## Do not

- Do not turn off or add exclusions to antivirus, SmartScreen or any other protection. If something is blocked, report it and stop.
- Do not run anything as administrator.
- Do not change files in the Premiere Pro folder.
- Do not remove the version check to force the mod into another version.
- Do not switch on **Start with Premiere Pro** or **Open with Windows** unless the person asks for that. They make a part of the program start with Windows.
- Prefer building from the source. If the person wants the ready-made files, take them only from https://github.com/mechugo/timeline-tweaks/releases and compare the SHA-256 with the release notes.

## Uninstall

Close Premiere Pro, then delete this folder.

## Changing the code

- All host functions are reached through the import-table hooks in `src/main.cpp`. No Adobe code is patched.
- The version is written only in `app/version.h`. A release needs a tag `vX.Y.Z` and a zip named `Timeline-Tweaks-vX.Y.Z.zip` with one folder, `Timeline Tweaks`, or the automatic update will not take it.
- Building with `/DTTW_TEST` lets a test program take the place of Premiere Pro and of GitHub. Never ship such a build.
- Test on a copy of a project, and compare clips and markers before and after.
