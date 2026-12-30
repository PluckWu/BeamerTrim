#include "trim.h"
#include <windows.h>
#include <pdfio.h>
#include <clocale>
#include <memory>
#include <vector>

namespace {
using namespace std;
using Pdf = unique_ptr<pdfio_file_t, decltype(&pdfioFileClose)>;
bool stopOnError(pdfio_file_t*, const char*, void*) { return false; }

string utf8(const wstring& path) {
    int n = WideCharToMultiByte(CP_UTF8, 0, path.data(), int(path.size()), nullptr, 0, nullptr, nullptr);
    string bytes(n, 0);
    WideCharToMultiByte(CP_UTF8, 0, path.data(), int(path.size()), bytes.data(), n, nullptr, nullptr);
    return bytes;
}

Pdf readPdf(const wstring& path) {
    return Pdf(pdfioFileOpen(utf8(path).c_str(), nullptr, nullptr, stopOnError, nullptr), pdfioFileClose);
}

// A constant page label (/P without /S) spans the overlays of a Beamer frame.
// Ordinary decimal/Roman page numbering must never collapse a whole chapter.
bool frameEnds(pdfio_file_t* pdf, size_t count, vector<size_t>& ends) {
    auto cat = pdfioFileGetCatalog(pdf);
    auto labels = pdfioDictGetDict(cat, "PageLabels");
    if (!labels) labels = pdfioObjGetDict(pdfioDictGetObj(cat, "PageLabels"));
    if (!labels) return false;
    auto nums = pdfioDictGetArray(labels, "Nums");
    if (!nums) nums = pdfioObjGetArray(pdfioDictGetObj(labels, "Nums"));
    size_t size = pdfioArrayGetSize(nums);
    if (!size || size % 2 || size / 2 > count) return false;
    const char* creator = pdfioFileGetCreator(pdf);
    if (size == 2 && (!creator || !strstr(creator, "Beamer"))) return false;
    for (size_t i = 0; i < size; i += 2) {
        double index = pdfioArrayGetNumber(nums, i);
        auto label = pdfioArrayGetDict(nums, i + 1);
        if (!label) label = pdfioObjGetDict(pdfioArrayGetObj(nums, i + 1));
        const char* prefix = label ? pdfioDictGetString(label, "P") : nullptr;
        if (!prefix || !*prefix || pdfioDictGetType(label, "S") != PDFIO_VALTYPE_NONE ||
            pdfioArrayGetType(nums, i) != PDFIO_VALTYPE_NUMBER ||
            !(index >= 0 && index < count) || index != size_t(index) ||
            (i == 0 ? index != 0 : index <= pdfioArrayGetNumber(nums, i - 2))) return false;
        if (i) ends.push_back(size_t(index) - 1);
    }
    ends.push_back(count - 1);
    return true;
}

// No frame labels. Compare the encoded glyph sequences, ignoring text positioning.
// Never discard a page just because no text could be extracted.
string glyphs(pdfio_obj_t* page) {
    string text;
    bool inText = false;
    vector<char> token(131073);
    for (size_t i = 0; i < pdfioPageGetNumStreams(page); ++i) {
        unique_ptr<pdfio_stream_t, decltype(&pdfioStreamClose)> stream(
            pdfioPageOpenStream(page, i, true), pdfioStreamClose);
        if (!stream) return {};
        while (pdfioStreamGetToken(stream.get(), token.data(), token.size())) {
            const char* s = token.data();
            if (!strcmp(s, "BI")) return {}; // inline image data
            if (!strcmp(s, "BT")) inText = true;
            else if (!strcmp(s, "ET")) inText = false;
            else if (inText && (*s == '(' || (*s == '<' && s[1] != '<'))) text += s + 1;
            if (text.size() > 4 * 1024 * 1024) return {};
        }
    }
    return text;
}

bool added(const string& current, const string& next) {
    if (current.empty() || next.size() <= current.size()) return false;
    size_t start = 0;
    while (start < current.size() && current[start] == next[start]) ++start;
    return next.compare(start + next.size() - current.size(), string::npos, current, start) == 0;
}

vector<size_t> pagesToKeep(pdfio_file_t* pdf, size_t count) {
    vector<size_t> keep;
    if (frameEnds(pdf, count, keep)) return keep;
    keep.clear();
    const char* creator = pdfioFileGetCreator(pdf);
    bool beamer = creator && strstr(creator, "Beamer");
    string prev;
    for (size_t i = 0; i < count; ++i) {
        auto next = glyphs(pdfioFileGetPage(pdf, i));
        bool same = beamer && !prev.empty() && prev == next;
        if (i && !same && !added(prev, next)) keep.push_back(i - 1);
        prev = move(next);
    }
    keep.push_back(count - 1);
    return keep;
}

struct TempFile {
    wchar_t path[MAX_PATH]{};
    ~TempFile() { if (*path) DeleteFileW(path); }
};
}

Result trim(const std::wstring& input, const std::wstring& directory) {
    using namespace std;
    _configthreadlocale(_ENABLE_PER_THREAD_LOCALE);
    setlocale(LC_CTYPE, ".UTF8"); // PDFio uses CRT narrow file names.
    auto pdf = readPdf(input);
    if (!pdf) return {Error::input};
    pdfio_encryption_t encryption{};
    pdfioFileGetPermissions(pdf.get(), &encryption);
    if (encryption != PDFIO_ENCRYPTION_NONE) return {Error::encrypted};
    size_t n = pdfioFileGetNumPages(pdf.get());
    if (!n) return {Error::input};
    auto keep = pagesToKeep(pdf.get(), n);

    auto base = input.find_last_of(L"\\/") + 1;
    auto dir = directory.empty() ? input.substr(0, base) : directory;
    if (dir.empty()) dir = L".";
    if (dir.back() != L'\\' && dir.back() != L'/') dir += L'\\';
    auto stem = dir + input.substr(base, input.rfind(L'.') - base) + L"_trimmed";

    TempFile tmp;
    if (!GetTempFileNameW(dir.c_str(), L"bt", 0, tmp.path)) {
        *tmp.path = 0;
        return {Error::output};
    }
    if (keep.size() == n) {
        if (!CopyFileW(input.c_str(), tmp.path, FALSE)) return {Error::output};
        SetFileAttributesW(tmp.path, FILE_ATTRIBUTE_NORMAL);
    } else {
        Pdf out(pdfioFileCreate(utf8(tmp.path).c_str(), pdfioFileGetVersion(pdf.get()),
                                nullptr, nullptr, stopOnError, nullptr), pdfioFileClose);
        if (!out) return {Error::output};
        for (size_t p : keep)
            if (!pdfioPageCopy(out.get(), pdfioFileGetPage(pdf.get(), p))) return {Error::copy};
        if (!pdfioFileClose(out.release())) return {Error::output};
        auto check = readPdf(tmp.path);
        if (!check || pdfioFileGetNumPages(check.get()) != keep.size()) return {Error::copy};
    }
    // Publish only a complete file. MoveFileW never replaces an existing path.
    for (unsigned i = 1; i <= 9999; ++i) {
        auto name = stem + (i == 1 ? L"" : L" (" + to_wstring(i) + L")") + L".pdf";
        if (MoveFileW(tmp.path, name.c_str())) {
            *tmp.path = 0;
            return {Error::none, n, keep.size(), name};
        }
        auto err = GetLastError();
        if (err != ERROR_ALREADY_EXISTS && err != ERROR_FILE_EXISTS) break;
    }
    return {Error::output};
}
