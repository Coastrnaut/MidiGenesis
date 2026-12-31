#pragma once
// MG-4498: the one rule for text that looks like an access key, for every place that keeps text (engineering ruling 371).
// Part of mg_core: no Qt, no locale, no I/O. Requests to a provider have their own cleaning
// (ai/privacy.h); it also knows other kinds of key.
//
// A key is
// - "sk-ant-" in any letter case, at any place, also directly behind a word, then at least 8 key characters; or
// - another "sk-" in any letter case at the start of a word, then at least 16 key characters with at least one digit.
// A key character is a letter A-Z or a-z, a digit, '-' or '_'. A word starts where no key character stands before it.
// Invisible characters between two key characters are read over, as in the cleaning of requests. A line break ends a key.
#include <cstddef>
#include <initializer_list>
#include <string>
#include <string_view>

namespace mg {

struct KeySpan {
    std::size_t begin = 0, end = 0;  // end == begin: no key
};

// The length of an invisible character at i (soft hyphen, zero-width space and joiners, word joiner, byte order mark), else 0.
inline std::size_t invisibleBytes(std::string_view s, std::size_t i) {
    for (const std::string_view mark : {"\xC2\xAD", "\xE2\x80\x8B", "\xE2\x80\x8C", "\xE2\x80\x8D", "\xE2\x81\xA0", "\xEF\xBB\xBF"})
        if (s.substr(i, mark.size()) == mark) return mark.size();
    return 0;
}

// The first key at or after `from`; it reaches to the last key character.
inline KeySpan findKey(std::string_view s, std::size_t from = 0) {
    constexpr std::string_view kStart = "sk-ant-";
    const auto lower = [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; };
    const auto digit = [](char c) { return c >= '0' && c <= '9'; };
    const auto keyChar = [&](char c) { return (lower(c) >= 'a' && lower(c) <= 'z') || digit(c) || c == '-' || c == '_'; };
    std::size_t noDigitBefore = 0;  // a key that needs a digit can't start before this place; so no text is read twice
    for (std::size_t i = from; i < s.size(); ++i) {
        const bool word = (i == 0 || !keyChar(s[i - 1])) && i >= noDigitBefore;
        bool ant = true, digits = false;
        std::size_t count = 0, end = i;
        for (std::size_t at = i; at < s.size() && keyChar(s[at]);) {
            if (count < kStart.size() && lower(s[at]) != kStart[count]) ant = false;
            if (!ant && (count < 3 || !word)) break;
            digits = digits || (count >= 3 && digit(s[at]));
            ++count;
            end = ++at;
            while (const std::size_t n = at < s.size() ? invisibleBytes(s, at) : 0) at += n;
        }
        if (ant && count >= kStart.size() + 8) return {i, end};
        if (word && digits && count >= 3 + 16) return {i, end};
        if (word && !digits && count >= 3) noDigitBefore = end;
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

// The same for a raw JSON text, also one that can't be parsed: in it the letter of an escape such as \n is no letter of a word, so a
// key behind it still starts a word.
inline std::string jsonTextWithoutKeys(std::string_view text) {
    std::string plain(text), out;
    for (std::size_t i = 0; i + 1 < plain.size(); ++i) {
        if (plain[i] != '\\') continue;
        std::size_t n = plain[i + 1] == 'u' ? 6 : 2;
        if (n > plain.size() - i) n = plain.size() - i;
        plain.replace(i, n, n, ' ');
    }
    std::size_t at = 0;
    for (KeySpan k = findKey(plain); k.end > k.begin; k = findKey(plain, at)) {
        out.append(text.substr(at, k.begin - at)).append(kKeyMark);
        at = k.end;
    }
    return out.append(text.substr(at));
}

// The same for a plan text, which is MGL (its strings know the escapes, too) or JSON: read as it stands and with its escapes.
inline std::string planTextWithoutKeys(std::string_view text) { return jsonTextWithoutKeys(withoutKeys(text)); }
inline bool planTextHoldsKey(std::string_view text) { return planTextWithoutKeys(text) != text; }

// "The <text> contains something that looks like an access key; remove it."
inline std::string keyIssueText(std::string_view text) {
    return "The " + std::string(text) + " contains something that looks like an access key; remove it.";
}

}  // namespace mg
