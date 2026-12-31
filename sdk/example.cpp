// The smallest program that turns on one function. Build it in a "x64 Native Tools Command Prompt for VS 2022", in this folder:
//     cl /EHsc example.cpp
// then open Premiere Pro with a copy of a project and run:   example.exe        (example.exe off turns it off)
#include "timeline_tweaks.h"
#include <tlhelp32.h>
#include <stdio.h>
#include <string.h>

static DWORD premiere() {
    DWORD pid = 0; HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0); PROCESSENTRY32W e = { sizeof e };
    for (BOOL b = Process32FirstW(s, &e); b; b = Process32NextW(s, &e)) if (!_wcsicmp(e.szExeFile, L"Adobe Premiere Pro.exe")) pid = e.th32ProcessID;
    CloseHandle(s); return pid;
}

int main(int argc, char** argv) {
    DWORD pid = argc > 2 ? strtoul(argv[2], 0, 10) : premiere();
    if (!pid) { puts("Open Premiere Pro first."); return 1; }

    wchar_t dll[MAX_PATH]; GetFullPathNameW(L"timeline_tweaks.dll", MAX_PATH, dll, 0);        // has to be a full path
    bool off = argc > 1 && !strcmp(argv[1], "off");

    int result = ttw_set(pid, dll, off ? 0 : TTW_SMOOTH);                                       // the function you want

    const char* say[] = { "done", "no access to Premiere Pro", "this is not Premiere Pro 2022 to 2027", "timeline_tweaks.dll not found", "could not start: open Premiere Pro again" };
    printf("%s. On now: %d\n", say[result], ttw_get(pid));
    return result;
}
