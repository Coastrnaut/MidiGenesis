// MG-1110: text normalisation, the T3 mask and the text measures T1, T2, T3, T5 (RULES section 2.1). See audit.h.
// T4 (equal normalised A1 + A10) is a string comparison in audit_commands.cpp.
#include "audit.h"

#include <algorithm>
#include <cstdint>

namespace mgevidence::audit {

namespace {

// Strict UTF-8 decode; false on an invalid sequence (overlong, surrogate, out of range, truncated).
bool decodeUtf8(std::string_view s, std::vector<char32_t>& out) {
    for (std::size_t i = 0; i < s.size();) {
        const auto b0 = static_cast<unsigned char>(s[i]);
        char32_t cp = 0;
        std::size_t n = 0;
        if (b0 < 0x80) { cp = b0; n = 1; }
        else if (b0 >= 0xC2 && b0 <= 0xDF) { cp = b0 & 0x1F; n = 2; }
        else if (b0 >= 0xE0 && b0 <= 0xEF) { cp = b0 & 0x0F; n = 3; }
        else if (b0 >= 0xF0 && b0 <= 0xF4) { cp = b0 & 0x07; n = 4; }
        else return false;
        if (i + n > s.size()) return false;
        for (std::size_t k = 1; k < n; ++k) {
            const auto b = static_cast<unsigned char>(s[i + k]);
            if ((b & 0xC0) != 0x80) return false;
            cp = (cp << 6) | (b & 0x3F);
        }
        if ((n == 3 && cp < 0x800) || (n == 4 && (cp < 0x10000 || cp > 0x10FFFF)) || (cp >= 0xD800 && cp <= 0xDFFF))
            return false;
        out.push_back(cp);
        i += n;
    }
    return true;
}

bool isSpaceCp(char32_t c) {
    return c == 0xA0 || c == 0x1680 || (c >= 0x2000 && c <= 0x200A) || c == 0x202F || c == 0x205F || c == 0x3000;
}

// The fixed NFKC compatibility table (spec Clarifications Q4): returns the ASCII expansion, or "" for a separator.
std::string compat(char32_t c) {
    if (c >= 0xFF01 && c <= 0xFF5E) return std::string(1, static_cast<char>(c - 0xFEE0));  // fullwidth ASCII
    switch (c) {
    case 0xFB00: return "ff";
    case 0xFB01: return "fi";
    case 0xFB02: return "fl";
    case 0xFB03: return "ffi";
    case 0xFB04: return "ffl";
    case 0xFB05: return "st";
    case 0xFB06: return "st";
    case 0xAA: return "a";
    case 0xBA: return "o";
    case 0xB9: return "1";
    case 0xB2: return "2";
    case 0xB3: return "3";
    default: break;
    }
    if (c >= 0x2070 && c <= 0x2079 && c != 0x2071 && c != 0x2072 && c != 0x2073)
        return std::string(1, static_cast<char>('0' + (c - 0x2070)));  // superscript digits 0, 4-9
    if (c >= 0x2080 && c <= 0x2089) return std::string(1, static_cast<char>('0' + (c - 0x2080)));  // subscript digits
    return "";
}

std::vector<std::string> words(const std::string& s) {
    std::vector<std::string> w;
    std::size_t i = 0;
    while (i < s.size()) {
        const std::size_t j = s.find(' ', i);
        w.push_back(s.substr(i, j == std::string::npos ? std::string::npos : j - i));
        if (j == std::string::npos) break;
        i = j + 1;
    }
    return w;
}

std::string join(const std::vector<std::string>& w, std::size_t from, std::size_t n) {
    std::string s;
    for (std::size_t k = 0; k < n; ++k) {
        if (k) s += ' ';
        s += w[from + k];
    }
    return s;
}

bool isNote(const std::string& w) {  // [a-g]b?
    return (w.size() == 1 && w[0] >= 'a' && w[0] <= 'g') || (w.size() == 2 && w[0] >= 'a' && w[0] <= 'g' && w[1] == 'b');
}
bool isAccidental(const std::string& w) { return w == "sharp" || w == "flat"; }
bool isQuality(const std::string& w) { return w == "major" || w == "minor"; }
bool isDigits(const std::string& w) {
    return !w.empty() && std::all_of(w.begin(), w.end(), [](char c) { return c >= '0' && c <= '9'; });
}
bool isNumberWord(const std::string& w) {
    static const char* const k[] = {"zero",    "one",     "two",       "three",    "four",    "five",    "six",
                                    "seven",   "eight",   "nine",      "ten",      "eleven",  "twelve",  "thirteen",
                                    "fourteen", "fifteen", "sixteen",  "seventeen", "eighteen", "nineteen", "twenty",
                                    "thirty",  "forty",   "fifty",     "sixty",    "seventy", "eighty",  "ninety",
                                    "hundred", "thousand"};
    for (const char* x : k)
        if (w == x) return true;
    return false;
}
// [a-g]b?[0-9] as one word, or sharp<d> / flat<d>
bool isNoteDigitWord(const std::string& w) {
    if (w.size() >= 2 && isDigits(w.substr(w.size() - 1)) && w.size() <= 3) return isNote(w.substr(0, w.size() - 1));
    return false;
}

using Words = std::vector<std::string>;

// One pass of a token pattern, left to right, non-overlapping (as a regex substitution with \b boundaries).
template <class Match>
Words substitute(const Words& in, const std::string& token, Match match) {
    Words out;
    for (std::size_t i = 0; i < in.size();) {
        const std::size_t n = match(in, i);
        if (n > 0) {
            out.push_back(token);
            i += n;
        } else {
            out.push_back(in[i]);
            ++i;
        }
    }
    return out;
}

std::size_t matchKeyOf(const Words& w, std::size_t i) {  // key of <note> [sharp|flat] [major|minor]
    if (i + 2 >= w.size() || w[i] != "key" || w[i + 1] != "of" || !isNote(w[i + 2])) return 0;
    std::size_t n = 3;
    if (i + n < w.size() && isAccidental(w[i + n])) ++n;
    if (i + n < w.size() && isQuality(w[i + n])) ++n;
    return n;
}
std::size_t matchKeyQuality(const Words& w, std::size_t i) {  // <note> [sharp|flat] major|minor
    if (!isNote(w[i])) return 0;
    std::size_t n = 1;
    if (i + n < w.size() && isAccidental(w[i + n])) ++n;
    if (i + n < w.size() && isQuality(w[i + n])) return n + 1;
    return 0;
}
std::size_t matchNoteOctave(const Words& w, std::size_t i) {  // [a-g]b?( sharp| flat)? ?[0-9]
    if (isNoteDigitWord(w[i])) return 1;
    if (!isNote(w[i])) return 0;
    std::size_t n = 1;
    if (i + n < w.size() && isAccidental(w[i + n])) {
        ++n;
    } else if (i + n < w.size()) {
        const std::string& x = w[i + n];  // "sharp3" / "flat3" glued to the digit
        for (const char* acc : {"sharp", "flat"}) {
            const std::string a(acc);
            if (x.size() == a.size() + 1 && x.compare(0, a.size(), a) == 0 && isDigits(x.substr(a.size()))) return n + 1;
        }
    }
    if (i + n < w.size() && w[i + n].size() == 1 && isDigits(w[i + n])) return n + 1;
    return 0;
}

}  // namespace

bool normaliseText(std::string_view utf8, std::string& out) {
    std::vector<char32_t> cps;
    if (!decodeUtf8(utf8, cps)) return false;
    std::string raw;
    auto put = [&raw](char ch) {
        if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch + 32);
        raw += ((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9')) ? ch : ' ';
    };
    for (char32_t c : cps) {
        if (c < 0x80) {
            put(static_cast<char>(c));
        } else if (c >= 0x300 && c <= 0x36F) {
            // A combining mark composes with the letter before it into a letter outside a-z (NFKC): a separator.
            if (!raw.empty() && raw.back() != ' ') raw.back() = ' ';
        } else if (isSpaceCp(c)) {
            raw += ' ';
        } else {
            const std::string x = compat(c);
            if (x.empty()) raw += ' ';
            for (char ch : x) put(ch);
        }
    }
    out.clear();
    for (char ch : raw) {
        if (ch == ' ' && (out.empty() || out.back() == ' ')) continue;
        out += ch;
    }
    while (!out.empty() && out.back() == ' ') out.pop_back();
    return true;
}

std::string maskText(const std::string& normalised, const std::vector<std::string>& steps) {
    Words w = normalised.empty() ? Words{} : words(normalised);
    for (const auto& step : steps) {
        if (step == "key_of") w = substitute(w, "keyx", matchKeyOf);
        else if (step == "key_quality") w = substitute(w, "keyx", matchKeyQuality);
        else if (step == "note_octave") w = substitute(w, "notex", matchNoteOctave);
        else if (step == "digits") w = substitute(w, "numx", [](const Words& x, std::size_t i) -> std::size_t { return isDigits(x[i]) ? 1 : 0; });
        else if (step == "number_words") w = substitute(w, "numx", [](const Words& x, std::size_t i) -> std::size_t { return isNumberWord(x[i]) ? 1 : 0; });
        else if (step == "collapse") {
            for (bool changed = true; changed;) {
                const std::size_t before = w.size();
                w = substitute(w, "numx", [](const Words& x, std::size_t i) -> std::size_t {
                    if (x[i] != "numx") return 0;
                    if (i + 1 < x.size() && x[i + 1] == "numx") return 2;
                    if (i + 2 < x.size() && x[i + 1] == "and" && x[i + 2] == "numx") return 3;
                    return 0;
                });
                changed = w.size() != before;
            }
        }
    }
    return join(w, 0, w.size());
}

namespace {
std::set<std::string> wordGrams(const Words& w, std::size_t n) {
    std::set<std::string> s;
    for (std::size_t i = 0; i + n <= w.size(); ++i) s.insert(join(w, i, n));
    return s;
}
std::set<std::string> charGrams(const std::string& t, std::size_t n) {
    std::set<std::string> s;
    for (std::size_t i = 0; i + n <= t.size(); ++i) s.insert(t.substr(i, n));
    return s;
}
std::int64_t sharedCount(const std::set<std::string>& a, const std::set<std::string>& b) {
    std::int64_t n = 0;
    for (const auto& x : a.size() <= b.size() ? a : b)
        if ((a.size() <= b.size() ? b : a).count(x)) ++n;
    return n;
}
Frac jaccard(const std::set<std::string>& a, const std::set<std::string>& b) {
    Frac f;
    if (a.empty() || b.empty()) return f;
    f.na = false;
    f.i = sharedCount(a, b);
    f.u = static_cast<std::int64_t>(a.size() + b.size()) - f.i;
    return f;
}
Frac containment(const std::set<std::string>& a, const std::set<std::string>& b) {
    Frac f;
    if (a.empty() || b.empty()) return f;
    f.na = false;
    f.i = sharedCount(a, b);
    f.u = static_cast<std::int64_t>(std::min(a.size(), b.size()));
    return f;
}
}  // namespace

TextFeatures textFeatures(const std::string& normalised, const Rules& rules) {
    TextFeatures f;
    f.present = true;
    f.normalised = normalised;
    const Words w = normalised.empty() ? Words{} : words(normalised);
    f.words = static_cast<std::int64_t>(w.size());
    f.w5 = wordGrams(w, 5);
    f.c8 = charGrams(normalised, 8);
    f.w3 = wordGrams(w, 3);
    const std::string masked = maskText(normalised, rules.maskSteps);
    const Words mw = masked.empty() ? Words{} : words(masked);
    f.m5 = wordGrams(mw, 5);
    f.mc8 = charGrams(masked, 8);
    return f;
}

TextPair measureText(const TextFeatures& a, const TextFeatures& b) {
    TextPair p;
    p.wordsA = a.words;
    p.wordsB = b.words;
    if (!a.present || !b.present) return p;
    p.t1 = jaccard(a.w5, b.w5);
    p.t2 = jaccard(a.c8, b.c8);
    p.t3t1 = jaccard(a.m5, b.m5);
    p.t3t2 = jaccard(a.mc8, b.mc8);
    p.t5 = containment(a.w3, b.w3);
    return p;
}

}  // namespace mgevidence::audit
