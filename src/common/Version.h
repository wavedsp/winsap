#pragma once

// WinSap Version Information
// The one place the version is set: change the three numbers below. The About
// dialog and the manifest (winsap.vcxproj reads this file) take it from here.

#define WINSAP_VERSION_MAJOR    3
#define WINSAP_VERSION_MINOR    2
#define WINSAP_VERSION_PATCH    0

// Version string for display (wide, for the About dialog)
#define WINSAP_VERSION_TEXT_(major, minor, patch) L ## #major L"." L ## #minor L"." L ## #patch
#define WINSAP_VERSION_TEXT(major, minor, patch) WINSAP_VERSION_TEXT_(major, minor, patch)
#define WINSAP_VERSION_STRING   WINSAP_VERSION_TEXT(WINSAP_VERSION_MAJOR, WINSAP_VERSION_MINOR, WINSAP_VERSION_PATCH)

// Copyright year
#define WINSAP_COPYRIGHT_YEAR   L"2026"