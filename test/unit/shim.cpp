#include <windows.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include "desktop.h"

namespace shim {
std::string  root;
std::wstring cwd = L"C:\\app", exe = L"C:\\app\\app.exe", cmdline;
DWORD        error, create_error, shell_error;
std::wstring fail_move_from;
Launch       created, shelled;
int          dialogs, window_polls;
bool         desktops;
std::vector<PROCESSENTRY32W> processes;
size_t       next_process;

static std::string narrow(const std::wstring& w) {
  std::string o;
  for (unsigned c : w) {
    if (c < 0x80) o += (char)c;
    else if (c < 0x800) { o += (char)(0xC0 | c >> 6); o += (char)(0x80 | (c & 63)); }
    else { o += (char)(0xE0 | c >> 12); o += (char)(0x80 | ((c >> 6) & 63)); o += (char)(0x80 | (c & 63)); }
  }
  return o;
}

static std::wstring widen(const char* s, int n) {
  std::wstring o;
  for (int i = 0; i < n;) {
    unsigned char c = s[i];
    if (c < 0x80) { o += c; i++; }
    else if (c < 0xE0 && i + 1 < n) { o += (c & 31) << 6 | (s[i + 1] & 63); i += 2; }
    else if (c < 0xF0 && i + 2 < n) { o += (c & 15) << 12 | (s[i + 1] & 63) << 6 | (s[i + 2] & 63); i += 3; }
    else { o += 0xFFFD; i++; }
  }
  return o;
}

// GetFullPathName: relative to the current directory, with . and .. removed.
static std::wstring full(std::wstring p) {
  for (auto& c : p) if (c == L'/') c = L'\\';
  if (p.size() < 2 || p[1] != L':') p = (p[0] == L'\\' ? cwd.substr(0, 2) : cwd + L"\\") + p;
  std::vector<std::wstring> parts;
  size_t i = 2;
  while (i < p.size()) {
    size_t e = p.find(L'\\', i);
    if (e == std::wstring::npos) e = p.size();
    std::wstring part = p.substr(i, e - i);
    if (part == L"..") { if (!parts.empty()) parts.pop_back(); }
    else if (!part.empty() && part != L".") parts.push_back(part);
    i = e + 1;
  }
  std::wstring out = p.substr(0, 2);
  for (auto& s : parts) out += L"\\" + s;
  return parts.empty() ? out + L"\\" : out;
}

std::string host(const std::wstring& path) {
  std::string o = root + narrow(full(path).substr(2));
  for (auto& c : o) if (c == '\\') c = '/';
  return o;
}

static DWORD put(const std::wstring& s, wchar_t* b, DWORD n) {
  if (s.size() + 1 > n) return s.size() + 1;
  wcscpy(b, s.c_str());
  return s.size();
}
}  // namespace shim
using namespace shim;

int WideCharToMultiByte(int, int, const wchar_t* s, int n, char* d, int, void*, void*) {
  auto o = narrow(std::wstring(s, n));
  if (d) memcpy(d, o.data(), o.size());
  return o.size();
}
int MultiByteToWideChar(int, int, const char* s, int n, wchar_t* d, int) {
  auto o = widen(s, n);
  if (d) wmemcpy(d, o.data(), o.size());
  return o.size();
}
DWORD GetModuleFileNameW(void*, wchar_t* b, DWORD n) { return put(exe, b, n); }
DWORD GetCurrentDirectoryW(DWORD n, wchar_t* b) { return put(cwd, b, n); }
DWORD GetFullPathNameW(const wchar_t* p, DWORD n, wchar_t* b, void*) { return put(full(p), b, n); }
LPWSTR GetCommandLineW() { return &cmdline[0]; }

DWORD GetFileAttributesW(const wchar_t* p) {
  struct stat st;
  if (stat(host(p).c_str(), &st)) return INVALID_FILE_ATTRIBUTES;
  return S_ISDIR(st.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
}
DWORD GetEnvironmentVariableW(const wchar_t* k, wchar_t* b, DWORD n) {
  const char* v = getenv(narrow(k).c_str());
  return v ? put(widen(v, strlen(v)), b, n) : 0;
}
LPWCH GetEnvironmentStringsW() {
  auto* s = new std::wstring;
  for (char** e = environ; *e; e++) { *s += widen(*e, strlen(*e)); *s += L'\0'; }
  *s += L'\0';
  return &(*s)[0];
}
void FreeEnvironmentStringsW(LPWCH) {}

HANDLE CreateFileW(const wchar_t* p, DWORD access, DWORD, void*, DWORD, DWORD, HANDLE) {
  int f = open(host(p).c_str(), access == GENERIC_WRITE ? O_WRONLY | O_CREAT | O_TRUNC : O_RDONLY, 0644);
  if (f < 0) { error = 5; return INVALID_HANDLE_VALUE; }
  return (HANDLE)(intptr_t)f;
}
BOOL ReadFile(HANDLE h, void* b, DWORD n, DWORD* got, void*) {
  ssize_t r = read((intptr_t)h, b, n);
  *got = r < 0 ? 0 : r;
  return r >= 0;
}
BOOL WriteFile(HANDLE h, const void* b, DWORD n, DWORD* got, void*) {
  ssize_t r = write((intptr_t)h, b, n);
  *got = r < 0 ? 0 : r;
  return r >= 0;
}
DWORD SetFilePointer(HANDLE h, LONG o, void*, DWORD) { return lseek((intptr_t)h, o, SEEK_SET); }
BOOL CloseHandle(HANDLE h) { return (intptr_t)h > 2 && !close((intptr_t)h); }
BOOL DeleteFileW(const wchar_t* p) { return !unlink(host(p).c_str()); }

BOOL MoveFileExW(const wchar_t* a, const wchar_t* b, DWORD flags) {
  if (fail_move_from == a) { error = 5; return 0; }
  if (!(flags & MOVEFILE_REPLACE_EXISTING) && !access(host(b).c_str(), F_OK)) { error = ERROR_ALREADY_EXISTS; return 0; }
  if (rename(host(a).c_str(), host(b).c_str())) { error = ERROR_FILE_NOT_FOUND; return 0; }
  return 1;
}
BOOL MoveFileW(const wchar_t* a, const wchar_t* b) { return MoveFileExW(a, b, 0); }
FILE* _wfopen(const wchar_t* p, const wchar_t* m) { return fopen(host(p).c_str(), narrow(m).c_str()); }

BOOL CreateProcessW(const wchar_t* app, wchar_t* cmd, void*, void*, BOOL, DWORD, void* env, const wchar_t* dir,
                    STARTUPINFOW*, PROCESS_INFORMATION* pi) {
  if (create_error) { error = create_error; return 0; }
  created = {true, app, cmd, dir ? dir : L"", L"", {}};
  for (auto* e = (wchar_t*)env; *e; e += wcslen(e) + 1) created.env.push_back(e);
  *pi = {};
  pi->dwProcessId = 7;
  return 1;
}
BOOL ShellExecuteExW(SHELLEXECUTEINFOW* s) {
  shelled = {true, s->lpFile, s->lpParameters ? s->lpParameters : L"", s->lpDirectory ? s->lpDirectory : L"",
             s->lpVerb ? s->lpVerb : L"", {}};
  if (shell_error) { error = shell_error; return 0; }
  s->hProcess = nullptr;
  return 1;
}
int MessageBoxW(HWND, const wchar_t* text, const wchar_t*, UINT) { dialogs++; printf("dialog: %ls\n", text); return 1; }

// Documented rules: argv[0] ends at its closing quote (or first space) with no
// escapes; later arguments use the 2n / 2n+1 backslash rule.
LPWSTR* CommandLineToArgvW(const wchar_t* s, int* argc) {
  std::vector<std::wstring> args(1);
  if (*s == L'"') { for (s++; *s && *s != L'"'; s++) args[0] += *s; if (*s) s++; }
  else for (; *s && *s != L' ' && *s != L'\t'; s++) args[0] += *s;
  for (;;) {
    while (*s == L' ' || *s == L'\t') s++;
    if (!*s) break;
    std::wstring a;
    bool q = false;
    for (; *s && (q || (*s != L' ' && *s != L'\t')); s++) {
      size_t n = 0;
      while (*s == L'\\') { n++; s++; }
      if (*s != L'"') { a.append(n, L'\\'); if (!n) a += *s; else s--; continue; }
      a.append(n / 2, L'\\');
      if (n % 2) a += L'"';
      else if (q && s[1] == L'"') { a += L'"'; s++; }
      else q = !q;
    }
    args.push_back(a);
  }
  auto** out = new LPWSTR[args.size() + 1]();
  for (size_t i = 0; i < args.size(); i++) out[i] = wcsdup(args[i].c_str());
  *argc = (int)args.size();
  return out;
}

// The COM engine needs a real Windows shell; here it is unavailable unless a case asks for it.
namespace vd {
bool init() { return shim::desktops; }
void shutdown() {}
int count() { return 0; }
int current_index() { return -1; }
std::vector<DesktopInfo> list() { return {}; }
bool switch_desktop(int) { return false; }
bool remove_desktop(int, int) { return false; }
bool move_window(HWND, int) { return false; }
const EngineInfo& engine_info() { static EngineInfo e; return e; }
ResolvedDesktop resolve(const std::string&, bool) {
  ResolvedDesktop r;
  if (shim::desktops) { r.index = 2; r.ok = true; }
  return r;
}
}
