// unit.exe <catalog folder> <temp folder> [filter]
#include <string>

#include "check.h"

std::wstring g_data, g_temp;

int wmain(int argc, wchar_t** argv) {
    if (argc < 3) return 2;
    g_data = argv[1], g_temp = argv[2];
    std::string filter;
    if (argc > 3)
        for (const wchar_t* c = argv[3]; *c; c++) filter += static_cast<char>(*c);
    return runTests(filter);
}
