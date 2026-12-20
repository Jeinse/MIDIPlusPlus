#include "Localization.hpp"
#include "../json.hpp"
#include <windows.h>
#include <cstdarg>
#include <cstdio>
#include <cwchar>
#include <filesystem>
#include <fstream>
#include <map>
#include <string_view>

namespace loc {
namespace {

struct Catalog {
    std::map<std::string, std::string, std::less<>> utf8;
    std::map<std::wstring, std::wstring, std::less<>> wide;
};

std::wstring wide(const std::string& text) {
    int size = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.c_str(), -1, nullptr, 0);
    if (!size)
        return {};
    std::wstring result(size, L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.c_str(), -1, result.data(), size);
    result.pop_back();
    return result;
}

// Only use an external printf template if every conversion, including %%,
// matches the original exactly. No new flags, widths, * arguments or %n.
bool sameFormats(std::string_view source, std::string_view target) {
    for (;;) {
        auto a = source.find('%'), b = target.find('%');
        if (a == source.npos || b == target.npos)
            return a == b;
        source.remove_prefix(a);
        target.remove_prefix(b);
        bool found = false;
        for (std::string_view token : { "%%", "%s", "%ls", "%c", "%d", "%+d", "%zu", "%.0f", "%.1f", "%.2f" }) {
            if (source.starts_with(token) && target.starts_with(token)) {
                source.remove_prefix(token.size());
                target.remove_prefix(token.size());
                found = true;
                break;
            }
        }
        if (!found)
            return false;
    }
}

int CALLBACK foundFont(const LOGFONTW*, const TEXTMETRICW*, DWORD, LPARAM data) {
    *reinterpret_cast<bool*>(data) = true;
    return 0;
}

const wchar_t* chineseFont() {
    HDC dc = GetDC(nullptr);
    if (!dc)
        return nullptr;
    const wchar_t* face = nullptr;
    LOGFONTW lf{};
    lf.lfCharSet = DEFAULT_CHARSET;
    for (const wchar_t* name : { L"Microsoft YaHei UI", L"Microsoft YaHei", L"Noto Sans CJK SC", L"SimSun" }) {
        wcscpy_s(lf.lfFaceName, name);
        bool available = false;
        EnumFontFamiliesExW(dc, &lf, foundFont, reinterpret_cast<LPARAM>(&available), 0);
        if (available) {
            face = name;
            break;
        }
    }
    ReleaseDC(nullptr, dc);
    return face;
}

Catalog load() {
    try {
        // Resolve relative to the executable even when launched from a shortcut.
        std::wstring exe(32768, L'\0');
        DWORD count = GetModuleFileNameW(nullptr, exe.data(), static_cast<DWORD>(exe.size()));
        if (!count || count >= exe.size())
            return {};
        exe.resize(count);
        std::ifstream file(std::filesystem::path(exe).parent_path() / L"Localization" / L"zh-CN.json", std::ios::binary);
        if (!file)
            return {};
        const auto json = nlohmann::json::parse(file, nullptr, false);
        if (!json.is_object())
            return {};

        Catalog result;
        for (const auto& [key, value] : json.items()) {
            if (key.empty() || key.find('\0') != key.npos || !value.is_string())
                continue;
            const auto& text = value.get_ref<const std::string&>();
            if (text.empty() || text.find('\0') != text.npos || !sameFormats(key, text))
                continue;
            result.utf8.emplace(key, text);
            result.wide.emplace(wide(key), wide(text));
        }
        return result;
    }
    catch (const std::exception&) {
        return {};
    }
}

const Catalog& catalog() {
    static const Catalog data = load();
    return data;
}

}

void initialize() {
    (void)catalog();
}

const char* tr(const char* english) {
    if (!english || !*english)
        return english;
    const auto& entries = catalog().utf8;
    auto it = entries.find(std::string_view(english));
    return it == entries.end() ? english : it->second.c_str();
}

const wchar_t* tr(const wchar_t* english, const wchar_t* key) {
    if (!english || !*english)
        return english;
    const auto& entries = catalog().wide;
    auto it = entries.find(std::wstring_view(key ? key : english));
    return it == entries.end() ? english : it->second.c_str();
}

const wchar_t* font(const wchar_t* fallback) {
    // Defer GDI setup until the splash or a window actually needs a font.
    static const wchar_t* const face = catalog().utf8.empty() ? nullptr : chineseFont();
    return face ? face : fallback;
}

std::string format(const char* english, ...) {
    const char* fmt = tr(english);
    va_list args;
    va_start(args, english);
    int n = _vscprintf(fmt, args);
    va_end(args);
    if (n < 0)
        return english;
    std::string text(n, '\0');
    va_start(args, english);
    vsnprintf(text.data(), text.size() + 1, fmt, args);
    va_end(args);
    return text;
}

std::wstring format(const wchar_t* english, ...) {
    const wchar_t* fmt = tr(english);
    va_list args;
    va_start(args, english);
    int n = _vscwprintf(fmt, args);
    va_end(args);
    if (n < 0)
        return english;
    std::wstring text(n, L'\0');
    va_start(args, english);
    vswprintf_s(text.data(), text.size() + 1, fmt, args);
    va_end(args);
    return text;
}

}
