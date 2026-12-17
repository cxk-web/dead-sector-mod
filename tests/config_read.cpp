#include <cstdint>
#include "../src/mod/config.h"
using namespace ds_mod;

int main() {
    wchar_t dir[MAX_PATH], path[MAX_PATH];
    DWORD n = GetTempPathW(MAX_PATH, dir);
    if (!n || n >= MAX_PATH || !GetTempFileNameW(dir, L"dsc", 0, path)) return 2;
    int failures = 0;
    auto check = [&](const char* name, const char* data, ConfigRead expected, int lang) {
        C.uiLang = 0;
        FILE* f = _wfopen(path, L"wb");
        if (!f) { ++failures; return; }
        int written = fputs(data, f);
        if (fclose(f) || written < 0 || ReadConfigFile(path, false) != expected || C.uiLang != lang) {
            fprintf(stderr, "FAIL %s (lang=%d)\n", name, C.uiLang);
            ++failures;
        }
    };
    check("legacy", "uiLang=1", ConfigRead::Loaded, 1);
    check("complete", "\xEF\xBB\xBF;format=1\r\n[DeadSectorMod]\r\nuiLang=2\r\n;complete\r\n# note", ConfigRead::Loaded, 2);
    check("truncated", ";format=1\nuiLang=2", ConfigRead::Invalid, 0);
    check("appended", ";format=1\nuiLang=1\n;complete\nuiLang=2", ConfigRead::Invalid, 0);
    check("joined", ";format=1\nuiLang=1\n;complete\n;format=1\nuiLang=2", ConfigRead::Invalid, 0);
    check("reversed", ";complete\n;format=1\nuiLang=1", ConfigRead::Invalid, 0);
    DeleteFileW(path);
    return failures != 0;
}
