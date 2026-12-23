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

TEST(force_rewraps_an_updated_app) {
  updated_app();
  EQ(wrap(L"app", "2", true), 0);
  EQ(get(L"C:\\app\\app.exe"), kLauncher);
  EQ(get(L"C:\\app\\_app.exe"), "app v2");
  EQ(get(L"C:\\app\\_app.exe.vdlold"), "<missing>");
  EQ(get(L"C:\\app\\app.vdlaunch.ini.bak"), "desktop = 5\n");
}

TEST(force_without_options_keeps_the_settings) {
  updated_app();
  EQ(wrap(L"app", "", true), 0);
  EQ(get(L"C:\\app\\app.exe"), kLauncher);
  EQ(get(L"C:\\app\\_app.exe"), "app v2");
  EQ(get(L"C:\\app\\app.vdlaunch.ini"), "desktop = 5\n");
  EQ(get(L"C:\\app\\app.vdlaunch.ini.bak"), "<missing>");
}

static void expect_untouched() {
  EQ(get(L"C:\\app\\app.exe"), "app v2");
  EQ(get(L"C:\\app\\_app.exe"), "app v1");
  EQ(get(L"C:\\app\\app.vdlaunch.ini"), "desktop = 5\n");
  EQ(get(L"C:\\app\\vdlaunch.ini"), "desktop = 9\n");
  EQ(get(L"C:\\app\\app.exe.vdlnew"), "<missing>");
  EQ(get(L"C:\\app\\_app.exe.vdlold"), "<missing>");
}

TEST(failed_rename_restores_everything) {
  updated_app();
  shim::fail_move_from = L"C:\\app\\app.exe";
  EQ(wrap(L"app", "2", true), 3);
  expect_untouched();
}

TEST(failed_placement_restores_everything) {
  updated_app();
  shim::fail_move_from = L"C:\\app\\app.exe.vdlnew";
  EQ(wrap(L"app", "2", true), 3);
  expect_untouched();
}

TEST(failed_ini_backup_restores_everything) {
  updated_app();
  shim::fail_move_from = L"C:\\app\\app.vdlaunch.ini";
  EQ(wrap(L"app", "2", true), 3);
  expect_untouched();
}

TEST(closed_input_ends_the_name_prompt) {
  vd::CreatorOptions o;
  o.dir = L"C:\\app";
  EQ(vd::creator_run(o), 2);
}
