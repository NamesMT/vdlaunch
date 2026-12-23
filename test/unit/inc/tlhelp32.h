#pragma once
#include <windows.h>
#include <vector>
#define TH32CS_SNAPPROCESS 2
struct PROCESSENTRY32W { DWORD dwSize, th32ProcessID, cntThreads, th32ParentProcessID; };
namespace shim { extern std::vector<PROCESSENTRY32W> processes; extern size_t next_process; }
inline HANDLE CreateToolhelp32Snapshot(DWORD, DWORD) { return nullptr; }
inline BOOL Process32NextW(HANDLE, PROCESSENTRY32W* e) {
  if (shim::next_process >= shim::processes.size()) return 0;
  *e = shim::processes[shim::next_process++];
  return 1;
}
inline BOOL Process32FirstW(HANDLE h, PROCESSENTRY32W* e) { shim::next_process = 0; return Process32NextW(h, e); }
