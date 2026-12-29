#pragma once
// Provider response isolation (MG-489). Pure C++20 in the composition core (no Qt, no network, no I/O). Every model
// text and tool argument is untrusted data. isolateResponse is a bounded, deterministic validator that every MG-482
// factory chain applies in its outermost validation layer. It denies, before musical code sees the response:
//   response.oversized       more text bytes or tool calls than the limits
//   response.encoding        invalid UTF-8, C0/C1 control characters (except tab, LF, CR), DEL, bidirectional marks,
//                            overrides and isolates (U+200E/F, U+202A..U+202E, U+2066..U+2069)
//   response.injection       a known injection phrase or chat-template token in text, arguments or structured values
//   response.malformed_json  a structured-output request whose reply is not well-formed JSON (a fenced reply is fine)
//   response.unexpected_tool a tool call whose name was not offered in the same request
//   response.tool_input      tool arguments that are not an object, exceed the bounds or violate the offered schema
// Schema and semantic validation of structured output stay with the MG-173 validator (with its bounded repair turns);
// isolation checks only well-formedness and bounds there. Denials are failures of kind MalformedResponse, not
// retryable, and their messages never contain model text. The marker screen is one layer behind least privilege
// (offered-tools allowlist, locks, user approval); it is not a complete defence.
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/result.h"

namespace mg::ai {

struct IsolationLimits {
    std::size_t maxTextBytes = 256 * 1024;       // maximum 4 MiB
    std::size_t maxToolCalls = 16;               // maximum 64
    std::size_t maxToolInputBytes = 64 * 1024;   // maximum 1 MiB (compact JSON)
    int maxDepth = 32;                           // maximum 64
    std::size_t maxStringBytes = 32 * 1024;      // maximum 1 MiB
    std::size_t maxArrayItems = 4096;            // maximum 65536
    std::size_t maxObjectMembers = 512;          // maximum 4096
};
// Every limit must be at least 1 and at most its maximum: isolation.invalid_limits (limits are tunable, never off).
Result<bool> validateIsolationLimits(const IsolationLimits& l);

// The first injection marker found (lowercase), case-insensitive; nullopt when none.
std::optional<std::string> injectionMarker(std::string_view text);

// MG-5293: whether a part of an answer (cut off, broken off, declined) or a text joined from parts may be kept in the song: at most
// IsolationLimits::maxTextBytes, no invalid or hidden character, no injection marker. An incomplete last character isn't judged; the
// caller cuts it off (withoutHalfCharacter). The checks that need a whole answer don't apply.
bool partMayBeKept(std::string_view text);
// The text without an incomplete UTF-8 character at its end.
std::string_view withoutHalfCharacter(std::string_view text);
// MG-5293: a safety check refused the reply. An answer that is no whole JSON because it was cut off (malformed_json) doesn't count.
bool refusedByCheck(const StructuredResponse& reply);
UnusedAnswer unusedAnswerOf(const StructuredResponse& reply);

// nullopt when the response is clean or is a failure (nothing to isolate).
std::optional<ProviderFailure> isolateResponse(const StructuredRequest& req, const StructuredResponse& resp, const IsolationLimits& limits = {});

}  // namespace mg::ai
