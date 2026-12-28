# Security

This project loads a DLL into a running Adobe Premiere Pro process, only when you start `Smooth Timeline.exe` yourself. It has no network access, no telemetry and no automatic start, and it does not ask for administrator rights. The loader only opens a process named `Adobe Premiere Pro.exe`, version 27.

The only official download is the zip in this repository's [Releases](https://github.com/mechugo/smooth-timeline/releases), with its SHA-256 in the release notes. A copy from anywhere else does not come from here.

## Reporting a problem

Use **Security > Report a vulnerability** in this repository to report privately. If that is not available, open an issue without the details and ask for a private contact.

If this code is being misused, or you believe something here should not be published, please report it the same way.
