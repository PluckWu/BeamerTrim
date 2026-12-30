#pragma once
#include <string>

enum class Error { none, input, encrypted, output, copy };
struct Result {
    Error error = Error::none;
    size_t before = 0, after = 0;
    std::wstring file;
};

// An empty directory means "next to the input file".
Result trim(const std::wstring& input, const std::wstring& directory);
