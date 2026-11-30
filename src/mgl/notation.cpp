// MGL value notations (MG-147, contract §2): durations, beats, identifiers, pitches, chord symbols.
#include <cstdint>
#include <numeric>
#include <string>

#include "midigenesis/mgl/ast.h"

namespace mg::mgl {
namespace {

bool isDigit(char c) { return c >= '0' && c <= '9'; }
bool isUpper(char c) { return c >= 'A' && c <= 'Z'; }
bool isLower(char c) { return c >= 'a' && c <= 'z'; }
bool isAlpha(char c) { return isUpper(c) || isLower(c); }

// Reads 1..7 decimal digits at s[i]; returns false when absent or too long.
bool readUint(std::string_view s, std::size_t& i, std::int64_t& out) {
    const std::size_t start = i;
    std::int64_t v = 0;
    while (i < s.size() && isDigit(s[i])) {
        if (i - start >= 7) return false;
        v = v * 10 + (s[i] - '0');
        ++i;
    }
    if (i == start) return false;
    out = v;
    return true;
}

bool isPowerOfTwo(std::int64_t v) { return v > 0 && (v & (v - 1)) == 0; }

Result<Duration> durationError(std::string_view text, const std::string& why) {
    return Result<Duration>::fail("mgl.duration", "invalid duration '" + std::string(text) + "': " + why +
                                                      " (expected N/D with optional dots and tuplet, e.g. 1/4, 1/8., 1/8t3:2)");
}

}  // namespace

Rational Duration::value() const {
    Rational v(num, den);
    if (dots == 1) v = v * Rational(3, 2);
    else if (dots == 2) v = v * Rational(7, 4);
    if (tupletActual > 0) v = v * Rational(tupletNormal, tupletActual);
    return v;
}

std::string Duration::toString() const {
    std::string s = std::to_string(num) + "/" + std::to_string(den);
    s.append(static_cast<std::size_t>(dots), '.');
    if (tupletActual > 0) s += "t" + std::to_string(tupletActual) + ":" + std::to_string(tupletNormal);
    return s;
}

Result<Duration> Duration::parse(std::string_view text) {
    std::size_t i = 0;
    std::int64_t n = 0, d = 0;
    if (!readUint(text, i, n)) return durationError(text, "missing numerator");
    if (i >= text.size() || text[i] != '/') return durationError(text, "missing '/'");
    ++i;
    if (!readUint(text, i, d)) return durationError(text, "missing denominator");
    if (n < 1 || n > kMaxDurationTerm || d < 1 || d > kMaxDurationTerm) return durationError(text, "terms must be 1..65536");
    Duration out;
    while (i < text.size() && text[i] == '.') { ++out.dots; ++i; }
    if (out.dots > 2) return durationError(text, "at most two dots");
    if (i < text.size() && text[i] == 't') {
        ++i;
        std::int64_t a = 3, b = 2;
        if (i < text.size() && isDigit(text[i])) {
            if (!readUint(text, i, a)) return durationError(text, "bad tuplet");
            if (i < text.size() && text[i] == ':') {
                ++i;
                if (!readUint(text, i, b)) return durationError(text, "bad tuplet normal count");
            } else {
                b = 1;
                while (b * 2 < a) b *= 2;
            }
        } else if (i < text.size()) {
            return durationError(text, "unexpected character after 't'");
        }
        if (a < 2 || a > kMaxDurationTerm || b < 1 || b > kMaxDurationTerm) return durationError(text, "tuplet terms out of range");
        out.tupletActual = static_cast<int>(a);
        out.tupletNormal = static_cast<int>(b);
    }
    if (i != text.size()) return durationError(text, "unexpected trailing characters");
    const std::int64_t g = std::gcd(n, d);
    out.num = n / g;
    out.den = d / g;
    if (!isPowerOfTwo(out.den)) return durationError(text, "reduced denominator must be a power of two (use a tuplet for thirds)");
    return out;
}

Result<Rational> parseBeat(std::string_view s) {
    std::size_t i = 0;
    std::int64_t n = 0, d = 1;
    auto fail = [&]() { return Result<Rational>::fail("mgl.beat", "invalid beat '" + std::string(s) + "' (expected a positive N or N/D, beat 1 = downbeat)"); };
    if (!readUint(s, i, n)) return fail();
    if (i < s.size() && s[i] == '/') {
        ++i;
        if (!readUint(s, i, d)) return fail();
    }
    if (i != s.size() || n < 1 || d < 1) return fail();
    return Rational(n, d);
}

std::string beatToString(const Rational& r) {
    if (r.den == 1) return std::to_string(r.num);
    return std::to_string(r.num) + "/" + std::to_string(r.den);
}

bool isIdentifier(std::string_view s) {
    if (s.empty() || s.size() > kMaxIdentifierLength) return false;
    if (!(isAlpha(s[0]) || s[0] == '_')) return false;
    for (char c : s) if (!(isAlpha(c) || isDigit(c) || c == '_')) return false;
    return true;
}

bool isEnumWord(std::string_view s) {
    if (!isIdentifier(s)) return false;
    for (char c : s) if (isUpper(c)) return false;
    return true;
}

namespace {
// Root letter A-G plus up to `maxAcc` identical accidentals; returns chars consumed or 0.
std::size_t readNoteRoot(std::string_view s, std::size_t i, int maxAcc) {
    if (i >= s.size() || s[i] < 'A' || s[i] > 'G') return 0;
    std::size_t j = i + 1;
    if (j < s.size() && (s[j] == '#' || s[j] == 'b')) {
        const char acc = s[j];
        int count = 0;
        while (j < s.size() && s[j] == acc && count < maxAcc) { ++j; ++count; }
    }
    return j - i;
}
}  // namespace

bool isPitchName(std::string_view s) {
    const std::size_t r = readNoteRoot(s, 0, 2);
    if (r == 0) return false;
    std::string_view oct = s.substr(r);
    if (oct == "-1") return true;
    return oct.size() == 1 && isDigit(oct[0]);
}

bool isPitchClassName(std::string_view s) {
    const std::size_t r = readNoteRoot(s, 0, 1);
    return r != 0 && r == s.size();
}

bool isChordSymbol(std::string_view s) {
    if (s.empty() || s.size() > kMaxChordLength) return false;
    std::size_t i = readNoteRoot(s, 0, 1);
    if (i == 0) return false;
    while (i < s.size() && s[i] != '/') {
        const char c = s[i];
        if (!(isAlpha(c) || isDigit(c) || c == '#' || c == '+' || c == '(' || c == ')')) return false;
        ++i;
    }
    if (i < s.size()) {  // slash bass
        ++i;
        const std::size_t b = readNoteRoot(s, i, 1);
        if (b == 0 || i + b != s.size()) return false;
    }
    return true;
}

namespace {
// Longest roman numeral (I..VII or i..vii, one case) at s[i]; returns its length or 0.
std::size_t readNumeral(std::string_view s, std::size_t i) {
    static constexpr const char* kNumerals[] = {"VII", "vii", "III", "iii", "VI", "vi", "IV", "iv", "II", "ii", "V", "v", "I", "i"};
    for (const char* n : kNumerals) {
        const std::string_view name(n);
        if (s.substr(i, name.size()) == name) return name.size();
    }
    return 0;
}
}  // namespace

bool isRomanNumeral(std::string_view s) {
    if (s.empty() || s.size() > kMaxChordLength) return false;
    std::size_t i = (s[0] == 'b' || s[0] == '#') ? 1 : 0;
    const std::size_t n = readNumeral(s, i);
    if (n == 0) return false;
    i += n;
    while (i < s.size() && s[i] != '/') {
        const char c = s[i];
        if (!(isAlpha(c) || isDigit(c) || c == '+')) return false;
        ++i;
    }
    if (i < s.size()) {  // secondary target: /numeral
        ++i;
        const std::size_t t = readNumeral(s, i);
        if (t == 0 || i + t != s.size()) return false;
    }
    return true;
}

}  // namespace mg::mgl
