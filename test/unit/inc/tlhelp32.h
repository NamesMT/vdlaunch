#pragma once
#include <windows.h>
#define TH32CS_SNAPPROCESS 2
struct PROCESSENTRY32W { DWORD dwSize, th32ProcessID, th32ParentProcessID; };
inline HANDLE CreateToolhelp32Snapshot(DWORD, DWORD) { return INVALID_HANDLE_VALUE; }
inline BOOL Process32FirstW(HANDLE, PROCESSENTRY32W*) { return 0; }
inline BOOL Process32NextW(HANDLE, PROCESSENTRY32W*) { return 0; }
