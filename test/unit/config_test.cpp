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

TEST(variables_expand_in_args_and_env) {
  put(L"C:\\app\\_app.exe", "app");
  put(L"C:\\app\\vdlaunch.ini", "args = --d=%EXE_DIR% a%20b%20c\nenv.VDL_P = %EXE_DIR%\\bin;%VDL_P%\n");
  std::string old(5000, 'p');   // a real PATH easily passes 1000 characters
  setenv("VDL_P", old.c_str(), 1);
  launch(L"");
  EQ(shim::created.params, L"C:\\app\\_app.exe --d=C:\\app a%20b%20c");
  EQ(env("VDL_P"), "VDL_P=C:\\app\\bin;" + old);
}

TEST(utf16_ini_from_powershell) {
  std::string text = "desktop = 2\r\n", wide16 = "\xFF\xFE";
  for (char c : text) { wide16 += c; wide16 += '\0'; }
  put(L"C:\\app\\vdlaunch.ini", wide16);
  EQ(vd::config_load(L"").desktop, "2");
}
