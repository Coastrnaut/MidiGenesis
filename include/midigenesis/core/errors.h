#pragma once
// Shared error vocabulary of the helpers (MG-1023, Round 8 F08-1). Part of mg_core: no Qt, no I/O, never throws.
//
// The convention (written once, here):
//   - A helper reports failure through a typed result (mg::Result<T> / mg::Status) carrying an mg::Error whose code is
//     one of the registered codes below (`<family>.<detail>`, lower-case ASCII letters, digits and `_`).
//   - A helper never throws, and never returns `false` or an empty string to mean failure.
//   - Messages name the path or the field concerned and never contain secrets (keys, tokens, prompt text).
//   - Exceptions remain only at the command boundaries that already use them (mg_evidence, mg_ledger and the
//     mg_repo_check checks); each boundary maps a helper error to its own exit code in one place
//     (tools/evidence/error_map.h, tools/repo_check/repo_check.h exitForHelperError).
//   - The registry is append-only: a later helper adds its codes at the end of kRegisteredCodes.
#include <array>
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>

#include "midigenesis/core/result.h"

namespace mg::err {

inline constexpr std::string_view kIoNotFound = "io.not_found";
inline constexpr std::string_view kIoTooLarge = "io.too_large";
inline constexpr std::string_view kIoRead = "io.read";
inline constexpr std::string_view kIoWrite = "io.write";
inline constexpr std::string_view kIoRename = "io.rename";
inline constexpr std::string_view kJsonDuplicateKey = "json.duplicate_key";
inline constexpr std::string_view kJsonIntRange = "json.int_range";
inline constexpr std::string_view kJsonUtf8 = "json.utf8";
inline constexpr std::string_view kProcStart = "proc.start";
inline constexpr std::string_view kProcTimeout = "proc.timeout";
inline constexpr std::string_view kProcOutputCap = "proc.output_cap";
// MG-1024 (appended)
inline constexpr std::string_view kJsonNotInt = "json.not_int";
// MG-1025 (shared atomic writer and reader).
inline constexpr std::string_view kIoOpen = "io.open";
inline constexpr std::string_view kIoBackup = "io.backup";
// MG-1032 (simple ids: session, project and candidate ids, digests, feature and experiment ids).
inline constexpr std::string_view kIdMalformed = "id.malformed";

inline constexpr std::array<std::string_view, 4> kFamilies = {"io", "json", "proc", "id"};

// Append-only.
inline constexpr std::array kRegisteredCodes = {
    kIoNotFound, kIoTooLarge, kIoRead, kIoWrite, kIoRename, kJsonDuplicateKey, kJsonIntRange, kJsonUtf8,
    kProcStart, kProcTimeout, kProcOutputCap,
    kJsonNotInt,  // MG-1024
    kIoOpen, kIoBackup,  // MG-1025
    kIdMalformed,        // MG-1032
};

namespace detail {
constexpr bool isSegmentStart(char c) { return c >= 'a' && c <= 'z'; }
constexpr bool isSegmentChar(char c) { return isSegmentStart(c) || (c >= '0' && c <= '9') || c == '_'; }
constexpr bool isSegment(std::string_view s) {
    if (s.empty() || !isSegmentStart(s.front())) return false;
    for (char c : s)
        if (!isSegmentChar(c)) return false;
    return true;
}
}  // namespace detail

// `<family>.<detail>`: exactly two segments, each starting with a lower-case ASCII letter.
constexpr bool isWellFormedCode(std::string_view code) {
    const auto dot = code.find('.');
    if (dot == std::string_view::npos) return false;
    return detail::isSegment(code.substr(0, dot)) && detail::isSegment(code.substr(dot + 1));
}

constexpr bool isRegistered(std::string_view code) {
    for (auto c : kRegisteredCodes)
        if (c == code) return true;
    return false;
}

inline Error makeError(std::string_view code, std::string message) {
    return Error{std::string(code), std::move(message)};
}

// True iff the code starts with `<family>.`.
inline bool inFamily(const Error& e, std::string_view family) {
    return e.code.size() > family.size() && e.code.compare(0, family.size(), family) == 0 &&
           e.code[family.size()] == '.';
}

// Message becomes `<message>: <context>` (the context alone when the message is empty); the code is unchanged.
inline Error withContext(Error e, std::string_view context) {
    if (e.message.empty())
        e.message = std::string(context);
    else
        e.message += ": " + std::string(context);
    return e;
}

template <class T>
T valueOr(const Result<T>& r, T fallback) {
    return r.ok() ? r.value() : std::move(fallback);
}

}  // namespace mg::err
