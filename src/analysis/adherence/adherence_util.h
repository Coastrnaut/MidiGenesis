// Private helpers of the brief adherence units (MG-1029 cohesion split of brief_adherence.cpp): the error builder and
// the key, meter, number and string readers used by both brief_parse.cpp and adherence_instrument.cpp. Not installed.
#pragma once

#include <cctype>
#include <cmath>
#include <string>
#include <utility>

#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/theory/theory.h"

namespace mg::analysis::adherence_detail {

inline Error bad(const std::string& code, const std::string& message) { return Error{"adherence.brief." + code, message}; }

inline std::string lower(std::string s) {
    for (auto& ch : s) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return s;
}

// "D minor", "D:minor", "D_MINOR", "d" (major).
inline Result<KeySignature> keyFromText(const std::string& text, const std::string& field) {
    std::string t = text;
    std::size_t cut = t.find_first_of(" :_");
    std::string tonic = t.substr(0, cut);
    std::string scale = cut == std::string::npos ? std::string("major") : lower(t.substr(cut + 1));
    while (!scale.empty() && (scale.front() == ' ' || scale.front() == ':' || scale.front() == '_')) scale.erase(scale.begin());
    if (!tonic.empty()) tonic[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(tonic[0])));
    auto pc = theory::pitchClassFromName(tonic);
    if (!pc.ok() || scale.empty()) return bad("value", field + " '" + text + "' is not a key such as \"D minor\"");
    return KeySignature{pc.value(), scale};
}

inline Result<std::pair<int, int>> meterFromText(const std::string& text, const std::string& field) {
    const auto slash = text.find('/');
    auto digits = [](const std::string& s) { return !s.empty() && s.size() <= 2 && s.find_first_not_of("0123456789") == std::string::npos; };
    if (slash == std::string::npos || !digits(text.substr(0, slash)) || !digits(text.substr(slash + 1)))
        return bad("value", field + " '" + text + "' is not a meter such as \"3/4\"");
    const int n = std::stoi(text.substr(0, slash)), d = std::stoi(text.substr(slash + 1));
    if (n < 1 || n > 32 || (d != 1 && d != 2 && d != 4 && d != 8 && d != 16 && d != 32))
        return bad("value", field + " '" + text + "' is not a supported meter");
    return std::pair<int, int>{n, d};
}

inline Result<double> numberFrom(const Json& j, const std::string& field) {
    if (!j.isNumber() || !std::isfinite(j.asDouble())) return bad("type", field + " must be a number");
    return j.asDouble();
}

inline Result<std::string> stringFrom(const Json& j, const std::string& field, std::size_t maxBytes = 256) {
    if (!j.isString()) return bad("type", field + " must be a string");
    if (j.asString().empty() || j.asString().size() > maxBytes) return bad("value", field + " must hold 1.." + std::to_string(maxBytes) + " bytes");
    return j.asString();
}

}  // namespace mg::analysis::adherence_detail
