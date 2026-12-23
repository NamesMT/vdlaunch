#pragma once
#include <windows.h>
#define SEE_MASK_NOCLOSEPROCESS 0x40
#define SEE_MASK_NOASYNC 0x100
#define SEE_MASK_FLAG_NO_UI 0x400
struct SHELLEXECUTEINFOW {
  DWORD cbSize, fMask; HWND hwnd; LPCWSTR lpVerb, lpFile, lpParameters, lpDirectory; int nShow; HANDLE hProcess;
};
BOOL ShellExecuteExW(SHELLEXECUTEINFOW*);
LPWSTR* CommandLineToArgvW(const wchar_t*, int*);
