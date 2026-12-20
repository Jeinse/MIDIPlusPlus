#pragma once

#include <string>

namespace loc {

// Call before creating windows or starting worker threads.
void initialize();

// A hit lives for the process lifetime. On a miss the original pointer is returned.
// Pass only program text here, never user data or persisted identifiers.
const char* tr(const char* english);
const wchar_t* tr(const wchar_t* english, const wchar_t* key = nullptr);

std::string format(const char* english, ...);
std::wstring format(const wchar_t* english, ...);
const wchar_t* font(const wchar_t* fallback = L"Segoe UI");

}
