#pragma once
// Simple ids by explicit ASCII grammar (MG-1032, Round 8 F10-b): session, project and candidate ids, sha256 digests,
// feature ids (MG-NNN) and experiment ids (ENN). No regular expression, no locale, no trimming: the whole string must
// match byte by byte. Part of mg_core: no Qt, no I/O, never throws. Failures carry code id.malformed (errors.h) with
// the message `<what> '<printable s>': <reason>` (non-printable bytes shown as \xNN).
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "midigenesis/core/result.h"

namespace mg::ids {

// Exactly `digits` characters of [0-9a-f].
bool isLowerHex(std::string_view s, std::size_t digits);
// `prefix` followed by exactly `digits` characters of [0-9a-f] (session ids: "s_" and 32).
bool isPrefixedHex(std::string_view s, std::string_view prefix, std::size_t digits);

// MG-1042 (kit ids): 1..maxLen characters of [a-z0-9-_.], the first a letter or digit, no "..". A '/' or '\' is
// never accepted (callers that need to tell a path-like value apart test hasPathSyntax first).
bool isSimpleName(std::string_view s, std::size_t maxLen = 64);
// True when s holds '/', '\', ".." or a drive colon: the value looks like a path, never an id.
bool hasPathSyntax(std::string_view s);

// `prefix` (case-sensitive) then minDigits..maxDigits ASCII digits (at most 18). A leading 0 is refused when the
// number has more than minDigits digits.
Result<std::uint64_t> parseNumbered(std::string_view s, std::string_view prefix, int minDigits, int maxDigits);
// "MG-" and 3..18 digits (MG-099 and MG-1000 are fine, MG-0999 is not).
Result<std::uint64_t> parseFeatureId(std::string_view s);
// "E" and 2..3 digits (E02 and E100 are fine, E012 is not).
Result<std::uint64_t> parseExperimentId(std::string_view s);

}  // namespace mg::ids
