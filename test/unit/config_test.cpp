#include "unit.h"

static std::string env(const std::string& name) {
  for (auto& e : shim::created.env)
    if (str(e).compare(0, name.size() + 1, name + "=") == 0) return str(e);
  return "<absent>";
}

TEST(false_values_mean_off) {
  put(L"C:\\app\\vdlaunch.ini", "desktop = 2\ndesktop_off = false\nenv.un.KEEP = 0\n");
  vd::Config c = vd::config_load(L"");
  EQ(c.has_desktop, true);
  EQ(c.env_unset.size(), 0);
}

TEST(true_values_mean_on) {
  put(L"C:\\app\\vdlaunch.ini", "desktop = 2\ndesktop_off = 1\nenv.un.DROP = 1\n");
  vd::Config c = vd::config_load(L"");
  EQ(c.has_desktop, false);
  EQ(c.env_unset.size(), 1);
}

TEST(env_un_removes_the_variable) {
  put(L"C:\\app\\_app.exe", "app");
  put(L"C:\\app\\vdlaunch.ini", "env.un.VDL_DROP = 1\n");
  setenv("VDL_DROP", "x", 1);
  setenv("VDL_KEEP", "y", 1);
  launch(L"");
  EQ(env("VDL_DROP"), "<absent>");
  EQ(env("VDL_KEEP"), "VDL_KEEP=y");
}
