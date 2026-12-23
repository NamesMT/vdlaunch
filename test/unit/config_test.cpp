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
