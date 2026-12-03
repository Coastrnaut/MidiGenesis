#pragma once
// real_validation as a library (MG-607): the developer tool's commands, callable in process so that the mock-only tests
// (tests/qt/test_real_validation_connect.cpp, tests/qt/test_real_song_production.cpp) drive the very same code the lead
// runs against real providers. Requires an existing QCoreApplication. args[0] is the program name, args[1] the command,
// then "--key value" pairs.
#include <QStringList>

namespace mgrv {
// Hard total Claude spend cap of every real run of this tool across the shared spend ledger, in USD. Owner approval
// 2026-12-03 (MG-642 and the Round 5 prompt A/Bs): another 20 USD on top of the earlier 71.711733 USD cap. Any --cap is
// clamped to it.
inline constexpr double kHardCapUsd = 91.711733;
int run(const QStringList& args);

// Wire log (wire.jsonl, research paper-code mismatch item 4): one "dispatch" line before and one "result" line after
// every provider call, holding counts, identities, timings and costs, never prompt or answer text. A dispatch line has
// exactly kWireDispatchFields; a result line has every kWireResultFields entry plus, when they apply, entries of
// kWireResultOptionalFields (tool names, the window task label, and the failure code/kind/redacted message/status).
// Listed in docs/guides/privacy-security.md ("Recorded fields"), checked by docs.audit_fields and by
// test_real_validation_connect against real lines of a mock run.
inline constexpr const char* kWireDispatchFields[] = {"event", "id",    "target",     "provider",     "model",      "max_tokens",
                                                      "input_upper_estimate", "tools_offered", "turns", "system_chars", "worst_usd", "utc"};
inline constexpr const char* kWireResultFields[] = {"event",          "id",            "target",          "ok",
                                                    "request_id",     "response_model", "stop_reason",     "usage_reported",
                                                    "input_tokens",   "output_tokens", "cache_creation_tokens", "cache_read_tokens",
                                                    "reasoning_tokens", "tool_calls",  "wall_ms",         "charged_usd",
                                                    "utc"};
inline constexpr const char* kWireResultOptionalFields[] = {"tool_names",   "window",      "failure_code", "failure_kind",
                                                            "failure_message", "http_status", "failed_before_sending"};
}  // namespace mgrv
