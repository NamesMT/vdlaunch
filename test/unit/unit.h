#pragma once
#include <windows.h>
#include <string>
#include "config.h"
#include "creator.h"
#include "util.h"

// One case per process: exe_path() and the ini override are process-wide.
struct Case {
  Case(const char* name, void (*fn)());
};
#define TEST(name) static void name(); static Case case_##name(#name, name); static void name()

void check_eq(const char* file, int line, const std::string& got, const std::string& want);
inline std::string str(const std::string& s) { return s; }
inline std::string str(const std::wstring& s) { return utf8(s); }
inline std::string str(const char* s) { return s; }
inline std::string str(const wchar_t* s) { return utf8(s); }
inline std::string str(int n) { return std::to_string(n); }
inline std::string str(size_t n) { return std::to_string(n); }
#define EQ(got, want) check_eq(__FILE__, __LINE__, str(got), str(want))

void        put(const std::wstring& path, const std::string& data);
std::string get(const std::wstring& path);   // "<missing>" when absent
int         launch(const std::wstring& arguments);  // the launcher's main(), as shim::exe
