# Security

This project loads a DLL into a running Adobe Premiere Pro process, only when you click **Turn on** in `Timeline Tweaks.exe`, or after you switched on **Turn on by itself**, which is off at first and starts a small helper with Windows (`app/wait.h`). It has no telemetry, and it does not ask for administrator rights. The program only opens a process named `Adobe Premiere Pro.exe`, version 26 or 27.

## Connections and updates

While **Update automatically** is on, which is the default, the program does this each time its window opens:

1. It asks `api.github.com` for the latest release of this repository.
2. If that is a newer version, it downloads its zip over HTTPS, only from this repository's releases, and compares its SHA-256 with the one GitHub gives.
3. It checks the version inside, replaces its own three files and opens again. If a step fails, the old files are put back.

The files are not signed. The SHA-256 protects against a damaged or swapped download, not against someone who controls the GitHub account, which is protected with a passkey and two-factor authentication. If you prefer to decide yourself, switch **Update automatically** off, or set `auto_update=0` in `settings.ini`: Timeline Tweaks itself then makes no connection. The window is drawn by Microsoft Edge WebView2, a part of Windows made by Microsoft. The program asks it to keep its background traffic off, but it may still contact Microsoft on its own.

The only official downloads are the zips in this repository's [Releases](https://github.com/mechugo/timeline-tweaks/releases), with their SHA-256 in the release notes. A copy from anywhere else does not come from here.

## Reporting a problem

Use **Security > Report a vulnerability** in this repository to report privately. If that is not available, open an issue without the details and ask for a private contact.

If this code is being misused, or you believe something here should not be published, please report it the same way.
