#include "unit.h"

static int wrap(const wchar_t* name, const char* desktop, bool force = false) {
  vd::CreatorOptions o;
  o.dir = L"C:\\app";
  o.name = name;
  o.desktop = desktop;
  o.force = force;
  o.assume_yes = true;
  return vd::creator_run(o);
}

static const char kLauncher[] = "NEW vdlaunch-wrapper";

TEST(wrapping_two_apps_keeps_both) {
  put(L"C:\\app\\a.exe", "app a");
  put(L"C:\\app\\b.exe", "app b");
  put(L"C:\\app\\vdlaunch.ini", "desktop = 9\n");
  EQ(wrap(L"a", "2"), 0);
  EQ(wrap(L"b", "3"), 0);
  EQ(get(L"C:\\app\\_a.exe"), "app a");
  EQ(get(L"C:\\app\\vdlaunch.ini"), "desktop = 9\n");
  shim::exe = L"C:\\app\\a.exe";
  vd::Config c = vd::config_load(L"");
  EQ(c.target, L"C:\\app\\_a.exe");
  EQ(c.desktop, "2");
}

TEST(shared_ini_still_read) {
  put(L"C:\\app\\vdlaunch.ini", "desktop = 9\n");
  EQ(vd::config_load(L"").desktop, "9");
}

TEST(wrapped_name_may_hold_a_semicolon) {
  put(L"C:\\app\\x ;y.exe", "app");
  EQ(wrap(L"x ;y", "2"), 0);
  shim::exe = L"C:\\app\\x ;y.exe";
  EQ(vd::config_load(L"").target, L"C:\\app\\_x ;y.exe");
}

static void updated_app() {
  put(L"C:\\app\\app.exe", "app v2");
  put(L"C:\\app\\_app.exe", "app v1");
  put(L"C:\\app\\app.vdlaunch.ini", "desktop = 5\n");
  put(L"C:\\app\\vdlaunch.ini", "desktop = 9\n");
}
