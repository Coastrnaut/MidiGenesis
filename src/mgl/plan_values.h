#pragma once
// Values shared by the writers of MGL plans (decompiler MG-158, note import MG-1600): note names, exact note values and
// plan identifiers. Moved unchanged out of decompiler.cpp. Private to src/mgl.
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <map>
#include <numeric>
#include <optional>
#include <set>
#include <string>

#include "midigenesis/core/time.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/lexer.h"

namespace mg::mgl {

// MIDI 0..127 as scientific pitch notation with sharps.
inline std::string pitchName(int p) {
    static const char* names[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    return std::string(names[p % 12]) + std::to_string(p / 12 - 1);
}

// Exact note value for `ticks` at `ppq`; non-power-of-two denominators become tuplets A:N (A odd factor, N largest power of
// two below A).
inline std::optional<Duration> encodeDuration(Tick ticks, int ppq) {
    if (ticks <= 0) return std::nullopt;
    std::int64_t p = ticks, q = 4LL * ppq;
    const std::int64_t g = std::gcd(p, q);
    p /= g;
    q /= g;
    std::int64_t pow2 = 1;
    while (q % 2 == 0) { q /= 2; pow2 *= 2; }
    Duration d;
    if (q == 1) {
        d.num = p;
        d.den = pow2;
    } else {
        std::int64_t normal = 1;
        while (normal * 2 < q) normal *= 2;
        if (q > kMaxDurationTerm) return std::nullopt;
        d.num = p;
        d.den = pow2 * normal;
        while (d.num % 2 == 0 && d.den % 2 == 0) { d.num /= 2; d.den /= 2; }
        d.tupletActual = static_cast<int>(q);
        d.tupletNormal = static_cast<int>(normal);
    }
    if (d.num > kMaxDurationTerm || d.den > kMaxDurationTerm) return std::nullopt;
    const Rational v = d.value();
    if (Rational(v.num * 4LL * ppq, v.den) == Rational(ticks, 1)) return d;
    return std::nullopt;
}

class Names {
public:
    // Valid, unique, non-keyword identifier; records whether it differs from the original.
    std::string make(const std::string& original, const std::string& prefix, std::size_t index, bool& renamed) {
        std::string s;
        for (unsigned char ch : original) s += (std::isalnum(ch) && ch < 128) || ch == '_' ? static_cast<char>(ch) : '_';
        if (s.empty()) s = prefix + std::to_string(index + 1);
        else if (std::isdigit(static_cast<unsigned char>(s[0]))) s = prefix + s;
        if (s.size() > 56) s.resize(56);
        if (isKeyword(s)) s += "_";
        std::string candidate = s;
        if (used_.count(candidate)) {
            int& k = nextNumber_.try_emplace(s, 2).first->second;  // smaller numbers of this name are in use already
            do candidate = s + "_" + std::to_string(k++);
            while (used_.count(candidate));
        }
        used_.insert(candidate);
        renamed = candidate != original;
        return candidate;
    }
    void reserve(const std::string& s) { used_.insert(s); }

private:
    std::set<std::string> used_;
    std::map<std::string, int> nextNumber_;
};

}  // namespace mg::mgl
