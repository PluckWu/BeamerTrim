#include "../src/trim.h"
#include <cstdio>

int wmain(int argc, wchar_t** argv) {
    if (argc < 2 || argc > 3) return 100;
    auto r = trim(argv[1], argc == 3 ? argv[2] : L"");
    printf("%zu %zu\n", r.before, r.after);
    return static_cast<int>(r.error);
}
