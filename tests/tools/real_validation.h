#pragma once
// real_validation as a library (MG-607): the developer tool's commands, callable in process so that the mock-only tests
// (tests/qt/test_real_validation_connect.cpp, tests/qt/test_real_song_production.cpp) drive the very same code the lead
// runs against real providers. Requires an existing QCoreApplication. args[0] is the program name, args[1] the command,
// then "--key value" pairs.
#include <QStringList>

#include <string>

namespace mgrv {
// Hard total Claude spend cap of every real run of this tool across the shared spend ledger, in USD. Owner approval
// 2026-12-03 (MG-642 and the Round 5 prompt A/Bs): another 20 USD on top of the earlier 71.711733 USD cap. Any --cap is
// clamped to it.
inline constexpr double kHardCapUsd = 91.711733;
int run(const QStringList& args);

// Reserve lane v2 (owner 2026-12-10, "Parallel after the check (Recommended)"): the run mutex of a key-ring run. The
// default stream ("") keeps Local\MidiGenesisRealKeyRingRun; `--stream optimised` takes Local\MidiGenesisRealKeyRingRun-optimised,
// so one run of each stream can be active at once (the ledger itself is protected per change by its own lock).
inline std::string ringRunLockName(const std::string& stream) {
    return stream.empty() ? std::string("MidiGenesisRealKeyRingRun") : "MidiGenesisRealKeyRingRun-" + stream;
}
// The run lock `stream-seed` must take before it reads the main ledger: the default stream's run mutex for a real seed
// (no default-stream run, of any build, then holds a copy of the main ledger); a per-ledger test name for --mock yes.
std::string seedRunLockName(const QString& mainLedger, bool mock);

// Round 6 shares (chore C15, owner 2026-12-05; amounts owner 2026-12-07, chore C32): real Claude runs charge the MG-871
// key ring (combined cap 1000 USD over the ring's spent + reserved amounts only, announced rollover, hard stop
// 2026-12-12 23:59 EST) and one spending party's share: `--share research` (500 USD, Evidence) or `--share engineering`
// (400 USD, MIDI). The 100 USD reserve (buffer) is owner-only; `--share reserve` selects it (below). --cap is clamped to the share. Each
// share's durable spend is a spend file beside the key-ring ledger (r6-share-<share>.jsonl, same dispatch/result format
// as --spend-file).
// `--share reserve` selects the 100 USD reserve on the same key ring with its own r6-share-reserve.jsonl. Owner
// 2026-12-09 (PM session, verbatim): 'yes, increase the midi batches to use the leftover, its fine, spend the extra 100
// on an unfrozen build if required'. Unfrozen build only; not RC1 evidence. One-off for the RC1 paid window only; NOT
// merged into main or round8/integ; X06 decides its fate. The proper Round 8 design is MG-1079's budget profile.
inline constexpr double kShareResearchUsd = 500.0;
inline constexpr double kShareEngineeringUsd = 400.0;
inline constexpr double kShareReserveUsd = 100.0;
// Opening balance (research item 6): spend made under the earlier caps, whose spend file is not on this disk.
// r6-opening-balance.jsonl beside the ledger is append-only; its last entry {amount_usd, source, date, note} is the
// recorded figure. Owner 2026-12-07 (chore C32): it stays recorded and is shown on its own line by spend-total, but it is
// OUTSIDE the 1000 USD combined cap, which counts the key ring only. A missing file is seeded with the worst case below
// on the first key-ring run; a later owner-measured figure replaces it only by an appended entry quoting the owner,
// never by a flag.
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
