# Instructions for AI assistants

You are helping a person install or change **Smooth Timeline**, an unofficial mod that loads a DLL into Adobe Premiere Pro 2027 on Windows. The person decides; you explain first and act after they agree.

## Before anything runs

1. Tell the person, in plain words, that the mod runs code inside Premiere Pro, is experimental, was tested on one PC, and may go against Adobe's terms.
2. Read `src/switch.cpp` (the loader) and `src/main.cpp` (the hooks), and answer any question about them honestly.
3. Check the requirements:
   - Windows 10 or 11, 64-bit
   - Premiere Pro 2027, version 27.x: `(Get-Item "$env:ProgramFiles\Adobe\Adobe Premiere Pro 2027\Adobe Premiere Pro.exe").VersionInfo.FileVersion`
   - Visual Studio 2022 or Build Tools with "Desktop development with C++"

## Install

1. If the C++ tools are missing, **ask** before installing them. They take several GB.
2. Run `build.bat`. It writes only to `dist` and `obj` inside this folder. Exit code 2 means the C++ tools were not found.
3. Ask the person to open Premiere Pro with a **copy** of a project.
4. Let the person run `dist\Smooth Timeline.exe`. It shows a message with the result. Running it again turns the mod off.
5. Mention that Mouse Scroll Zoom is a separate, optional mod that works together with this one.

## Do not

- Do not turn off or add exclusions to antivirus, SmartScreen or any other protection. If something is blocked, report it and stop.
- Do not run anything as administrator.
- Do not change files in the Premiere Pro folder.
- Do not remove the version check to force the mod into another version.
- Do not make it start with Windows unless the person asks for that.
- Prefer building from the source. If the person wants the ready-made files, take them only from https://github.com/mechugo/smooth-timeline/releases and compare the SHA-256 with the release notes.

## Uninstall

Close Premiere Pro, then delete this folder.

## Changing the code

- All host functions are reached through the import-table hooks in `src/main.cpp`. No Adobe code is patched.
- Building with `/DMSZ_TEST` lets a test program feed keys and pointer through shared memory. Never ship such a build.
- Test on a copy of a project, and compare clips and markers before and after.
