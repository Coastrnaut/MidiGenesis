// Text helpers that reproduce the Python behaviour ledger.py relies on (MG-837, R6-261): file reads, universal
// newlines, UTF-8 and code page 1252 decoding, Unicode whitespace and word classes, str.strip/splitlines/lower.
// Code points are held in std::u32string; strings in the JSON value are UTF-8 (lone surrogates as 3 bytes).
#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace mgledger {

std::optional<std::string> readFileBytes(const std::filesystem::path& p);
bool writeFileBytes(const std::filesystem::path& p, std::string_view bytes);

// "\r\n" and lone "\r" become "\n" (Python text-mode reads).
std::string universalNewlines(std::string_view s);

// Strict UTF-8 (Python's codec: no surrogates, no overlongs). Returns nullopt on any error.
std::optional<std::u32string> decodeUtf8Strict(std::string_view s);
// errors="replace": every invalid sequence becomes U+FFFD.
std::u32string decodeUtf8Replace(std::string_view s);
// Code page 1252 (strict: the five undefined bytes are an error).
std::optional<std::u32string> decodeCp1252(std::string_view s);
// UTF-8 bytes of the JSON string representation (WTF-8) -> code points (surrogates kept).
std::u32string wtf8ToU32(std::string_view s);
std::string u32ToWtf8(std::u32string_view s);

// Encode for the stdout of a Python process on this platform: cp1252 on Windows, UTF-8 elsewhere; strict.
std::optional<std::string> encodeStdout(std::u32string_view s);
// Python's subprocess text decoding of child output on this platform (locale: cp1252 on Windows, UTF-8 elsewhere).
std::optional<std::u32string> decodeLocale(std::string_view s);

bool isPySpace(char32_t c);   // str.isspace / str.strip set
bool isPyWord(char32_t c);    // re \w for str patterns (approximation for rare scripts, plan K2)
bool isPyDigit(char32_t c);   // re \d (ASCII digits; plan K2)
bool isPyPrintable(char32_t c);  // str.isprintable (approximation, plan K2)

std::u32string pyStrip(std::u32string_view s);
std::u32string pyLower(std::u32string_view s);  // ASCII and Latin-1 (plan K2)
// str.split() with no argument
std::vector<std::u32string> pySplitWs(std::u32string_view s);

}  // namespace mgledger
