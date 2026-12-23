#pragma once
#include <windows.h>
inline HRESULT SHGetFolderPathW(HWND, int, HANDLE, DWORD, wchar_t*) { return -1; }
