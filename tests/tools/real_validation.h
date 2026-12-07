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

// Round 6 shares (chore C15, owner 2026-12-05): real Claude runs charge the MG-871 key ring (combined cap 491.711733 USD,
// announced rollover) and one spending party's share: `--share research` (40 USD) or `--share engineering` (160 USD).
// The 200 USD reserve is owner-only and no flag selects it. --cap is clamped to the share. Each share's durable spend is
// a spend file beside the key-ring ledger (r6-share-<share>.jsonl, same dispatch/result format as --spend-file).
inline constexpr double kShareResearchUsd = 40.0;
inline constexpr double kShareEngineeringUsd = 160.0;
inline constexpr double kShareReserveUsd = 200.0;
// Opening balance (research item 6): the combined cap includes spend made under the earlier caps, whose spend file is
// not on this disk. r6-opening-balance.jsonl beside the ledger is append-only; its last entry {amount_usd, source, date,
// note} counts against the combined cap. A missing file is seeded with the worst case below on the first key-ring run;
// a later owner-measured figure replaces it only by an appended entry quoting the owner, never by a flag.
inline constexpr double kOpeningSeedUsd = 91.711733;
inline constexpr const char* kOpeningSeedSource = "worst-case seed: Round 5 cap, spend file absent";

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
// Key-ring notice line (chore C15): written before the first call on the next key when the ring rolls over or stops;
// `text` holds key labels, the reason and amounts only.
inline constexpr const char* kWireNoticeFields[] = {"event", "kind", "text", "utc"};
}  // namespace mgrv
