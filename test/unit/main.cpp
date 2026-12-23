#include "unit.h"
#include <clocale>
#include <sys/stat.h>

struct Entry { std::string name; void (*fn)(); };
static std::vector<Entry>& cases() { static std::vector<Entry> v; return v; }
static int failures;

Case::Case(const char* name, void (*fn)()) { cases().push_back({name, fn}); }

void check_eq(const char* file, int line, const std::string& got, const std::string& want) {
  if (got == want) return;
  failures++;
  fprintf(stderr, "    %s:%d\n      got  [%s]\n      want [%s]\n", file, line, got.c_str(), want.c_str());
}

void put(const std::wstring& path, const std::string& data) {
  std::string h = shim::host(path);
  for (size_t i = shim::root.size() + 1; (i = h.find('/', i)) != std::string::npos; i++) mkdir(h.substr(0, i).c_str(), 0755);
  FILE* f = fopen(h.c_str(), "wb");
  if (!f) { perror(h.c_str()); exit(2); }
  fwrite(data.data(), 1, data.size(), f);
  fclose(f);
}

std::string get(const std::wstring& path) {
  FILE* f = fopen(shim::host(path).c_str(), "rb");
  if (!f) return "<missing>";
  std::string s;
  for (int c; (c = fgetc(f)) != EOF;) s += (char)c;
  fclose(f);
  return s;
}

int vdlaunch_main();
int launch(const std::wstring& arguments) {
  if (shim::cmdline.empty()) shim::cmdline = L"\"" + shim::exe + L"\"";
  if (!arguments.empty()) shim::cmdline += L" " + arguments;
  return vdlaunch_main();
}

int main(int argc, char** argv) {
  setlocale(LC_ALL, "C.UTF-8");
  if (argc < 3) { for (auto& c : cases()) puts(c.name.c_str()); return 0; }
  shim::root = argv[1];
  for (auto& c : cases()) if (c.name == argv[2]) c.fn();
  return failures ? 1 : 0;
}
