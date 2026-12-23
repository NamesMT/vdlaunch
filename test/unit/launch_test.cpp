#include "unit.h"
#include <tlhelp32.h>

static void app(const char* ini) {
  put(L"C:\\app\\_app.exe", "app");
  if (ini) put(L"C:\\app\\vdlaunch.ini", ini);
}
static std::string cmdline() { return str(shim::created.params); }

TEST(caller_arguments_are_verbatim) {
  app(nullptr);
  launch(L"\"a b\"  --p=\"C:\\x y\\\\\" \"q\\\"r\" ; %TEMP% ");
  EQ(cmdline(), L"C:\\app\\_app.exe \"a b\"  --p=\"C:\\x y\\\\\" \"q\\\"r\" ; %TEMP% ");
}

TEST(partly_quoted_launcher_path) {
  shim::exe = L"C:\\my apps\\app.exe";
  put(L"C:\\my apps\\_app.exe", "app");
  shim::cmdline = L"C:\\\"my apps\"\\app.exe";
  launch(L"one two");
  EQ(cmdline(), L"\"C:\\my apps\\_app.exe\" one two");
}

TEST(switch_after_partly_quoted_path) {
  shim::exe = L"C:\\my apps\\app.exe";
  put(L"C:\\my apps\\_app.exe", "app");
  put(L"C:\\app\\other.exe", "app");
  shim::cmdline = L"\"C:\\my apps\"\\app.exe";
  launch(L"--target C:\\app\\other.exe one");
  EQ(cmdline(), L"C:\\app\\other.exe one");
}

TEST(switch_value_ending_in_backslash) {
  app(nullptr);
  put(L"C:\\app\\d\\x", "");
  launch(L"--ini \"C:\\app\\d\\\\\" one two");
  EQ(cmdline(), L"C:\\app\\_app.exe one two");
}

TEST(args_of_several_quoted_values) {
  app("args = \"--profile\" \"My Work\"\n");
  launch(L"");
  EQ(cmdline(), L"C:\\app\\_app.exe \"--profile\" \"My Work\"");
}

TEST(args_in_one_outer_pair) {
  app("args = \"--a --b\"\n");
  launch(L"");
  EQ(cmdline(), L"C:\\app\\_app.exe --a --b");
}

TEST(args_doubled_outer_quotes) {
  app("args = \"\"C:\\my docs\\a.txt\"\"\n");
  launch(L"");
  EQ(cmdline(), L"C:\\app\\_app.exe \"C:\\my docs\\a.txt\"");
}

TEST(elevated_target_goes_through_the_shell) {
  app(nullptr);
  shim::create_error = ERROR_ELEVATION_REQUIRED;
  EQ(launch(L"\"a b\" c"), 0);
  EQ(shim::shelled.verb, L"runas");
  EQ(shim::shelled.app, L"C:\\app\\_app.exe");
  EQ(shim::shelled.params, L"\"a b\" c");
  EQ(shim::shelled.cwd, L"C:\\app");
  EQ(shim::dialogs, 0);
}

TEST(elevated_target_with_args_all) {
  app("args = all\n");
  shim::create_error = ERROR_ELEVATION_REQUIRED;
  EQ(launch(L"\"a b\" c"), 0);
  EQ(shim::shelled.params, L"\"a b\" c");
}

TEST(declined_elevation_is_quiet) {
  app(nullptr);
  shim::create_error = ERROR_ELEVATION_REQUIRED;
  shim::shell_error = ERROR_CANCELLED;
  EQ(launch(L""), 3);
  EQ(shim::shelled.called, true);
  EQ(shim::dialogs, 0);
}

TEST(other_launch_errors_stay_errors) {
  app(nullptr);
  shim::create_error = 5;
  EQ(launch(L""), 3);
  EQ(shim::shelled.called, false);
  EQ(shim::dialogs, 1);
}

static PROCESSENTRY32W process(DWORD pid, DWORD parent) {
  PROCESSENTRY32W p = {};
  p.th32ProcessID = pid; p.th32ParentProcessID = parent; p.cntThreads = 1;
  return p;
}

TEST(ended_target_stops_the_window_wait) {
  app("desktop = 2\n");
  shim::desktops = true;
  shim::processes = {process(4, 0)};
  EQ(launch(L""), 0);
  EQ(shim::window_polls, 1);
}

TEST(child_of_an_ended_target_is_still_awaited) {
  app("desktop = 2\n");
  shim::desktops = true;
  shim::processes = {process(10, 9), process(9, 7)};
  EQ(launch(L""), 0);
  EQ(shim::window_polls > 3, true);
}
