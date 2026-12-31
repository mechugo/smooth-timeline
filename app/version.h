#pragma once
// The only place where the version is written
#define TTW_V1 2
#define TTW_V2 0
#define TTW_V3 1
#define VSTR_(x) L## #x
#define VSTR(x) VSTR_(x)
#define VERSION VSTR(TTW_V1) L"." VSTR(TTW_V2) L"." VSTR(TTW_V3)
#define VERSION_NUMBERS TTW_V1,TTW_V2,TTW_V3,0
