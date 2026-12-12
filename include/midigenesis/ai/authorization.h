#pragma once
// MG-1078 (Round 8 F39-A): the `mg.auth/1` authorization record a paid or local-model run must present before anything
// is sent. Qt-free (mg_core). The record names one mode, provider, model, share, a cap no larger than the share, the
// commands it covers, a validity window and the approval it came from. The validator is pure: the caller passes the UTC
// clock (nullopt when it could not be read) and the share cap. Messages never contain the approval quote.
// Contract: specs/1078-mg-1078-authorization-record-real-dry-run/contracts/auth-record.md.
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"

namespace mg::ai {

inline constexpr const char* kAuthSchema = "mg.auth/1";
inline constexpr std::size_t kAuthMaxBytes = 64 * 1024;

struct AuthorizationRecord {
    std::string authorizationId;
    std::string mode;      // paid | local_model | subscription (MG-1215: Claude Code CLI runs)
    std::string provider;  // claude (paid) | local (local_model) | claude-cli (subscription)
    std::string model;
    std::string share;     // research | engineering (paid); none (local_model, subscription)
    std::int64_t capMicros = 0;  // micro-USD, exact
    std::vector<std::string> commands;
    std::int64_t notBeforeMs = 0, notAfterMs = 0, approvedMs = 0;  // UTC milliseconds since the epoch
    std::string approvedBy;
    std::string approvalQuote;
};

struct AuthorizationRequest {
    std::string mode, provider, model, share, command;
};

struct AuthorizationVerdict {
    bool ok = false;
    std::string code;   // "" when ok; auth.* otherwise
    std::string field;  // the field a mismatch or form error names
    std::string message;
};

// Parses the record's bytes: <= 64 KiB, valid UTF-8, one JSON object without duplicate keys, every field present with
// its form, no other field. Codes: auth.malformed, auth.unknown_field, auth.missing_field (first failure wins).
Result<AuthorizationRecord> parseAuthorization(std::string_view bytes);

// Checks a parsed record against one request. Order: auth.clock_unavailable, auth.mismatch (mode, provider, model, share,
// command), auth.not_yet_valid / auth.expired, auth.over_share (cap above the share cap; equal is accepted).
AuthorizationVerdict checkAuthorization(const AuthorizationRecord& record, const AuthorizationRequest& request,
                                        std::optional<std::int64_t> nowUtcMillis, std::int64_t shareCapMicros);

// `YYYY-MM-DDTHH:MM:SS[.mmm]Z` (UTC only) to milliseconds since the epoch.
std::optional<std::int64_t> parseUtcTimestamp(std::string_view text);
// Non-negative decimal with at most 6 fraction digits ("12", "0.5", "400.000000") to micro-USD.
std::optional<std::int64_t> parseUsdMicros(std::string_view text);

}  // namespace mg::ai
