#include "unit.h"

TEST(target_ignores_callers_folder) {
  put(L"C:\\app\\_app.exe", "app");
  put(L"C:\\docs\\_app.exe", "planted");
  shim::cwd = L"C:\\docs";
  EQ(launch(L"file.txt"), 0);
  EQ(shim::created.app, L"C:\\app\\_app.exe");
  EQ(shim::created.params, L"C:\\app\\_app.exe file.txt");
}

TEST(relative_ini_paths_start_at_launcher) {
  put(L"C:\\app\\bin\\real.exe", "app");
  put(L"C:\\app\\data\\x", "");
  put(L"C:\\app\\vdlaunch.ini", "target = bin/real.exe\ncwd = data\n");
  shim::cwd = L"C:\\docs";
  EQ(launch(L""), 0);
  EQ(shim::created.app, L"C:\\app\\bin\\real.exe");
  EQ(shim::created.cwd, L"C:\\app\\data");
}

TEST(root_relative_target_uses_launchers_drive) {
  put(L"C:\\tools\\real.exe", "app");
  put(L"C:\\app\\vdlaunch.ini", "target = \\tools\\real.exe\n");
  shim::cwd = L"D:\\docs";
  EQ(vd::config_load(L"").target, L"C:\\tools\\real.exe");
}

TEST(target_switch_uses_callers_folder) {
  put(L"C:\\docs\\tool.exe", "app");
  shim::cwd = L"C:\\docs";
  EQ(launch(L"--target tool.exe x"), 0);
  EQ(shim::created.app, L"C:\\docs\\tool.exe");
}

TEST(self_target_refused_however_spelled) {
  put(L"C:\\app\\app.exe", "launcher");
  put(L"C:\\app\\vdlaunch.ini", "target = C:/app/./app.exe\n");
  EQ(launch(L""), 2);
  EQ(shim::created.called, false);
}
