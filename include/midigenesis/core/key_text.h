#pragma once
// MG-4498: the one rule for text that looks like an access key, for every place that keeps text (engineering ruling 371).
// Part of mg_core: no Qt, no locale, no I/O. Requests to a provider have their own, wider cleaning (ai/privacy.h).
//
// A key is
// - "sk-ant-" in any letter case, at any place, also directly behind a word, then at least 8 key characters; or
// - another "sk-" in any letter case at the start of a word, then at least 16 key characters with at least one digit.
// A key character is a letter A-Z or a-z, a digit, '-' or '_'. A word starts where no key character stands before it.
#include <cstddef>
#include <string>
#include <string_view>

namespace mg {

struct KeySpan {
    std::size_t begin = 0, end = 0;  // end == begin: no key
};

// The first key at or after `from`; it reaches to the last key character.
inline KeySpan findKey(std::string_view s, std::size_t from = 0) {
    const auto digit = [](char c) { return c >= '0' && c <= '9'; };
    const auto keyChar = [&](char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || digit(c) || c == '-' || c == '_'; };
    const auto starts = [&](std::size_t i, std::string_view lower) {
        if (s.size() - i < lower.size()) return false;
        for (std::size_t k = 0; k < lower.size(); ++k) {
            const char c = s[i + k];
            if ((c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c) != lower[k]) return false;
        }
        return true;
    };
    for (std::size_t i = from; i < s.size(); ++i) {
        if (!starts(i, "sk-")) continue;
        std::size_t end = i + 3;
        bool digits = false;
        for (; end < s.size() && keyChar(s[end]); ++end) digits = digits || digit(s[end]);
        if (starts(i, "sk-ant-") && end - i >= 7 + 8) return {i, end};
        if ((i == 0 || !keyChar(s[i - 1])) && digits && end - i >= 3 + 16) return {i, end};
    }
    return {};
}

inline bool looksLikeKey(std::string_view text) {
    const KeySpan k = findKey(text);
    return k.end > k.begin;
}

// What stands in a kept text where a key was taken out: the mark the program already uses for a key it left out.
inline constexpr const char* kKeyMark = "[secret]";

// The text with every key replaced by kKeyMark; everything else stays byte for byte.
inline std::string withoutKeys(std::string_view text) {
    std::string out;
    std::size_t at = 0;
    for (KeySpan k = findKey(text); k.end > k.begin; k = findKey(text, at)) {
        out.append(text.substr(at, k.begin - at)).append(kKeyMark);
        at = k.end;
    }
    return out.append(text.substr(at));
}

// "The <text> contains something that looks like an access key; remove it."
inline std::string keyIssueText(std::string_view text) {
    return "The " + std::string(text) + " contains something that looks like an access key; remove it.";
}

}  // namespace mg
