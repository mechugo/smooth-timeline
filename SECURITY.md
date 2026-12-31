# Security

This project loads a DLL into a running Adobe Premiere Pro process, only when you click **Start mods** in `Timeline Tweaks.exe`, or after you switched on **Start with Premiere Pro**, which is off at first and starts a small helper with Windows (`app/wait.h`). It has no telemetry, and it does not ask for administrator rights. The program only loads the DLL into a process named `Adobe Premiere Pro.exe`, version 22 to 27.

## Connections and updates

Each time its window opens, and once an hour while it is open, the program asks `api.github.com` for the latest release of this repository. If that is a newer version, a notice shows it. Then, by itself when the window opens and **Update automatically** is on, which is the default, or when you click **Update**:

1. It downloads its zip over HTTPS, only from this repository's releases, and compares its SHA-256 with the one GitHub gives.
2. It checks the version inside, replaces its own three files and opens again. If a step fails, the old files are put back.

The files are not signed. The SHA-256 protects against a damaged or swapped download, not against someone who controls the GitHub account, which is protected with a passkey and two-factor authentication. If you prefer to decide yourself, switch **Update automatically** off, or set `auto_update=0` in `settings.ini`: nothing is then downloaded until you click **Update**. The program still asks GitHub for the latest version number. The window is drawn by Microsoft Edge WebView2, a part of Windows made by Microsoft. The program asks it to keep its background traffic off, but it may still contact Microsoft on its own.

The only official downloads are the zips in this repository's [Releases](https://github.com/mechugo/timeline-tweaks/releases), with their SHA-256 in the release notes. A copy from anywhere else does not come from here.

## The report

**Report a problem** in the settings writes a text with what went wrong, the versions of Premiere Pro and Windows, the hardware, the antivirus, and the names of the files of other companies that are loaded in Premiere Pro (`app/report.h`). It leaves out names of people, of the PC, of folders and of projects. The program does not send it: it shows the text, and you copy it and decide where it goes. The result of the last start is kept in `settings.ini`.

## Reporting a problem

Use **Security > Report a vulnerability** in this repository to report privately. If that is not available, open an issue without the details and ask for a private contact.

If this code is being misused, or you believe something here should not be published, please report it the same way.
