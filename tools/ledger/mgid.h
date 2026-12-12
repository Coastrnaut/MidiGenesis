// MG id form (lead chore 2026-12-09, four-digit MG ids; owner "Authorize the chore (Recommended)", round8-master-plan.md
// section 12.1 item 1). One place for the shape of a feature id, shared by mg_ledger and mg_repo_check:
//   - canonical ids are "MG-" + exactly three digits (MG-000..MG-999, zero padded as before) or "MG-" + exactly four
//     digits without a leading zero (MG-1000..MG-9999); MG-01000, MG-0100, MG-10000 and MG-1a00 are not ids, so one
//     number has exactly one spelling (MG-1000 and MG-01000 can never both name a feature);
//   - ids order by number, never by string (MG-999 < MG-1000);
//   - MG-994..MG-999 are reserved by Round 7 (round7-plan.md, risk R9) and are never allocated by a later round; the plan
//     sequence may skip the unused tail of that range once, straight to MG-1000.
// Every ledger record and plan heading before this chore is a canonical three-digit id, so the three-digit paths
// behave exactly as before. Header only; standard C++20.
#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace mgledger::mgid {

inline constexpr long long kMaxId = 9999;           // four digits at most
inline constexpr long long kFourDigitFirst = 1000;  // the first id with four digits (Round 8 starts here)
inline constexpr long long kReservedFirst = 994;    // Round 7 reservation (round7-plan.md section 4, risk R9)
inline constexpr long long kReservedLast = 999;
inline constexpr long long kFourDigitPlanLast = 1286;  // MG-3434: the four-digit append range ends here; later ids are backlog

inline bool asciiDigit(char32_t c) { return c >= U'0' && c <= U'9'; }

// The length of a canonical id number written at s[pos..]: 3 (three digits) or 4 (four digits, first not '0'), when the
// digit run there has exactly that length; 0 otherwise. Works on std::string and std::u32string alike.
template <class Str>
std::size_t digitsAt(const Str& s, std::size_t pos) {
    std::size_t e = pos;
    while (e < s.size() && asciiDigit(static_cast<char32_t>(s[e]))) ++e;
    const std::size_t n = e - pos;
    if (n == 3) return 3;
    if (n == 4 && static_cast<char32_t>(s[pos]) != U'0') return 4;
    return 0;
}

// The number of a canonical id ("MG-042" -> 42, "MG-1000" -> 1000); nullopt for anything else.
inline std::optional<long long> number(std::string_view s) {
    if (s.size() < 6 || s.substr(0, 3) != "MG-") return std::nullopt;
    const std::size_t n = digitsAt(s, 3);
    if (n == 0 || 3 + n != s.size()) return std::nullopt;
    long long v = 0;
    for (std::size_t i = 3; i < s.size(); ++i) v = v * 10 + (s[i] - '0');
    return v;
}

inline bool isCanonical(std::string_view s) { return number(s).has_value(); }

// "MG-" + the number, zero padded to three digits (MG-007, MG-993, MG-1000); the inverse of number().
inline std::string format(long long n) {
    std::string t = std::to_string(n);
    if (t.size() < 3) t = std::string(3 - t.size(), '0') + t;
    return "MG-" + t;
}

inline bool isReserved(long long n) { return n >= kReservedFirst && n <= kReservedLast; }

// Numeric order of two ids; a non-canonical id sorts after every canonical one, then by string (stable, total order).
inline bool less(std::string_view a, std::string_view b) {
    const auto x = number(a), y = number(b);
    if (x && y) return *x < *y;
    if (x != y) return x.has_value();
    return a < b;
}

// May plan id `next` follow plan id `prev`? Contiguous (prev + 1), or the one jump over the unused tail of the Round 7
// reservation (prev in MG-993..MG-998, next MG-1000).
inline bool planSuccessor(long long prev, long long next) {
    if (next == prev + 1) return true;
    return next == kFourDigitFirst && prev >= kReservedFirst - 1 && prev < kReservedLast;
}

}  // namespace mgledger::mgid
