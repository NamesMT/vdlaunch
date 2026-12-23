#include "unit.h"
#include "ini.h"

static std::string value(const std::string& line) {
  vd::IniFile ini = vd::ini_parse(line + "\n");
  return ini.sections.empty() || ini.sections[0].entries.empty() ? "<none>" : ini.sections[0].entries[0].value;
}

TEST(shipped_example_works) {
  put(L"C:\\app\\_app.exe", "app");
  std::string repo = getenv("REPO");
  FILE* f = fopen((repo + "/vdlaunch.ini.example").c_str(), "rb");
  std::string text;
  for (int c; (c = fgetc(f)) != EOF;) text += (char)c;
  fclose(f);
  put(L"C:\\app\\vdlaunch.ini", text);
  vd::Config c = vd::config_load(L"");
  EQ(c.target, L"C:\\app\\_app.exe");
  EQ(c.desktop, "2");
}

TEST(inline_comments) {
  EQ(value("desktop = 2 ; note"), "2");
  EQ(value("desktop = 2\t;note"), "2");
  EQ(value("desktop = ; note"), "");
  EQ(value("target = \"C:\\a ;b\\x.exe\" ; note"), "C:\\a ;b\\x.exe");
}

TEST(semicolons_that_are_data) {
  EQ(value("env.PATH = C:\\a;C:\\b"), "C:\\a;C:\\b");
  EQ(value("args = --x \"a ; b\" --y"), "--x \"a ; b\" --y");
  EQ(value("args = --tag #1"), "--tag #1");
}
