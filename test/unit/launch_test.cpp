#include "unit.h"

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

TEST(args_in_one_outer_pair) {
  app("args = \"--a --b\"\n");
  launch(L"");
  EQ(cmdline(), L"C:\\app\\_app.exe --a --b");
}

TEST(other_launch_errors_stay_errors) {
  app(nullptr);
  shim::create_error = 5;
  EQ(launch(L""), 3);
  EQ(shim::shelled.called, false);
  EQ(shim::dialogs, 1);
}
