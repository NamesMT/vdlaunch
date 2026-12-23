#pragma once
// Just enough Win32 to run the launcher's logic on Linux. File calls map C:\ to
// shim::root and follow Microsoft's documented semantics; this is not Windows.
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <string>
#include <vector>

typedef unsigned int DWORD, UINT;
typedef unsigned long long ULONGLONG;
typedef unsigned short WORD;
typedef int LONG, BOOL;
typedef long HRESULT;
typedef intptr_t LPARAM;
typedef const wchar_t* LPCWSTR;
typedef wchar_t *LPWSTR, *LPWCH;
typedef void *HANDLE, *HMODULE, *HRSRC, *HGLOBAL, *HWND, *PVOID;
typedef BOOL (*WNDENUMPROC)(HWND, LPARAM);

#define WINAPI
#define CALLBACK
#define TRUE 1
#define FALSE 0
#define SUCCEEDED(h) ((h) >= 0)
#define MAX_PATH 260
#define CP_UTF8 65001
#define INFINITE 0xFFFFFFFFu
#define _TRUNCATE ((size_t)-1)
#define CSIDL_DESKTOPDIRECTORY 16
#define INVALID_FILE_ATTRIBUTES ((DWORD)-1)
#define FILE_ATTRIBUTE_DIRECTORY 16
#define FILE_ATTRIBUTE_NORMAL 128
#define GENERIC_READ 1u
#define GENERIC_WRITE 2u
#define FILE_SHARE_READ 1
#define FILE_SHARE_WRITE 2
#define OPEN_EXISTING 3
#define CREATE_ALWAYS 2
#define FILE_BEGIN 0
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
#define MOVEFILE_REPLACE_EXISTING 1
#define ATTACH_PARENT_PROCESS ((DWORD)-1)
#define CREATE_UNICODE_ENVIRONMENT 0x400
#define MB_OK 0
#define MB_ICONWARNING 0x30
#define MB_ICONERROR 0x10
#define MB_SETFOREGROUND 0x10000
#define GW_OWNER 4
#define SW_SHOWNORMAL 1
#define ERROR_FILE_NOT_FOUND 2
#define ERROR_ALREADY_EXISTS 183
#define ERROR_ELEVATION_REQUIRED 740
#define ERROR_CANCELLED 1223
#define COINIT_APARTMENTTHREADED 2
#define COINIT_DISABLE_OLE1DDE 4
#define MAKEINTRESOURCEW(i) ((LPCWSTR)(uintptr_t)(i))
#define RT_RCDATA ((LPCWSTR)10)
#define IMAGE_DOS_SIGNATURE 0x5A4D
#define IMAGE_NT_SIGNATURE 0x4550
#define IMAGE_SUBSYSTEM_WINDOWS_CUI 3
#define IMAGE_FILE_MACHINE_I386 0x14c
#define IMAGE_FILE_MACHINE_AMD64 0x8664

struct IMAGE_DOS_HEADER { WORD e_magic; WORD rest[29]; LONG e_lfanew; };
struct IMAGE_FILE_HEADER { WORD Machine; WORD sections; DWORD a, b, c; WORD d, e; };
struct IMAGE_NT_HEADERS { DWORD Signature; IMAGE_FILE_HEADER FileHeader; struct { WORD pad[34]; WORD Subsystem; } OptionalHeader; };
struct CRITICAL_SECTION {};
struct SYSTEMTIME { WORD wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds; };
typedef struct { DWORD dwOSVersionInfoSize, dwMajorVersion, dwMinorVersion, dwBuildNumber; } RTL_OSVERSIONINFOW, *PRTL_OSVERSIONINFOW;
struct STARTUPINFOW { DWORD cb; };
struct PROCESS_INFORMATION { HANDLE hProcess, hThread; DWORD dwProcessId, dwThreadId; };

namespace shim {
struct Launch { bool called = false; std::wstring app, params, cwd, verb; std::vector<std::wstring> env; };
extern std::string  root;              // host folder standing in for C:
extern std::wstring cwd, exe, cmdline;
extern DWORD        error;
extern DWORD        create_error, shell_error;  // non-zero: that launch call fails
extern std::wstring fail_move_from;    // a move of this path fails
extern Launch       created, shelled;
extern int          dialogs;
extern bool         desktops;          // virtual desktops are available
extern int          window_polls;
std::string host(const std::wstring& path);
}

int WideCharToMultiByte(int, int, const wchar_t*, int, char*, int, void*, void*);
int MultiByteToWideChar(int, int, const char*, int, wchar_t*, int);
DWORD GetModuleFileNameW(void*, wchar_t*, DWORD);
DWORD GetCurrentDirectoryW(DWORD, wchar_t*);
DWORD GetFullPathNameW(const wchar_t*, DWORD, wchar_t*, void*);
DWORD GetFileAttributesW(const wchar_t*);
DWORD GetEnvironmentVariableW(const wchar_t*, wchar_t*, DWORD);
LPWCH GetEnvironmentStringsW();
void  FreeEnvironmentStringsW(LPWCH);
LPWSTR GetCommandLineW();
HANDLE CreateFileW(const wchar_t*, DWORD, DWORD, void*, DWORD, DWORD, HANDLE);
BOOL ReadFile(HANDLE, void*, DWORD, DWORD*, void*);
BOOL WriteFile(HANDLE, const void*, DWORD, DWORD*, void*);
DWORD SetFilePointer(HANDLE, LONG, void*, DWORD);
BOOL CloseHandle(HANDLE);
BOOL DeleteFileW(const wchar_t*);
BOOL MoveFileW(const wchar_t*, const wchar_t*);
BOOL MoveFileExW(const wchar_t*, const wchar_t*, DWORD);
BOOL CreateProcessW(const wchar_t*, wchar_t*, void*, void*, BOOL, DWORD, void*, const wchar_t*, STARTUPINFOW*, PROCESS_INFORMATION*);
int  MessageBoxW(HWND, const wchar_t*, const wchar_t*, UINT);
FILE* _wfopen(const wchar_t*, const wchar_t*);

inline void* LocalFree(void* p) { return p; }
inline DWORD GetLastError() { return shim::error; }
inline void SetLastError(DWORD e) { shim::error = e; }
inline BOOL FlushFileBuffers(HANDLE) { return 1; }
inline void InitializeCriticalSection(void*) {}
inline void EnterCriticalSection(void*) {}
inline void LeaveCriticalSection(void*) {}
inline void GetLocalTime(SYSTEMTIME* s) { *s = {}; }
inline HMODULE GetModuleHandleW(const wchar_t*) { return nullptr; }
inline void* GetProcAddress(HMODULE, const char*) { return nullptr; }
inline HRSRC FindResourceW(HMODULE, LPCWSTR, LPCWSTR) { return (void*)"NEW vdlaunch-wrapper"; }
inline HGLOBAL LoadResource(HMODULE, HRSRC r) { return r; }
inline void* LockResource(HGLOBAL h) { return h; }
inline DWORD SizeofResource(HMODULE, HRSRC r) { return strlen((const char*)r); }
inline HWND GetConsoleWindow() { return nullptr; }
inline BOOL AttachConsole(DWORD) { return 0; }
inline int freopen_s(FILE**, const char*, const char*, FILE*) { return 0; }
inline int _wtoi(const wchar_t* s) { return (int)wcstol(s, nullptr, 10); }
inline DWORD GetCurrentProcessId() { return 1; }
inline DWORD GetProcessId(HANDLE) { return 7; }
inline DWORD WaitForSingleObject(HANDLE, DWORD) { return 0; }
inline BOOL GetExitCodeProcess(HANDLE, DWORD* c) { *c = 0; return 1; }
inline ULONGLONG GetTickCount64() { static ULONGLONG t; return t += 1000; }
inline void Sleep(DWORD) {}
inline BOOL EnumWindows(WNDENUMPROC, LPARAM) { shim::window_polls++; return 1; }
inline DWORD GetWindowThreadProcessId(HWND, DWORD*) { return 0; }
inline BOOL IsWindowVisible(HWND) { return 0; }
inline HWND GetWindow(HWND, UINT) { return nullptr; }
inline int GetClassNameW(HWND, wchar_t*, int) { return 0; }
inline HRESULT CoInitializeEx(void*, DWORD) { return 0; }
inline void CoUninitialize() {}
template <size_t N> int _vsnwprintf_s(wchar_t (&b)[N], size_t, const wchar_t* f, va_list a) { return vswprintf(b, N, f, a); }
