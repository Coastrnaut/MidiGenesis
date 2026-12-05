// Python number formatting helpers (MG-863, R6-287). Standard C++20 only.
#include "pyfmt.h"

#include <charconv>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <system_error>
#include <vector>

namespace oracle {

std::string pyRepr(double x) {
    if (std::isnan(x)) return "nan";
    if (std::isinf(x)) return x < 0 ? "-inf" : "inf";
    char buf[64];
    auto res = std::to_chars(buf, buf + sizeof buf, x, std::chars_format::scientific);
    if (res.ec != std::errc()) throw std::runtime_error("pyRepr: to_chars failed");
    std::string s(buf, res.ptr);
    // s = [-]d[.ddd]e(+|-)XX
    bool neg = false;
    if (s[0] == '-') {
        neg = true;
        s.erase(0, 1);
    }
    const auto e = s.find('e');
    std::string mant = s.substr(0, e);
    const int exp10 = std::atoi(s.c_str() + e + 1);
    std::string digits;
    for (char c : mant) {
        if (c != '.') digits.push_back(c);
    }
    std::string out;
    if (exp10 >= -4 && exp10 < 16) {
        const int point = exp10 + 1;  // digits before the decimal point
        if (point <= 0) {
            out = "0." + std::string(static_cast<std::size_t>(-point), '0') + digits;
        } else if (point >= static_cast<int>(digits.size())) {
            out = digits + std::string(static_cast<std::size_t>(point) - digits.size(), '0') + ".0";
        } else {
            out = digits.substr(0, static_cast<std::size_t>(point)) + "." + digits.substr(static_cast<std::size_t>(point));
        }
    } else {
        out = digits.substr(0, 1);
        if (digits.size() > 1) out += "." + digits.substr(1);
        char eb[16];
        std::snprintf(eb, sizeof eb, "e%c%02d", exp10 < 0 ? '-' : '+', exp10 < 0 ? -exp10 : exp10);
        out += eb;
    }
    return neg ? "-" + out : out;
}

std::string pyReprOpt(const std::optional<double>& x) { return x ? pyRepr(*x) : std::string("None"); }

double pyRound(double x, int digits) {
    char buf[128];
    auto res = std::to_chars(buf, buf + sizeof buf, x, std::chars_format::fixed, digits);
    if (res.ec != std::errc()) throw std::runtime_error("pyRound: to_chars failed");
    double v = 0.0;
    std::from_chars(buf, res.ptr, v);
    return v;
}

std::string fixed(double x, int digits) {
    char buf[128];
    std::snprintf(buf, sizeof buf, "%.*f", digits, x);
    return buf;
}

std::string padRight(const std::string& s, std::size_t width) {
    return s.size() >= width ? s : s + std::string(width - s.size(), ' ');
}

double fsum(const double* v, std::size_t n) {
    // Shewchuk's exact partial sums, as math.fsum (finite inputs only).
    std::vector<double> partials;
    for (std::size_t k = 0; k < n; ++k) {
        double x = v[k];
        std::size_t i = 0;
        for (double y : partials) {
            if (std::fabs(x) < std::fabs(y)) std::swap(x, y);
            const double hi = x + y;
            const double lo = y - (hi - x);
            if (lo != 0.0) partials[i++] = lo;
            x = hi;
        }
        partials.resize(i);
        partials.push_back(x);
    }
    double hi = 0.0;
    if (!partials.empty()) {
        std::size_t idx = partials.size();
        hi = partials[--idx];
        double lo = 0.0;
        while (idx > 0) {
            const double x = hi;
            const double y = partials[--idx];
            hi = x + y;
            const double yr = hi - x;
            lo = y - yr;
            if (lo != 0.0) break;
        }
        if (idx > 0 && ((lo < 0.0 && partials[idx - 1] < 0.0) || (lo > 0.0 && partials[idx - 1] > 0.0))) {
            const double y = lo * 2.0;
            const double x = hi + y;
            const double yr = x - hi;
            if (y == yr) hi = x;
        }
    }
    return hi;
}

}  // namespace oracle
