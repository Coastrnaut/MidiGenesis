#include "midigenesis/ai/number_words.h"

#include <cctype>

namespace mg::ai {
namespace {

bool isAlnum(char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0; }

std::size_t skipSpace(std::string_view t, std::size_t i, bool allowSeparator) {
    while (i < t.size() && (t[i] == ' ' || t[i] == '\t' || (allowSeparator && (t[i] == ':' || t[i] == '=' || t[i] == '-')))) ++i;
    return i;
}

// A case-insensitive whole word at i; returns the index after it.
std::optional<std::size_t> wordAt(std::string_view t, std::size_t i, std::string_view w) {
    if (i + w.size() > t.size() || (i > 0 && isAlnum(t[i - 1]))) return std::nullopt;
    for (std::size_t k = 0; k < w.size(); ++k)
        if (std::tolower(static_cast<unsigned char>(t[i + k])) != w[k]) return std::nullopt;
    if (i + w.size() < t.size() && isAlnum(t[i + w.size()])) return std::nullopt;
    return i + w.size();
}

}  // namespace

std::optional<std::pair<double, std::size_t>> readNumberWords(std::string_view t, std::size_t i) {
    static constexpr std::string_view kOnes[] = {"", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten",
                                                 "eleven", "twelve", "thirteen", "fourteen", "fifteen", "sixteen", "seventeen",
                                                 "eighteen", "nineteen"};
    static constexpr std::string_view kTens[] = {"", "", "twenty", "thirty", "forty", "fifty", "sixty", "seventy", "eighty", "ninety"};
    auto below100 = [&](std::size_t at) -> std::optional<std::pair<int, std::size_t>> {
        for (int n = 19; n >= 1; --n)
            if (auto e = wordAt(t, at, kOnes[n])) return std::make_pair(n, *e);
        for (int n = 9; n >= 2; --n)
            if (auto e = wordAt(t, at, kTens[n])) {
                if (*e < t.size() && (t[*e] == '-' || t[*e] == ' '))
                    for (int k = 9; k >= 1; --k)
                        if (auto e2 = wordAt(t, *e + 1, kOnes[k])) return std::make_pair(n * 10 + k, *e2);
                return std::make_pair(n * 10, *e);
            }
        return std::nullopt;
    };
    for (int h = 9; h >= 1; --h) {
        auto e = wordAt(t, i, kOnes[h]);
        if (!e) continue;
        std::size_t j = skipSpace(t, *e, false);
        auto hundred = j > *e ? wordAt(t, j, "hundred") : std::nullopt;
        if (!hundred) break;
        int value = h * 100;
        std::size_t end = *hundred;
        std::size_t k = skipSpace(t, end, false);
        if (k > end) {
            if (auto andW = wordAt(t, k, "and")) {
                const std::size_t k2 = skipSpace(t, *andW, false);
                if (k2 > *andW) k = k2;
            }
            if (auto rest = below100(k)) {
                value += rest->first;
                end = rest->second;
            }
        }
        return std::make_pair(static_cast<double>(value), end);
    }
    if (auto r = below100(i)) return std::make_pair(static_cast<double>(r->first), r->second);
    return std::nullopt;
}

std::optional<std::pair<double, std::size_t>> readSpokenTempoWords(std::string_view t, std::size_t i) {
    static constexpr std::string_view kOnes[] = {"", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine"};
    // "a hundred", "a hundred and twenty", "a hundred twenty" = one hundred ... (the reader's finding of 22 December: "a hundred
    // and twenty bpm" was read as 20)
    // also a bare "hundred and twenty" (the second reader's finding: it was read as 20)
    const auto a = wordAt(t, i, "a");
    const std::size_t j = a && *a < t.size() && t[*a] == ' ' ? skipSpace(t, *a, false) : i;
    if (a || wordAt(t, i, "hundred")) {
        if (const auto h = wordAt(t, j, "hundred")) {
            std::size_t end = *h, k = skipSpace(t, end, false);
            if (k > end) {
                if (const auto andW = wordAt(t, k, "and")) {
                    const std::size_t k2 = skipSpace(t, *andW, false);
                    if (k2 > *andW) k = k2;
                }
                if (const auto rest = readNumberWords(t, k); rest && rest->first >= 1 && rest->first <= 99)
                    return std::make_pair(100.0 + rest->first, rest->second);
            }
            return std::make_pair(100.0, end);
        }
    }
    for (int h = 1; h <= 9; ++h) {
        const auto e = wordAt(t, i, kOnes[h]);
        if (!e || *e >= t.size() || (t[*e] != ' ' && t[*e] != '-')) continue;
        const std::size_t after = t[*e] == '-' ? *e + 1 : skipSpace(t, *e, false);
        if (wordAt(t, after, "hundred")) break;  // "one hundred forty": the earlier form
        if (const auto rest = readNumberWords(t, after); rest && rest->first >= 10 && rest->first <= 99)
            return std::make_pair(static_cast<double>(h * 100) + rest->first, rest->second);
        break;
    }
    return readNumberWords(t, i);
}

}  // namespace mg::ai
