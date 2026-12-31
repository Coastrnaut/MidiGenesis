#pragma once
// real_validation as a library (MG-607): the developer tool's commands, callable in process so that the mock-only tests
// (tests/qt/test_real_validation_connect.cpp, tests/qt/test_real_song_production.cpp) drive the very same code the lead
// runs against real providers. Requires an existing QCoreApplication. args[0] is the program name, args[1] the command,
// then "--key value" pairs.
#include <QStringList>

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/ai/gen_census.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/full_song_workflow.h"
#include "midigenesis/qt/credentials.h"

namespace mg::qt {
class CredentialStore;
}

namespace mgrv {
// Hard total Claude spend cap of every real run of this tool across the shared spend ledger, in USD. Owner approval
// 2026-12-03 (MG-642 and the Round 5 prompt A/Bs): another 20 USD on top of the earlier 71.711733 USD cap. Any --cap is
// clamped to it.
inline constexpr double kHardCapUsd = 91.711733;
int run(const QStringList& args);
// MG-4742: `run` for the program mg_real_run only (tests/tools/real_validation_main.cpp). Without it the tool loop of
// `--backend cli` starts marked stand-ins only, also when a test drives these commands without --mock yes.
int runPaidClient(const QStringList& args);
// MG-1078: every option name the commands read (one table); any other name is refused with real.unknown_option.
const std::set<std::string>& optionNames();
// MG-1078 T026: the names one command accepts (the common names + that command's row); empty for an unknown command.
std::set<std::string> optionNamesFor(const std::string& command);
// MG-4538: true for the commands that never contact a provider; every other command needs an approval.
bool contactsNobody(const std::string& cmd);

// MG-1078: counts of the last (or running) command, reset at the start of every run(): chains built, scripted mock
// adapter sends, wire-guard sends and the Qt transport counters' deltas. A dry run must leave every count at 0.
struct TransportSpyCounts {
    std::int64_t chainBuilds = 0, adapterSends = 0, wireSends = 0, transportAttempts = 0, hostLookups = 0, networkObjects = 0;
    std::int64_t cloudChainBuilds = 0, cloudAdapterSends = 0;  // the Claude share of chainBuilds and adapterSends (not in the records)
};
TransportSpyCounts transportSpy();
namespace testing {
// MG-4831: the key store of practice runs (--mock yes), in memory and shared by all of them in this program.
std::shared_ptr<mg::qt::CredentialStore> practiceCredentialStore();
// Plants a defect for the dry-run test: the fullsong dry run sends one request to a scripted mock adapter.
void plantDryRunSend(bool on);
// MG-4538: every key this tool reads comes from `store` instead of the Windows credential store (nullptr = the real one again).
void setCredentialStore(std::shared_ptr<mg::qt::CredentialStore> store);
// MG-4538: how often this process opened a --key-file.
int keyFilesOpened();
// While set, a run without stand-ins that passed every check returns kStoppedAtBarrier before the share, a key or a request.
constexpr int kStoppedAtBarrier = 99;
void setRealRunBarrier(bool on);
int realRunsStopped();  // how many runs ended there
// MG-1079: the campaign end of the deadline check (nullopt = the key ring's hard stop on the key-ring route, none otherwise).
void setCampaignEnd(std::optional<std::int64_t> utcMillis);
// MG-1079 wire probe: resolves the share from `options` (mock runs only: --mock yes, temporary --spend-file or
// --key-ring-ledger, --cap, --allowance-usd, --timeout, --out), then sends `sends` fixed fake requests through a fresh
// Claude wire guard per thread over a scripted mock adapter. Each result holds the refusal code ("ok" when answered,
// "crashed" when the adapter stopped after the dispatch line), the request's worst case and the run's adapter sends.
// ErrorInsideAnswer: an error event inside a started answer, without a count of its tokens. CutOffWithUsage: an answer cut
// off at the output limit, with its usage. LongPrompt: an answer to a prompt whose upper estimate is above 100,000 tokens.
// Given (MG-5239): the answer of setProbeAnswer. The pseudo option --through-ring yes puts the key ring around the guard, as in a paid
// run (a mock share with its own --key-ring-ledger). The hook of setMockSendHook is called at each request of the probe too.
enum class WireProbeMode { Answer, TimeoutAfterDispatch, CrashAfterDispatch, ErrorInsideAnswer, CutOffWithUsage, LongPrompt, Given };
// `realConnection`: the adapter says that it is no stand-in. It still contacts nobody.
void setProbeAnswer(mg::ai::StructuredResponse answer, bool realConnection = false);
struct WireProbeResult {
    std::string code;
    double worstUsd = 0;
    std::int64_t adapterSends = 0;
};
std::vector<WireProbeResult> wireProbe(const QStringList& options, int sends, WireProbeMode mode, int threads = 1);
// The share spend file's durable total (dispatched requests at their worst case until a result line), in micro-USD.
std::int64_t spendTotalMicrosOf(const QString& spendFile);
// MG-5239: what the run in this process counts as spent, in micro-USD (the amount that --allowance-usd limits).
std::int64_t runSpentMicrosOf();
// MG-5239: the scripted practice adapter answers as this model ("" = the model asked for).
void setMockAnswerModel(const std::string& model);
// MG-5239: how many requests the start check of a paid run finds booked differently in the spend file and its journal; -1 = not readable.
int spendDifferencesOf(const QString& spendFile);
// MG-5239, ruling 466: the money lock or the lock for one key-ring run at a time gets a name that no system can make, so that the
// system's own call fails.
enum class BrokenLock { None, Money, KeyRingRun };
void setLockThatFails(BrokenLock which);
int locksAskedFor();  // MG-5229: how often this program made one of the two locks above
// SC-007 (MG-1079 amendment 004): the reservation check alone, the in-memory decision over the cached spend total with
// nothing in flight. Writes nothing. Returns "ok" or the refusal code (budget.cap_below_spent, budget.over_share).
std::string reservationCheckOf(const QString& spendFile, double cap, double worstUsd);
// MG-1080 T006: the mock adapters record every request they receive (system, turns, tool calls and results, flattened
// to one string per request) while recording is on; recordRequests(true) also clears the list. Tests only.
void recordRequests(bool on);
std::vector<std::string> recordedRequests();
// MG-3518: the offered tool names of each recorded request (comma separated, offer order; empty without tools), kept
// apart from recordedRequests so the recorded request strings are unchanged. Tests only.
std::vector<std::string> recordedToolNames();
// MG-1144 (tests only): the window_check_draft tool of one window as the T arm offers it (`metric` = --check-draft-metric
// yes), called once on `draft`: its description, input schema (JSON text) and output (JSON text).
struct CheckDraftProbe {
    std::string description, schema, output;
};
CheckDraftProbe windowCheckDraftProbe(const mg::Composition& base, const mg::orch::StudyWindow& w, const mg::orch::IngestScope& scope, bool metric,
                                      const std::string& draft);
// MG-1080: one request (system, user text, one tool result) through a fresh Claude wire guard over a mock adapter that
// echoes the given values back (a failure message when failureMessage is not empty, else the reply text) with the given
// request id and stop reason. Mock runs only (--mock yes, temporary --spend-file, --out); returns the result code
// ("ok" when answered). The wire log and spend file are written as in a run.
struct WireEcho {
    std::string failureMessage, requestId, replyText, stopReasonRaw = "end_turn";
};
std::string wireSendEcho(const QStringList& options, const std::string& system, const std::string& user, const std::string& toolResult,
                         const WireEcho& echo);
// The UTC clock the authorization check uses: nullopt = the system clock; a value holding nullopt = "unavailable".
void setAuthorizationClock(std::optional<std::optional<std::int64_t>> utcMillis);
// The provider pin of the wire guard: true when a request for requestModel reaching Claude (or not) is refused as
// auth.provider_swap in a run of runProvider/runModel.
bool providerPinRefuses(const std::string& runProvider, const std::string& runModel, bool requestReachesClaude, const std::string& requestModel);
// MG-1145 (tests only): a planted T-arm tool set per role for gen-census and the GEN run's census check (empty function =
// the real T arm); the binary the census hashes (empty = the running executable); the build-tokens folder holding the
// quiet-window marker and protected-roots.txt (nullopt = the main checkout's .claude/worktrees/build-tokens).
void plantGenTools(std::function<std::vector<mg::ai::ClientTool>(const std::string& role)> tools);
void setCensusBinaryPath(const QString& path);
void setBuildTokenDir(std::optional<QString> dir);
// MG-1134: called by the scripted mock adapter at each request, with its 1-based number, before the answer (empty = none).
void setMockSendHook(std::function<void(int)> hook);
// MG-1134: the next write to a file whose name contains `file`, of a line with this `event` ("" = any write), fails as
// the fault of the durable append says. It fires once; AppendFault::None takes it back.
void plantRecordFault(const QString& file, const std::string& event, mg::platform::AppendFault fault);
// MG-5372: the run folder that a run of `experiment` which started at `runUtc` takes under the songs root (made by this call);
// empty when it can't be made.
QString songsRunFolder(const QString& root, const QString& experiment, const QString& runUtc);
// MG-1146: replaces the shared facts the GEN route checks tool constraints against (nullopt = the built-in facts).
void setGenSharedFacts(std::optional<std::string> facts);
// MG-1145: one tool loop over a scripted mock that always calls probe_tool (returning resultBytes bytes), behind the GEN
// request gate with `caps`; the loop's maxIterations and resultBoundBytes as given and a system text of systemBytes. code
// = the loop's failure code ("ok" when it ended); innerSends = requests that passed the gate; toolResults = the
// tool_result blocks the mock received ("ok: "/"error: " + the first 200 bytes).
struct GenGateProbe {
    std::string code;
    std::int64_t innerSends = 0;
    int requests = 0;
    std::vector<std::string> toolResults;
};
GenGateProbe genGateProbe(const mg::ai::GenCaps& caps, int loopIterations, std::size_t resultBoundBytes, std::size_t resultBytes, std::size_t systemBytes);
}  // namespace testing

// Round 6 shares (chore C15, owner 2026-12-05; amounts owner 2026-12-07, chore C32): real Claude runs charge the MG-871
// key ring (combined cap 1000 USD over the ring's spent + reserved amounts only, announced rollover, hard stop
// 2026-12-12 23:59 EST) and one spending party's share: `--share research` (500 USD, Evidence) or `--share engineering`
// (400 USD, MIDI). The 100 USD reserve (buffer) is owner-only and no flag selects it. --cap is clamped to the share. Each
// share's durable spend is a spend file beside the key-ring ledger (r6-share-<share>.jsonl, same dispatch/result format
// as --spend-file).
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
// MG-4907: also counts of the answer (letters, notes, candidates, tools offered) and what it delivered (diagnosis). No text.
// Listed in docs/guides/privacy-security.md ("Recorded fields"), checked by docs.audit_fields and by
// test_real_validation_connect against real lines of a mock run.
inline constexpr const char* kWireDispatchFields[] = {"event", "id",    "target",     "provider",     "model",      "max_tokens",
                                                      "input_upper_estimate", "tools_offered", "turns", "system_chars", "worst_usd", "utc"};
inline constexpr const char* kWireResultFields[] = {"event",          "id",            "target",          "ok",
                                                    "request_id",     "response_model", "stop_reason",     "usage_reported",
                                                    "input_tokens",   "output_tokens", "cache_creation_tokens", "cache_read_tokens",
                                                    "reasoning_tokens", "tool_calls",  "wall_ms",         "charged_usd",
                                                    "max_tokens",     "utc"};
inline constexpr const char* kWireResultOptionalFields[] = {"tool_names",   "window",      "failure_code", "failure_kind",
                                                            "failure_message", "http_status", "failed_before_sending", "role",
                                                            "request_key",  "attempt",
                                                            "visible_chars", "tools_offered", "reasoning_reported",
                                                            "notes_parsed", "candidates", "diagnosis",
                                                            "price_unknown", "key_missing_usd", "failure_message_withheld"};
// MG-1079b FR-007: optional dispatch-line fields, written only when they apply (the budget profile's SHA-256, only with
// --budget-profile). Listed in docs/guides/privacy-security.md ("Recorded fields").
// MG-1128/MG-1141: `role` (dispatch and result), the role label of the request (`plan` for aisong plan calls), only
// when the request names one; a local label, never sent or hashed.
inline constexpr const char* kWireDispatchOptionalFields[] = {"budget_profile_sha256", "role", "request_key", "attempt"};
// Key-ring notice line (chore C15): written before the first call on the next key when the ring rolls over or stops;
// `text` holds key labels, the reason and amounts only.
inline constexpr const char* kWireNoticeFields[] = {"event", "kind", "text", "utc"};
// MG-3475: the aisong record's model-written rule, version 2 (`generation.model_written_rule`; MG-1141's rule is 1).
inline constexpr int kModelWrittenRule = 2;
// Roles with no provider call path by design (today the revision specialist), listed in the record as
// `generation.roles_offline_by_design`.
const std::vector<std::string>& offlineByDesignRoles();
// True when there is at least one outcome, none fell back, and every outcome came from a real model, except an outcome
// of a listed role that is offline with 0 calls and no fallback (mocks never count).
bool allRolesModelWritten(const std::vector<mg::orch::RoleOutcome>& outcomes);
}  // namespace mgrv
