// MG-973 (the platform plan HB): decimal text helpers on digit strings only (no binary floating point, no product formatter):
// half-even rounding of a decimal spelling to n places, and the `format(x, ".6g")` rendering the claim-table weights
// test compares, applied to the shortest decimal spelling a JSON file holds.
#pragma once

#include <algorithm>
#include <string>

namespace hb::dec {

struct Digits {
    bool negative = false;
    std::string d;  // significant digits, no leading zeros ("" for zero)
    int x = 0;      // decimal exponent of the first digit: value = d[0].d[1..] * 10^x
};

inline Digits parse(const std::string& s) {
    Digits r;
    std::size_t i = 0;
    if (i < s.size() && (s[i] == '-' || s[i] == '+')) r.negative = s[i++] == '-';
    std::string all;
    int point = -1;
    for (; i < s.size() && s[i] != 'e' && s[i] != 'E'; ++i) {
        if (s[i] == '.') point = static_cast<int>(all.size());
        else all += s[i];
    }
    int exp = 0;
    if (i < s.size()) exp = std::stoi(s.substr(i + 1));
    if (point < 0) point = static_cast<int>(all.size());
    std::size_t lead = all.find_first_not_of('0');
    if (lead == std::string::npos) return r;  // zero
    r.d = all.substr(lead);
    while (!r.d.empty() && r.d.back() == '0') r.d.pop_back();
    r.x = point - static_cast<int>(lead) - 1 + exp;
    return r;
}

// Rounds to `keep` significant digits, half to even, on the digit string.
inline void roundSignificant(Digits& v, std::size_t keep) {
    if (v.d.size() <= keep) return;
    const std::string rest = v.d.substr(keep);
    std::string head = v.d.substr(0, keep);
    bool up = rest[0] > '5';
    if (rest[0] == '5') {
        const bool tail = rest.find_first_not_of('0', 1) != std::string::npos;
        up = tail || (!head.empty() && (head.back() - '0') % 2 == 1);
    }
    if (up) {
        int k = static_cast<int>(head.size()) - 1;
        while (k >= 0 && head[static_cast<std::size_t>(k)] == '9') head[static_cast<std::size_t>(k--)] = '0';
        if (k < 0) {
            head.insert(head.begin(), '1');
            head.pop_back();
            ++v.x;
        } else {
            ++head[static_cast<std::size_t>(k)];
        }
    }
    while (!head.empty() && head.back() == '0') head.pop_back();
    v.d = head;
}

// Python format(value, ".<p>g") of the value the spelling denotes (p significant digits, trailing zeros removed,
// scientific when the exponent is below -4 or at least p).
inline std::string g(const std::string& spelling, int p = 6) {
    Digits v = parse(spelling);
    if (v.d.empty()) return v.negative ? "-0" : "0";
    roundSignificant(v, static_cast<std::size_t>(p));
    std::string out = v.negative ? "-" : "";
    if (v.x < -4 || v.x >= p) {
        out += v.d.substr(0, 1);
        if (v.d.size() > 1) out += "." + v.d.substr(1);
        const int ax = v.x < 0 ? -v.x : v.x;
        out += std::string("e") + (v.x < 0 ? "-" : "+") + (ax < 10 ? "0" : "") + std::to_string(ax);
    } else if (v.x >= 0) {
        std::string intPart = v.d.substr(0, std::min(v.d.size(), static_cast<std::size_t>(v.x) + 1));
        intPart += std::string(static_cast<std::size_t>(v.x) + 1 - intPart.size(), '0');
        out += intPart;
        if (v.d.size() > static_cast<std::size_t>(v.x) + 1) out += "." + v.d.substr(static_cast<std::size_t>(v.x) + 1);
    } else {
        out += "0." + std::string(static_cast<std::size_t>(-v.x - 1), '0') + v.d;
    }
    return out;
}

// Half-even rounding of a decimal spelling to n places after the point, as fixed text ("0.125", 2 -> "0.12").
inline std::string fixed(const std::string& spelling, int places) {
    Digits v = parse(spelling);
    std::string out;
    if (!v.d.empty()) {
        const int keep = v.x + 1 + places;  // significant digits that survive
        if (keep <= 0) {
            // below half a unit of the last place unless exactly at or above half
            const bool up = keep == 0 && (v.d[0] > '5' || (v.d[0] == '5' && v.d.find_first_not_of('0', 1) != std::string::npos));
            v.d = up ? "1" : "";
            if (up) v.x = -places;
        } else {
            roundSignificant(v, static_cast<std::size_t>(keep));
        }
    }
    std::string digits;  // the value * 10^places as an integer digit string
    if (!v.d.empty()) {
        const int len = v.x + 1 + places;
        digits = v.d + std::string(static_cast<std::size_t>(std::max(0, len - static_cast<int>(v.d.size()))), '0');
    }
    if (digits.size() < static_cast<std::size_t>(places) + 1)
        digits.insert(0, static_cast<std::size_t>(places) + 1 - digits.size(), '0');
    out = digits.substr(0, digits.size() - static_cast<std::size_t>(places));
    if (places > 0) out += "." + digits.substr(digits.size() - static_cast<std::size_t>(places));
    const bool zero = digits.find_first_not_of('0') == std::string::npos;
    return (v.negative && !zero ? "-" : "") + out;
}

}  // namespace hb::dec
