// MG-1215 (Claude Code CLI backend, group C): --backend api|cli (default api; real.backend_invalid). cli runs fullsong
// and aisong only (other commands real.backend_unsupported) through Claude Code headless: single-turn requests via the
// provider factory's experiment_cli entry (MG-1208), tool loops as one CLI process each (MG-1212) with the bridge
// `mg_real_run tool-bridge --pipe NAME` (MG-1210). It needs --provider claude, --cli-program and --cli-version (the
// lane's recorded `claude --version` text; the CLI is never run to ask), optional --cli-help FILE (the recorded
// `claude --help` text, MG-1205 flag report); no --share, --key-file, --key-ring-ledger or --budget-profile
// (real.backend_options); the MG-1209 auth preflight refuses API-key variables (cli.api_key_env, exit 3); a real CLI run
// needs an mg.auth/1 record of mode subscription. --loop-turn-budget N sets the loop limit on both backends (1..32;
// aisong 2..8). Records: backend on every result record, the `backend` wire event, <out>/cli-cells.jsonl
// (mg.rv.cli_cell/1) and the result's `cli` block; the CLI books nothing to spend files or the key ring. Mock seams
// (--mock yes only): --cli-program-args, --cli-loop-program[-args], --cli-bridge-program/--cli-bridge-args.
// MG-1219: both backends keep songs through the same SongKeeper; CLI songs use the arm `<provider>-cli` (owner Q5, never
// pooled) and the songs index command column ends with ` --backend cli`; the nine index columns are unchanged (lead
// divergence D-1219-1 from the gap analysis' backend column: research readers keep the fixed columns). The aisong final
// block names song_sha256 and plan_sha256 on both backends.
// MG-1078 (Round 8): a real (non-mock, non-dry-run) run of resume, resolve --retry yes, fullsong, bench, connect, aisong
// or production needs --authorization <mg.auth/1 file> matching provider, model, share and command (mock runs only with
// --require-authorization yes); --consent denied stops a Claude run (consent.denied); fullsong --dry-run yes prices every
// provider window and sends nothing; unknown or repeated option names are refused (exit 2); every result record carries
// transport_spy and authorization; the wire guard refuses another provider or model (auth.provider_swap).
// MG-1079 (Round 8): --cap is CUMULATIVE (the share's whole spend, earlier runs included; a cap below the spend is
// budget.cap_below_spent) and --allowance-usd limits THIS run's own reserved + spent amount (budget.over_allowance); both
// are decimal USD strings with at most six fraction digits and every limit decision compares integer micro-USD
// (budget.over_share, budget.over_combined; key-level refusals keep keyring.*). With --allowance-usd the records carry a
// `limits` report. On the key-ring route each request's deadline (--timeout) must end before the campaign end (the key
// ring's hard stop): budget.deadline_after_end, budget.campaign_ended, budget.clock_unavailable. A production stage reply
// cut at the output limit is refused (ab.truncated / stage.truncated), charged, never accepted and never repaired.
// real_validation: owner-approved real-provider validation runs (owner, 2026-12-01: "Qwen + capped Claude", hard total
// Claude spend cap of 10 USD across every run; raised the same day to a hard total of 30 USD including the earlier spend:
// MG-375 "Qwen + raise cap", MG-286 "Build + Qwen + Claude"; raised again on 2026-12-02 by another 50 USD for the MG-375
// effort-medium tool-use run, a hard total of 79.231769 USD; set on 2026-12-02 for MG-607 to a hard total of 71.711733 USD =
// 61.711733 spent + the owner's 10 USD for the real provider connect check); raised on 2026-12-03 by another 20 USD to a
// hard total of 91.711733 USD (owner approval for MG-642 and the Round 5 prompt A/Bs). Developer tool, never run by CTest: it contacts LM Studio on loopback
// (qwen/qwen3.8-27b) and, when asked, the Claude API (first key-file account only). Every chain comes from the shared
// MG-482 provider factory; directly around the adapter sits a wire guard that
//   - computes each Claude request's worst case before sending (pessimistic input estimate plus 400 tokens, priced at
//     the higher of the input and cache-write rates, plus max_tokens at the output rate; official Anthropic prices),
//   - refuses any request whose worst case would push the durable spend file's total over the cap,
//   - writes a dispatch line before and a result line after every send (request id, usage, timing; never content),
//   - stops every further send of the run after any failure or refusal (no automatic resend, no retry).
// Commands:
//   resume   MG-494: one phase of a durable curated tool loop on a SQLite project, optionally killed with
//            TerminateProcess inside the N-th tool handler (after its acknowledged tool_started record) or while the
//            N-th request is in flight (after its acknowledged turn_dispatched record).
//   resolve  MG-494: the person's decision on an unknown turn (retry with the duplicate-charge acknowledgement, or abandon).
//   fullsong MG-375: one full-song workflow variant against a real provider. MG-1127: strict option values (exit 2),
//            --dry-run prices each window from its real first request, --song-cap-usd USD (required on Claude key-ring
//            runs), the 800 USD ring credit gate, Claude mock runs on a mock key ring only (no key file). MG-1133: study
//            mode --brief-file PATH --brief-sha256 HEX --brief-id ID --seed N (mg.fullsong.brief/1; exit 4 on a bad
//            brief) chooses the song, its form and the window text; --tool-turns N (1..32, default 8) bounds every T
//            attempt; with a brief, --check-draft yes gives both arms one shared sentence and T one more. MG-3817:
//            --repair-turn-location yes|no (not given = no) lets the turn between two attempts name each issue's place.
//   bench    MG-286: the real-model arms of the comparative benchmark (matched budgets) against one real provider.
//   connect  MG-607: the studio's one-step Claude connect (model list, newest Opus, derived parameters, consent) with a
//            test-scoped Credential Manager target that is deleted and verified absent, and the studio's local detect.
//            --pin-model <id>: connect to exactly that listed model instead of the newest Opus (no fallback); the run
//            record names the pin and model_id_used.
//   production MG-642: one brief through the research song stages S0-S8 on the MG-633 campaign with a Claude lane and a
//            Qwen lane (preflight with worst cases and the 80% stop line, --dry-run yes, resume, held requests, --resolve).
//   aisong   MG-607: one AI song end to end (brief, MG-593 plan, approval, MG-218 coordinator with the MG-611 role tool
//            loop, approval of every staged proposal, final song) against one real provider.
//   gen-census MG-1145: the no-send census of the tools study's T arm (`--tool-subset gen-t`): per role and stage every
//            offered tool with its projected-schema, description and handler digests, the counts and the caps, checked on
//            the request as serialized for the wire; one file at --out (schema mg.gen.census/1). Its own strict option row
//            (no key, share, provider, mock or dry-run option); exit 0 met, 5 failed condition, 7 refused (gen.quiet_window,
//            gen.protected_path), 2 usage, 1 internal. fullsong --tool-subset gen-t (tool_use only) adds the GEN request
//            gate (gen.cap_exceeded, gen.turn_bound, gen.request_bytes; exit 7 when a cap fails before the first send),
//            --tool-turns N, --request-bytes N and --tool-result-bytes N (gen.result_too_large to the model).
// --mock yes (tests only): scripted adapter / model list; the result is labelled mock and is never real evidence.
// Checkpoint (--checkpoint FILE): every answer is saved before the run proceeds; a restarted run replays saved answers
// instead of sending again, and a request that was dispatched without a saved answer (outcome unknown) is never resent
// (that request fails and its window or cell is recorded as failed with real.uncertain; the rest of the run continues).
// The cap is clamped to kHardCapUsd whatever --cap says; the spend check and the dispatch line are written under a
// cross-process lock so that concurrent runs cannot both pass the check.
// Round 6 (chore C15): a real Claude run needs --share research|engineering (exit 3 without it; the Round 5 route is
// closed) and then charges the MG-871 key ring: the studio's key-ring ledger and Credential Manager keys (labels only;
// --key-file is not read), the combined cap 1000 USD over the ring's spent + reserved amounts (the recorded opening
// balance is outside it; owner 2026-12-07, chore C32), the hard stop 2026-12-12 23:59 EST, the share's sub-cap
// (research 500, engineering 400; --cap is clamped to it; the 100 USD reserve is owner-only and never selectable) and an
// announced rollover (a key_ring line in the wire log and on stdout before the first call on the next key). A request
// whose worst case does not fit the share or the combined cap is refused before sending. `spend-total` prints the
// opening balance, each share and the combined totals, read-only and without key material. --mock yes runs may give
// --key-ring-ledger FILE (mock keys only); real runs always use the studio's ledger.
// --preflight yes (chore C27, any command with --share; without --mock yes it needs --authorization, MG-5239): the no-send real-path
// probe. It opens the key-ring ledger, seeds
// the opening balance, checks the hard stop, the caps and the active key's credential (loaded, shown masked to the last 4
// characters), writes result.json and STOPS before any chain or dispatch exists (exit 0 ready, 3 blocked).
// Chore C33 (required before any paid run; every new option is strict, a wrong value is a usage exit, and without
// them bench and aisong run exactly as before):
//   bench, aisong --dry-run yes   per-cell and per-run worst-case USD (worst_usd) from the price table and the caps,
//            written to <out>/dry-run.json and printed; no chain, no key, no ledger write, nothing sent (exit 0
//            accepted, 3 refused; an unknown model id is refused by the price table).
//   aisong --seed N               the coordinator seed (default 1); --brief-id ID names the brief (a tuning-set prompt
//            unless --brief is given) and the kept song (<ID>_s<seed>); --hints yes fills genre and tempo from the
//            prompt's bench hints (default no).
//   bench --effort low|medium|high|xhigh|max   the Claude effort (default low, unchanged).
//   bench, aisong --keep-copy DIR   copies every song kept by the run (.mid and its plan .mgl) into DIR with index.csv
//            (path, sha256, brief_id, arm, engine_seed, d_candidate, model_id, cost_usd, plan_path, plan_sha256), then a
//            verify pass recomputes every sha256 and checks every column against out/ (<out>/keep-copy.json; exit 4 when
//            it fails). No key material, no transcripts.
//   bench --mock yes              scripted adapter (tests only): every cell is marked mock and is never a result.
// MG-1134 (fullsong records and resume; contract specs/1134-mg-1134-fullsong-records-resume/contracts/): a fullsong
// --checkpoint file starts with one settings line (every option that changes a request or a limit); a rerun with other
// settings is refused (exit 2: real.checkpoint_settings_mismatch, _missing, _invalid). result.json gains cell_id,
// generation, final, window_outcomes and records; the song goes to the songs index; <out>/records/ holds the raw window
// records and one lineage record per note, <out>/tool-results.jsonl one row per tool call, <out>/usage.tsv one row per
// Claude request. --pause-file PATH (needs --checkpoint, API backend): when the file exists no further window starts
// (real.paused, exit 3). A paid run needs --checkpoint; a request whose dispatch lines are not on disk is never sent and
// a record that cannot be written ends the run (real.record_write, exit 3). --kill-send N --kill-ms M: test-only planted
// stop (needs --mock yes and --checkpoint).
//   fullsong-summary --cells FILE --out FILE [--songs-root DIR]: one row per planned cell (unrun ones too), file checks
//            and rates per route; sends nothing (exit 0, 2 bad list, 4 output not written, 5 a file check failed).
// Exit codes: 0 done, 2 usage, 3 refused/blocked (see output), 4 tool error, 99 deliberate kill.
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStringList>
#include <QTemporaryDir>
#include <QUrl>

#include "midigenesis/core/platform.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <limits>
#include <set>
#include <sstream>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include "../core_standalone/session_mode_fixture.h"
#include "../support/mg4741_counting_stores.h"
#include "midigenesis/ai/authorization.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/budget_journal.h"
#include "midigenesis/ai/budget_profile.h"
#include "midigenesis/ai/record_text.h"
#include "midigenesis/ai/secret_scan.h"
#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/ai/model_parameters.h"
#include "midigenesis/composer/ai_song_flow.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/theory/theory.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/reply_records.h"  // MG-4907
#include "midigenesis/orchestration/role_run_report.h"  // MG-2826
#include "midigenesis/orchestration/revision_specialist.h"
#include "midigenesis/orchestration/stop_finish.h"  // MG-2519
#include "midigenesis/orchestration/batch_campaign.h"
#include "midigenesis/orchestration/pairwise_judge.h"
#include "midigenesis/orchestration/prompt_kit.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/analysis/analysis.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/role_tool_session.h"
#include "midigenesis/orchestration/role_tools.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/song_tools.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/qt/claude.h"
#include "midigenesis/qt/claude_connect_service.h"
#include "midigenesis/qt/local_detect.h"
#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/mgl/song_flags.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/ai/gen_census.h"
#include "midigenesis/ai/gen_readonly.h"
#include "midigenesis/orchestration/gen_f16_mock.h"
#include "midigenesis/orchestration/gen_replay.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/ai/structured.h"
#include "midigenesis/orchestration/durable_critique.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/evolution/comparative_benchmark.h"
#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/orchestration/full_song_workflow.h"
#include "midigenesis/orchestration/fullsong_records.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/ai/credential_guard.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/qt/key_ring_vault.h"
#include "midigenesis/qt/keyfile.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/qt/transport_counters.h"
#include "midigenesis/workspace/content_hash.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/durable_tool_loop.h"
#include "midigenesis/ai/audit.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/provider_pause.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "bridge_server.h"
#include "claude_stand_in.h"
#include "cli_tool_loop.h"
#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/qt/claude_cli.h"
#include "provider_smoke_lib.h"
#include "real_validation.h"

using namespace mg;

namespace {

// MG-4538: the only two places this tool takes a key from. A test puts its own store here and counts what is read.
std::shared_ptr<qt::CredentialStore> g_testCredentialStore;  // mgrv::testing::setCredentialStore; empty = the real one
std::atomic<int> g_keyFilesOpened{0};
bool g_realRunBarrier = false;  // mgrv::testing::setRealRunBarrier; off in the tool itself
std::atomic<int> g_realRunsStopped{0};
// MG-4831: a practice run keeps its made-up keys in memory; only a paid run opens this computer's key store.
std::shared_ptr<qt::CredentialStore> credentialStore(bool mock) {
    if (g_testCredentialStore) return g_testCredentialStore;
    if (mock) return mgrv::testing::practiceCredentialStore();
    return std::make_shared<qt::WindowsCredentialStore>();
}
auto readKeyFile(const QString& file) {
    ++g_keyFilesOpened;
    return qt::loadKeyFile(file);
}

// MG-1078: transport spy. Reset at the start of every command; counts chain builds, wire-guard sends, scripted mock
// adapter sends and the Qt transport counters' deltas. A dry run must end with every count at 0.
struct TransportSpyState {
    std::atomic<std::int64_t> chainBuilds{0}, wireSends{0}, adapterSends{0}, pinRefusals{0};
    std::atomic<std::int64_t> cloudChainBuilds{0}, cloudAdapterSends{0};  // the Claude share of the two counts (FR-010)
    qt::TransportCounters base;
    bool plantDryRunSend = false;  // mgrv::testing::plantDryRunSend (tests only)
} g_spy;
// MG-1078: the authorization verdict of the current command ({} when no record was given), reported in dry-run.json.
Json g_auth;
std::optional<std::optional<std::int64_t>> g_testClock;  // mgrv::testing::setAuthorizationClock (tests only)
// MG-1155 T015: the session audit of every chain this command built. The chains may end before the command's records are
// stamped, so the audits are kept here until the next command starts (then no chain of the last one is left).
struct RunAudits {
    std::mutex m;
    std::vector<std::unique_ptr<ai::SessionAudit>> audits;
} g_runAudits;
ai::SessionAudit* newRunAudit(qt::ProviderEntryPoint entry) {
    auto a = std::make_unique<ai::SessionAudit>();
    a->sessionId = qt::entryPointName(entry);  // as the chain's own audit
    std::lock_guard<std::mutex> lk(g_runAudits.m);
    g_runAudits.audits.push_back(std::move(a));
    return g_runAudits.audits.back().get();
}
Json runCapabilityFingerprints() {
    std::lock_guard<std::mutex> lk(g_runAudits.m);
    std::vector<const ai::SessionAudit*> audits;
    for (const auto& a : g_runAudits.audits) audits.push_back(a.get());
    return ai::capabilityFingerprintsJson(audits);
}
// MG-1134 FR-019/FR-020: the files of this run that could not be written (names only). Once one is listed no further
// request is sent, and the command exits 3 (real.record_write).
struct RecordFailures {
    std::mutex m;
    std::vector<std::string> files;
} g_recordFailures;
void resetSpy() {
    {
        std::lock_guard<std::mutex> lk(g_recordFailures.m);
        g_recordFailures.files.clear();
    }
    {
        std::lock_guard<std::mutex> lk(g_runAudits.m);
        g_runAudits.audits.clear();
    }
    g_spy.chainBuilds = 0;
    g_spy.wireSends = 0;
    g_spy.adapterSends = 0;
    g_spy.pinRefusals = 0;
    g_spy.cloudChainBuilds = 0;
    g_spy.cloudAdapterSends = 0;
    g_spy.base = qt::transportCounters();
}
// MG-1080 T006: request recorder of the mock adapters (tests only): the system text, every turn's text, tool-call
// inputs and tool results of each request that reaches a mock adapter, flattened to one string per request.
struct RequestRecorder {
    std::mutex m;
    bool on = false;
    std::vector<std::string> requests;
    std::vector<std::string> toolNames;  // MG-3518
} g_recorder;
void recordRequest(const ai::StructuredRequest& r) {
    std::lock_guard<std::mutex> lk(g_recorder.m);
    if (!g_recorder.on) return;
    std::string s = "system: " + r.system + "\n";
    for (const auto& t : r.turns) {
        s += t.role + ": " + t.text + "\n";
        for (const auto& c : t.toolCalls) s += "tool_call " + c.name + ": " + c.input.dump() + "\n";
        for (const auto& tr : t.toolResults) s += "tool_result: " + tr.content + "\n";
    }
    g_recorder.requests.push_back(std::move(s));
    std::string names;
    for (const auto& t : r.tools) names += (names.empty() ? "" : ",") + t.name;
    g_recorder.toolNames.push_back(std::move(names));
}
// MG-1080 T007 (FR-003): every request the paid route sends passes the privacy redaction (paths, e-mails, secrets,
// credential fields, session secrets) in the wire guard, the one place every chain's adapter is reached through: the
// system text, each turn's text and each tool result. Tool-call ids, names and inputs are the model's own and stay.
ai::StructuredRequest minimisedRequest(const ai::StructuredRequest& in) {
    ai::StructuredRequest r = in;
    const ai::PrivacyPolicy p{};
    r.system = ai::redactText(r.system, p);
    for (auto& t : r.turns) {
        t.text = ai::redactText(t.text, p);
        for (auto& tr : t.toolResults) tr.content = ai::redactText(tr.content, p);
    }
    return r;
}

constexpr const char* kQwenModel = "qwen/qwen3.8-27b";
constexpr const char* kLocalEndpoint = "http://127.0.0.1:1234/v1";
constexpr const char* kPriceSource = "https://platform.claude.com/docs/en/about-claude/pricing (read 2026-12-01)";
// MG-4538: the approval a result names is the record this run was started with, never a fixed text.
std::string approvalText() {
    const Json& auth = g_auth;
    if (auth.isObject() && auth["verdict"].asString() == "accepted") return "approval record " + auth["authorization_id"].asString();
    return "none: this run was started without an approval record";
}
using mgrv::kHardCapUsd;  // 91.711733 USD (owner, 2026-12-03), tests/tools/real_validation.h
using mgrv::kShareResearchUsd;
using mgrv::kShareEngineeringUsd;
using mgrv::kShareReserveUsd;
using mgrv::kOpeningSeedUsd;
using mgrv::kOpeningSeedSource;

struct Price {
    double in = 0, out = 0, cacheWrite = 0, cacheRead = 0;  // USD per million tokens
    std::int64_t maxPromptTokens = 0;                       // the price holds up to this prompt size; 0 = any size
};
// Official Anthropic model prices (kPriceSource). Only models whose price was confirmed there.
const std::vector<std::pair<std::string, Price>>& claudePrices() {
    static const std::vector<std::pair<std::string, Price>> all = {{"claude-opus-5-5", {4.0, 20.0, 5.0, 0.20}},
                                                                   {"claude-sonnet-5-5", {2.0, 10.0, 2.50, 0.10}},
                                                                   {"claude-haiku-5-5", {0.10, 0.50, 0.125, 0.01, 100000}}};
    return all;
}
std::optional<Price> claudePrice(const std::string& model) {
    for (const auto& [name, price] : claudePrices())
        if (name == model) return price;
    return std::nullopt;
}

std::string nowUtc() { return QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs).toStdString(); }

// ---------------- records on disk (MG-1134 FR-019, FR-020) ----------------
// A failed write is never silent: the file is named at once, no further request is sent and the command exits 3.
// `lost` names what the file misses ("song A/u1_s7.mid", MG-5372); it stands behind the file in the last line of the run.
void noteRecordFailure(const QString& path, const std::string& what, const std::string& lost = {}) {
    std::string name = QFileInfo(path).fileName().toStdString();
    std::fprintf(stderr, "real.record_write: %s: %s\n", name.c_str(), what.c_str());
    if (!lost.empty()) name += " (" + lost + ")";
    std::lock_guard<std::mutex> lk(g_recordFailures.m);
    if (std::find(g_recordFailures.files.begin(), g_recordFailures.files.end(), name) == g_recordFailures.files.end()) g_recordFailures.files.push_back(name);
}
bool recordFailed() {
    std::lock_guard<std::mutex> lk(g_recordFailures.m);
    return !g_recordFailures.files.empty();
}
// The names of the files that could not be written, "" when every write succeeded.
std::string failedRecordFiles() {
    std::lock_guard<std::mutex> lk(g_recordFailures.m);
    std::string names;
    for (const auto& n : g_recordFailures.files) names += (names.empty() ? "" : ", ") + n;
    return names;
}
// MG-1134 FR-032: what the person can do next.
constexpr const char* kRecordNextStep = "free disk space or make the file writable, then repeat the same command with the same checkpoint";
// The refusal of a request when a record is missing on disk.
ai::ProviderFailure recordRefusal() {
    return ai::makeFailure(ai::FailureKind::LimitExceeded, "real.record_write",
                           "these records could not be written: " + failedRecordFiles() + "; this request was not sent; " + kRecordNextStep);
}
// A refusal whose message also goes to the screen (the run's records keep only the code).
ai::ProviderFailure shownRefusal(const char* code, const std::string& message) {
    std::fprintf(stderr, "%s: %s\n", code, message.c_str());
    return ai::makeFailure(ai::FailureKind::LimitExceeded, code, message);
}
constexpr const char* kUncertainNextStep = "it stays without an answer; asking again needs a new checkpoint and costs again";

// Tests only (testing::plantRecordFault): the next write to a file whose name contains `file`, of a line with this
// event ("" = any write), fails through the switch of the durable append. It fires once.
struct PlantedRecordFault {
    std::mutex m;
    QString file;
    std::string event;
    platform::AppendFault fault = platform::AppendFault::None;
} g_plantedRecordFault;
platform::AppendFault takePlantedFault(const QString& path, const std::string& event) {
    auto& p = g_plantedRecordFault;
    std::lock_guard<std::mutex> lk(p.m);
    if (p.fault == platform::AppendFault::None || !QFileInfo(path).fileName().contains(p.file) || (!p.event.empty() && p.event != event))
        return platform::AppendFault::None;
    return std::exchange(p.fault, platform::AppendFault::None);
}

// Appends whole lines, written through to the disk. They start on a new line also when the last line of the file was
// cut off, so that a cut-off line never swallows the next one.
[[nodiscard]] Status appendRecord(const QString& path, const std::string& lines, const std::string& event) {
    std::string bytes;
    if (QFile last(path); last.open(QIODevice::ReadOnly) && last.size() > 0 && last.seek(last.size() - 1) && last.read(1) != "\n") bytes = "\n";
    platform::AppendOptions options;
    options.failAt = takePlantedFault(path, event);
    return platform::appendDurable(std::filesystem::path(path.toStdWString()), bytes + lines, options);
}

// One JSON line of a record file. The caller handles a failure; recordLine() does so for every line that is not a
// condition of a send. An empty path means the run keeps no such file.
[[nodiscard]] Status appendLine(const QString& path, const Json& j) {
    if (path.isEmpty()) return okStatus();
#ifdef Q_OS_WIN
    const char* end = "\r\n";  // as before: these files are text files of the platform
#else
    const char* end = "\n";
#endif
    return appendRecord(path, j.dump() + end, j["event"].asString());
}
bool recordLine(const QString& path, const Json& j) {
    const Status s = appendLine(path, j);
    if (!s.ok()) noteRecordFailure(path, "a line could not be written (" + s.error().code + ")");
    return s.ok();
}

// Writes a whole file and checks the write, the flush and the close. A failure is noted (exit 3) and leaves no new
// half-written file.
bool writeFile(const QString& path, const std::string& text) {
    const platform::AppendFault planted = takePlantedFault(path, std::string());
    const bool existed = QFileInfo::exists(path);
    QFile f(path);
    if (planted != platform::AppendFault::Open && f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        const qint64 size = static_cast<qint64>(planted == platform::AppendFault::None ? text.size() : text.size() / 2);
        bool ok = f.write(text.data(), size) == size && f.flush() && planted == platform::AppendFault::None;
        f.close();
        ok = ok && f.error() == QFileDevice::NoError;
        if (ok) return true;
        if (!existed) f.remove();
    }
    noteRecordFailure(path, "the file could not be written");
    return false;
}

// Durable spend total: dispatched requests are charged their worst case until a result line with the actual cost exists.
double spendTotal(const QString& path) {
    if (path.isEmpty()) return 0;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return 0;
    std::map<std::string, double> worst, actual;
    while (!f.atEnd()) {
        const QByteArray line = f.readLine().trimmed();
        if (line.isEmpty()) continue;
        auto j = Json::parse(line.toStdString());
        if (!j.ok() || !j.value().isObject()) continue;
        const auto& o = j.value();
        const std::string id = o["id"].asString();
        if (o["event"].asString() == "dispatch") worst[id] = o["worst_usd"].asDouble();
        else if (o["event"].asString() == "result") actual[id] = o["charged_usd"].asDouble();
    }
    double t = 0;
    for (const auto& [id, w] : worst) {
        auto it = actual.find(id);
        t += it != actual.end() ? it->second : w;
    }
    return t;
}

// MG-1079: micro-USD helpers. Limit decisions compare integers; a worst case is rounded up, an amount to the nearest.
std::int64_t usdMicros(double usd) { return static_cast<std::int64_t>(std::llround(usd * 1e6)); }
std::int64_t worstMicrosOf(double usd) { return static_cast<std::int64_t>(std::ceil(usd * 1e6 - 1e-6)); }
// spendTotal() in micro-USD: every line's amount rounded to the micro-USD and summed as integers. The spend file is
// append-only, so the parsed lines are cached per path and only the bytes appended since the last call are read (SC-007);
// a file that shrank or was replaced is read again from the start. `fault` says why the sum can't be trusted: the file exists and can't
// be read, or one of its lines is no record (MG-5239 FR-028). For the run's own share the comparison with the journal decides.
struct SpendSum {
    std::int64_t micros = 0;
    std::string fault;
};
SpendSum readSpendSum(const QString& path) {
    struct Cache {
        qint64 offset = 0;
        std::map<std::string, std::int64_t> worst, actual;
        int lines = 0, damaged = 0;  // `damaged`: the number of the first one
    };
    static std::mutex m;
    static std::map<QString, Cache> caches;
    std::lock_guard<std::mutex> lk(m);
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        caches.erase(path);
        return {0, QFileInfo::exists(path) ? "can't be read" : ""};
    }
    Cache& c = caches[path];
    if (f.size() < c.offset) c = Cache{};
    if (!f.seek(c.offset)) c = Cache{};
    const QByteArray tail = f.readAll();
    qsizetype pos = 0;
    for (qsizetype nl = tail.indexOf('\n'); nl >= 0; pos = nl + 1, nl = tail.indexOf('\n', pos)) {
        const QByteArray line = tail.mid(pos, nl - pos).trimmed();
        ++c.lines;
        if (line.isEmpty()) continue;
        auto j = Json::parse(line.toStdString());
        if (!j.ok() || !j.value().isObject()) {
            if (c.damaged == 0) c.damaged = c.lines;
            continue;
        }
        const auto& o = j.value();
        const std::string id = o["id"].asString();
        if (o["event"].asString() == "dispatch") c.worst[id] = worstMicrosOf(o["worst_usd"].asDouble());
        else if (o["event"].asString() == "result") c.actual[id] = usdMicros(o["charged_usd"].asDouble());
    }
    c.offset += pos;  // an unfinished last line is read again next time
    std::int64_t t = 0;
    for (const auto& [id, w] : c.worst) {
        auto it = c.actual.find(id);
        t += it != c.actual.end() ? it->second : w;
    }
    const int damaged = c.damaged != 0 ? c.damaged : tail.mid(pos).trimmed().isEmpty() ? 0 : c.lines + 1;  // the last line was cut off
    return {t, damaged == 0 ? std::string() : "holds a damaged line (line " + std::to_string(damaged) + ")"};
}
std::int64_t spendTotalMicros(const QString& path) { return readSpendSum(path).micros; }
// MG-5239 FR-028: why this spend file of another share can't be counted, "" when it can. A file that doesn't exist holds nothing.
std::string otherShareFault(const QString& path) {
    const std::string fault = readSpendSum(path).fault;
    return fault.empty() ? fault : "the spend file \"" + QFileInfo(path).fileName().toStdString() + "\" of another share " + fault +
                                             "; what it holds can't be counted. How to repair it: cli-backend-runbook.md, \"A damaged spend file of another share\"";
}

// Part of spendTotal() still held at the worst case: dispatched requests without a result line (chore C27/C32).
double spendPending(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return 0;
    std::map<std::string, double> worst;
    std::set<std::string> resulted;
    while (!f.atEnd()) {
        const QByteArray line = f.readLine().trimmed();
        if (line.isEmpty()) continue;
        auto j = Json::parse(line.toStdString());
        if (!j.ok() || !j.value().isObject()) continue;
        const auto& o = j.value();
        if (o["event"].asString() == "dispatch") worst[o["id"].asString()] = o["worst_usd"].asDouble();
        else if (o["event"].asString() == "result") resulted.insert(o["id"].asString());
    }
    double t = 0;
    for (const auto& [id, w] : worst)
        if (!resulted.count(id)) t += w;
    return t;
}

// MG-1338 (CAP-0052 AC-4): the same requests one by one, in the order of the file. Reads the spend file and the budget journal beside it;
// takes no lock and writes nothing.
struct HeldReservation {
    std::string id, utc, role, provider;
    std::int64_t heldMicros = 0;
    std::string key;  // the key that the dispatch line names (MG-5239); "" on a line from before
    std::int64_t keyHeldMicros = 0;
    std::string resolution, nextStep;
};
struct HeldReservations {
    std::vector<HeldReservation> held;
    std::vector<int> unreadableLines;  // 1-based
};
HeldReservations heldShareReservations(const QString& spendFile) {
    HeldReservations out;
    QFile f(spendFile);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return out;
    std::map<std::string, HeldReservation> dispatched;
    std::vector<std::string> order;
    std::set<std::string> resulted;
    for (int number = 1; !f.atEnd(); ++number) {
        const QByteArray line = f.readLine().trimmed();
        if (line.isEmpty()) continue;
        const auto j = Json::parse(line.toStdString());
        if (!j.ok() || !j.value().isObject()) {
            out.unreadableLines.push_back(number);
            continue;
        }
        const Json& o = j.value();
        HeldReservation h;
        h.id = o["id"].asString();
        if (o["event"].asString() == "result") resulted.insert(h.id);
        if (o["event"].asString() != "dispatch") continue;
        h.utc = o["utc"].asString().empty() ? "missing" : o["utc"].asString();
        h.role = o["role"].asString();
        if (!h.role.empty() && !ai::validateKeyTerms(h.role, "role").ok()) h.role = "(not shown)";  // it looks like a key
        h.provider = o["provider"].asString();
        h.heldMicros = worstMicrosOf(o["worst_usd"].asDouble());
        if (ai::validateKeyLabel(o["key"].asString()).ok()) {
            h.key = o["key"].asString();
            h.keyHeldMicros = worstMicrosOf(o["key_worst_usd"].asDouble());
        }
        if (!dispatched.count(h.id)) order.push_back(h.id);
        dispatched[h.id] = h;
    }
    for (const auto& id : order)
        if (!resulted.count(id)) out.held.push_back(dispatched[id]);
    if (out.held.empty()) return out;

    // Per request name what the journal booked; a name with an entry that is still open has no result yet.
    struct Entry {
        bool open = false, refused = true;
        std::int64_t micros = 0;
    };
    std::map<std::string, Entry> journal;
    QFile jf(spendFile + ".journal");
    if (jf.open(QIODevice::ReadOnly)) {
        const auto details = ai::journalRequestDetails(jf.readAll().toStdString());
        if (details.ok()) {
            using S = ai::JournalRequestState;
            for (const auto& d : details.value().requests) {
                if (d.request.empty()) continue;
                Entry& e = journal[d.request];
                e.open = e.open || d.state == S::Reserved || d.state == S::Dispatched || d.state == S::Uncertain;
                e.refused = e.refused && (d.state == S::RateLimited || d.state == S::SpendRefused);
                e.micros += d.costMicros;
            }
            for (auto& [name, e] : journal)
                if (const auto more = details.value().bookedMore.find(name); more != details.value().bookedMore.end()) e.micros += more->second;
        }
    }
    for (auto& h : out.held) {
        const auto it = journal.find(h.id);
        if (it == journal.end()) {
            h.resolution = "journal_missing";
            h.nextStep = "the budget journal can't be read or doesn't name this request; look for it in the provider's usage";
        } else if (it->second.open) {
            h.resolution = "awaiting_result";
            h.nextStep = "no result was recorded; look for this request in the provider's usage. It is never sent again";
        } else {
            h.resolution = "journal_settled";
            // The same rule as compareSpendRecords: only such a difference can be booked by --reconcile-spend.
            const bool differs = !(it->second.refused && it->second.micros == 0) && std::abs(h.heldMicros - it->second.micros) > 1;
            h.nextStep = differs ? "the budget journal has its result; to book the higher of the two amounts: spend-total --spend-file <the spend file of this share> "
                                   "--reconcile-spend \"" + h.id + "\""
                                 : std::string("the budget journal has its result and needs no correction; the amount stays booked here");
        }
    }
    return out;
}
Json heldJson(const std::vector<HeldReservation>& held) {
    Json out = Json::array();
    for (const auto& h : held) {
        Json j = Json::object();
        j["id"] = h.id;
        j["utc"] = h.utc;
        j["held_micros"] = h.heldMicros;
        j["role"] = h.role;
        j["provider"] = h.provider;
        j["key"] = h.key;
        j["key_held_micros"] = h.keyHeldMicros;
        j["resolution"] = h.resolution;
        j["next_step"] = h.nextStep;
        out.push(j);
    }
    return out;
}

// MG-1338: which part of what the key ring holds the listed requests explain. Compared per key, so that a surplus on one key never hides
// a gap on another. A Claude request without a key on its line (from before MG-5239) takes from what the keys have left.
struct RingHeld {
    std::map<std::string, std::int64_t> byKey;  // the listed requests' amounts per key
    std::int64_t attributed = 0, unattributed = 0, overattributed = 0;
};
RingHeld ringHeld(const ai::KeyRingLedger& ring, const std::vector<HeldReservation>& held) {
    RingHeld r;
    std::int64_t withoutKey = 0;
    for (const auto& h : held) {
        if (h.provider != "claude") continue;
        if (h.key.empty()) withoutKey += h.heldMicros;
        else r.byKey[h.key] += h.keyHeldMicros;
    }
    r.attributed = withoutKey;
    std::int64_t left = 0;
    for (const auto& [label, micros] : r.byKey) {
        r.attributed += micros;
        if (!ring.find(label)) r.overattributed += micros;  // the ring has no such key
    }
    for (const auto& k : ring.keys) {
        const auto it = r.byKey.find(k.label);
        const std::int64_t rest = k.reservedMicros - (it == r.byKey.end() ? 0 : it->second);
        (rest > 0 ? left : r.overattributed) += std::abs(rest);
    }
    r.unattributed = std::max<std::int64_t>(0, left - withoutKey);
    r.overattributed += std::max<std::int64_t>(0, withoutKey - left);
    return r;
}

// Tests only (testing::setLockThatFails): a folder that doesn't exist is part of the name, so no system can make this lock.
std::atomic<mgrv::testing::BrokenLock> g_brokenLock{mgrv::testing::BrokenLock::None};
std::atomic<int> g_locksAskedFor{0};  // testing::locksAskedFor
std::string lockName(mgrv::testing::BrokenLock which, const char* name) {
    ++g_locksAskedFor;
    return g_brokenLock == which ? "none\\none/none" : name;
}

// Serializes the spend check and the dispatch line across concurrent real_validation processes.
// Through the platform seam (chore C47a): on Windows the same Local\MidiGenesisRealSpendLedger mutex, waited on without
// limit. held() is false when the lock can't be made; whoever takes it then refuses (MG-5239, ruling 466).
constexpr const char* kNoSpendLock = "the lock that keeps two paid runs apart could not be made on this computer";
std::atomic<bool> g_spendLockLost{false};  // a request was refused for it: the run ends with exit 3
class SpendLock {
public:
    SpendLock() : local_(localMutex()), lock_(lockName(mgrv::testing::BrokenLock::Money, "MidiGenesisRealSpendLedger")) { lock_.acquire(true); }
    SpendLock(const SpendLock&) = delete;
    SpendLock& operator=(const SpendLock&) = delete;
    bool held() const { return lock_.held(); }

private:
    // MG-1079: threads of one process are serialized here too (a platform lock may be per process, not per thread).
    static std::mutex& localMutex() {
        static std::mutex m;
        return m;
    }
    std::lock_guard<std::mutex> local_;
    mg::platform::NamedProcessLock lock_;
};

// ---------------- the wire guard (innermost decorator, directly around the adapter) ----------------
// The worst case of one request: the input upper estimate (+400) at the dearer of the input and cache-write rates, plus
// the request's maximum output.
double wireWorstUsd(const Price& price, const ai::StructuredRequest& req) {
    const double inRate = std::max(price.in, price.cacheWrite);
    const double inTok = static_cast<double>(ai::estimateInputTokensUpperBound(req) + 400);
    return inTok * inRate / 1e6 + static_cast<double>(req.maxTokens) * price.out / 1e6;
}
ai::ModelPrice modelPrice(const std::string& name, const Price& price) {
    ai::ModelPrice mp;
    mp.model = name;
    mp.inputPerMTok = price.in;
    mp.outputPerMTok = price.out;
    mp.cacheWritePerMTok = price.cacheWrite;
    mp.cacheReadPerMTok = price.cacheRead;
    return mp;
}
std::string usd6(double v);
// MG-5239 FR-001: what one answer costs, by the rule of the key ring (MG-4969, MG-5240). `worst` is what the guard reserved.
struct Booking {
    double usd = 0;
    bool priceUnknown = false;  // the answer named no model, or one without a known price for a prompt of this size
    bool dearer = false;        // another model answered, and it costs more than the asked one
    bool cheaper = false;       // another model answered, and none of its prices is higher
};
Booking bookedFor(const ai::StructuredRequest& req, const ai::StructuredResponse& r, double worst, const std::string& asked, bool mock) {
    if (!r.usage.reported && !r.ok && ai::failedBeforeSending(r.failure)) return {};
    ai::PreflightEstimate held;
    held.inputTokens = ai::estimateInputTokensUpperBound(req) + 400;  // as in wireWorstUsd
    held.outputTokens = req.maxTokens;
    held.cost.known = true;
    held.cost.amount = worst;
    // Every confirmed price that holds for a prompt of this size; the key ring's own table can't tell the size.
    std::int64_t prompt = r.usage.inputTokens + r.usage.cacheCreationInputTokens + r.usage.cacheReadInputTokens;
    if (!r.usage.reported) prompt = std::max(prompt, held.inputTokens);
    ai::PriceTable prices;
    for (const auto& [name, price] : claudePrices())
        if (price.maxPromptTokens == 0 || prompt <= price.maxPromptTokens) (void)prices.set(modelPrice(name, price));
    const ai::AnswerBooking b = ai::bookAnswer(held, r.usage, prices, asked, r.model, r.model.empty() && !mock && (r.ok || r.usage.reported));
    return {b.cost.amount, b.priceUnknown, b.dearer, !b.priceUnknown && !b.dearer && ai::billedModel(prices, asked, r.model) != asked};
}
// MG-5239 FR-024, FR-025 (ruling 469): after an answer of a dearer model, or of one whose price isn't known, the whole run sends nothing
// more: the next request would be reserved at too low a price.
std::atomic<bool> g_otherModel{false}, g_cheaperModel{false};
// FR-031: a cheaper model doesn't stop the run. The person reads it once.
void nameCheaperModel(const std::string& asked, const std::string& served) {
    if (g_cheaperModel.exchange(true)) return;
    std::printf("real_validation: this run asked for %s, and %s answered, which costs no more. The run goes on\n", asked.c_str(),
                ai::boundedRedacted(served, ai::kRecordIdBytes).c_str());
    std::fflush(stdout);
}
void stopForOtherModel(const std::string& asked, const std::string& served, const Booking& b, bool usable) {
    g_otherModel = true;
    const std::string who = served.empty() ? "the answer names no model" : ai::boundedRedacted(served, ai::kRecordIdBytes) + " answered";
    std::fprintf(stderr, "real.other_model: this run asked for %s, and %s%s %s USD were booked for the answer%s. The answer %s; the run was stopped\n",
                 asked.c_str(), who.c_str(), b.priceUnknown ? ": cost unknown." : ", which costs more.", usd6(b.usd).c_str(),
                 b.priceUnknown ? ", at the highest known price or as reserved" : "", usable ? "is kept" : "could not be used");
}
struct WireState {
    std::mutex m;
    std::string provider;  // claude | local
    std::string target;    // e.g. MG-494/qwen/phase1
    std::string model;
    std::optional<Price> price;  // Claude only
    QString spendFile;           // Claude only (cross-run total)
    QString wireLog;             // every request of this run
    double cap = kHardCapUsd;
    double inflight = 0;
    std::int64_t inflightMicros = 0;   // MG-1079: the same in micro-USD (limit decisions)
    std::int64_t requestTimeoutMs = 0;  // MG-1079: the request deadline (the chain's timeout), checked against the campaign end
    double chargedThisRun = 0;
    bool halted = false;
    std::string haltReason;
    int sends = 0;
    std::int64_t input = 0, output = 0, cacheWrite = 0, cacheRead = 0, reasoning = 0;
    std::int64_t wallMs = 0;
    std::vector<Json> results;
    std::function<void(int)> beforeSend;  // kill hook (send index, 1-based)
    // MG-1127 (fullsong only; unset elsewhere, so other commands are unchanged): the per-song cap on this process's
    // charged + in-flight + worst case, this process's charged micro-USD, and the 800 USD ring credit gate.
    std::optional<std::int64_t> songCapMicros;
    std::int64_t chargedMicrosThisRun = 0;
    bool creditGate = false;
    // MG-1134 FR-014 (fullsong on the Claude API only): one usage.tsv row per dispatched request.
    std::filesystem::path usageFile;
    std::string usageLane;
};
// MG-1127: the ring credit gate of the fullsong lanes (owner lane rule, deviations items 43/48: "inside the 800 USD on
// keys 2-5 under the credit gate"); fixed, never an option (raising it needs an owner amendment).
inline constexpr std::int64_t kFullsongCreditGateMicros = 800'000'000;

// ---------------- Round 6 shares and the key ring (chore C15) ----------------
struct ShareConfig {
    bool ring = false;       // --share given: the key-ring route
    bool mock = false;
    std::string share;       // research | engineering
    double shareCapUsd = 0;
    QString ledgerPath;      // MG-871 key-ring ledger
    QString balanceFile;     // r6-opening-balance.jsonl beside the ledger
    QString spendFile;       // legacy --spend-file, or the share's spend file beside the ledger
    double cap = kHardCapUsd;  // cumulative: the share's whole spend, earlier runs included (MG-1079 FR-004)
    std::optional<std::int64_t> allowanceMicros;  // MG-1079 --allowance-usd: this run's own reserved + spent
    std::string nowUtcArg;                        // --now-utc of a mock run (the deadline clock)
    bool amountsUnread = false;  // MG-5229: a real dry run. A live lane may be writing the records, so none is opened and no path to one is kept
};
ShareConfig g_share;
// MG-1079b: the budget profile of this run (--budget-profile), its share files beside the key-ring ledger.
// MG-4717: a window's request names its track by position ("track0@1-4"). The run's records, tool log and checkpoint name the
// window by the plan's key, one form for all, so an answer always leads back to its window. Set at the start of a fullsong run.
std::map<std::string, std::string> g_planKeys;  // sent task -> the plan's window key
std::string planKeyOf(const std::string& task) {
    const auto it = g_planKeys.find(task);
    return it == g_planKeys.end() ? task : it->second;
}
std::optional<ai::BudgetProfile> g_profile;
bool g_paidClient = false;  // MG-4742: true only in the program mg_real_run (runPaidClient)
std::string g_shareRefusal;  // MG-1079b: the budget.* code of the last resolveShare refusal (the wire probe reports it)
QString profileShareFileFor(const QString& ledger, const std::string& profileId, const std::string& share) {
    return QDir(QFileInfo(ledger).absolutePath()).filePath(QString::fromStdString("budget-" + profileId + "-share-" + share + ".jsonl"));
}
// MG-1079: this run's own reserved and spent Claude amounts over every wire of the run (micro-USD).
struct RunSpend {
    std::mutex m;
    std::int64_t reservedMicros = 0, spentMicros = 0;
};
RunSpend g_runSpend;
std::optional<std::int64_t> g_testCampaignEnd;  // mgrv::testing::setCampaignEnd (tests only)
std::string usd6(double v);
std::optional<std::int64_t> campaignEndMillis();
std::optional<std::int64_t> deadlineNowMillis();
std::shared_ptr<ai::KeyRingSession> g_ring;
std::weak_ptr<WireState> g_ringWire;  // the Claude wire whose log receives key_ring notice lines
double g_openingUsd = 0;

struct OpeningBalance {
    double amountUsd = kOpeningSeedUsd;
    std::string source = kOpeningSeedSource, date, note;
    int entries = 0;
    bool recorded = false;  // false: no file yet (the seed applies and is written on the first key-ring run)
    std::string error;
};

// Append-only entries {"amount_usd","source","date","note"}; the last one counts. Every entry needs a non-negative
// amount within the combined cap and a non-empty source, date and note; entries after the first need a source other
// than the seed text (a replacement quotes the owner). Any defect is an error and blocks key-ring runs.
OpeningBalance readOpeningBalance(const QString& path) {
    OpeningBalance b;
    QFile f(path);
    if (!f.exists()) return b;
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        b.error = "opening balance file unreadable";
        return b;
    }
    b.recorded = true;
    int lineNo = 0;
    while (!f.atEnd()) {
        const QByteArray line = f.readLine().trimmed();
        ++lineNo;
        if (line.isEmpty()) continue;
        auto j = Json::parse(line.toStdString());
        const Json o = j.ok() ? j.value() : Json();
        const bool shape = o.isObject() && o["amount_usd"].isNumber() && o["source"].isString() && o["date"].isString() && o["note"].isString();
        const double amount = shape ? o["amount_usd"].asDouble() : -1;
        if (!shape || amount < 0 || amount * 1e6 > static_cast<double>(ai::kCombinedCapMicros) || o["source"].asString().empty() ||
            o["date"].asString().empty() || o["note"].asString().empty() || (b.entries > 0 && o["source"].asString() == kOpeningSeedSource)) {
            b.error = "opening balance entry on line " + std::to_string(lineNo) + " is malformed";
            return b;
        }
        b.amountUsd = amount;
        b.source = o["source"].asString();
        b.date = o["date"].asString();
        b.note = o["note"].asString();
        ++b.entries;
    }
    if (b.entries == 0) b.error = "opening balance file has no entry";
    return b;
}

bool seedOpeningBalance(const QString& path) {
    Json e = Json::object();
    e["amount_usd"] = kOpeningSeedUsd;
    e["source"] = std::string(kOpeningSeedSource);
    e["date"] = nowUtc().substr(0, 10);
    e["note"] = std::string("the full Round 5 cap counted as spent until the owner records a measured figure (append a new entry, never edit this one)");
    QDir().mkpath(QFileInfo(path).absolutePath());
    return recordLine(path, e);
}

// MG-5239 FR-026, FR-027: a line about the part of an answer's cost above its reservation, with the id of the request. key_booked: it is on
// its key now. key_missing repeats what the line about the answer says (key_missing_usd), for the version that looks for this line only.
Json keyAmountLine(const char* event, const char* field, const std::string& id, const std::string& label, std::int64_t micros) {
    Json j = Json::object();
    j["event"] = event;
    j["id"] = id;
    j["key"] = label;
    j[field] = static_cast<double>(micros) / 1e6;
    j["utc"] = nowUtc();
    return j;
}
// Whether a damaged line can have been a key_missing line: not when it still begins as another line of this file does (keys are sorted).
bool canNameMissingAmount(const QByteArray& line) {
    for (const char* other : {"{\"attempt", "{\"booked_", "{\"budget_", "{\"cache_", "{\"charged_", "{\"event\":\"d", "{\"event\":\"r", "{\"event\":\"key_b"})
        if (line.startsWith(other)) return false;
    return true;
}
// The answer that this thread booked last: its id, and whether the line about it, with the missing part, is on disk.
struct AnswerLine {
    std::string id;
    bool kept = false;
};
thread_local AnswerLine t_answerLine;
// The spend files of the other shares beside the key ring's file, those of every budget profile included.
QStringList otherShareFiles() {
    const QString own = QFileInfo(g_share.spendFile).fileName();
    QStringList files;
    const QDir dir = QFileInfo(g_share.ledgerPath).absoluteDir();
    for (const QString& name : dir.entryList({"r6-share-*.jsonl", "budget-*-share-*.jsonl"}, QDir::Files | QDir::Dirs | QDir::Hidden | QDir::System, QDir::Name))
        if (name != own) files << dir.filePath(name);
    return files;
}
int spendRecordsGate(const QString& spend);
// Before a run that may use Claude reads a key: every other share's file can be counted (FR-028) and agrees with its journal, and what
// earlier answers cost above their reservation is on their keys (FR-027). First the key's amount, then the line: a stop in between books it twice, never too little.
int sharesGate() {
    if (!g_share.ring) return 0;
    const QStringList others = otherShareFiles();
    for (const QString& path : others)
        if (const std::string fault = otherShareFault(path); !fault.empty()) {
            std::fprintf(stderr, "budget.share_unreadable: %s. Nothing was sent\n", fault.c_str());
            return 3;
        }
    for (const QString& path : others)  // the line about an answer can be missing there without a trace: only the journal shows it
        if (const int code = spendRecordsGate(path); code != 0) return code;
    for (const QString& path : QStringList{g_share.spendFile} + others) {
        struct Request {
            std::string key;
            std::int64_t reserved = 0, missing = 0, booked = 0;
        };
        std::map<std::string, Request> requests;
        int number = 0, damaged = 0;  // `damaged`: the first line that can have named an amount that stands nowhere else
        bool standsBefore = false;    // the line before is about an answer and holds its missing amount
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly)) continue;  // the run's own file: its comparison with the journal follows
        while (!f.atEnd()) {
            const QByteArray raw = f.readLine().trimmed();
            ++number;
            if (raw.isEmpty()) continue;
            const auto j = Json::parse(raw.toStdString());
            if (!j.ok() || !j.value().isObject()) {
                if (damaged == 0 && !standsBefore && canNameMissingAmount(raw)) damaged = number;
                standsBefore = false;
                continue;
            }
            const Json& line = j.value();
            const std::string event = line["event"].asString(), id = line["id"].asString();
            standsBefore = event == "result" && !line["key_missing_usd"].isNull();
            if (event == "dispatch" && line["key"].isString()) {
                requests[id].key = line["key"].asString();
                requests[id].reserved = usdMicros(line["key_worst_usd"].asDouble());
            } else if (event == "result" && requests.contains(id)) {
                // A person's correction can't know what the key lacks: everything above the reservation on it.
                requests[id].missing = line["reconciled"].asBool() ? usdMicros(line["charged_usd"].asDouble()) - requests[id].reserved
                                                                   : usdMicros(line["key_missing_usd"].asDouble());
            } else if (event == "key_missing") {  // version dcd82139a6 has the amount only here, with an id of its own
                requests[id].key = line["key"].asString();
                requests[id].missing = std::max(requests[id].missing, usdMicros(line["missing_usd"].asDouble()));
            } else if (event == "key_booked") {  // that version names no amount: the whole of it
                requests[id].booked = line["booked_usd"].isNull() ? requests[id].missing : requests[id].booked + usdMicros(line["booked_usd"].asDouble());
            }
        }
        f.close();
        if (damaged != 0) {  // the run's own file: another share's never gets this far
            std::fprintf(stderr,
                         "real.key_amount_missing: the spend file \"%s\" holds a damaged line (line %d) that may name an amount not yet counted on a key. "
                         "How to repair it: cli-backend-runbook.md, \"A damaged line about a missing amount\". No key was read and nothing was sent\n",
                         QFileInfo(path).fileName().toUtf8().constData(), damaged);
            return 3;
        }
        for (const auto& [id, request] : requests) {
            const std::string& label = request.key;
            const std::int64_t micros = request.missing - request.booked;
            if (micros <= 0) continue;
            const Status s = [&, &key = label, &extra = micros]() -> Status {
                auto held = ai::holdKeyRing(g_share.ledgerPath.toStdString());
                if (!held.ok()) return held.error();
                ai::RingKey* k = held.value().ledger.find(key);
                if (!k) return Status::fail("keyring.unknown_label", "the key list holds no key with this name");
                k->spentMicros += extra;
                return ai::saveKeyRingLedger(g_share.ledgerPath.toStdString(), held.value().ledger);
            }();
            if (!s.ok()) {
                std::fprintf(stderr, "real.key_amount_missing: %s that an earlier answer cost are not yet counted on key \"%s\", and can't be counted now: %s. No key was read and nothing was sent\n",
                             ai::formatMicrosUsd(micros).c_str(), label.c_str(), ai::keyRingReason(s.error()).c_str());
                return 3;
            }
            std::printf("real_validation: %s that an earlier answer cost are now counted on key \"%s\"\n", ai::formatMicrosUsd(micros).c_str(), label.c_str());
            if (!recordLine(path, keyAmountLine("key_booked", "booked_usd", id, label, micros))) return 3;
        }
    }
    return 0;
}

// The key ring of this run: the ledger, the opening balance (seeded when missing) and a session whose notices go to
// stdout and to the Claude wire log as key_ring lines. Created by the first Claude chain of a key-ring run.
bool ensureRing(std::string& error) {
    if (g_ring) return true;
    // MG-1079b: with a budget profile the opening balance comes from the profile; the RC1 balance file is not touched.
    OpeningBalance b = g_profile ? OpeningBalance{} : readOpeningBalance(g_share.balanceFile);
    if (g_profile) {
        b.recorded = true;
        b.amountUsd = static_cast<double>(g_profile->openingBalanceMicros) / 1e6;
    }
    if (b.error.empty() && !b.recorded) {
        if (!seedOpeningBalance(g_share.balanceFile)) {
            error = "could not record the opening balance";
            return false;
        }
        b = readOpeningBalance(g_share.balanceFile);
    }
    if (!b.error.empty()) {
        error = b.error;
        return false;
    }
    g_openingUsd = b.amountUsd;
    auto l = ai::loadKeyRingLedger(g_share.ledgerPath.toStdString());
    if (!l.ok()) {
        error = "key ring: " + l.error().code;
        return false;
    }
    const std::string path = g_share.ledgerPath.toStdString();
    g_ring = std::make_shared<ai::KeyRingSession>(
        l.value(),
        [path](const ai::KeyRingLedger& x) {
            auto s = ai::saveKeyRingLedger(path, x);
            if (!s.ok()) noteRecordFailure(QString::fromStdString(path), "the key ring could not be written (" + s.error().code + ")");
            return s;
        },
        ai::KeyRingSession::JournalSink{},
        [path](const ai::KeyRingNotice& n) {
            std::printf("real_validation: key ring %s: %s\n", n.kind.c_str(), n.text.c_str());
            std::fflush(stdout);
            if (n.kind == "ledger_unsaved") noteRecordFailure(QString::fromStdString(path), n.text);  // no further request, exit 3
            if (auto w = g_ringWire.lock()) {
                Json j = Json::object();
                j["event"] = "key_ring";
                j["kind"] = n.kind;
                j["text"] = n.text;
                j["utc"] = nowUtc();
                recordLine(w->wireLog, j);
            }
        });
    // MG-5239, MG-4756: a person may change the key list during the run; every reservation and cost is booked on the file as it is then.
    g_ring->followFile(path);
    g_ring->setExtraRecord([](const std::string& label, std::int64_t extraMicros, bool booked) {  // FR-026
        const bool ok = booked ? recordLine(g_share.spendFile, keyAmountLine("key_booked", "booked_usd", t_answerLine.id, label, extraMicros)) : t_answerLine.kept;
        if (ok && !booked) (void)recordLine(g_share.spendFile, keyAmountLine("key_missing", "missing_usd", t_answerLine.id, label, extraMicros));
        return ok ? okStatus() : Status::fail("real.record_write", "the amount could not be written");
    });
    if (g_profile) g_ring->setHardStop(g_profile->endUtc, g_profile->endUtc + " (budget profile " + g_profile->profileId + ")");
    return true;
}

// MG-1078 provider pin: true when a request must be refused as auth.provider_swap.
bool pinRefuses(const std::string& runProvider, const std::string& runModel, ai::ProviderKind kind, const std::string& reqModel) {
    const bool kindOk = (runProvider == "claude" || runProvider == "claude-cli") ? (kind == ai::ProviderKind::Claude || kind == ai::ProviderKind::Mock) : kind != ai::ProviderKind::Claude;
    return !kindOk || (!reqModel.empty() && !runModel.empty() && reqModel != runModel);
}

// MG-1079 amendment 003: the durable budget journal beside the spend file (`<spend file>.journal`, one pot "share").
// The spend-file checks of the wire guard stay in force (FR-013b); the journal adds the cross-process check under its
// own lock and the reservation flushed to disk before the send. The journal's header caps are open (the cumulative
// --cap is passed per request); its opening line holds the spend file's total when the journal is created.
struct JournalTicket {
    std::string id;
    std::string code, why;  // set when the journal refused or failed
};
// One opened journal per path for the process (SC-007: no open and replay per request); dropped when the file is gone.
std::mutex g_journalMutex;
std::map<std::wstring, ai::BudgetJournal> g_journals;
ai::BudgetJournal* cachedJournal(const std::filesystem::path& path) {
    std::error_code ec;
    if (!std::filesystem::exists(path, ec)) {
        g_journals.erase(path.wstring());
        return nullptr;
    }
    auto it = g_journals.find(path.wstring());
    return it == g_journals.end() ? nullptr : &it->second;
}
// `request` is the id of the spend file's dispatch line.
JournalTicket journalReserve(const QString& spendFile, std::int64_t worstMicros, std::int64_t capMicros, const std::string& model, const std::string& request) {
    JournalTicket t;
    if (spendFile.isEmpty()) return t;  // no spend file, nothing to journal (behaviour unchanged)
    std::filesystem::path path(spendFile.toStdWString());
    path += ".journal";
    ai::JournalHeader h;
    h.globalCapMicros = std::numeric_limits<std::int64_t>::max() / 4;
    h.pots["share"] = std::numeric_limits<std::int64_t>::max() / 4;
    std::lock_guard<std::mutex> lk(g_journalMutex);
    ai::BudgetJournal* journal = cachedJournal(path);
    if (!journal) {
        // The spend file is read for the opening line only when the journal is created (SC-007: no re-read per request).
        std::error_code ec;
        auto j = std::filesystem::exists(path, ec) ? ai::BudgetJournal::open(path)
                                                   : ai::BudgetJournal::openOrCreate(path, h, {{"share", spendTotalMicros(spendFile)}});
        if (!j) {
            t.code = j.error().code;
            t.why = j.error().message + "; nothing was sent";
            return t;
        }
        journal = &g_journals.insert_or_assign(path.wstring(), std::move(j).take()).first->second;
    }
    ai::PriceStamp stamp;
    stamp.tableDate = "2026-12-01";
    stamp.tableSha256 = sha256Hex(std::string(kPriceSource) + " " + model);
    auto r = journal->reserveAndDispatch("share", worstMicros, stamp, capMicros, request);
    if (!r) {
        t.code = r.error().code == "journal.over_pot" ? "budget.over_share" : r.error().code == "journal.over_global" ? "budget.over_combined" : r.error().code;
        t.why = r.error().message + "; nothing was sent";
        return t;
    }
    t.id = r.value();
    return t;
}
void journalSettle(const QString& spendFile, const std::string& id, const ai::StructuredResponse& r, std::int64_t chargedMicros, std::int64_t worstMicros) {
    if (spendFile.isEmpty() || id.empty()) return;
    std::filesystem::path path(spendFile.toStdWString());
    path += ".journal";
    std::lock_guard<std::mutex> lk(g_journalMutex);
    ai::BudgetJournal* journal = cachedJournal(path);
    std::optional<ai::BudgetJournal> opened;
    if (!journal) {
        auto j = ai::BudgetJournal::open(path);
        if (!j) {  // the run's records stay; the open request stays held at its worst case (the safe direction)
            noteRecordFailure(QString::fromStdWString(path.wstring()), "the settlement could not be written (" + j.error().code + ")");
            return;
        }
        opened.emplace(std::move(j).take());
        journal = &*opened;
    }
    ai::SettleOutcome o;
    // Refused before any answer (FR-026), and by the closed list free (MG-5239).
    const bool free = !r.ok && r.failure.httpStatus >= 400 && ai::keyRingCostWithoutUsage(r.failure) == ai::KeyRingCost::Release;
    if (r.usage.reported) o = ai::SettleOutcome::Charged;         // a reported use is charged, whatever the failure
    else if (!r.ok && ai::failedBeforeSending(r.failure)) o = ai::SettleOutcome::NotSent;
    else if (free && r.failure.kind == ai::FailureKind::RateLimited) o = ai::SettleOutcome::RateLimited;  // never a spend refusal
    else if (free && r.failure.kind == ai::FailureKind::SpendLimit) o = ai::SettleOutcome::SpendRefused;
    else if (chargedMicros > worstMicros) o = ai::SettleOutcome::Charged;  // one count that could be read is above its part
    else o = ai::SettleOutcome::Uncertain;  // sent without a known cost: held at its worst case
    if (const auto s = journal->settle(id, o, o == ai::SettleOutcome::Charged ? chargedMicros : 0); !s.ok())  // MG-1134 FR-020
        noteRecordFailure(QString::fromStdWString(path.wstring()), "the settlement could not be written (" + s.error().code + ")");
}

// MG-1134 FR-014: rows of usage.tsv, with the header in a new file. A failed write is noted.
bool appendUsageRows(const std::filesystem::path& file, const std::string& rows) {
    const QString path = QString::fromStdWString(file.wstring());
    const QFileInfo info(path);
    const bool fresh = !info.exists() || info.size() == 0;
    const Status s = appendRecord(path, (fresh ? std::string(orch::kUsageHeader) + "\n" : std::string()) + rows, std::string());
    if (s.ok()) return true;
    noteRecordFailure(path, "a row could not be written (" + s.error().code + ")");
    if (fresh) QFile::remove(path);  // never a cut-off header: the next run writes the rows from the request log
    return false;
}

// MG-1134 FR-021: the spend file and its budget journal hold the same requests; at the start of a paid run they are
// compared request by request (micro-USD). The journal names a request as the spend file does; lines from before that are
// compared as one sum, "unlinked". A missing spend file counts as 0, so the caps never start again from 0. The journal is
// read from a copy: reading one with a cut-off line writes a note beside it, and this check changes nothing.
constexpr const char* kUnlinked = "unlinked";
struct SpendDifference {
    std::string request;
    std::int64_t spendFile = 0, journal = 0;
    bool dispatched = false;  // the spend file has a dispatch line for it
    bool answered = false;    // and a result line
};
struct SpendComparison {
    std::int64_t spendFile = 0, journal = 0;
    std::string error;
    std::vector<SpendDifference> differences;
    bool agree() const { return error.empty() && differences.empty(); }
};
// The caller holds the spend lock.
SpendComparison compareSpendRecords(const QString& spendFile) {
    struct Booked {
        std::int64_t micros = 0;  // the worst case until a result line
        bool answered = false, refused = false;
    };
    SpendComparison c;
    std::map<std::string, Booked> booked;
    QFile f(spendFile);
    if (f.open(QIODevice::ReadOnly)) {
        while (!f.atEnd()) {
            const auto j = Json::parse(f.readLine().trimmed().toStdString());
            if (!j.ok() || !j.value().isObject()) continue;
            const Json& line = j.value();
            const std::string id = line["id"].asString();
            if (line["event"].asString() == "dispatch") {
                booked[id] = Booked{worstMicrosOf(line["worst_usd"].asDouble()), false, false};
            } else if (const auto it = booked.find(id); line["event"].asString() == "result" && it != booked.end()) {
                const std::string kind = line["failure_kind"].asString();
                it->second = Booked{usdMicros(line["charged_usd"].asDouble()), true,
                                    kind == ai::failureKindName(ai::FailureKind::RateLimited) || kind == ai::failureKindName(ai::FailureKind::SpendLimit)};
            }
        }
    } else if (f.exists()) {
        c.error = "the spend file could not be read";
        return c;
    }
    QTemporaryDir copy;
    const QString file = copy.filePath("copy.journal");
    if (!copy.isValid() || !QFile::copy(spendFile + ".journal", file)) {
        c.error = "the budget journal could not be read";
        return c;
    }
    auto journal = ai::BudgetJournal::open(std::filesystem::path(file.toStdWString()));
    const auto totals = journal.ok() ? journal.value().readOut() : Result<ai::JournalReadOut>(journal.error());
    if (!totals.ok()) {
        c.error = "the budget journal could not be read (" + totals.error().code + ")";
        return c;
    }
    c.journal = totals.value().global.settled + totals.value().global.held + totals.value().global.reserved;
    SpendDifference rest{kUnlinked, 0, c.journal, true, true};
    for (const auto& [request, entry] : totals.value().requests) {
        rest.journal -= entry.micros;
        SpendDifference d{request, 0, entry.micros};
        if (const auto it = booked.find(request); it != booked.end()) {
            d.spendFile = it->second.micros;
            d.dispatched = true;
            d.answered = it->second.answered;
            booked.erase(it);
        }
        c.spendFile += d.spendFile;
        // The spend file books a request refused for its rate or its credit at its worst case, the journal at 0.
        const bool refusal = entry.refused && d.journal == 0;
        if (!refusal && std::abs(d.spendFile - d.journal) > 1) c.differences.push_back(d);
    }
    std::int64_t answered = 0, refused = 0;
    for (const auto& [id, b] : booked) {
        rest.spendFile += b.micros;
        answered += b.answered ? 1 : 0;  // one micro-USD of rounding each
        refused += b.refused ? b.micros : 0;
    }
    c.spendFile += rest.spendFile;
    if (rest.journal > rest.spendFile + answered || rest.journal < rest.spendFile - refused - answered) c.differences.push_back(rest);
    return c;
}
std::string microsText(std::int64_t micros) { return usd6(static_cast<double>(micros) / 1e6) + " USD"; }
int refuseWithoutSpendLock(const char* outcome) {
    std::fprintf(stderr, "real.spend_lock: %s; %s\n", kNoSpendLock, outcome);
    return 3;
}
// 0 = they agree, or there is no journal yet (a new one starts from the spend file's sum); 3 = refused.
int spendRecordsGate(const QString& spend) {
    if (spend.isEmpty() || !QFileInfo::exists(spend + ".journal")) return 0;
    const auto look = [&]() -> std::optional<SpendComparison> {
        const SpendLock lock;
        if (!lock.held()) return std::nullopt;
        return compareSpendRecords(spend);
    };
    std::optional<SpendComparison> seen = look();
    if (seen && !seen->agree()) {  // another process may be between its two lines of one answer: look once more
        std::this_thread::sleep_for(std::chrono::seconds(1));
        seen = look();
    }
    if (!seen) return refuseWithoutSpendLock("nothing was changed or sent");
    const SpendComparison& c = *seen;
    if (c.agree()) return 0;
    if (!c.error.empty()) {
        std::fprintf(stderr, "budget.records_disagree: %s; nothing was changed or sent\n", c.error.c_str());
        return 3;
    }
    std::fprintf(stderr, "budget.records_disagree: the spend file %s %s, its budget journal %s; nothing was changed or sent\n",
                 QFileInfo::exists(spend) ? "says" : "is missing and counts as", microsText(c.spendFile).c_str(), microsText(c.journal).c_str());
    constexpr std::size_t kNamed = 5;
    for (std::size_t i = 0; i < std::min(kNamed, c.differences.size()); ++i)
        std::fprintf(stderr, "  request \"%s\": spend file %s, journal %s\n", c.differences[i].request.c_str(),
                     microsText(c.differences[i].spendFile).c_str(), microsText(c.differences[i].journal).c_str());
    if (c.differences.size() > kNamed) std::fprintf(stderr, "  and %zu more\n", c.differences.size() - kNamed);
    std::fprintf(stderr, "To book the higher amount of one request in both files, by added lines only:\n"
                         "  real_validation spend-total --spend-file \"%s\" --reconcile-spend \"%s\"\n",
                 spend.toUtf8().constData(), c.differences.front().request.c_str());
    return 3;
}
// MG-1134 FR-024: books the higher amount of one named difference in both files. Lines are only added; the journal comes
// first, so that after a failed write the same command finds the same difference again.
int reconcileSpend(const QString& spendFile, const std::string& request) {
    const SpendLock lock;
    if (!lock.held()) return refuseWithoutSpendLock("nothing was changed or sent");
    if (!QFileInfo::exists(spendFile + ".journal")) {
        std::fprintf(stderr, "budget.reconcile_no_match: %s; nothing was changed\n",
                     QFileInfo::exists(spendFile) ? "there is no budget journal beside the spend file; the next paid run starts a new one from the spend file's sum"
                                                  : "neither the spend file nor its budget journal exists; check the path");
        return 3;
    }
    const SpendComparison c = compareSpendRecords(spendFile);
    const auto d = std::find_if(c.differences.begin(), c.differences.end(), [&](const SpendDifference& x) { return x.request == request; });
    if (d == c.differences.end()) {
        std::fprintf(stderr, "budget.reconcile_no_match: %s; nothing was changed\n",
                     c.error.empty() ? ("the two files do not differ for \"" + request + "\"").c_str() : c.error.c_str());
        return 3;
    }
    const bool unlinked = request == kUnlinked;
    const std::int64_t higher = std::max(d->spendFile, d->journal);
    if (d->journal < higher) {
        const QString path = spendFile + ".journal";
        auto journal = ai::BudgetJournal::open(std::filesystem::path(path.toStdWString()));
        const Status s = journal.ok() ? journal.value().bookMore("share", higher - d->journal, unlinked ? std::string() : request) : Status(journal.error());
        if (!s.ok()) {
            noteRecordFailure(path, "the correction could not be written (" + s.error().code + ")");
            return 3;
        }
    }
    // An unnamed difference gets a line of its own with the missing part. A request without a line about its answer gets one also when the
    // spend file holds enough (MG-5239 FR-027): from this line the next run knows what its key lacks.
    if (d->spendFile < higher || !d->answered) {
        const std::string now = nowUtc(), id = unlinked ? "correction@" + now : request;
        const double usd = static_cast<double>(unlinked ? higher - d->spendFile : higher) / 1e6;
        Json line = Json::object();
        line["id"] = id;
        line["reconciled"] = true;
        line["utc"] = now;
        if (unlinked || !d->dispatched) {
            Json dispatch = line;
            dispatch["event"] = "dispatch";
            dispatch["worst_usd"] = usd;
            if (!recordLine(spendFile, dispatch)) return 3;
        }
        line["event"] = "result";
        line["charged_usd"] = usd;
        if (!recordLine(spendFile, line)) return 3;
    }
    std::printf("request \"%s\": %s in both files (before: spend file %s, journal %s); nothing was sent\n", request.c_str(), microsText(higher).c_str(),
                microsText(d->spendFile).c_str(), microsText(d->journal).c_str());
    return 0;
}

// SC-007 (MG-1079 amendment 004): the reservation check, the in-memory decision over the cached spend total of the share.
// It writes nothing; the durable journal reservation and the record lines that follow it are not part of it.
struct ReservationCheck {
    std::int64_t committedMicros = 0;
    std::string code, why;  // empty code: the request fits
};
ReservationCheck reservationCheck(const QString& spendFile, double cap, std::int64_t inflightMicros, std::int64_t worstMicros) {
    ReservationCheck c;
    c.committedMicros = spendTotalMicros(spendFile);
    const std::int64_t capMicros = usdMicros(cap);
    const double committed = static_cast<double>(c.committedMicros) / 1e6;
    if (c.committedMicros > capMicros) {
        c.code = "budget.cap_below_spent";
        c.why = "cumulative cap " + usd6(cap) + " USD is below the share's spend " + usd6(committed) + " USD; nothing was sent";
    } else if (c.committedMicros + inflightMicros + worstMicros > capMicros) {
        c.code = "budget.over_share";
        c.why = "the worst case would exceed the cumulative cap " + usd6(cap) + " USD; nothing was sent";
    }
    return c;
}

// MG-2775: the stable name of the request being sent (its checkpoint key) and the run's attempt, on every wire-log
// line about it, so the lines of one request join across the processes of a resumed run. Neither field is written
// without a checkpoint (there is no stable key to name).
extern int g_attempt;
thread_local std::string t_requestKey;
void stampRequest(Json& line, const std::string& key) {
    if (key.empty()) return;
    line["request_key"] = key;
    line["attempt"] = g_attempt;
}

class WireGuard : public ai::ModelProvider {
public:
    WireGuard(ai::ModelProvider& inner, std::shared_ptr<WireState> s) : inner_(inner), s_(std::move(s)) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ai::ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    void cancel() override { inner_.cancel(); }
    ai::StructuredResponse send(const ai::StructuredRequest& original) override {
        ++g_spy.wireSends;
        const ai::StructuredRequest req = minimisedRequest(original);  // MG-1080 T007
        double worst = 0;
        std::int64_t worstMicros = 0;
        int index = 0;
        std::string id;
        std::string journalId;  // MG-1079 amendment 003
        bool recorded = true;   // MG-1134 FR-019: the dispatch lines are on disk
        {
            std::lock_guard<std::mutex> lk(s_->m);
            std::optional<SpendLock> spendLock;
            if (s_->provider == "claude") spendLock.emplace();
            if (g_otherModel) {  // MG-5239 FR-024
                s_->halted = true;
                s_->haltReason = "real.other_model";
                return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::LimitExceeded, "real.other_model",
                                                                 "another model answered an earlier request of this run; this request was not sent"));
            }
            if (s_->halted)
                return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::LimitExceeded, "real.halted",
                                                                 "an earlier failure stopped this run; nothing was sent"));
            if (recordFailed()) {  // MG-1134 FR-020
                s_->halted = true;
                s_->haltReason = "real.record_write";
                return ai::failedResponse(*this, recordRefusal());
            }
            if (spendLock && !spendLock->held()) {  // MG-5239 FR-022: the money limits can't be checked safely
                s_->halted = true;
                s_->haltReason = "real.spend_lock";
                g_spendLockLost = true;
                return ai::failedResponse(*this, shownRefusal("real.spend_lock", std::string(kNoSpendLock) + "; this request was not sent"));
            }
            // MG-1078 provider pin: a request for another model, or reaching another provider kind, than the run's
            // command line (and authorization record) is refused before the transport; never a silent switch.
            if (pinRefuses(s_->provider, s_->model, inner_.capabilities().kind, req.model)) {
                ++g_spy.pinRefusals;
                return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::InvalidRequest, "auth.provider_swap",
                                                                 "the request names another provider or model than the run; nothing was sent"));
            }
            index = s_->sends + 1;
            id = s_->target + "#" + std::to_string(index) + "@" + nowUtc();
            if (s_->provider == "claude") {
                if (!s_->price)
                    return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::LimitExceeded, "real.price_unknown",
                                                                     "no confirmed official price for this model; nothing was sent"));
                if (const std::int64_t limit = s_->price->maxPromptTokens, prompt = ai::estimateInputTokensUpperBound(req); limit > 0 && prompt > limit) {
                    s_->halted = true;  // MG-1134 FR-028: the price above this size is not known
                    s_->haltReason = "real.prompt_over_price_limit";
                    return ai::failedResponse(*this, shownRefusal("real.prompt_over_price_limit",
                                                                  "the prompt may hold up to " + std::to_string(prompt) + " tokens (upper estimate); the price of " +
                                                                      s_->model + " holds up to " + std::to_string(limit) +
                                                                      "; nothing was sent; shorten the prompt or choose another model"));
                }
                worst = wireWorstUsd(*s_->price, req);
                worstMicros = worstMicrosOf(worst);
                // MG-1079 deadlines: the request's own deadline must end before the campaign end (fail closed when
                // the clock cannot be read); at or after the end every dispatch stops.
                if (const auto end = campaignEndMillis()) {
                    const auto now = deadlineNowMillis();
                    const Status dl = now ? ai::checkDeadline(*now, s_->requestTimeoutMs, *end)
                                          : Status::fail("budget.clock_unavailable", "the clock cannot be read; nothing was sent");
                    if (!dl.ok()) {
                        s_->halted = true;
                        s_->haltReason = dl.error().code;
                        return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::LimitExceeded, dl.error().code, dl.error().message));
                    }
                }
                const ReservationCheck check = reservationCheck(s_->spendFile, s_->cap, s_->inflightMicros, worstMicros);
                const double committed = static_cast<double>(check.committedMicros) / 1e6;
                const std::string& capCode = check.code;
                const std::string& capWhy = check.why;
                if (!capCode.empty()) {
                    s_->halted = true;
                    s_->haltReason = "cap";
                    Json r = Json::object();
                    r["event"] = "refused";
                    r["target"] = s_->target;
                    r["worst_usd"] = worst;
                    r["committed_usd"] = committed;
                    r["inflight_usd"] = s_->inflight;
                    r["cap_usd"] = s_->cap;
                    r["utc"] = nowUtc();
                    recordLine(s_->wireLog, r);
                    return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::LimitExceeded, capCode, capWhy));
                }
                // MG-1127 FR-004: the per-song cap on this process's charged + in-flight + this request's worst case.
                if (s_->songCapMicros && s_->chargedMicrosThisRun + s_->inflightMicros + worstMicros > *s_->songCapMicros) {
                    s_->halted = true;
                    s_->haltReason = "song_cap";
                    Json r = Json::object();
                    r["event"] = "refused";
                    r["code"] = "real.song_cap";
                    r["target"] = s_->target;
                    r["worst_usd"] = worst;
                    r["committed_usd"] = static_cast<double>(s_->chargedMicrosThisRun) / 1e6;
                    r["inflight_usd"] = s_->inflight;
                    r["cap_usd"] = static_cast<double>(*s_->songCapMicros) / 1e6;
                    r["utc"] = nowUtc();
                    recordLine(s_->wireLog, r);
                    return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::LimitExceeded, "real.song_cap",
                                                                     "the worst case would exceed this song's cap of " +
                                                                         usd6(static_cast<double>(*s_->songCapMicros) / 1e6) + " USD; nothing was sent"));
                }
                // MG-1079b: with a budget profile, this profile's own spend (all its share files, spent plus open
                // reservations at their worst case) plus this request's worst case stays within its combined cap.
                if (g_share.ring && g_profile) {
                    std::int64_t profileMicros = s_->inflightMicros + worstMicros;
                    std::string fault;  // MG-5239 FR-028: another share's file that can't be read isn't 0
                    for (const auto& [name, sh] : g_profile->shares) {
                        const QString file = profileShareFileFor(g_share.ledgerPath, g_profile->profileId, name);
                        profileMicros += spendTotalMicros(file);
                        if (fault.empty() && file != s_->spendFile) fault = otherShareFault(file);
                    }
                    if (!fault.empty()) {
                        s_->halted = true;
                        s_->haltReason = "budget.share_unreadable";
                        return ai::failedResponse(*this, shownRefusal("budget.share_unreadable", fault + ". This request was not sent"));
                    }
                    if (profileMicros > g_profile->combinedCapMicros) {
                        s_->halted = true;
                        s_->haltReason = "combined_cap";
                        Json r = Json::object();
                        r["event"] = "refused";
                        r["target"] = s_->target;
                        r["worst_usd"] = worst;
                        r["committed_usd"] = static_cast<double>(profileMicros - worstMicros) / 1e6;
                        r["inflight_usd"] = s_->inflight;
                        r["cap_usd"] = static_cast<double>(g_profile->combinedCapMicros) / 1e6;
                        r["utc"] = nowUtc();
                        recordLine(s_->wireLog, r);
                        return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::LimitExceeded, "budget.over_combined",
                                                                         "the worst case would exceed the budget profile's combined cap; nothing was sent"));
                    }
                }
                // Key-ring route: the ring's spent and reserved amounts (this request's worst case was reserved by the
                // key_ring layer just outside) must stay within the combined cap. The opening balance is outside it
                // (owner 2026-12-07, chore C32).
                if (g_share.ring && g_ring) {
                    const ai::KeyRingLedger l = g_ring->snapshot();
                    const std::int64_t combinedMicros = l.combinedSpentMicros() + l.combinedReservedMicros();
                    if (combinedMicros > ai::kCombinedCapMicros) {
                        const double combined = static_cast<double>(combinedMicros) / 1e6;
                        const double combinedCap = static_cast<double>(ai::kCombinedCapMicros) / 1e6;
                        s_->halted = true;
                        s_->haltReason = "combined_cap";
                        Json r = Json::object();
                        r["event"] = "refused";
                        r["target"] = s_->target;
                        r["worst_usd"] = worst;
                        r["committed_usd"] = combined;
                        r["inflight_usd"] = s_->inflight;
                        r["cap_usd"] = combinedCap;
                        r["utc"] = nowUtc();
                        recordLine(s_->wireLog, r);
                        return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::LimitExceeded, "budget.over_combined",
                                                                         "the worst case would exceed the combined key-ring cap; nothing was sent"));
                    }
                    // MG-1127 FR-005: the 800 USD credit gate of the fullsong lanes (this request's reservation included).
                    if (s_->creditGate && combinedMicros > kFullsongCreditGateMicros) {
                        s_->halted = true;
                        s_->haltReason = "credit_gate";
                        Json r = Json::object();
                        r["event"] = "refused";
                        r["code"] = "budget.credit_gate";
                        r["target"] = s_->target;
                        r["worst_usd"] = worst;
                        r["committed_usd"] = static_cast<double>(combinedMicros - worstMicros) / 1e6;
                        r["inflight_usd"] = s_->inflight;
                        r["cap_usd"] = static_cast<double>(kFullsongCreditGateMicros) / 1e6;
                        r["utc"] = nowUtc();
                        recordLine(s_->wireLog, r);
                        return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::LimitExceeded, "budget.credit_gate",
                                                                         "the worst case would bring the key ring above the 800 USD credit gate; nothing was sent"));
                    }
                }
                // MG-1079 run allowance (--allowance-usd): this run's own reserved + spent amount, every wire of the run.
                {
                    std::lock_guard<std::mutex> rl(g_runSpend.m);
                    if (g_share.allowanceMicros && g_runSpend.reservedMicros + g_runSpend.spentMicros + worstMicros > *g_share.allowanceMicros) {
                        s_->halted = true;
                        s_->haltReason = "allowance";
                        return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::LimitExceeded, "budget.over_allowance",
                                                                         "the worst case would exceed this run's allowance of " +
                                                                             usd6(static_cast<double>(*g_share.allowanceMicros) / 1e6) + " USD; nothing was sent"));
                    }
                    g_runSpend.reservedMicros += worstMicros;
                }
                s_->inflightMicros += worstMicros;
                s_->inflight += worst;
                // MG-1079 amendment 003: the durable journal reservation, flushed before the send; a refusal or a
                // journal failure halts the run and nothing is sent.
                const JournalTicket jt = journalReserve(s_->spendFile, worstMicros, usdMicros(s_->cap), s_->model, id);
                if (!jt.code.empty()) {
                    {
                        std::lock_guard<std::mutex> rl(g_runSpend.m);
                        g_runSpend.reservedMicros -= worstMicros;
                    }
                    s_->inflightMicros -= worstMicros;
                    s_->inflight -= worst;
                    s_->halted = true;
                    s_->haltReason = jt.code;
                    return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::LimitExceeded, jt.code, jt.why));
                }
                journalId = jt.id;
            }
            s_->sends = index;
            Json d = Json::object();
            d["event"] = "dispatch";
            d["id"] = id;
            d["target"] = s_->target;
            d["provider"] = s_->provider;
            d["model"] = s_->model;
            d["max_tokens"] = req.maxTokens;
            if (!req.role.empty()) d["role"] = req.role;  // MG-1128/MG-1141: a local label (never sent or hashed)
            d["input_upper_estimate"] = ai::estimateInputTokensUpperBound(req);
            d["tools_offered"] = static_cast<std::int64_t>(req.tools.size());
            d["turns"] = static_cast<std::int64_t>(req.turns.size());
            d["system_chars"] = static_cast<std::int64_t>(req.system.size());
            d["worst_usd"] = worst;
            d["utc"] = nowUtc();
            if (g_profile) d["budget_profile_sha256"] = g_profile->sha256;  // MG-1079b FR-007 (optional dispatch field)
            if (const auto onKey = ai::keyRingRequestUnderWay()) {  // MG-5239 FR-026
                d["key"] = onKey->label;
                d["key_worst_usd"] = static_cast<double>(onKey->reservedMicros) / 1e6;
            }
            t_answerLine = {id, false};
            stampRequest(d, t_requestKey);
            recorded = recordLine(s_->wireLog, d) && (s_->provider != "claude" || recordLine(s_->spendFile, d));
        }
        if (recorded && s_->beforeSend) s_->beforeSend(index);
        const auto t0 = std::chrono::steady_clock::now();
        // Not recorded: nothing is sent. The refusal is settled below like any other one, so the reservations are released.
        ai::StructuredResponse r = recorded ? inner_.send(req) : ai::failedResponse(*this, recordRefusal());
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
        std::lock_guard<std::mutex> lk(s_->m);
        Booking booking;
        if (s_->provider == "claude") {
            s_->inflight -= worst;
            s_->inflightMicros -= worstMicros;
            booking = bookedFor(req, r, worst, s_->model, inner_.isMock());
            const double charged = booking.usd;
            s_->chargedThisRun += charged;
            s_->chargedMicrosThisRun += worstMicrosOf(charged);
            journalSettle(s_->spendFile, journalId, r, worstMicrosOf(charged), worstMicros);  // MG-1079 amendment 003
            std::lock_guard<std::mutex> rl(g_runSpend.m);
            g_runSpend.reservedMicros -= worstMicros;
            g_runSpend.spentMicros += worstMicrosOf(charged);
        }
        s_->input += r.usage.inputTokens;
        s_->output += r.usage.outputTokens;
        s_->cacheWrite += r.usage.cacheCreationInputTokens;
        s_->cacheRead += r.usage.cacheReadInputTokens;
        s_->reasoning += r.usage.reasoningTokens;
        s_->wallMs += ms;
        Json o = Json::object();
        o["event"] = "result";
        o["id"] = id;
        o["target"] = s_->target;
        if (!req.role.empty()) o["role"] = req.role;  // MG-1128/MG-1141: the role behind the send (`plan` for plan calls)
        o["max_tokens"] = req.maxTokens;              // MG-1128: the granted output limit of this call
        o["ok"] = r.ok;
        o["request_id"] = ai::boundedRedacted(r.requestId, ai::kRecordIdBytes);  // MG-1080
        o["response_model"] = r.model;
        o["stop_reason"] = ai::boundedRedacted(r.stopReasonRaw, ai::kRecordIdBytes);  // MG-1080: provider text, bounded
        o["usage_reported"] = r.usage.reported;
        o["input_tokens"] = r.usage.inputTokens;
        o["output_tokens"] = r.usage.outputTokens;
        o["cache_creation_tokens"] = r.usage.cacheCreationInputTokens;
        o["cache_read_tokens"] = r.usage.cacheReadInputTokens;
        o["reasoning_tokens"] = r.usage.reasoningTokens;
        o["tool_calls"] = static_cast<std::int64_t>(r.toolCalls.size());
        if (!r.toolCalls.empty()) {
            Json names = Json::array();
            for (const auto& c : r.toolCalls) names.push(Json(c.name));
            o["tool_names"] = names;
        }
        if (!req.turns.empty())
            if (auto pj = Json::parse(req.turns.front().text); pj.ok() && pj.value().isObject() && pj.value()["task"].isString())
                o["window"] = planKeyOf(pj.value()["task"].asString());
        o["wall_ms"] = static_cast<std::int64_t>(ms);
        o["charged_usd"] = booking.usd;
        if (booking.priceUnknown) o["price_unknown"] = true;  // MG-5239: response_model names the model, or none
        // MG-5239 FR-026: in this line, so that no stop of the program can come between the answer and what its key lacks.
        if (const std::int64_t above = ai::keyRingAboveReservation(r); above > 0) o["key_missing_usd"] = static_cast<double>(above) / 1e6;
        if (!r.ok) {
            o["failure_code"] = r.failure.code;
            o["failure_kind"] = ai::failureKindName(r.failure.kind);
            o["failure_message"] = ai::boundedRedacted(r.failure.message, ai::kRecordMessageBytes);  // MG-1080: redact, then cut on a UTF-8 boundary
            // MG-1080 FR-007: text over the scanner's bound is withheld whole, and the record says so.
            if (r.failure.message.size() > ai::secretscan::kMaxRedactBytes) o["failure_message_withheld"] = true;
            o["http_status"] = r.failure.httpStatus;
            o["failed_before_sending"] = ai::failedBeforeSending(r.failure);
        }
        o["utc"] = nowUtc();
        stampRequest(o, t_requestKey);  // MG-2775
        Json logged = o;  // MG-4907: the diagnosis goes into the run's own log only; the spend file keeps its line
        orch::addReplyFacts(logged, r, static_cast<int>(req.tools.size()));
        recordLine(s_->wireLog, logged);
        if (s_->provider == "claude") t_answerLine.kept = recordLine(s_->spendFile, o);
        // MG-1134: the bound reserved before the send beside the reported usage
        if (recorded && !s_->usageFile.empty()) appendUsageRows(s_->usageFile, orch::usageRow(id, s_->usageLane, worstMicros, r.usage));
        s_->results.push_back(logged);
        // A truncated answer (the output limit was reached: a model outcome on an HTTP 200, already charged above) is not
        // a provider error; every other failure, a refusal or an unknown stop reason stops the run.
        const bool truncated = !r.ok && r.failure.code == "response.truncated";
        if ((!r.ok && !truncated) || r.stopReason == ai::StopReason::Refusal || r.stopReason == ai::StopReason::Unknown) {
            s_->halted = true;
            s_->haltReason = r.ok ? "stop_reason " + r.stopReasonRaw : r.failure.code;
        }
        // MG-5239 FR-024, FR-030: an answer; an error of the service names no model.
        if ((booking.dearer || booking.priceUnknown) && (r.ok || r.usage.reported || !r.model.empty())) {
            stopForOtherModel(s_->model, r.model, booking, r.ok || truncated);
            s_->halted = true;
            s_->haltReason = "real.other_model";
        }
        if (booking.cheaper && (r.ok || truncated)) nameCheaperModel(s_->model, r.model);
        if (recordFailed()) {  // MG-1134 FR-020: this answer is kept, no further request is sent
            s_->halted = true;
            s_->haltReason = "real.record_write";
        }
        return r;
    }

private:
    ai::ModelProvider& inner_;
    std::shared_ptr<WireState> s_;
};

Json wireSummary(const WireState& s) {
    Json j = Json::object();
    j["provider"] = s.provider;
    j["model"] = s.model;
    j["sends"] = s.sends;
    j["input_tokens"] = s.input;
    j["output_tokens"] = s.output;
    j["cache_creation_tokens"] = s.cacheWrite;
    j["cache_read_tokens"] = s.cacheRead;
    j["reasoning_tokens"] = s.reasoning;
    j["wall_ms_sum"] = s.wallMs;
    j["charged_usd_this_run"] = s.chargedThisRun;
    j["halted"] = s.halted;
    j["halt_reason"] = s.haltReason;
    Json rs = Json::array();
    for (const auto& r : s.results) rs.push(r);
    j["results"] = rs;
    return j;
}

// MG-4907: MG-2871's diagnosis of the whole request log, the same as `midigenesis replies` gives for this folder. `result`: the finished
// result file, which knows whether the plan or a role's answer could be used. null: the log can't be read.
Json replyDiagnosis(const QString& wireLog, const Json& result) {
    std::string log;
    if (QFile::exists(wireLog)) {
        QFile f(wireLog);
        if (!f.open(QIODevice::ReadOnly)) return Json();
        log = f.readAll().toStdString();
    }
    return orch::repliesJson({orch::repliesOfLog(log, result, QFileInfo(wireLog).absoluteDir().dirName().toStdString())});
}

// Totals over every line of a wire log (all processes of a resumed run; replayed answers are not sends).
Json wireLogTotals(const QString& path) {
    Json j = Json::object();
    QFile f(path);
    std::int64_t dispatched = 0, results = 0, ok = 0, input = 0, output = 0, cacheWrite = 0, cacheRead = 0, reasoning = 0, wallMs = 0, toolCalls = 0,
                 refused = 0, uncertain = 0, replayRefused = 0;
    double charged = 0;
    std::set<std::string> resulted, dispatchedIds;
    // MG-1141: results stopped at the output limit or the context window, by distinct result id (an appended wire log
    // of a resumed run counts one send once), and truncated results by role label.
    std::set<std::string> truncatedIds, contextIds;
    std::map<std::string, std::int64_t> truncatedByRole;
    if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        while (!f.atEnd()) {
            const QByteArray line = f.readLine().trimmed();
            if (line.isEmpty()) continue;
            auto p = Json::parse(line.toStdString());
            if (!p.ok() || !p.value().isObject()) continue;
            const auto& o = p.value();
            const std::string ev = o["event"].asString();
            if (ev == "dispatch") {
                ++dispatched;
                dispatchedIds.insert(o["id"].asString());
            } else if (ev == "result") {
                ++results;
                resulted.insert(o["id"].asString());
                if (o["ok"].asBool()) ++ok;
                input += o["input_tokens"].asInt();
                output += o["output_tokens"].asInt();
                cacheWrite += o["cache_creation_tokens"].asInt();
                cacheRead += o["cache_read_tokens"].asInt();
                reasoning += o["reasoning_tokens"].asInt();
                wallMs += o["wall_ms"].asInt();
                toolCalls += o["tool_calls"].asInt();
                charged += o["charged_usd"].asDouble();
                const std::string stop = o["stop_reason"].asString();
                const std::string id = o["id"].asString();
                if (stop == "max_tokens" || stop == "length") {
                    if (truncatedIds.insert(id).second) ++truncatedByRole[o["role"].isString() ? o["role"].asString() : std::string("unlabelled")];
                } else if (stop == "model_context_window_exceeded") {
                    contextIds.insert(id);
                }
            } else if (ev == "refused") {
                ++refused;
            } else if (ev == "uncertain_not_resent") {
                ++uncertain;
            } else if (ev == "replay_refused") {
                ++replayRefused;
            }
        }
    }
    std::int64_t noResult = 0;
    for (const auto& id : dispatchedIds) noResult += resulted.count(id) ? 0 : 1;
    j["dispatched"] = dispatched;
    j["results"] = results;
    j["results_ok"] = ok;
    j["dispatched_without_result"] = noResult;
    j["input_tokens"] = input;
    j["output_tokens"] = output;
    j["cache_creation_tokens"] = cacheWrite;
    j["cache_read_tokens"] = cacheRead;
    j["reasoning_tokens"] = reasoning;
    j["wall_ms_sum"] = wallMs;
    j["tool_calls_in_answers"] = toolCalls;
    j["charged_usd"] = charged;
    j["refused_by_cap"] = refused;
    j["uncertain_not_resent"] = uncertain;
    j["replay_refused"] = replayRefused;
    j["results_truncated"] = static_cast<std::int64_t>(truncatedIds.size());  // MG-1141
    j["results_context_exhausted"] = static_cast<std::int64_t>(contextIds.size());
    Json tr = Json::object();
    for (const auto& [k, n] : truncatedByRole) tr[k] = n;
    j["results_truncated_by_role"] = tr;
    return j;
}

// ---------------- checkpoint: saved answers are replayed, uncertain requests are never resent ----------------
Json responseToJson(const ai::StructuredResponse& r) {
    Json j = Json::object();
    j["ok"] = r.ok;
    j["text"] = r.text;
    Json calls = Json::array();
    for (const auto& c : r.toolCalls) {
        Json x = Json::object();
        x["id"] = c.id;
        x["name"] = c.name;
        x["input"] = c.input;
        calls.push(x);
    }
    j["tool_calls"] = calls;
    j["stop_reason"] = static_cast<std::int64_t>(r.stopReason);
    j["stop_reason_raw"] = r.stopReasonRaw;
    Json u = Json::object();
    u["input"] = r.usage.inputTokens;
    u["output"] = r.usage.outputTokens;
    u["cache_write"] = r.usage.cacheCreationInputTokens;
    u["cache_read"] = r.usage.cacheReadInputTokens;
    u["reasoning"] = r.usage.reasoningTokens;
    u["reported"] = r.usage.reported;
    j["usage"] = u;
    j["model"] = r.model;
    j["provider_name"] = r.providerName;
    j["provider_kind"] = static_cast<std::int64_t>(r.providerKind);
    j["request_id"] = ai::boundedRedacted(r.requestId, ai::kRecordIdBytes);  // MG-1080 T009 (checkpoint)
    Json fl = Json::object();
    fl["kind"] = static_cast<std::int64_t>(r.failure.kind);
    fl["code"] = r.failure.code;
    fl["message"] = ai::boundedRedacted(r.failure.message, ai::kRecordMessageBytes);
    fl["http_status"] = r.failure.httpStatus;
    j["failure"] = fl;
    return j;
}

ai::StructuredResponse responseFromJson(const Json& j) {
    ai::StructuredResponse r;
    r.ok = j["ok"].asBool();
    r.text = j["text"].asString();
    for (const auto& c : j["tool_calls"].asArray()) r.toolCalls.push_back(ai::ToolCall{c["id"].asString(), c["name"].asString(), c["input"]});
    r.stopReason = static_cast<ai::StopReason>(j["stop_reason"].asInt());
    r.stopReasonRaw = j["stop_reason_raw"].asString();
    const auto& u = j["usage"];
    r.usage.inputTokens = u["input"].asInt();
    r.usage.outputTokens = u["output"].asInt();
    r.usage.cacheCreationInputTokens = u["cache_write"].asInt();
    r.usage.cacheReadInputTokens = u["cache_read"].asInt();
    r.usage.reasoningTokens = u["reasoning"].asInt();
    r.usage.reported = u["reported"].asBool();
    r.model = j["model"].asString();
    r.providerName = j["provider_name"].asString();
    r.providerKind = static_cast<ai::ProviderKind>(j["provider_kind"].asInt());
    r.isMock = false;
    r.requestId = j["request_id"].asString();
    const auto& fl = j["failure"];
    r.failure.kind = static_cast<ai::FailureKind>(fl["kind"].asInt());
    r.failure.code = fl["code"].asString();
    r.failure.message = fl["message"].asString();
    r.failure.httpStatus = static_cast<int>(fl["http_status"].asInt());
    return r;
}

// MG-4538: the first line of a checkpoint that a practice run (--mock yes) began. Without it a checkpoint belongs to a real run.
constexpr const char* kPracticeEvent = "practice_run";

struct Checkpoint {
    QString path;
    std::mutex m;
    std::map<std::string, Json> saved;  // key#ordinal -> answer
    std::map<std::string, std::string> savedHash;  // key#ordinal -> request hash the answer belongs to ("" = not recorded)
    std::set<std::string> dispatched;   // key#ordinal dispatched in an earlier process
    std::vector<std::string> cutKeys, cutLoopKeys;  // MG-1134 FR-019: the readable start of a key in a cut-off line
    std::map<std::string, int> ordinals;
    int replayed = 0, uncertain = 0, refused = 0;
    // MG-1218: the checkpoint's backend (first line of a new file; absent = api) and the CLI tool-loop units.
    std::string backend;
    bool fresh = true;
    std::map<std::string, Json> loopAnswers;
    std::set<std::string> loopDispatched;
    std::map<std::string, int> loopOrdinals;
    int loopsReplayed = 0, loopsUncertain = 0, loopsRefused = 0;
    // MG-4369: the program build the CLI lane last ran with (the newest checkpoint_build line), and whether this process
    // resumes the lane on another build; such a lane says so in its records.
    std::string build;
    bool resumedOnNewBuild = false;
    // MG-1134 (fullsong only; unset elsewhere): the test-only planted stop and the pause file.
    int killSend = 0, killMs = 0, sent = 0;
    QString pauseFile;
    bool paused = false;
    std::string restartWindow;          // the first window the pause held back
    std::set<std::string> sentWindows;  // windows this process already sent a request for
    void load() {
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            if (QFileInfo::exists(path)) noteRecordFailure(path, "the checkpoint cannot be read");  // nothing is sent
            return;
        }
        while (!f.atEnd()) {
            const std::string line = f.readLine().trimmed().toStdString();
            if (line.empty()) continue;
            if (const auto p = Json::parse(line); p.ok() && p.value().isObject()) {
                apply(p.value());
                continue;
            }
            // MG-1134 FR-019: a cut-off line; an earlier version could write the next line right behind it.
            for (std::size_t at = 0; at < line.size();) {
                const std::size_t next = std::min(line.find("{\"event\":\"", at + 1), line.find("{\"attempt\":", at + 1));
                const std::string part = line.substr(at, next == std::string::npos ? next : next - at);
                if (const auto p = Json::parse(part); p.ok() && p.value().isObject()) apply(p.value());
                else applyCutOff(part);
                at = std::min(next, line.size());
            }
        }
    }
    // Whether an earlier process may have sent this request (or started this loop) without a saved answer.
    bool maySent(const std::string& key) const { return dispatched.count(key) > 0 || startsWithAny(key, cutKeys); }
    bool mayStarted(const std::string& key) const { return loopDispatched.count(key) > 0 || startsWithAny(key, cutLoopKeys); }

private:
    static bool startsWithAny(const std::string& key, const std::vector<std::string>& starts) {
        return std::any_of(starts.begin(), starts.end(), [&](const std::string& s) { return key.rfind(s, 0) == 0; });
    }
    // MG-3020: a line of today says whether the request left. An older program judged by the kind of the failure and wrote
    // "before_sending" also where Claude Code had run; there the code decides, and one that isn't known counts as sent.
    static bool nothingLeft(const Json& failed) {
        if (failed["request_left"].isBool()) return !failed["request_left"].asBool();
        return failed["before_sending"].asBool() && !ai::cliEndedAfterStart(failed["code"].asString());
    }
    void apply(const Json& o) {
        const std::string ev = o["event"].asString();
        if (ev == "checkpoint_build") {  // MG-4369: no answer and no dispatch; it leaves the checkpoint fresh or not
            build = o["build_sha256"].asString();
            return;
        }
        if (ev == "settings" || ev == "paused" || ev == kPracticeEvent) return;  // MG-1134: no answers and no dispatches
        fresh = false;
        if (ev == "checkpoint_backend") backend = o["backend"].asString();
        else if (ev == "loop_dispatch") loopDispatched.insert(o["key"].asString());
        else if (ev == "loop_answer") loopAnswers[o["key"].asString()] = o;
        else if (ev == "loop_failed" && o["before_start"].asBool()) loopDispatched.erase(o["key"].asString());
        else if (ev == "dispatch") dispatched.insert(o["key"].asString());
        else if (ev == "answer") {
            saved[o["key"].asString()] = o["response"];
            savedHash[o["key"].asString()] = o["request_hash"].asString();
        }
        // never sent (refused before sending), or a local request whose failure was received (HTTP status): the
        // outcome is known and nothing was answered, so it is not an uncertain request
        else if (ev == "failed" && (nothingLeft(o) || (o["provider"].asString() == "local" && o["http_status"].asInt() > 0)))
            dispatched.erase(o["key"].asString());
    }
    // A cut-off line may be the dispatch line of a request that was sent. Its fields are written in the order event,
    // key, so a readable key has a readable event before it. The request it names is uncertain; when the key is cut
    // too, every request whose key starts with the readable part is.
    void applyCutOff(const std::string& line) {
        fresh = false;
        struct Field {
            std::string text;
            bool whole = false;
        };
        const auto field = [&line](const std::string& name) {
            Field f;
            const std::string mark = "\"" + name + "\":\"";
            const std::size_t start = line.find(mark);
            if (start == std::string::npos) return f;
            std::size_t i = start + mark.size();
            for (; i < line.size() && line[i] != '"' && line[i] != '\\'; ++i) f.text += line[i];
            f.whole = i < line.size() && line[i] == '"';
            return f;
        };
        const Field event = field("event"), key = field("key");
        const auto mayBe = [&event](const std::string& kind) { return event.whole ? event.text == kind : kind.rfind(event.text, 0) == 0; };
        if (mayBe("dispatch")) {
            if (key.whole) dispatched.insert(key.text);
            else cutKeys.push_back(key.text);
        }
        if (mayBe("loop_dispatch")) {
            if (key.whole) loopDispatched.insert(key.text);
            else cutLoopKeys.push_back(key.text);
        }
    }
};

[[noreturn]] void killSelf(const char* why);
// MG-1134: whether the last ReplayProvider::send on this thread served a saved answer (read by RequestLogProvider).
thread_local bool t_fromCheckpoint = false;

// Outermost decorator (outside the chain): replays saved answers, records every new one, refuses to resend an
// uncertain request. keyOf names the logical request (window key or benchmark cell); the n-th send per key is keyed n.
// A saved answer is served only to the request it answered: its recorded request hash (ai::requestHash) must equal the
// incoming request's. A different or unrecorded hash (a checkpoint written before this check) is refused with
// real.replay_diverged: nothing is served and nothing is resent.
class ReplayProvider : public ai::ModelProvider {
public:
    ReplayProvider(ai::ModelProvider& inner, std::shared_ptr<Checkpoint> cp, std::shared_ptr<WireState> wire,
                   std::function<std::string(const ai::StructuredRequest&)> keyOf)
        : inner_(inner), cp_(std::move(cp)), wire_(std::move(wire)), keyOf_(std::move(keyOf)) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ai::ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    void cancel() override { inner_.cancel(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        std::string key;
        bool killHere = false;
        t_fromCheckpoint = false;
        {
            std::unique_lock<std::mutex> lk(cp_->m);
            const std::string base = keyOf_(req);
            key = base + "#" + std::to_string(++cp_->ordinals[base]);
            if (auto it = cp_->saved.find(key); it != cp_->saved.end()) {
                const std::string want = cp_->savedHash[key];
                const std::string got = ai::requestHash(req);
                if (want != got) {
                    ++cp_->refused;
                    Json n = Json::object();
                    n["event"] = "replay_refused";
                    n["key"] = key;
                    n["reason"] = want.empty() ? "no_request_hash" : "request_hash_mismatch";
                    n["utc"] = nowUtc();
                    stampRequest(n, key);  // MG-2775
                    recordLine(wire_->wireLog, n);
                    return ai::failedResponse(
                        *this, ai::makeFailure(ai::FailureKind::InvalidRequest, "real.replay_diverged",
                                               want.empty() ? "the saved answer for " + key + " records no request hash; not served and not resent"
                                                            : "the request differs from the one the saved answer for " + key +
                                                                  " belongs to (request hash mismatch); not served and not resent"));
                }
                ++cp_->replayed;
                t_fromCheckpoint = true;
                Json n = Json::object();  // MG-2775: the served request named in this process's wire log
                n["event"] = "replayed";
                n["key"] = key;
                n["utc"] = nowUtc();
                stampRequest(n, key);
                recordLine(wire_->wireLog, n);
                return responseFromJson(it->second);
            }
            if (cp_->maySent(key)) {
                // Outcome unknown (the earlier process ended while it was in flight): never resent. This request fails
                // (its window or cell is recorded as failed with real.uncertain); the rest of the run continues.
                ++cp_->uncertain;
                Json n = Json::object();
                n["event"] = "uncertain_not_resent";
                n["key"] = key;
                n["utc"] = nowUtc();
                stampRequest(n, key);  // MG-2775
                recordLine(wire_->wireLog, n);
                return ai::failedResponse(*this, shownRefusal("real.uncertain", "an earlier process dispatched " + base +
                                                                                    " without a saved answer; not resent; " + kUncertainNextStep));
            }
            // MG-1134 FR-015: a window that already sent in this process may finish; no other window starts after the
            // pause. Nothing is recorded as dispatched, so the next run starts this window.
            if (!cp_->pauseFile.isEmpty() && !cp_->sentWindows.count(base)) {
                if (!cp_->paused && QFileInfo::exists(cp_->pauseFile)) {
                    cp_->paused = true;
                    cp_->restartWindow = base;
                    Json p = Json::object();
                    p["event"] = "paused";
                    p["key"] = base;
                    p["utc"] = nowUtc();
                    recordLine(cp_->path, p);
                }
                if (cp_->paused)
                    return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::LimitExceeded, "real.paused",
                                                                     "the pause file exists; this window was not started"));
            }
            Json d = Json::object();
            d["event"] = "dispatch";
            d["key"] = key;
            d["request_hash"] = ai::requestHash(req);
            d["utc"] = nowUtc();
            if (recordFailed() || !recordLine(cp_->path, d)) {  // MG-1134 FR-019: no send without its line on disk
                lk.unlock();
                haltForRecord();
                return ai::failedResponse(*this, recordRefusal());
            }
            cp_->sentWindows.insert(base);
            killHere = cp_->killSend > 0 && ++cp_->sent == cp_->killSend;
        }
        if (killHere && cp_->killMs > 0) {  // MG-1134 FR-008a: stopped with the request outstanding
            std::this_thread::sleep_for(std::chrono::milliseconds(cp_->killMs));
            killSelf("after a recorded dispatch, before any answer");
        }
        t_requestKey = key;  // MG-2775: the wire guard below names its lines with this key
        ai::StructuredResponse r = inner_.send(req);
        t_requestKey.clear();
        std::unique_lock<std::mutex> lk(cp_->m);
        if (r.ok || r.failure.code == "response.truncated") {
            Json a = Json::object();
            a["event"] = "answer";
            a["key"] = key;
            a["request_hash"] = ai::requestHash(req);
            a["response"] = responseToJson(r);
            recordLine(cp_->path, a);
            if (killHere) killSelf("after a saved answer");  // MG-1134 FR-008a (--kill-ms 0)
        } else {
            Json f = Json::object();
            f["event"] = "failed";
            f["key"] = key;
            f["provider"] = wire_->provider;
            f["code"] = r.failure.code;
            f["http_status"] = r.failure.httpStatus;
            f["before_sending"] = ai::failedBeforeSending(r.failure);
            f["request_left"] = !ai::failedBeforeSending(r.failure);  // MG-3020: marks a line whose writer knew it
            f["utc"] = nowUtc();
            recordLine(cp_->path, f);
        }
        lk.unlock();
        if (recordFailed()) haltForRecord();  // MG-1134 FR-020: this answer is used, no further request is sent
        return r;
    }

private:
    void haltForRecord() {
        std::lock_guard<std::mutex> lk(wire_->m);
        wire_->halted = true;
        wire_->haltReason = "real.record_write";
    }
    ai::ModelProvider& inner_;
    std::shared_ptr<Checkpoint> cp_;
    std::shared_ptr<WireState> wire_;
    std::function<std::string(const ai::StructuredRequest&)> keyOf_;
};

class NoCredentialStore : public qt::CredentialStore {
public:
    std::optional<QString> read(const QString&) const override { return std::nullopt; }
    Result<bool> write(const QString&, const QString&) override { return Result<bool>::fail("cred.disabled", "not used"); }
    Result<bool> remove(const QString&) override { return false; }
    QString backendName() const override { return "none"; }
};

// ---------------- arguments ----------------
struct Args {
    std::map<std::string, QString> v;
    QString get(const std::string& k, const QString& def = {}) const {
        auto it = v.find(k);
        return it == v.end() ? def : it->second;
    }
    int num(const std::string& k, int def) const {
        bool ok = false;
        const int n = get(k).toInt(&ok);
        return ok ? n : def;
    }
    double dbl(const std::string& k, double def) const {
        bool ok = false;
        const double n = get(k).toDouble(&ok);
        return ok ? n : def;
    }
};

// MG-4538: the file in a work folder that names its run: a practice run or a real one, and its checkpoint.
// One name per project, so that aisong and fullsong in one folder never overwrite each other's mark.
constexpr const char* kSongMark = "aisong.run-mark.json";
constexpr const char* kStudyMark = "study.run-mark.json";
// What decides which song an aisong run writes. Folders, money, time limits and the approval are left out.
std::string songSettings(const Args& a) {
    Json j = Json::object();
    for (const char* k : {"backend", "brief", "brief-id", "duration", "effort", "hints", "loop-turn-budget", "max-calls", "max-tokens", "model",
                          "plan-max-tokens", "provider", "repo", "seed", "unstated-values"})
        j[k] = a.get(k).toStdString();
    return j.dump();
}
bool writeRunMark(const QString& workDir, const char* name, const Args& a) {
    Json j = Json::object();
    j["schema"] = "mg.real.run_mark/1";
    j["mock"] = a.get("mock") == "yes";
    j["checkpoint"] = a.get("checkpoint").isEmpty() ? std::string() : QFileInfo(a.get("checkpoint")).absoluteFilePath().toStdString();
    if (std::string_view(name) == kSongMark) j["settings"] = songSettings(a);
    if (writeFile(QDir(workDir).filePath(name), j.dump())) return true;
    std::fprintf(stderr, "real.record_write: %s cannot be written; nothing was sent\n", name);
    return false;
}

std::shared_ptr<Checkpoint> makeCheckpoint(const Args& a) {
    if (a.get("checkpoint").isEmpty()) return nullptr;
    auto cp = std::make_shared<Checkpoint>();
    cp->path = a.get("checkpoint");
    QDir().mkpath(QFileInfo(cp->path).absolutePath());
    if (a.get("mock") == "yes" && QFileInfo(cp->path).size() == 0) {  // new or empty; fullsong has its settings line by now
        Json b = Json::object();
        b["event"] = kPracticeEvent;
        b["utc"] = nowUtc();
        recordLine(cp->path, b);
    }
    cp->load();
    // MG-1218: a checkpoint belongs to one backend (owner Q4: a backend switch is a new attempt, never a resume).
    const std::string want = a.get("backend", "api").toStdString();
    if (cp->fresh && want == "cli") {  // an API checkpoint stays as before (no backend line = api)
        Json b = Json::object();
        b["event"] = "checkpoint_backend";
        b["backend"] = want;
        b["utc"] = nowUtc();
        recordLine(cp->path, b);
        cp->backend = want;
    } else if (cp->backend.empty()) {
        cp->backend = cp->fresh ? want : std::string("api");
    }
    if (want == "cli") {  // MG-4369: a lane resumed on another build says so; the newest build is written once
        const std::string now = qt::cliBinarySha256(QCoreApplication::applicationFilePath());
        cp->resumedOnNewBuild = !cp->fresh && !cp->build.empty() && cp->build != now;
        if (cp->build != now) {
            Json b = Json::object();
            b["event"] = "checkpoint_build";
            b["build_sha256"] = now;
            b["utc"] = nowUtc();
            recordLine(cp->path, b);
            cp->build = now;
        }
    }
    return cp;
}

// ---------------- kept songs (owner 2026-12-05: every experiment song stays importable into a DAW) ----------------
// Every song a run makes is written as a type-1 SMF to <songs-root>/<experiment>/<run-utc>/songs/<arm>/<unit>_s<seed>.mid
// with its .mgproj (and the MGL plan, .mgl) beside it, and listed in songs/index.csv (file, kind, experiment, arm,
// unit, seed, model, sha256, command). --songs-root defaults to <--repo, default .>/out/experiments (gitignored), and to
// <--out>/experiments for a mock run; --experiment defaults to the command name. Each process gets its own run folder
// (a taken one gets -2, -3); nothing is overwritten.
struct SongKeeper {
    QString root, experiment, command, runUtc, dir;
    bool noFolder = false;  // MG-5372: the run folder could not be made; it isn't tried again

    void begin(const Args& a, const QString& cmd) {
        experiment = a.get("experiment", cmd);
        root = a.get("songs-root");
        if (root.isEmpty())
            root = a.get("mock") == "yes" ? QDir(a.get("out", ".")).filePath("experiments") : QDir(a.get("repo", ".")).filePath("out/experiments");
        command = "real_validation " + cmd + " --provider " + a.get("provider", "local") + (a.get("model").isEmpty() ? "" : " --model " + a.get("model"));
        if (a.get("backend") == "cli") command += " --backend cli";  // MG-1219: the API text is unchanged
        runUtc = QDateTime::currentDateTimeUtc().toString("yyyyMMddTHHmmssZ");
        dir.clear();
        noFolder = false;
    }
    // MG-5372: the run takes its folder by making it, so two runs that start in the same second never share one.
    // Empty when no folder can be made there.
    static QString runFolder(const QString& root, const QString& experiment, const QString& runUtc) {
        const QString base = QDir(root).filePath(experiment + "/" + runUtc);
        // Another run may be making the same folders right now: mkpath can then fail although the folder is there a moment later.
        const QString above = QFileInfo(base).path();
        bool there = false;
        for (int i = 0; i < 20 && !there; ++i) {
            there = QDir().mkpath(above) || QFileInfo(above).isDir();
            if (!there) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        if (!there) return {};
        QString run = base;
        for (int n = 2; !QDir().mkdir(run); ++n) {
            if (!QFileInfo::exists(run)) return {};
            run = base + "-" + QString::number(n);
        }
        return run;
    }
    // Empty when the folder can't be made.
    QString songsDir() {
        if (dir.isEmpty() && !noFolder) {
            const QString run = runFolder(root, experiment, runUtc);
            const QString songs = run.isEmpty() ? QString() : QDir(run).filePath("songs");
            if (!songs.isEmpty() && QDir().mkpath(songs)) dir = songs;
            noFolder = dir.isEmpty();
        }
        return dir;
    }
    // The songs folder relative to the songs root (no home path), "" when there is none.
    std::string songsFolder() {
        const QString d = songsDir();
        return d.isEmpty() ? std::string() : QDir(root).relativeFilePath(d).toStdString();
    }
    // Rows of the index in one piece. A failure names the file that is there but not listed: `lost` is "song A/u1_s7.mid"
    // or "file A/u1_s7.mgl".
    bool addRows(const std::string& rows, const std::string& lost, const char* event) {
        const QString index = QDir(songsDir()).filePath("index.csv");
        const std::string header = QFileInfo(index).size() == 0 ? "file,kind,experiment,arm,unit,seed,model,sha256,command\n" : "";
        const Status s = appendRecord(index, header + rows, event);
        if (!s.ok()) noteRecordFailure(index, "could not be written (" + s.error().code + "); the " + lost + " is kept but not listed", lost);
        return s.ok();
    }
    static QString clean(const std::string& x) {
        QString q = QString::fromStdString(x);
        for (auto& c : q)
            if (!c.isLetterOrNumber() && c != '.' && c != '_' && c != '-') c = '-';
        return q;
    }
    // What keep() wrote (chore C33 --keep-copy): absolute paths, the path of the .mid relative to the songs root, the
    // index values as written (cleaned) and the sha256 of the .mid and the plan .mgl.
    struct Kept {
        QString midAbs, mglAbs, rel;
        std::string arm, unit, model, midSha, mglSha;
        std::uint64_t seed = 0;
    };
    // Writes the song and its sources; returns false when a file could not be written.
    bool keep(const std::string& arm, const std::string& unit, std::uint64_t seed, const std::string& model, const Composition& score,
              const std::string& mgl = {}, Kept* kept = nullptr) {
        const QString d = songsDir(), armDir = QDir(d).filePath(clean(arm));
        if (d.isEmpty()) {
            const std::string song = (clean(arm) + "/" + clean(unit) + "_s" + QString::number(seed) + ".mid").toStdString();
            noteRecordFailure(QDir(root).filePath(experiment + "/" + runUtc), "the songs folder could not be made; the song " + song + " is not kept", "song " + song);
            return false;
        }
        QDir().mkpath(armDir);
        QString stem = clean(unit) + "_s" + QString::number(seed);
        for (int n = 2; QFileInfo::exists(QDir(armDir).filePath(stem + ".mid")); ++n) stem = clean(unit) + "_s" + QString::number(seed) + "_" + QString::number(n);
        const auto smf = midi::writeSmf(midi::compositionToSmf(score));
        std::vector<std::pair<QString, std::string>> files = {{".mid", std::string(smf.begin(), smf.end())}, {".mgproj", projectText(score)}};
        if (!mgl.empty()) files.push_back({".mgl", mgl});
        bool ok = true;
        std::string rows, lost;  // MG-5372: the files first, then their rows in one piece
        for (const auto& [ext, bytes] : files) {
            if (!writeFile(QDir(armDir).filePath(stem + ext), bytes)) {
                ok = false;
                continue;  // no index row for a file that is not there
            }
            const QString row = clean(arm) + "/" + stem + ext + "," + (ext == ".mid" ? "midi" : "source") + "," + experiment + "," + clean(arm) + "," +
                                clean(unit) + "," + QString::number(seed) + "," + clean(model) + "," + QString::fromStdString(sha256Hex(bytes)) + "," +
                                command + "\n";
            rows += row.toStdString();
            if (lost.empty()) lost = (ext == ".mid" ? "song " : "file ") + (clean(arm) + "/" + stem + ext).toStdString();
        }
        if (!rows.empty() && !addRows(rows, lost, "song")) ok = false;
        if (kept) {
            *kept = Kept{};
            kept->midAbs = QDir(armDir).filePath(stem + ".mid");
            kept->rel = QDir(root).relativeFilePath(kept->midAbs);
            kept->arm = clean(arm).toStdString();
            kept->unit = clean(unit).toStdString();
            kept->model = clean(model).toStdString();
            kept->seed = seed;
            kept->midSha = sha256Hex(files[0].second);
            if (!mgl.empty()) {
                kept->mglAbs = QDir(armDir).filePath(stem + ".mgl");
                kept->mglSha = sha256Hex(mgl);
            }
        }
        return ok;
    }
    // MG-1134: one more file beside a kept song (the records manifest), with its own index row of kind `source`.
    bool addSource(const Kept& kept, const QString& ext, const std::string& bytes) {
        const QFileInfo mid(kept.midAbs);
        const QString name = mid.completeBaseName() + ext;
        if (!writeFile(mid.dir().filePath(name), bytes)) return false;
        const QString arm = QString::fromStdString(kept.arm);
        const QString row = arm + "/" + name + ",source," + experiment + "," + arm + "," + QString::fromStdString(kept.unit) + "," +
                            QString::number(kept.seed) + "," + QString::fromStdString(kept.model) + "," + QString::fromStdString(sha256Hex(bytes)) + "," +
                            command + "\n";
        return addRows(row.toStdString(), "file " + (arm + "/" + name).toStdString(), "source");
    }
};
SongKeeper g_songs;

// ---------------- chore C33: strict options, --keep-copy and its verify pass ----------------
// Strict yes|no option: absent gives def; any other value is a usage error (nullopt), never a silent default.
std::optional<bool> strictYesNo(const Args& a, const std::string& key, bool def) {
    if (!a.v.count(key)) return def;
    const QString v = a.get(key);
    if (v == "yes") return true;
    if (v == "no") return false;
    std::fprintf(stderr, "usage: --%s yes|no (got '%s')\n", key.c_str(), v.toStdString().c_str());
    return std::nullopt;
}

// --keep-copy DIR: every song kept by this process (.mid with its plan .mgl beside it) copied to DIR/<path relative to
// the songs root>, listed in DIR/index.csv. Never overwrites a file; writes no key material and no transcript (only the
// SMF, the MGL plan and the index). Columns (kKeepCopyHeader): path (relative to DIR), sha256 of the .mid, brief_id (the
// kept song's unit: the prompt id for bench, --brief-id or "aisong" for aisong), arm, engine_seed (the compile seed),
// d_candidate (bench: the 1-based position of the bench seed in --seeds, one candidate per seed; aisong: empty),
// model_id, cost_usd (bench: the cell's usd; aisong: the run's charged USD), plan_path and plan_sha256.
constexpr const char* kKeepCopyHeader = "path,sha256,brief_id,arm,engine_seed,d_candidate,model_id,cost_usd,plan_path,plan_sha256";
struct CopyRow {
    SongKeeper::Kept kept;
    std::string dCandidate;  // "" for aisong
    std::string costUsd;     // %.6f
};
std::string usd6(double v) {
    char b[64];
    std::snprintf(b, sizeof b, "%.6f", v);
    return b;
}
std::string fileSha(const QString& path, bool* ok = nullptr) {
    QFile f(path);
    const bool opened = f.open(QIODevice::ReadOnly);
    if (ok) *ok = opened;
    if (!opened) return {};
    const QByteArray b = f.readAll();
    return sha256Hex(std::string(b.constData(), static_cast<std::size_t>(b.size())));
}
Json readJsonAt(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return Json();
    auto j = Json::parse(f.readAll().toStdString());
    return j.ok() ? j.value() : Json();
}
std::vector<QStringList> readCsv(const QString& path) {
    std::vector<QStringList> rows;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return rows;
    for (const auto& line : QString::fromUtf8(f.readAll()).split('\n', Qt::SkipEmptyParts)) rows.push_back(line.split(','));
    return rows;
}

// Copies and indexes the rows; returns the number of copied songs or an error text.
Result<int> writeKeepCopy(const QString& dir, const std::vector<CopyRow>& rows) {
    QDir().mkpath(dir);
    const QString index = QDir(dir).filePath("index.csv");
    const bool fresh = !QFileInfo::exists(index);
    QFile f(index);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Append)) return Result<int>::fail("real.keep_copy", "index.csv cannot be written");
    bool written = true;
    const auto add = [&](const std::string& line) { written = f.write(line.data(), static_cast<qint64>(line.size())) == static_cast<qint64>(line.size()) && written; };
    if (fresh) add(std::string(kKeepCopyHeader) + "\n");
    int n = 0;
    for (const auto& r : rows) {
        const QString mid = QDir(dir).filePath(r.kept.rel);
        QDir().mkpath(QFileInfo(mid).absolutePath());
        if (QFileInfo::exists(mid) || !QFile::copy(r.kept.midAbs, mid))
            return Result<int>::fail("real.keep_copy", "cannot copy " + r.kept.rel.toStdString() + " (an existing file is never overwritten)");
        QString planRel;
        if (!r.kept.mglAbs.isEmpty()) {
            planRel = QDir(dir).relativeFilePath(QDir(QFileInfo(mid).absolutePath()).filePath(QFileInfo(r.kept.mglAbs).fileName()));
            const QString plan = QDir(dir).filePath(planRel);
            if (QFileInfo::exists(plan) || !QFile::copy(r.kept.mglAbs, plan))
                return Result<int>::fail("real.keep_copy", "cannot copy " + planRel.toStdString() + " (an existing file is never overwritten)");
        }
        const std::string row = r.kept.rel.toStdString() + "," + r.kept.midSha + "," + r.kept.unit + "," + r.kept.arm + "," + std::to_string(r.kept.seed) +
                                "," + r.dCandidate + "," + r.kept.model + "," + r.costUsd + "," + planRel.toStdString() + "," + r.kept.mglSha + "\n";
        add(row);
        ++n;
    }
    f.close();
    if (!written || f.error() != QFileDevice::NoError) return Result<int>::fail("real.keep_copy", "index.csv could not be written");
    return n;
}

// The verify pass: re-reads DIR/index.csv and, for every row this process wrote, recomputes the sha256 of the copied
// .mid and plan, and checks every column against out/: the source files and the songs index.csv of the run (sha256,
// arm, unit, seed, model) and the run's own record (`expected`: cost_usd and d_candidate per path, read back from
// cells.jsonl/result.json by the command after the run).
Json verifyKeepCopy(const QString& dir, const QString& songsRoot, const std::vector<CopyRow>& rows,
                    const std::map<std::string, std::pair<std::string, std::string>>& expected) {
    Json errors = Json::array();
    auto err = [&](const std::string& path, const std::string& what) { errors.push(Json(path + ": " + what)); };
    std::map<std::string, QStringList> copied;
    const auto csv = readCsv(QDir(dir).filePath("index.csv"));
    if (csv.empty() || csv.front().join(',').toStdString() != kKeepCopyHeader) err("index.csv", "missing or wrong header");
    for (std::size_t i = 1; i < csv.size(); ++i)
        if (!csv[i].isEmpty()) copied[csv[i][0].toStdString()] = csv[i];
    std::map<std::string, std::map<std::string, QStringList>> songIndexes;  // songs dir -> file -> row
    int checked = 0;
    for (const auto& r : rows) {
        const std::string path = r.kept.rel.toStdString();
        auto it = copied.find(path);
        if (it == copied.end()) {
            err(path, "no row in index.csv");
            continue;
        }
        const QStringList& c = it->second;
        if (c.size() != 10) {
            err(path, "row has " + std::to_string(c.size()) + " columns, not 10");
            continue;
        }
        ++checked;
        bool ok = false;
        const std::string copySha = fileSha(QDir(dir).filePath(c[0]), &ok);
        if (!ok || copySha != c[1].toStdString()) err(path, "sha256 of the copy differs from the index");
        const std::string srcSha = fileSha(QDir(songsRoot).filePath(c[0]), &ok);
        if (!ok || srcSha != c[1].toStdString()) err(path, "sha256 differs from the kept song in out/");
        // the run's songs index.csv: <songs dir>/index.csv lists "<arm>/<stem>.mid"
        const QString songsDir = QFileInfo(QFileInfo(QDir(songsRoot).filePath(c[0])).absolutePath()).absolutePath();
        auto& idx = songIndexes[songsDir.toStdString()];
        if (idx.empty())
            for (const auto& row : readCsv(QDir(songsDir).filePath("index.csv")))
                if (!row.isEmpty()) idx[row[0].toStdString()] = row;
        const QString armFile = QDir(songsDir).relativeFilePath(QDir(songsRoot).filePath(c[0]));
        auto s = idx.find(armFile.toStdString());
        if (s == idx.end() || s->second.size() < 8) {
            err(path, "not listed in the run's songs index.csv");
        } else {
            const QStringList& k = s->second;  // file,kind,experiment,arm,unit,seed,model,sha256,command
            if (k[3] != c[3]) err(path, "arm differs from out/");
            if (k[4] != c[2]) err(path, "brief_id differs from out/");
            if (k[5] != c[4]) err(path, "engine_seed differs from out/");
            if (k[6] != c[6]) err(path, "model_id differs from out/");
            if (k[7] != c[1]) err(path, "sha256 differs from the songs index in out/");
        }
        if (QFileInfo(c[0]).path().section('/', -1) != c[3]) err(path, "arm differs from the path");
        auto e = expected.find(path);
        if (e == expected.end()) {
            err(path, "the run record in out/ has no entry for this song");
        } else {
            if (e->second.first != c[7].toStdString()) err(path, "cost_usd differs from out/ (" + e->second.first + ")");
            if (e->second.second != c[5].toStdString()) err(path, "d_candidate differs from out/ (" + e->second.second + ")");
        }
        if (c[8].isEmpty() != c[9].isEmpty()) err(path, "plan_path and plan_sha256 disagree");
        if (!c[8].isEmpty()) {
            const std::string planSha = fileSha(QDir(dir).filePath(c[8]), &ok);
            if (!ok || planSha != c[9].toStdString()) err(path, "plan sha256 of the copy differs from the index");
            const QString srcPlan = QDir(QFileInfo(QDir(songsRoot).filePath(c[0])).absolutePath()).filePath(QFileInfo(c[8]).fileName());
            const std::string srcPlanSha = fileSha(srcPlan, &ok);
            if (!ok || srcPlanSha != c[9].toStdString()) err(path, "plan sha256 differs from out/");
            if (QFileInfo(c[8]).path() != QFileInfo(c[0]).path()) err(path, "the plan is not beside the song");
            auto p = idx.find(QDir(songsDir).relativeFilePath(srcPlan).toStdString());
            if (p == idx.end() || p->second.size() < 8 || p->second[7] != c[9]) err(path, "plan sha256 differs from the songs index in out/");
        }
    }
    Json v = Json::object();
    v["rows"] = static_cast<std::int64_t>(rows.size());
    v["checked"] = checked;
    v["errors"] = errors;
    v["verified"] = errors.asArray().empty() && checked == static_cast<int>(rows.size());
    return v;
}

// Writes the copy, runs the verify pass, writes <out>/keep-copy.json and prints one line. 0 verified, 4 otherwise.
int finishKeepCopy(const QString& dir, const QString& outDir, const std::vector<CopyRow>& rows,
                   const std::map<std::string, std::pair<std::string, std::string>>& expected) {
    Json j = Json::object();
    j["schema"] = "mg.real.keep_copy/1";
    j["columns"] = std::string(kKeepCopyHeader);
    auto written = writeKeepCopy(dir, rows);
    if (!written.ok()) {
        j["error"] = ai::boundedRedacted(written.error().message, ai::kRecordTextBytes);  // MG-1080 T009
        j["verified"] = false;
    } else {
        j["copied"] = written.value();
        j["verify"] = verifyKeepCopy(dir, g_songs.root, rows, expected);
        j["verified"] = j["verify"]["verified"].asBool();
    }
    writeFile(QDir(outDir).filePath("keep-copy.json"), j.dump());
    std::printf("keep-copy: %d song(s) copied, verify %s\n", written.ok() ? written.value() : 0, j["verified"].asBool() ? "ok" : "FAILED");
    std::fflush(stdout);
    return j["verified"].asBool() ? 0 : 4;
}

// ---------------- chore C33: --dry-run worst-case preflight (nothing is sent) ----------------
// Worst case of one request, as the wire guard computes it before sending: (input estimate + 400) tokens at the higher of
// the input and cache-write rates plus max_tokens at the output rate. The dry run bounds the input of the requests that
// follow the first one of a cell by adding, per earlier request, its answer at max_tokens and one returned message (tool
// result or repair text) at kDryTurnReturnTokens. aisong role requests, whose context the coordinator builds at run time,
// start from kDryRoleFixedTokens.
constexpr std::int64_t kDryTurnReturnTokens = 4096;
// The role context is capped at orch::kMaxContextBytes (65536 bytes, at most 32768 tokens by the ceil(chars/2)
// estimate); the other 32768 tokens cover the role's system prompt, its at most 20 tools and the brief.
constexpr std::int64_t kDryRoleFixedTokens = 65536;
double dryRequestUsd(std::int64_t inputTokensWithMargin, int maxTokens, const Price& p) {
    return static_cast<double>(inputTokensWithMargin) * std::max(p.in, p.cacheWrite) / 1e6 + static_cast<double>(maxTokens) * p.out / 1e6;
}
// The worst case of `requests` requests of one cell whose first input (margin included) is `firstInput`.
double dryCellUsd(std::int64_t firstInput, int requests, int maxTokens, const Price& p) {
    double t = 0;
    for (int j = 0; j < requests; ++j) t += dryRequestUsd(firstInput + static_cast<std::int64_t>(j) * (maxTokens + kDryTurnReturnTokens), maxTokens, p);
    return t;
}
Json dryAssumptions() {
    Json a = Json::array();
    a.push(Json("request worst case = (input estimate + 400) x max(input, cache-write rate) + max_tokens x output rate, as the wire guard"));
    a.push(Json("each later request of a cell adds the earlier answer at max_tokens and " + std::to_string(kDryTurnReturnTokens) +
                " tokens of returned text (tool result or repair message)"));
    a.push(Json("aisong role requests start from " + std::to_string(kDryRoleFixedTokens) +
                " input tokens (role context cap 65536 bytes plus system prompt, tools and brief) and grow over every call of the session"));
    a.push(Json("the wire guard still checks every real request's own worst case against the caps before sending"));
    return a;
}
// MG-1378 (AC-2): the whole-number bounds of one dry-run cell, per request number n (from 0): input firstInput + n x
// (maxTokens + kDryTurnReturnTokens), output maxTokens, and the request's reservation in whole micro-USD rounded up (the
// input at the higher of the input and cache-write rates, the output at the output rate; rates in whole micro-USD per million
// tokens). No price: every reservation is null and reservation_reason says why. A reservation is what a real run would hold
// before sending, never a charge.
Json dryRequestBounds(std::int64_t firstInput, int requests, int maxTokens, const std::optional<Price>& price, const std::string& noPriceReason) {
    const auto perMillion = [](double usd) { return static_cast<std::int64_t>(std::llround(usd * 1e6)); };
    Json list = Json::array();
    std::int64_t inputSum = 0, outputSum = 0, reservationSum = 0;
    for (int n = 0; n < requests; ++n) {
        const std::int64_t input = firstInput + static_cast<std::int64_t>(n) * (maxTokens + kDryTurnReturnTokens);
        const std::int64_t output = maxTokens;
        Json r = Json::object();
        r["n"] = n;
        r["input_tokens"] = input;
        r["output_tokens"] = output;
        if (price) {
            const std::int64_t units = input * perMillion(std::max(price->in, price->cacheWrite)) + output * perMillion(price->out);
            const std::int64_t reservation = (units + 999999) / 1000000;
            r["reservation_micros"] = reservation;
            reservationSum += reservation;
        } else {
            r["reservation_micros"] = Json();
        }
        inputSum += input;
        outputSum += output;
        list.push(r);
    }
    Json total = Json::object();
    total["input_tokens"] = inputSum;
    total["output_tokens"] = outputSum;
    total["reservation_micros"] = price ? Json(reservationSum) : Json();
    Json b = Json::object();
    b["requests"] = list;
    b["total"] = total;
    b["money_label"] = "reservation";
    if (!price) b["reservation_reason"] = noPriceReason;
    return b;
}

// MG-1079: deadline clock and campaign end. The campaign end is the key ring's hard stop on the key-ring route (the
// legacy mock route has none); the clock is the authorization test clock, a mock run's --now-utc, or the system clock.
std::optional<std::int64_t> campaignEndMillis() {
    if (g_testCampaignEnd) return g_testCampaignEnd;
    if (!g_share.ring) return std::nullopt;
    if (g_profile) return g_profile->endMillis;  // MG-1079b: the profile's end
    return ai::parseUtcTimestamp(ai::kKeyRingHardStopUtc);
}
std::optional<std::int64_t> deadlineNowMillis() {
    if (g_testClock) return *g_testClock;
    if (!g_share.nowUtcArg.empty()) return ai::parseUtcTimestamp(g_share.nowUtcArg);
    return QDateTime::currentMSecsSinceEpoch();
}
// The same clock as text, for the dry run's hard-stop check: a mock run's --now-utc, else the system clock.
std::string deadlineNowUtc() { return g_share.nowUtcArg.empty() ? nowUtc() : g_share.nowUtcArg; }
// MG-5229: what the plan of a real dry run with a share says beside its cap.
std::string amountsUnreadNote() {
    return std::string("what is already spent was not read, a real run checks it before its first request") +
           (g_profile ? ", and whether the share is open and the keys belong to the budget profile" : "");
}
// ... and why such a run alone passes a limit, "" when it doesn't.
std::string aloneAbove(const std::string& code, double worst, std::int64_t limitMicros, const std::string& limit) {
    if (worstMicrosOf(worst) <= limitMicros) return {};
    return code + ": the run's worst case " + usd6(worst) + " USD alone exceeds the " + limit;
}
std::string verdictLine(const std::string& verdict, bool unread) {
    return verdict + (unread && verdict == "accepted" ? " (what is already spent was not checked)" : "");
}
// Why the run's worst case passes --allowance-usd, "" when it doesn't or none is given.
std::string aboveAllowance(double worst) {
    if (!g_share.allowanceMicros || worstMicrosOf(worst) <= *g_share.allowanceMicros) return {};
    return "budget.over_allowance: the run's worst case " + usd6(worst) + " USD exceeds the allowance " + usd6(static_cast<double>(*g_share.allowanceMicros) / 1e6) + " USD";
}
// MG-1079 FR-005 limit report (six-decimal USD strings), written only when --allowance-usd is given.
Json limitReport() {
    Json l = Json::object();
    l["cap_cumulative_usd"] = usd6(g_share.cap);
    l["allowance_usd"] = g_share.allowanceMicros ? usd6(static_cast<double>(*g_share.allowanceMicros) / 1e6) : std::string("none");
    l["share_spent_usd"] = g_share.amountsUnread ? std::string("not read") : usd6(static_cast<double>(spendTotalMicros(g_share.spendFile)) / 1e6);
    std::lock_guard<std::mutex> rl(g_runSpend.m);
    l["run_spent_usd"] = usd6(static_cast<double>(g_runSpend.spentMicros) / 1e6);
    l["run_reserved_usd"] = usd6(static_cast<double>(g_runSpend.reservedMicros) / 1e6);
    return l;
}

// The caps a real run would charge, read only (no key, no credential, no ledger write, no opening-balance seed).
// Adds the refusal reasons to `reasons`.
Json dryCaps(const std::string& provider, double runWorst, bool mock, Json& reasons) {
    Json c = Json::object();
    if (provider == "claude-cli") {  // MG-1216: the CLI books nothing; the estimate is never charged (owner Q3)
        c["note"] = "Claude Code CLI backend: nothing is booked to a spend file or the key ring; worst_usd is an estimate at API prices";
        return c;
    }
    if (provider != "claude") {
        c["note"] = "local model, no price: no cost is booked";
        return c;
    }
    if (g_share.amountsUnread) {  // MG-5229: the run alone against the fixed limits
        const std::int64_t combined = g_profile ? g_profile->combinedCapMicros : ai::kCombinedCapMicros;
        const std::string combinedCap = usd6(static_cast<double>(combined) / 1e6), hardStop = g_profile ? g_profile->endUtc : std::string(ai::kKeyRingHardStopText);
        const bool ended = g_profile ? ai::keyRingHardStopReached(deadlineNowUtc(), g_profile->endUtc) : ai::keyRingHardStopReached(deadlineNowUtc());
        c["share"] = g_share.share;
        c["cap_usd"] = g_share.cap;
        c[g_profile ? "profile_combined_cap_usd" : "combined_cap_usd"] = static_cast<double>(combined) / 1e6;
        if (g_profile) c["budget_profile_sha256"] = g_profile->sha256;
        c["hard_stop"] = hardStop;
        c["hard_stop_reached"] = ended;
        c["recorded_amounts"] = "not_read";
        c["note"] = amountsUnreadNote();
        for (const std::string& why : {aloneAbove("budget.over_share", runWorst, usdMicros(g_share.cap), "cumulative cap " + usd6(g_share.cap) + " USD"),
                                       aloneAbove("budget.over_combined", runWorst, combined, (g_profile ? "budget profile's combined cap " : "combined cap ") + combinedCap + " USD")})
            if (!why.empty()) reasons.push(Json(why));
        if (ended && g_profile) reasons.push(Json("budget.campaign_ended: the budget profile's end " + hardStop + " has passed"));
        else if (ended) reasons.push(Json("keyring.hard_stop: the hard stop of " + hardStop + " has passed"));
        return c;
    }
    // MG-1079 T027: every limit decision in integer micro-USD with the wire guard's codes (the run worst case rounded up).
    const std::int64_t committedMicros = spendTotalMicros(g_share.spendFile), capMicros = usdMicros(g_share.cap), runMicros = worstMicrosOf(runWorst);
    const double committed = static_cast<double>(committedMicros) / 1e6;
    c["share"] = g_share.ring ? g_share.share : std::string();
    c["cap_usd"] = g_share.cap;
    c["committed_usd"] = committed;
    c["room_usd"] = std::max(0.0, g_share.cap - committed);
    if (!g_share.ring && !mock) reasons.push(Json("a real Claude run needs a Round 6 share: give --share research|engineering (chore C15)"));
    if (committedMicros > capMicros)
        reasons.push(Json("budget.cap_below_spent: cumulative cap " + usd6(g_share.cap) + " USD is below the share's booked total " + usd6(committed) + " USD"));
    else if (committedMicros + runMicros > capMicros)
        reasons.push(Json("budget.over_share: committed " + usd6(committed) + " USD plus the run's worst case " + usd6(runWorst) +
                          " USD exceeds the cumulative cap " + usd6(g_share.cap) + " USD"));
    if (g_share.ring) {
        for (const QString& path : otherShareFiles())  // MG-5239 FR-028: a real run would be refused
            if (const std::string fault = otherShareFault(path); !fault.empty()) reasons.push(Json("budget.share_unreadable: " + fault));
        const double combinedCap = static_cast<double>(ai::kCombinedCapMicros) / 1e6;
        c["combined_cap_usd"] = combinedCap;
        auto l = ai::loadKeyRingLedger(g_share.ledgerPath.toStdString());
        if (!l.ok()) {
            c["key_ring_error"] = l.error().code;
            reasons.push(Json("key ring: " + l.error().code));
        } else {
            const std::int64_t usedMicros = l.value().combinedSpentMicros() + l.value().combinedReservedMicros();
            const double used = static_cast<double>(usedMicros) / 1e6;
            c["combined_used_usd"] = used;
            c["combined_room_usd"] = std::max(0.0, combinedCap - used);
            if (usedMicros + runMicros > ai::kCombinedCapMicros)
                reasons.push(Json("budget.over_combined: the key ring's " + usd6(used) + " USD plus the run's worst case " + usd6(runWorst) + " USD exceeds the combined cap " +
                                  usd6(combinedCap) + " USD"));
        }
        if (g_profile) {  // MG-1079b: the profile's combined cap over its own share files, and its end
            std::int64_t profileMicros = 0;
            for (const auto& [name, sh] : g_profile->shares)
                profileMicros += spendTotalMicros(profileShareFileFor(g_share.ledgerPath, g_profile->profileId, name));
            c["budget_profile_sha256"] = g_profile->sha256;
            c["profile_combined_cap_usd"] = static_cast<double>(g_profile->combinedCapMicros) / 1e6;
            c["profile_used_usd"] = static_cast<double>(profileMicros) / 1e6;
            if (profileMicros + runMicros > g_profile->combinedCapMicros)
                reasons.push(Json("budget.over_combined: the budget profile's " + usd6(static_cast<double>(profileMicros) / 1e6) +
                                  " USD plus the run's worst case " + usd6(runWorst) + " USD exceeds its combined cap " +
                                  usd6(static_cast<double>(g_profile->combinedCapMicros) / 1e6) + " USD"));
            const bool ended = ai::keyRingHardStopReached(deadlineNowUtc(), g_profile->endUtc);
            c["hard_stop"] = g_profile->endUtc;
            c["hard_stop_reached"] = ended;
            if (ended) reasons.push(Json("budget.campaign_ended: the budget profile's end " + g_profile->endUtc + " has passed"));
            return c;
        }
        const bool stopped = ai::keyRingHardStopReached(deadlineNowUtc());
        c["hard_stop"] = std::string(ai::kKeyRingHardStopText);
        c["hard_stop_reached"] = stopped;
        if (stopped) reasons.push(Json(std::string("keyring.hard_stop: the hard stop of ") + ai::kKeyRingHardStopText + " has passed"));
    }
    return c;
}

// Writes <out>/dry-run.json, prints the per-cell and per-run worst cases and the verdict. 0 accepted, 3 refused.
Json spyJson() {
    const auto now = qt::transportCounters();
    Json s = Json::object();
    s["chain_builds"] = g_spy.chainBuilds.load();
    s["adapter_sends"] = g_spy.adapterSends.load();
    s["wire_sends"] = g_spy.wireSends.load();
    s["transport_attempts"] = static_cast<std::int64_t>(now.attempts - g_spy.base.attempts);
    s["host_lookups"] = static_cast<std::int64_t>(now.hostLookups - g_spy.base.hostLookups);
    s["network_objects"] = static_cast<std::int64_t>(now.networkObjects - g_spy.base.networkObjects);
    return s;
}
bool spyClean(const Json& s) {
    for (const auto& [k, v] : s.asObject())
        if (v.asInt() != 0) return false;
    return true;
}

int finishDryRun(const QString& outDir, Json j, const Json& cells, double runWorst, Json reasons, const std::string& provider, bool mock) {
    // MG-1078: a dry run that touched a chain, an adapter or the transport is a failure (real.dry_run_send, exit 3).
    const Json spy = spyJson();
    j["transport_spy"] = spy;
    if (!spyClean(spy)) {
        reasons.push(Json("real.dry_run_send: the dry run built a chain or sent a request"));
        j["code"] = "real.dry_run_send";
    }
    if (g_auth.isObject()) j["authorization"] = g_auth;
    j["schema"] = "mg.real.dry_run/1";
    j["mock"] = mock;
    j["sent"] = std::int64_t(0);
    j["assumptions"] = dryAssumptions();
    j["cells"] = cells;
    j["run_worst_usd"] = runWorst;
    j["caps"] = dryCaps(provider, runWorst, mock, reasons);
    if (j.contains("credit_gate")) {  // MG-1127 FR-005: the ring credit gate is one of the caps
        Json caps = j["caps"];
        caps["credit_gate"] = j["credit_gate"];
        Json moved = Json::object();
        for (const auto& [k, v] : j.asObject())
            if (k != "credit_gate") moved[k] = v;
        moved["caps"] = caps;
        j = moved;
    }
    if (g_share.allowanceMicros) {
        j["limits"] = limitReport();
        if (const std::string why = aboveAllowance(runWorst); !why.empty()) reasons.push(Json(why));
    }
    j["verdict"] = reasons.asArray().empty() ? "accepted" : "refused";
    j["reasons"] = reasons;
    j["utc"] = nowUtc();
    writeFile(QDir(outDir).filePath("dry-run.json"), j.dump());
    std::printf("real_validation %s --dry-run%s: nothing is sent\n", j["command"].asString().c_str(), mock ? " (mock)" : "");
    for (const auto& c : cells.asArray())
        std::printf("  cell %-40s requests %3lld worst_usd %.6f\n", c["cell"].asString().c_str(), static_cast<long long>(c["requests"].asInt()),
                    c["worst_usd"].asDouble());
    if (provider == "claude-cli") std::printf("  run worst_estimate_usd %.6f (API prices, not booked)\n", runWorst);  // MG-1216
    else std::printf("  run worst_usd %.6f\n", runWorst);
    const Json& caps = j["caps"];
    if (caps.contains("recorded_amounts")) std::printf("  cap %.6f USD; %s\n", caps["cap_usd"].asDouble(), caps["note"].asString().c_str());  // MG-5229
    else if (caps.contains("cap_usd"))
        std::printf("  cap %.6f USD, committed %.6f, room %.6f%s\n", caps["cap_usd"].asDouble(), caps["committed_usd"].asDouble(), caps["room_usd"].asDouble(),
                    caps.contains("combined_room_usd") ? (", combined room " + usd6(caps["combined_room_usd"].asDouble())).c_str() : "");
    std::printf("  verdict: %s\n", verdictLine(j["verdict"].asString(), caps.contains("recorded_amounts")).c_str());
    for (const auto& r : reasons.asArray()) std::printf("    - %s\n", r.asString().c_str());
    std::fflush(stdout);
    return reasons.asArray().empty() ? 0 : 3;
}

// ---------------- MG-1215..1219: the Claude Code CLI backend (`--backend cli`) ----------------
// Owner rulings 2026-12-11 (PM relay 17:40 EST, "yea approved as recommended"): Q2 only lanes started with an explicit
// --backend cli use the CLI, host and auth mode recorded, the in-app path never does; Q3 no dollar cap, per-cell turn and
// time caps, the lane stops at weekly usage +5 points or 85%; Q5 a separate arm, never pooled, the CLI version per cell;
// Q6 Claude Code's credentials are never read, copied or logged; Q7 transcripts only in out/ run folders, hashes
// recorded; Q8 the isolation flags and variables recorded on every cell. One run = one backend (a switch is a new
// invocation, announced by the lane: group D). Single-turn requests go through the provider factory's experiment_cli
// entry (MG-1208); tool loops run as one CLI process each through the MG-1212 runner and the MG-1210 bridge
// (`mg_real_run tool-bridge --pipe NAME`). Records: <out>/cli-cells.jsonl (mg.rv.cli_cell/1), the wire log (provider
// claude-cli, charged 0) and the result record's `cli` block. Spend files and the key ring are never touched.
struct CliBackend {
    bool mock = false;
    QString program, loopProgram, bridgeProgram;
    QStringList programArgs, loopProgramArgs, bridgeArgs;  // test seams (mock only)
    std::string cliVersion, binarySha256, authMode, preflightLine, supportSource = "default";
    ai::CliOptionalSupport support;
    bool listsResume = false;  // MG-4116: the recorded help lists --resume (a tool loop's final turn needs it)
    QString outDir;
    int attempt = 1;
    std::atomic<int> cells{0}, loops{0};
    // MG-1217 (owner Q3): the weekly usage stop (a lane-kept reading; start + 5 points or 85%) and the per-cell time cap.
    QString usageFile;
    std::optional<double> usageStart;
    std::optional<int> timeCap;
    double estimateUsd = 0;  // API-price estimate over the run's started cells (never booked)
    // Mock runs only (set by installCliMocks): the scripted answer of one single-turn request, and the fake tool-loop
    // script of one loop, both from the same scripted mock as the API backend's --mock yes runs (MG-1219 parity).
    std::function<std::string(const ai::StructuredRequest&)> mockSingle;
    std::function<Json(const ai::StructuredRequest&, const std::vector<ai::ClientTool>&, int budget)> mockLoop;
};
std::string g_mockAnswerModel;      // mgrv::testing::setMockAnswerModel (tests only)
std::unique_ptr<CliBackend> g_cli;  // set for --backend cli runs only (reset by every run)
std::string g_backend = "api";
std::optional<int> g_loopBudget;  // --loop-turn-budget
int g_attempt = 1;  // MG-1218: --attempt
std::shared_ptr<Checkpoint> g_cliCheckpoint;  // MG-1218: the run's --checkpoint, for the CLI tool-loop units
void installCliMocks(CliBackend& c, const std::string& script);  // defined after the scripted mock adapter

// The fixed isolation flags of every CLI cell (research amendment v2 section 3, owner Q8), as group A's command line
// has them; the tool-loop runner (group B) gets the ones its own argv lacks as extra arguments.
const std::vector<std::string>& cliIsolationFlagText() {
    static const std::vector<std::string> k = {"--tools \"\"", "--setting-sources project,local", "--settings " + ai::cliSettingsJson(),
                                               "--disable-slash-commands", "--disallowedTools Skill,Agent", "--permission-mode dontAsk",
                                               "--no-session-persistence", "--strict-mcp-config", "--verbose", "--include-hook-events"};
    return k;
}
const std::vector<std::string>& cliLoopExtraArgs() {
    static const std::vector<std::string> k = {"--include-hook-events", "--tools", "", "--setting-sources", "project,local", "--settings",
                                               ai::cliSettingsJson(), "--disable-slash-commands", "--disallowedTools", "Skill,Agent",
                                               "--permission-mode", "dontAsk", "--no-session-persistence"};
    return k;
}
Json cliIsolationJson() {
    Json flags = Json::array();
    for (const auto& f : cliIsolationFlagText()) flags.push(Json(f));
    Json vars = Json::array();
    for (const auto& [k, v] : ai::cliIsolationVariables()) vars.push(Json(k));
    Json j = Json::object();
    j["flags"] = flags;
    j["variables"] = vars;
    return j;
}
Json cliDivergences(bool loop) {
    Json d = Json::object();
    d["sampling"] = "not_controlled";
    d["system_prompt"] = "replaced_best_effort (Claude Code may add its own instructions)";
    d["caching"] = "cli_own";
    d["thinking"] = "cli_own";
    d["cost"] = "estimate_subscription (not billed per token; never booked to the key ring)";
    d["transcript"] = "hashes only in the records";
    d["turns"] = loop ? "one CLI process per tool loop" : "single";
    if (loop) {
        d["invoker"] = "interim (group B process invoker)";
        d["resume"] = "per loop, not turn-replayable";
    }
    return d;
}
// Mock runs only: the variables the fake programs read (never a real run, never a credential-named variable).
ai::EnvMap cliMockEnv() {
    ai::EnvMap m;
    if (!g_cli || !g_cli->mock) return m;
    for (const auto& [k, v] : qt::processEnvironmentMap())
        if ((k.rfind("FAKE_CLAUDE_", 0) == 0 || k.rfind("MG_FAKE_CLAUDE_", 0) == 0) && !ai::isCredentialVariable(k)) m[k] = v;
    return m;
}
QString cliFakeDir() { return QDir(g_cli->outDir).filePath("cli-fake"); }
// MG-1217: the lane-kept weekly usage reading (mg.cli_usage_reading/1); nullopt when unreadable or malformed.
inline constexpr double kCliUsageCeiling = 85.0, kCliUsageDelta = 5.0;
std::optional<double> readCliUsage(const QString& path) {
    QFile f(path);
    if (path.isEmpty() || !f.open(QIODevice::ReadOnly) || f.size() > 65536) return std::nullopt;
    auto j = Json::parse(f.readAll().toStdString());
    if (!j.ok() || !j.value().isObject() || !j.value()["weekly_used_percent"].isNumber()) return std::nullopt;
    const double v = j.value()["weekly_used_percent"].asDouble();
    if (!(v >= 0.0 && v <= 100.0)) return std::nullopt;
    return v;
}
// Before every CLI cell: nullopt = go (the reading, or none without usage options, is in `reading`); otherwise the
// failure code (cli.usage_stop | cli.usage_unknown). A stop halts the run and writes a wire event; nothing is started.
std::optional<ai::ProviderFailure> cliUsageGate(const std::shared_ptr<WireState>& wire, std::optional<double>& reading) {
    reading.reset();
    if (!g_cli || !g_cli->usageStart) return std::nullopt;
    reading = readCliUsage(g_cli->usageFile);
    std::string reason;
    if (!reading) reason = "unknown";
    else if (*reading >= kCliUsageCeiling) reason = "ceiling";
    else if (*reading >= *g_cli->usageStart + kCliUsageDelta) reason = "delta";
    if (reason.empty()) return std::nullopt;
    const std::string code = reason == "unknown" ? "cli.usage_unknown" : "cli.usage_stop";
    std::lock_guard<std::mutex> lk(wire->m);
    if (!wire->halted) {
        wire->halted = true;
        wire->haltReason = code;
        Json e = Json::object();
        e["event"] = "usage_stop";
        e["code"] = code;
        e["reason"] = reason;
        e["reading"] = reading ? Json(*reading) : Json();
        e["start"] = *g_cli->usageStart;
        e["utc"] = nowUtc();
        recordLine(wire->wireLog, e);
    }
    std::fprintf(stderr, "blocked: %s (%s): weekly usage %s, lane start %.2f; no CLI cell starts\n", code.c_str(), reason.c_str(),
                 reading ? usd6(*reading).c_str() : "unreadable", *g_cli->usageStart);
    return ai::makeFailure(ai::FailureKind::LimitExceeded, code, "the CLI lane's weekly usage stop (" + reason + "); nothing was started");
}
// MG-1217: one cli-usage.jsonl row per started CLI cell (estimate only; spend files and the key ring are never touched).
void appendCliUsage(const std::string& key, const std::string& kind, bool ok, const ai::TokenUsage& u, const std::string& model,
                    const std::optional<double>& reading) {
    double est = 0;
    if (const auto p = claudePrice(model))
        est = (static_cast<double>(u.inputTokens) * p->in + static_cast<double>(u.outputTokens) * p->out +
               static_cast<double>(u.cacheCreationInputTokens) * p->cacheWrite + static_cast<double>(u.cacheReadInputTokens) * p->cacheRead) / 1e6;
    Json r = Json::object();
    r["schema"] = "mg.rv.cli_usage/1";
    r["key"] = key;
    r["kind"] = kind;
    r["ok"] = ok;
    r["model"] = model;
    r["input_tokens"] = u.inputTokens;
    r["output_tokens"] = u.outputTokens;
    r["cache_creation_tokens"] = u.cacheCreationInputTokens;
    r["cache_read_tokens"] = u.cacheReadInputTokens;
    r["usage_source"] = u.reported ? "cli_reported" : "not_reported";
    r["estimate_usd_api_prices"] = est;
    r["label"] = "estimate: subscription";
    r["cost_basis"] = "estimate_subscription";
    r["charged_usd"] = 0.0;
    r["weekly_used_percent"] = reading ? Json(*reading) : Json();
    r["usage_start"] = g_cli->usageStart ? Json(*g_cli->usageStart) : Json();
    r["attempt"] = g_cli->attempt;
    r["mock"] = g_cli->mock;
    r["utc"] = nowUtc();
    {
        static std::mutex m;
        std::lock_guard<std::mutex> lk(m);
        g_cli->estimateUsd += est;
        recordLine(QDir(g_cli->outDir).filePath("cli-usage.jsonl"), r);
    }
}
Json cliCaps(int turnCap, int timeoutSeconds, int outputCap) {
    Json c = Json::object();
    c["turn_cap"] = turnCap;
    c["time_cap_seconds"] = g_cli->timeCap.value_or(timeoutSeconds);
    c["output_cap_tokens"] = outputCap;
    return c;
}
void appendCliCell(Json rec) {
    rec["schema"] = "mg.rv.cli_cell/1";
    rec["backend"] = "cli";
    rec["arm"] = "cli";
    rec["mock"] = g_cli->mock;
    rec["cli_version"] = g_cli->cliVersion;
    rec["binary_sha256"] = g_cli->binarySha256;
    rec["auth_mode"] = g_cli->authMode;
    rec["isolation"] = cliIsolationJson();
    {  // MG-4369: Claude Code's own repeats beside isolation, when the cell was measured (absent = not measured)
        const Json& seen = rec;
        // a copy, taken before rec changes: a single cell's record, or a tool loop's record
        const Json repeats = seen["cell"]["repeats"].isObject() ? seen["cell"]["repeats"] : seen["loop"]["repeats"];
        if (repeats.isObject()) rec["repeats"] = repeats;
        if (const std::string said = ai::cliRepeatsSentence(ai::cliRepeatLinesFromJson(repeats)); !said.empty()) {
            std::printf("cli cell %s: %s\n", seen["key"].asString().c_str(), said.c_str());  // the lane's report, plain words
            std::fflush(stdout);
        }
        if (g_cliCheckpoint && g_cliCheckpoint->resumedOnNewBuild) rec["resumed_on_new_build"] = true;
    }
    rec["attempt"] = g_cli->attempt;
    rec["utc"] = nowUtc();
    ++g_cli->cells;
    recordLine(QDir(g_cli->outDir).filePath("cli-cells.jsonl"), rec);
}
// The result record's `cli` block (FR-010): file name only, never a folder.
Json cliRunJson() {
    Json j = Json::object();
    j["program"] = QFileInfo(g_cli->program).fileName().toStdString();
    j["binary_sha256"] = g_cli->binarySha256;
    j["cli_version"] = g_cli->cliVersion;
    j["auth_mode"] = g_cli->authMode;
    j["isolation"] = cliIsolationJson();
    j["repeats"] = ai::cliRepeatsPlanJson();  // MG-4369: 0 asked for, not confirmed
    if (g_cliCheckpoint && g_cliCheckpoint->resumedOnNewBuild) j["resumed_on_new_build"] = true;
    j["cells"] = g_cli->cells.load();
    j["loops"] = g_cli->loops.load();
    j["arm"] = "cli";
    j["pooled_with_api"] = false;
    j["mock"] = g_cli->mock;
    j["attempt"] = g_cli->attempt;
    j["estimate_usd_api_prices"] = g_cli->estimateUsd;  // MG-1217: never booked
    if (g_cliCheckpoint) {  // MG-1218
        j["loops_replayed"] = g_cliCheckpoint->loopsReplayed;
        j["loops_uncertain"] = g_cliCheckpoint->loopsUncertain;
        j["loops_refused"] = g_cliCheckpoint->loopsRefused;
    }
    j["cost_basis"] = "estimate_subscription";
    if (g_cli->usageStart) j["usage_start"] = *g_cli->usageStart;
    if (g_cli->timeCap) j["time_cap_seconds"] = *g_cli->timeCap;
    Json fs = Json::object();
    fs["max_turns"] = g_cli->support.maxTurns;
    fs["effort"] = g_cli->support.effort;
    fs["source"] = g_cli->supportSource;
    j["flag_support"] = fs;
    return j;
}

std::optional<std::int64_t> strictInt(const Args& a, const std::string& key, std::int64_t lo, std::int64_t hi) {
    const QString v = a.get(key);
    bool ok = !v.isEmpty() && v.size() <= 9;
    for (const QChar c : v) ok = ok && c >= '0' && c <= '9';
    const qlonglong n = ok ? v.toLongLong(&ok) : 0;
    if (!ok || n < lo || n > hi) return std::nullopt;
    return n;
}

// MG-4538: the stand-ins for claude carry this mark in their program file (cli_bridge/claude_stand_in.h). The file is only
// read, never started, to find out.
bool isClaudeStandIn(const QString& program) {
    QFile f(program);
    if (!f.open(QIODevice::ReadOnly)) return false;
    const QByteArray mark(clibridge::kClaudeStandInMark);
    QByteArray tail;
    while (!f.atEnd()) {
        const QByteArray block = tail + f.read(1 << 20);
        if (block.contains(mark)) return true;
        tail = block.right(mark.size() - 1);
    }
    return false;
}

// Parses --backend and the CLI options (contract specs/1215-mg-1215-rv-backend-option/contracts/options.md) and runs
// the MG-1209 auth preflight. 0 = go on; 2 usage; 3 refused. Prints nothing secret: variable names only.
int parseBackend(const Args& a, const std::string& cmd) {
    g_cli.reset();
    g_backend = "api";
    g_loopBudget.reset();
    static const char* kCliOnly[] = {"cli-program", "cli-version", "cell-time-cap", "usage-file", "usage-start", "cli-help", "cli-program-args", "cli-loop-program", "cli-loop-program-args",
                                     "cli-bridge-program", "cli-bridge-args"};
    const QString b = a.get("backend", "api");
    if (b != "api" && b != "cli") {
        std::fprintf(stderr, "real.backend_invalid: --backend api|cli (got '%s'); nothing was done\n", b.toStdString().c_str());
        return 2;
    }
    if (a.v.count("loop-turn-budget")) {
        const bool aisong = cmd == "aisong";
        const auto n = strictInt(a, "loop-turn-budget", aisong ? orch::kMinRoleToolTurns : 1, aisong ? orch::kMaxRoleToolTurns : 32);
        if (!n) {
            std::fprintf(stderr, "usage: --loop-turn-budget N (%s)\n", aisong ? "2..8 role tool turns for aisong" : "1..32");
            return 2;
        }
        g_loopBudget = static_cast<int>(*n);
    }
    // MG-1218: --attempt N (1..99, default 1) on both backends; the lane numbers attempts, never this tool.
    g_attempt = 1;
    if (a.v.count("attempt")) {
        const auto n = strictInt(a, "attempt", 1, 99);
        if (!n) {
            std::fprintf(stderr, "usage: --attempt N (1..99; a rerun of the same cell is the next attempt in a new folder)\n");
            return 2;
        }
        g_attempt = static_cast<int>(*n);
    }
    if (b == "api") {
        for (const char* k : kCliOnly)
            if (a.v.count(k)) {
                std::fprintf(stderr, "real.backend_options: --%s belongs to --backend cli; nothing was done\n", k);
                return 2;
            }
        return 0;
    }
    if (cmd != "fullsong" && cmd != "aisong") {
        std::fprintf(stderr, "real.backend_unsupported: real_validation %s runs on the API backend only; nothing was done\n", cmd.c_str());
        return 2;
    }
    for (const char* k : {"share", "key-file", "key-ring-ledger", "budget-profile"})
        if (a.v.count(k)) {
            std::fprintf(stderr, "real.backend_options: --%s is an API-backend option (no API key, share or key ring is used with --backend cli); "
                                 "nothing was done\n", k);
            return 2;
        }
    if (a.get("provider") != "claude") {
        std::fprintf(stderr, "real.backend_options: --backend cli needs --provider claude; nothing was done\n");
        return 2;
    }
    auto c = std::make_unique<CliBackend>();
    c->mock = a.get("mock") == "yes";
    for (const char* k : {"cli-program-args", "cli-loop-program", "cli-loop-program-args", "cli-bridge-program", "cli-bridge-args"})
        if (!c->mock && a.v.count(k)) {
            std::fprintf(stderr, "usage: --%s is a test seam of --mock yes runs\n", k);
            return 2;
        }
    c->program = a.get("cli-program");
    if (c->program.isEmpty() || !QFileInfo(c->program).isFile()) {
        std::fprintf(stderr, "real.cli_program: --cli-program must name the claude executable file; nothing was started\n");
        return 2;
    }
    // MG-4538: a mock run needs no approval, so it may start the project's stand-ins only, never the real program.
    if (c->mock && a.get("dry-run") != "yes" && a.get("preflight") != "yes")
        for (const QString& p : {c->program, a.get("cli-loop-program"), a.get("cli-bridge-program")})
            if (!p.isEmpty() && !isClaudeStandIn(p)) {
                std::fprintf(stderr, "real.cli_program: a --mock yes run starts only the project's stand-in programs; nothing was started\n");
                return 2;
            }
    const std::string version = a.get("cli-version").trimmed().toStdString();
    bool versionOk = !version.empty() && version.size() <= 200;
    for (const char ch : version) versionOk = versionOk && ch >= 0x20 && ch < 0x7f;
    if (!versionOk) {
        std::fprintf(stderr, "real.cli_version: --cli-version TEXT (the `claude --version` text the lane recorded; at most 200 printable "
                             "characters); the CLI is never run to ask\n");
        return 2;
    }
    auto split = [](const QString& v) { return v.split(',', Qt::SkipEmptyParts); };
    c->programArgs = split(a.get("cli-program-args"));
    c->loopProgram = a.get("cli-loop-program");
    c->loopProgramArgs = split(a.get("cli-loop-program-args"));
    c->bridgeProgram = a.get("cli-bridge-program");
    c->bridgeArgs = split(a.get("cli-bridge-args"));
    c->cliVersion = version;
    // MG-4116 FR-005: without a recorded help text no optional flag is passed (the parent enforces the turn cap and
    // effort is recorded not controlled), and the flag source says no help was read.
    c->support.maxTurns = false;
    c->support.helpNotAsked = true;  // said openly: the flag source below names it in every record
    c->supportSource = "no help read";
    if (a.v.count("cli-help")) {
        QFile hf(a.get("cli-help"));
        if (!hf.open(QIODevice::ReadOnly) || hf.size() > (1 << 20)) {
            std::fprintf(stderr, "usage: --cli-help FILE (the recorded `claude --help` text, at most 1 MiB)\n");
            return 2;
        }
        const QByteArray help = hf.readAll();
        const auto report = ai::checkCliHelp(std::string_view(help.constData(), static_cast<std::size_t>(help.size())), c->mock, version);
        if (!report.ok) {
            std::string missing;
            for (const auto& m : report.missingRequired) missing += (missing.empty() ? "" : ", ") + m;
            std::fprintf(stderr, "blocked: real.cli_flags: the recorded help text lacks required flags (%s); nothing was started\n", missing.c_str());
            return 3;
        }
        c->support = ai::cliOptionalSupport(report);
        c->supportSource = "help_file";
        c->listsResume = ai::cliHelpListsFlag(std::string_view(help.constData(), static_cast<std::size_t>(help.size())), "--resume");
    }
    c->binarySha256 = qt::cliBinarySha256(c->program);
    c->support.programSha256 = c->binarySha256;  // MG-4116: the recorded help counts for the program file of this run's start
    const ai::CliPreflight pf = ai::cliAuthPreflight(qt::processEnvironmentMap(), ai::EnvMap{}, version, c->binarySha256);
    if (!pf.ok) {
        std::string names;
        for (const auto& n : pf.offending) names += (names.empty() ? "" : ", ") + n;
        std::fprintf(stderr, "blocked: cli.api_key_env: API-key variables are set (%s); a CLI run uses the subscription only; nothing was started\n",
                     names.c_str());
        if (!a.get("out").isEmpty()) {
            QDir().mkpath(a.get("out"));
            Json j = Json::object();
            j["schema"] = "mg.rv.cli_preflight_refused/1";
            j["code"] = "cli.api_key_env";
            Json vs = Json::array();
            for (const auto& n : pf.offending) vs.push(Json(n));
            j["variables"] = vs;  // names only, never values (owner Q6)
            j["utc"] = nowUtc();
            writeFile(QDir(a.get("out")).filePath("cli-preflight-refused.json"), j.dump());
        }
        return 3;
    }
    // MG-1217 (owner Q3): the weekly usage stop needs the lane's reading on a real CLI run; a start or reading at the
    // ceiling refuses before anything starts. The per-cell time cap (30..3600 s).
    if (a.v.count("usage-file") != a.v.count("usage-start") || (!c->mock && !a.v.count("usage-start"))) {
        std::fprintf(stderr, "usage: --backend cli needs --usage-file FILE and --usage-start PCT together (required on a real CLI run: the "
                             "weekly usage stop, owner Q3)\n");
        return 2;
    }
    if (a.v.count("usage-start")) {
        bool okNum = false;
        const double start = a.get("usage-start").toDouble(&okNum);
        if (!okNum || !(start >= 0.0 && start <= 100.0)) {
            std::fprintf(stderr, "usage: --usage-start PCT (0..100, the weekly usage percent when the lane started)\n");
            return 2;
        }
        c->usageFile = a.get("usage-file");
        c->usageStart = start;
        const auto now = readCliUsage(c->usageFile);
        if (start >= kCliUsageCeiling || (now && *now >= kCliUsageCeiling)) {
            std::fprintf(stderr, "blocked: cli.usage_stop (ceiling): weekly usage is at or above %.0f%%; nothing was started\n", kCliUsageCeiling);
            return 3;
        }
    }
    if (a.v.count("cell-time-cap")) {
        const auto t = strictInt(a, "cell-time-cap", 30, 3600);
        if (!t) {
            std::fprintf(stderr, "usage: --cell-time-cap SECONDS (30..3600, the wall clock of each CLI process)\n");
            return 2;
        }
        c->timeCap = static_cast<int>(*t);
    }
    c->authMode = pf.authMode;
    c->preflightLine = pf.logLine;
    c->outDir = a.get("out");
    c->attempt = g_attempt;
    if (c->mock) installCliMocks(*c, a.get("mock-script", "ok").toStdString());
    g_cli = std::move(c);
    g_backend = "cli";
    std::printf("%s\n", g_cli->preflightLine.c_str());
    return 0;
}

// FR-008: the backend line on stdout, once per run before the first send; a CLI run also writes it as a wire event (an
// API run's wire log is unchanged, FR-012).
void announceBackend(const QString& wireLog) {
    std::printf("backend: %s\n", g_backend.c_str());
    std::fflush(stdout);
    if (wireLog.isEmpty() || !g_cli) return;
    Json e = Json::object();
    e["event"] = "backend";
    e["backend"] = g_backend;
    if (g_cli) e["preflight"] = g_cli->preflightLine;
    e["utc"] = nowUtc();
    recordLine(wireLog, e);
}

// The single-turn CLI cell guard (directly around the MG-1208 adapter): the run's wire guard (provider claude-cli, so no
// spend file and no worst-case booking), the mock fixture of the fake, and one cli-cells.jsonl record per request.
class CliCellGuard : public ai::ModelProvider {
public:
    CliCellGuard(ai::ModelProvider& adapter, std::shared_ptr<WireState> wire) : adapter_(adapter), wire_(wire), guard_(adapter, std::move(wire)) {}
    std::string name() const override { return guard_.name(); }
    bool isMock() const override { return guard_.isMock(); }
    ai::ProviderCapabilities capabilities() const override { return guard_.capabilities(); }
    void cancel() override { guard_.cancel(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        std::optional<double> reading;
        if (auto stop = cliUsageGate(wire_, reading)) return ai::failedResponse(*this, *stop);  // MG-1217: nothing started
        if (g_cli->mock && g_cli->mockSingle) writeMockFixture(req);
        ai::StructuredResponse r = guard_.send(req);
        Json rec = Json::object();
        rec["kind"] = "request";
        rec["key"] = cellKeyOf(req);
        rec["ok"] = r.ok;
        rec["failure_code"] = r.ok ? std::string() : r.failure.code;
        rec["started"] = r.ok || !ai::failedBeforeSending(r.failure);
        auto* check = dynamic_cast<ai::PrivateGateProvider*>(&adapter_);  // MG-4338: the private check sits around the adapter
        if (auto* cli = dynamic_cast<qt::ClaudeCodeCliProvider*>(check ? &check->inner() : &adapter_); cli && rec["started"].asBool()) rec["cell"] = cli->lastCellRecord();
        rec["caps"] = cliCaps(1, capTimeout_, req.maxTokens);
        rec["cli_divergences"] = cliDivergences(false);
        appendCliCell(rec);
        if (rec["started"].asBool()) appendCliUsage(rec["key"].asString(), "request", r.ok, r.usage, req.model, reading);
        return r;
    }

private:
    static std::string cellKeyOf(const ai::StructuredRequest& req) {
        if (req.turns.empty()) return "request";
        auto j = Json::parse(req.turns.front().text);
        if (j.ok() && j.value().isObject() && j.value()["task"].isString()) return planKeyOf(j.value()["task"].asString());
        return "request";
    }
    void writeMockFixture(const ai::StructuredRequest& req) {
        const std::string text = g_cli->mockSingle(req);
        const std::string model = !g_mockAnswerModel.empty() ? g_mockAnswerModel : req.model.empty() ? std::string("claude-opus-5-5") : req.model;
        const std::string session = "mock-cli-" + std::to_string(g_cli->cells.load() + 1);
        Json init = Json::object();
        init["type"] = "system";
        init["subtype"] = "init";
        init["session_id"] = session;
        init["model"] = model;
        init["tools"] = Json::array();
        init["mcp_servers"] = Json::array();
        init["plugins"] = Json::array();
        init["apiKeySource"] = "none";
        init["claude_code_version"] = "0.0.0-fake";
        init["permissionMode"] = "dontAsk";
        Json usage = Json::object();
        usage["input_tokens"] = 100;
        usage["output_tokens"] = 20;
        usage["cache_creation_input_tokens"] = 0;
        usage["cache_read_input_tokens"] = 0;
        Json block = Json::object();
        block["type"] = "text";
        block["text"] = text;
        Json content = Json::array();
        content.push(block);
        Json msg = Json::object();
        msg["id"] = "msg_" + session;
        msg["type"] = "message";
        msg["role"] = "assistant";
        msg["model"] = model;
        msg["content"] = content;
        msg["stop_reason"] = "end_turn";
        msg["usage"] = usage;
        Json asst = Json::object();
        asst["type"] = "assistant";
        asst["session_id"] = session;
        asst["message"] = msg;
        Json res = Json::object();
        res["type"] = "result";
        res["subtype"] = "success";
        res["is_error"] = false;
        res["num_turns"] = 1;
        res["result"] = text;
        res["session_id"] = session;
        res["total_cost_usd"] = 0.0012;
        res["usage"] = usage;
        res["stop_reason"] = "end_turn";
        QDir().mkpath(cliFakeDir());
        writeFile(QDir(cliFakeDir()).filePath("fixture.jsonl"), init.dump() + "\n" + asst.dump() + "\n" + res.dump() + "\n");
    }
public:
    int capTimeout_ = 300;

private:
    ai::ModelProvider& adapter_;
    std::shared_ptr<WireState> wire_;
    WireGuard guard_;
};
std::unique_ptr<ai::ModelProvider> makeCliGuard(ai::ModelProvider& adapter, std::shared_ptr<WireState> wire, int timeoutSeconds) {
    auto g = std::make_unique<CliCellGuard>(adapter, std::move(wire));
    g->capTimeout_ = timeoutSeconds;
    return g;
}

// The MG-1208 adapter configuration of a CLI run (ChainBuilder uses it instead of the Claude API configuration).
qt::ClaudeCodeCliConfig cliAdapterConfig(const std::string& model, int maxTokens, const QString& effort, int timeoutSeconds, bool consentDenied) {
    const CliBackend& c = *g_cli;
    qt::ClaudeCodeCliConfig cfg;
    cfg.run.program = c.program;
    cfg.run.programPrefixArgs = c.programArgs;
    cfg.run.cliVersion = c.cliVersion;
    cfg.run.timeoutMs = std::max(1, c.timeCap.value_or(timeoutSeconds)) * 1000;  // MG-1217: the per-cell time cap
    cfg.run.idleTimeoutMs = std::min(cfg.run.timeoutMs, 120000);
    cfg.run.extraEnv = cliMockEnv();
    if (c.mock) cfg.run.extraEnv["FAKE_CLAUDE_FIXTURE"] = QDir(QDir(c.outDir).filePath("cli-fake")).filePath("fixture.jsonl").toStdString();
    cfg.model = QString::fromStdString(model);
    cfg.maxTokens = maxTokens;
    cfg.maxTurns = 1;  // single-turn requests: no tools, one turn
    cfg.effort = effort;
    cfg.support = c.support;
    cfg.consent = [consentDenied] { return !consentDenied; };  // the lane's explicit --backend cli is the consent (Q2)
    cfg.fake = c.mock;
    cfg.authMode = c.authMode;
    cfg.cliVersion = c.cliVersion;
    cfg.binarySha256 = c.binarySha256;
    return cfg;
}

// MG-1216: the no-send CLI plan of a dry run: the single-turn command line (MG-1206 builder, the system prompt a
// placeholder), the loop command template (the MG-1212 runner's order plus the isolation extras), the bridge wiring and
// the lane's recorded facts. Builds strings only: no chain, no process, no file.
Json cliDryPlan(const std::string& model, const QString& effort, bool loops, int loopBudget) {
    const CliBackend& c = *g_cli;
    static const std::string kPromptPlaceholder = "<system prompt: per request, sha256 recorded at run time>";
    Json plan = Json::object();
    ai::CliInvocation inv;
    inv.model = model;
    inv.systemPrompt = kPromptPlaceholder;
    inv.maxTurns = 1;
    inv.effort = effort.toStdString();
    inv.support = c.support;
    const auto built = ai::buildCliArgs(inv);
    Json st = Json::object();
    Json argv = Json::array();
    argv.push(Json(QFileInfo(c.program).fileName().toStdString()));
    if (built.args) {
        for (const auto& x : built.args->args) argv.push(Json(x));
        st["max_turns_control"] = built.args->maxTurnsControl;
        st["effort_control"] = built.args->effortControl;
    } else {
        st["refused"] = built.failure.code;
    }
    st["argv"] = argv;
    plan["single_turn"] = st;
    if (loops) {
        Json lp = Json::object();
        Json t = Json::array();
        const QString prog = c.loopProgram.isEmpty() ? c.program : c.loopProgram;
        t.push(Json(QFileInfo(prog).fileName().toStdString()));
        for (const char* x : {"-p", "--output-format", "stream-json", "--verbose", "--model"}) t.push(Json(x));
        t.push(Json(model));
        if (c.support.maxTurns) {
            t.push(Json("--max-turns"));
            t.push(Json(std::to_string(loopBudget)));
        }
        lp["max_turns_control"] = c.support.maxTurns ? "passed" : "enforced_by_parent";  // MG-4116
        t.push(Json("--system-prompt"));
        t.push(Json(kPromptPlaceholder));
        t.push(Json("--mcp-config"));
        t.push(Json("<cell folder>/mcp.json"));
        t.push(Json("--strict-mcp-config"));
        t.push(Json("--allowedTools"));
        t.push(Json("<the cell's tools>"));
        for (const auto& x : cliLoopExtraArgs()) t.push(Json(x));
        lp["argv_template"] = t;
        Json br = Json::object();
        br["program"] = c.bridgeProgram.isEmpty() ? QFileInfo(QCoreApplication::applicationFilePath()).fileName().toStdString()
                                                  : QFileInfo(c.bridgeProgram).fileName().toStdString();
        Json ba = Json::array();
        if (c.bridgeProgram.isEmpty()) ba.push(Json("tool-bridge"));
        else
            for (const auto& x : c.bridgeArgs) ba.push(Json(x.toStdString()));
        ba.push(Json("--pipe"));
        ba.push(Json("<per loop>"));
        br["args"] = ba;
        lp["bridge"] = br;
        lp["mcp_server"] = clibridge::kBridgeServerName;
        plan["loop"] = lp;
    }
    plan["isolation"] = cliIsolationJson();
    plan["repeats"] = ai::cliRepeatsPlanJson();  // MG-4369: beside isolation, never in it
    plan["preflight"] = c.preflightLine;
    Json fs = Json::object();
    fs["source"] = c.supportSource;
    fs["max_turns"] = c.support.maxTurns;
    fs["effort"] = c.support.effort;
    plan["flag_support"] = fs;
    plan["cli_version"] = c.cliVersion;
    plan["binary_sha256"] = c.binarySha256;
    plan["auth_mode"] = c.authMode;
    plan["estimate_basis"] = "api_prices_worst_case";
    if (c.usageStart) {  // MG-1217: the weekly usage stop of the lane
        Json u = Json::object();
        u["file"] = QFileInfo(c.usageFile).fileName().toStdString();
        u["start"] = *c.usageStart;
        const auto now = readCliUsage(c.usageFile);
        u["reading"] = now ? Json(*now) : Json();
        u["stop_at"] = std::min(kCliUsageCeiling, *c.usageStart + kCliUsageDelta);
        plan["usage_stop"] = u;
    }
    plan["mock"] = c.mock;
    return plan;
}
Json cliToolNames(const std::vector<std::string>& tools) {
    Json t = Json::array();
    for (const auto& x : tools) t.push(Json(clibridge::cliToolName(x)));
    return t;
}

// One tool loop as one CLI process (MG-1212 runner, MG-1210 bridge). Wire dispatch/result lines like a request (charged
// 0), one cli-cells.jsonl record (the runner's record with the census, the loop budget pair, the divergences). A CLI
// failure stops the run like any provider failure (no automatic resend).
ai::ToolLoopResult runCliLoopCell(const std::string& key, const ai::StructuredRequest& req, const std::vector<ai::ClientTool>& tools,
                                  const ai::ToolLoopOptions& opts, const std::shared_ptr<WireState>& wire, const std::string& model, int timeoutSeconds) {
    CliBackend& c = *g_cli;
    ai::ToolLoopResult halted;
    std::string id;
    // MG-1218: one checkpoint unit per loop. A saved answer to the same request is served by re-running its recorded tool
    // calls through this run's handlers (staged state rebuilt offline); a loop dispatched earlier without an answer is
    // uncertain and never restarted; nothing starts in either case.
    const std::shared_ptr<Checkpoint> cp = g_cliCheckpoint;
    std::string cpKey, reqHash;
    if (cp) {
        std::string names;
        for (const auto& t : tools) names += t.definition.name + ",";
        reqHash = ai::requestHash(req) + ":" + QCryptographicHash::hash(QByteArray::fromStdString(names), QCryptographicHash::Sha256).toHex().toStdString();
        std::lock_guard<std::mutex> lk(cp->m);
        cpKey = "loop:" + key + "#" + std::to_string(++cp->loopOrdinals[key]);
        auto note = [&](const char* ev) {
            Json n = Json::object();
            n["event"] = ev;
            n["key"] = cpKey;
            n["utc"] = nowUtc();
            stampRequest(n, cpKey);  // MG-2775
            recordLine(wire->wireLog, n);
        };
        if (auto it = cp->loopAnswers.find(cpKey); it != cp->loopAnswers.end()) {
            const Json& sv = it->second;
            if (sv["request_hash"].asString() != reqHash) {
                ++cp->loopsRefused;
                note("replay_refused");
                halted.ok = false;
                halted.failure = ai::makeFailure(ai::FailureKind::InvalidRequest, "real.replay_diverged",
                                                 "the loop differs from the one the saved answer for " + cpKey + " belongs to; not served and not started");
                return halted;
            }
            ++cp->loopsReplayed;
            note("loop_replayed");
            ai::ToolLoopResult rr;
            for (const auto& call : sv["tool_calls"].asArray())
                for (const auto& t : tools)
                    if (t.definition.name == call["name"].asString()) {
                        t.handler(call["input"]);
                        ++rr.toolCallsExecuted;
                    }
            rr.ok = sv["ok"].asBool();
            rr.text = sv["text"].asString();
            rr.stopReasonRaw = sv["stop_reason"].asString();
            rr.stopReason = ai::parseStopReason(rr.stopReasonRaw);
            rr.iterations = static_cast<int>(sv["iterations"].asInt());
            rr.replayedTurns = rr.iterations;
            if (!rr.ok) {
                rr.failure = ai::makeFailure(ai::FailureKind::LimitExceeded, sv["failure_code"].asString(), "replayed loop outcome");
                rr.failure.requestLeft = true;  // MG-3020: the first run sent it
            }
            return rr;
        }
        if (cp->mayStarted(cpKey)) {
            ++cp->loopsUncertain;
            note("uncertain_not_resent");
            halted.ok = false;
            halted.failure = shownRefusal("real.uncertain", std::string("an earlier process started this CLI loop without a saved answer; not restarted; ") +
                                                                kUncertainNextStep);
            return halted;
        }
    }
    // MG-4116: the recorded help belongs to the program file of the run's start; an updated program starts nothing.
    if (c.support.helpRead && c.loopProgram.isEmpty() && qt::cliBinarySha256(c.program) != c.support.programSha256) {
        halted.ok = false;
        halted.failure = ai::cliProgramChangedRefusal(true);
        Json rec = Json::object();  // the refused loop is in the records, as a refused request is
        rec["kind"] = "loop";
        rec["key"] = key;
        rec["ok"] = false;
        rec["failure_code"] = halted.failure.code;
        rec["started"] = false;
        appendCliCell(rec);
        std::lock_guard<std::mutex> lk(wire->m);
        if (!wire->halted) {  // the run stops with this reason (exit 3); the parts before it are kept
            wire->halted = true;
            wire->haltReason = halted.failure.code;
        }
        return halted;
    }
    std::optional<double> reading;
    if (auto stop = cliUsageGate(wire, reading)) {  // MG-1217: the weekly usage stop; nothing started
        halted.ok = false;
        halted.failure = *stop;
        return halted;
    }
    {
        std::unique_lock<std::mutex> lk(wire->m, std::defer_lock), cpLock;
        if (cp) {
            cpLock = std::unique_lock<std::mutex>(cp->m, std::defer_lock);
            std::lock(lk, cpLock);
        } else {
            lk.lock();
        }
        if (wire->halted) {
            halted.ok = false;
            halted.failure = ai::makeFailure(ai::FailureKind::LimitExceeded, "real.halted", "an earlier failure stopped this run; nothing was started");
            return halted;
        }
        const auto notRecorded = [&]() {  // MG-1134 FR-019: no start without its lines on disk
            wire->halted = true;
            wire->haltReason = "real.record_write";
            halted.ok = false;
            halted.failure = recordRefusal();
            return halted;
        };
        if (recordFailed()) return notRecorded();
        if (cp) {  // MG-1218: the checkpoint's dispatch line before the start
            Json s = Json::object();
            s["event"] = "loop_dispatch";
            s["key"] = cpKey;
            s["request_hash"] = reqHash;
            s["attempt"] = c.attempt;
            s["utc"] = nowUtc();
            if (!recordLine(cp->path, s)) return notRecorded();
        }
        const int index = ++wire->sends;
        id = wire->target + "#" + std::to_string(index) + "@" + nowUtc();
        Json d = Json::object();
        d["event"] = "dispatch";
        d["id"] = id;
        d["target"] = wire->target;
        d["provider"] = wire->provider;
        d["model"] = model;
        d["max_tokens"] = req.maxTokens;
        d["input_upper_estimate"] = ai::estimateInputTokensUpperBound(req);
        d["tools_offered"] = static_cast<std::int64_t>(tools.size());
        d["turns"] = static_cast<std::int64_t>(req.turns.size());
        d["system_chars"] = static_cast<std::int64_t>(req.system.size());
        d["worst_usd"] = 0.0;
        d["utc"] = nowUtc();
        stampRequest(d, cpKey);  // MG-2775
        if (!recordLine(wire->wireLog, d)) {
            if (cp) {  // known not to have started
                Json s = Json::object();
                s["event"] = "loop_failed";
                s["key"] = cpKey;
                s["code"] = "real.record_write";
                s["before_start"] = true;
                s["utc"] = nowUtc();
                recordLine(cp->path, s);
            }
            return notRecorded();
        }
    }
    const int n = ++c.loops;
    clibridge::CliRunnerOptions ro;
    const bool ownLoopProgram = !c.loopProgram.isEmpty();
    ro.program = (ownLoopProgram ? c.loopProgram : c.program).toStdString();
    for (const auto& s : ownLoopProgram ? c.loopProgramArgs : c.programArgs) ro.programArgs.push_back(s.toStdString());
    ro.bridgeProgram = (c.bridgeProgram.isEmpty() ? QCoreApplication::applicationFilePath() : c.bridgeProgram).toStdString();
    if (c.bridgeProgram.isEmpty()) ro.bridgeArgs = {"tool-bridge"};
    else
        for (const auto& s : c.bridgeArgs) ro.bridgeArgs.push_back(s.toStdString());
    ro.model = model;
    ro.mock = c.mock;
    ro.wallClockMs = std::max(1, c.timeCap.value_or(timeoutSeconds)) * 1000;  // MG-1217: the per-cell time cap
    ro.extraArgs = cliLoopExtraArgs();
    ro.listsMaxTurns = c.support.maxTurns;  // MG-4116
    ro.listsResume = c.listsResume;
    if (req.maxTokens > 0) ro.extraEnv["CLAUDE_CODE_MAX_OUTPUT_TOKENS"] = std::to_string(req.maxTokens);  // MG-1217: the output cap
    for (const auto& [k, v] : ai::cliIsolationVariables()) ro.extraEnv[k] = v;
    for (const auto& [k, v] : cliMockEnv()) ro.extraEnv[k] = v;
    if (c.mock && c.mockLoop) {
        QDir().mkpath(cliFakeDir());
        const QString script = QDir(cliFakeDir()).filePath(QStringLiteral("loop-%1.json").arg(n));
        writeFile(script, c.mockLoop(req, tools, clibridge::loopTurnBudget(opts)).dump());
        ro.extraEnv["MG_FAKE_CLAUDE_SCRIPT"] = script.toStdString();
    }
    // MG-1218: the loop's tool calls (name and input) for the checkpoint answer.
    auto calls = std::make_shared<std::vector<Json>>();
    auto callsM = std::make_shared<std::mutex>();
    std::vector<ai::ClientTool> runTools = tools;
    if (cp) {
        for (auto& t : runTools) {
            auto inner = t.handler;
            const std::string nm = t.definition.name;
            t.handler = [inner, nm, calls, callsM](const Json& in) {
                {
                    std::lock_guard<std::mutex> lk(*callsM);
                    Json c = Json::object();
                    c["name"] = nm;
                    c["input"] = in;
                    calls->push_back(c);
                }
                return inner(in);
            };
        }
    }
    // MG-4742: the one place that lets the tool loop start the real program: mg_real_run, `--backend cli` without `--mock yes`.
    clibridge::ProcessCliInvoker invoker(g_paidClient && !c.mock ? clibridge::CliPrograms::RealAllowed : clibridge::CliPrograms::StandInsOnly);
    const auto t0 = std::chrono::steady_clock::now();
    clibridge::CliLoopOutcome out = clibridge::runCliToolLoop(req, runTools, opts, ro, invoker);
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
    const ai::ToolLoopResult& r = out.result;
    {
        std::lock_guard<std::mutex> lk(wire->m);
        wire->input += r.usage.inputTokens;
        wire->output += r.usage.outputTokens;
        wire->cacheWrite += r.usage.cacheCreationInputTokens;
        wire->cacheRead += r.usage.cacheReadInputTokens;
        wire->wallMs += ms;
        Json o = Json::object();
        o["event"] = "result";
        o["id"] = id;
        o["target"] = wire->target;
        o["ok"] = r.ok;
        o["request_id"] = ai::boundedRedacted(out.record["session_id"].asString(), ai::kRecordIdBytes);
        o["response_model"] = model;
        o["stop_reason"] = ai::boundedRedacted(r.stopReasonRaw, ai::kRecordIdBytes);
        o["usage_reported"] = r.usage.reported;
        o["input_tokens"] = r.usage.inputTokens;
        o["output_tokens"] = r.usage.outputTokens;
        o["cache_creation_tokens"] = r.usage.cacheCreationInputTokens;
        o["cache_read_tokens"] = r.usage.cacheReadInputTokens;
        o["reasoning_tokens"] = r.usage.reasoningTokens;
        o["tool_calls"] = static_cast<std::int64_t>(r.toolCallsExecuted);
        o["wall_ms"] = static_cast<std::int64_t>(ms);
        o["charged_usd"] = 0.0;
        if (!r.ok) {
            o["failure_code"] = r.failure.code;
            o["failure_kind"] = ai::failureKindName(r.failure.kind);
            o["failure_message"] = ai::boundedRedacted(r.failure.message, ai::kRecordMessageBytes);
            o["http_status"] = 0;
            o["failed_before_sending"] = !out.record.contains("argv");
        }
        o["utc"] = nowUtc();
        stampRequest(o, cpKey);  // MG-2775
        // MG-4907: of the tool calls only the number is known here, so their notes stay unknown
        orch::addReplyFacts(o, r.ok || r.lastAnswer.raw ? r.text : r.lastAnswer.text, nullptr, r.usage.reasoningReported, static_cast<int>(tools.size()));
        recordLine(wire->wireLog, o);
        wire->results.push_back(o);
        // a CLI-level failure (start, timeout, model swap, uncertain, error result, a host stop) stops the run; the
        // loop limit is a loop outcome, as on the API backend
        if (!r.ok && r.failure.code != "tool.loop_limit") {
            wire->halted = true;
            wire->haltReason = r.failure.code;
        }
    }
    Json rec = Json::object();
    rec["kind"] = "loop";
    rec["key"] = key;
    rec["ok"] = r.ok;
    rec["failure_code"] = r.ok ? std::string() : r.failure.code;
    rec["loop"] = out.record;
    ai::ToolLoopOptions declared = opts;
    if (g_loopBudget) declared.maxIterations = *g_loopBudget;
    rec["loop_budget_pair"] = clibridge::loopBudgetPair(clibridge::apiLoopRecord(declared), out.record);
    rec["caps"] = cliCaps(clibridge::loopTurnBudget(opts), timeoutSeconds, req.maxTokens);
    rec["cli_divergences"] = cliDivergences(true);
    appendCliCell(rec);
    if (out.record.contains("argv")) appendCliUsage(key, "loop", r.ok, r.usage, model, reading);
    if (cp) {  // MG-1218: the loop's checkpoint outcome (an answer also for the loop limit: a known outcome)
        std::lock_guard<std::mutex> lk(cp->m);
        Json e = Json::object();
        const bool answered = r.ok || r.failure.code == "tool.loop_limit";
        e["event"] = answered ? "loop_answer" : "loop_failed";
        e["key"] = cpKey;
        e["request_hash"] = reqHash;
        if (answered) {
            e["ok"] = r.ok;
            e["failure_code"] = r.ok ? std::string() : r.failure.code;
            e["text"] = r.text;
            e["stop_reason"] = r.stopReasonRaw;
            e["iterations"] = r.iterations;
            Json cs = Json::array();
            {
                std::lock_guard<std::mutex> lk2(*callsM);
                for (const auto& x : *calls) cs.push(x);
            }
            e["tool_calls"] = cs;
            Json u = Json::object();
            u["input_tokens"] = r.usage.inputTokens;
            u["output_tokens"] = r.usage.outputTokens;
            u["cache_creation_tokens"] = r.usage.cacheCreationInputTokens;
            u["cache_read_tokens"] = r.usage.cacheReadInputTokens;
            u["reported"] = r.usage.reported;
            e["usage"] = u;
        } else {
            e["code"] = r.failure.code;
            e["before_start"] = !out.record.contains("argv");
        }
        e["utc"] = nowUtc();
        recordLine(cp->path, e);
    }
    if (recordFailed()) {  // MG-1134 FR-020: this answer is used, no further loop starts
        std::lock_guard<std::mutex> lk(wire->m);
        wire->halted = true;
        wire->haltReason = "real.record_write";
    }
    return out.result;
}

// ---------------- provider chains ----------------
// The prices of a chain: the confirmed Claude price, or 0 for the local model. A Claude model without a confirmed price
// gives an empty table (ChainBuilder::init refuses it before any chain is built).
ai::PriceTable driverPrices(const std::string& provider, const std::string& model) {
    ai::PriceTable p;
    ai::ModelPrice mp;
    if (provider == "claude") {
        if (!claudePrice(model)) return p;
        // MG-5239: another model may answer. One whose price ends at a prompt size is left out: the table can't say where it ends.
        for (const auto& [name, price] : claudePrices()) {
            if (name != model && price.maxPromptTokens > 0) continue;
            (void)p.set(modelPrice(name, price));
        }
        return p;
    } else {
        mp.model = model;
        mp.inputPerMTok = 0.0;
        mp.outputPerMTok = 0.0;
        mp.cacheWritePerMTok = 0.0;
        mp.cacheReadPerMTok = 0.0;
    }
    (void)p.set(mp);
    return p;
}

// ---------------- MG-1337 per-request cost records (--spend-records FILE) ----------------
// The open record file of this run (null without the option) and the command name, the task label of a request sent
// outside a checkpointed cell.
std::shared_ptr<ai::SpendRecordFile> g_spendRecords;
std::string g_spendCommand;
// The record sink of every budget layer this run builds: task = the request's checkpoint key (its cell) or the command,
// "/" and the role; lane = the share; key = the key-ring label the request was reserved on. A failed write names the
// file and stops the run (no send without its record).
ai::SpendRecorder spendRecorderFor(const std::shared_ptr<ai::SpendRecordFile>& file) {
    auto record = ai::fileSpendRecorder(file, "run", [](const ai::SpendObservation& o) {
        ai::SpendContext c;
        const std::string role = o.request && !o.request->role.empty() ? o.request->role : std::string(ai::kUnlabelledCallClass);
        c.task = (t_requestKey.empty() ? g_spendCommand : t_requestKey) + "/" + role;
        c.lane = g_share.share;
        c.key = o.sent ? ai::keyRingLastUsedLabel() : std::string();
        return c;
    });
    const QString path = QString::fromStdWString(file->path().wstring());
    return [record, path](const ai::SpendObservation& o) {
        const Status s = record(o);
        if (!s.ok()) noteRecordFailure(path, "a cost record could not be written (" + s.error().code + ")");
        return s;
    };
}

struct ChainBuilder {
    std::string provider;  // claude | local
    std::string model;
    int maxTokens = 2048;
    QString effort;
    int timeoutSeconds = 600;
    QString localEndpoint = kLocalEndpoint;  // MG-607: --local-url (loopback)
    std::shared_ptr<WireState> wire;
    qt::ProviderFactory factory;
    // Claude
    std::shared_ptr<ai::AccountPool> pool;
    qt::CredentialSource credential;
    QTemporaryDir consentDir;
    std::unique_ptr<qt::ConsentStore> consent;
    qt::ConsentRequest consentRequest;
    std::optional<qt::ClaudeConfig> claudeCfg;
    std::optional<qt::LlmEndpointConfig> localCfg;
    std::optional<qt::ClaudeCodeCliConfig> cliCfg;  // MG-1215: --backend cli (provider claude)
    bool consentDenied = false;
    std::string error;

    bool init(const QString& keyFile) {
        if (g_cli && provider == "claude") {  // MG-1215: no price, key, share or key ring on the CLI backend
            cliCfg = cliAdapterConfig(model, maxTokens, effort, timeoutSeconds, consentDenied);
            return true;
        }
        if (provider == "local") {
            qt::ProviderSettings ps;
            ps.provider = qt::ProviderChoice::LocalCompatible;
            ps.localModel = QString::fromStdString(model);
            ps.localEndpoint = localEndpoint;
            ps.limits.maxOutputTokens = maxTokens;
            ps.limits.timeoutSeconds = std::min(timeoutSeconds, 600);
            ps.local.timeoutSeconds = std::min(timeoutSeconds, qt::kMaxLocalTimeoutSeconds);
            qt::NetworkSettings net;
            net.mode = qt::NetworkMode::LocalOnly;
            localCfg = qt::localConfigFrom(ps, net, qt::ConsentCheck{});
            return true;
        }
        if (!claudePrice(model)) {
            error = "no confirmed official price for " + model;
            return false;
        }
        if (g_share.ring) {
            // Round 6 key ring (chore C15): labels and Credential Manager keys; --key-file is never read.
            if (!ensureRing(error)) return false;
            if (g_share.mock) {
                g_ring->setCredentialCheck([](const std::string&) { return true; });
                credential = []() -> std::optional<QString> {  // MOCK key (never a real credential): the adapter is scripted
                    const std::string label = g_ring ? g_ring->activeLabel() : std::string();
                    if (label.empty()) return std::nullopt;
                    return QString::fromStdString("sk-ant-mock-c15-" + label + std::string(24, '0'));
                };
            } else {
                auto vault = std::make_shared<qt::CredentialKeyVault>(credentialStore(false));
                g_ring->setKeyStore(vault);
                credential = qt::makeKeyRingCredentialSource(vault, g_ring);
            }
            g_ringWire = wire;
        } else {
            if (!g_share.mock) {
                error = "a real Claude run charges a Round 6 share: give --share research|engineering (chore C15); nothing was sent";
                return false;
            }
            auto kf = readKeyFile(keyFile);
            if (!kf) {
                error = "key file: " + kf.error().code;
                return false;
            }
            auto accounts = kf.value().accounts;
            for (const auto& a : accounts) {
                ai::registerSessionSecret(a.key);
                ai::registerSessionSecret(a.email);
            }
            if (accounts.empty()) {
                error = "key file has no usable account";
                return false;
            }
            accounts.resize(1);  // the first account only (no failover to other accounts)
            pool = std::make_shared<ai::AccountPool>();
            pool->setAccounts(std::move(accounts));
            pool->selectIndex(0);
            credential = qt::makeAccountCredentialSource(pool, std::make_shared<NoCredentialStore>(), qt::CredentialPolicy{});
        }
        qt::ProviderSettings ps;
        ps.provider = qt::ProviderChoice::Claude;
        ps.claudeModel = QString::fromStdString(model);
        ps.claudeEndpoint = mgsmoke::kClaudeApiBase;
        ps.limits.maxOutputTokens = maxTokens;
        ps.limits.timeoutSeconds = std::min(timeoutSeconds, 600);
        consent = std::make_unique<qt::ConsentStore>(consentDir.filePath("consent.ini"));  // never the user's settings
        consentRequest = qt::consentRequestFor(ps);
        consent->grant(consentRequest, qt::ConsentScope::Session);
        auto cc = qt::claudeConfigFrom(ps, mgsmoke::claudeNetworkSettings(), credential, qt::consentCheckFor(*consent, consentRequest));
        cc.baseUrl = mgsmoke::kClaudeApiBase;
        cc.maxTokens = maxTokens;
        cc.effort = effort;
        cc.stream = false;
        claudeCfg = cc;
        return true;
    }

    ai::PriceTable prices() const { return driverPrices(provider, model); }

    // remainingUsd: the in-memory budget layer's cost limit (second, independent enforcement of the cap).
    // MG-4338: every request of this tool is about a song that the tool makes itself.
    static Result<std::unique_ptr<qt::ProviderChain>> ofOwnSongs(Result<std::unique_ptr<qt::ProviderChain>> chain) {
        if (chain.ok()) chain.value()->stateContent(ai::SongContent::noSong());
        return chain;
    }

    Result<std::unique_ptr<qt::ProviderChain>> build(double remainingUsd, ws::WorkspaceStore* store = nullptr, const std::string& budgetLabel = {},
                                                     const std::string& role = {}, bool useConsentStore = true) {
        ++g_spy.chainBuilds;
        if (provider == "claude") ++g_spy.cloudChainBuilds;
        if (wire) wire->requestTimeoutMs = static_cast<std::int64_t>(timeoutSeconds) * 1000;  // MG-1079 request deadline
        qt::ProviderChainOptions o;
        o.entry = qt::ProviderEntryPoint::SmokeTool;
        if (cliCfg) {  // MG-1215: experiment_cli entry (owner Q2), no price (cost 0), no key ring; the CLI cell guard inside
            o.entry = qt::ProviderEntryPoint::ExperimentCli;
            o.audit = newRunAudit(o.entry);  // MG-1155 T015
            o.claudeCli = cliCfg;
            ai::BudgetLimits cl;
            cl.maxRateLimitRetries = 0;
            o.budget = cl;
            o.privacy = qt::defaultPrivacyPolicy();
            auto cw = wire;
            const int ts = timeoutSeconds;
            o.innerGuard = [cw, ts](ai::ModelProvider& adapter) { return makeCliGuard(adapter, cw, ts); };
            return ofOwnSongs(factory.build(std::move(o)));
        }
        o.audit = newRunAudit(o.entry);  // MG-1155 T015
        if (provider == "claude") {
            o.claude = claudeCfg;
            if (useConsentStore) {
                o.consentStore = consent.get();
                o.consentRequest = consentRequest;
            }
        } else {
            o.local = localCfg;
        }
        ai::BudgetLimits lim;
        lim.maxRateLimitRetries = 0;
        if (provider == "claude") lim.maxCost = std::max(remainingUsd, 1e-9);
        o.budget = lim;
        o.prices = prices();
        if (g_spendRecords) o.spendRecorder = spendRecorderFor(g_spendRecords);  // MG-1337
        o.privacy = qt::defaultPrivacyPolicy();
        if (provider == "claude" && g_share.ring) o.keyRing = g_ring;  // MG-871 layer: per-key caps and announced rollover
        auto w = wire;
        o.innerGuard = [w](ai::ModelProvider& adapter) -> std::unique_ptr<ai::ModelProvider> { return std::make_unique<WireGuard>(adapter, w); };
        if (store) {
            o.retryOwner = qt::RetryOwner::DurablePolicy;
            const std::string profile = provider == "claude" ? "pp_c1a0de00c1a0de00" : "pp_0a3e000000000027";
            o.persistentBudget = qt::ProviderChainOptions::PersistentBudget{std::make_shared<ws::DirectBudgetPort>(*store), budgetLabel, role, profile};
            o.persistentAudit = qt::ProviderChainOptions::PersistentAudit{std::make_shared<ws::DirectAuditPort>(*store), budgetLabel, role, profile};
            o.failoverPolicy = qt::ProviderChainOptions::FailoverPolicy{std::make_shared<ws::DirectPausePort>(*store)};
        }
        return ofOwnSongs(factory.build(std::move(o)));
    }
};

constexpr const char* kProductionClaudeModel = "claude-opus-5-5";  // --claude-model's default; the approval check asks for the same

// MG-1337: opens --spend-records FILE before the first send. FILE must lie inside the --out folder and must not exist yet;
// its first line holds the lane, the tariff and the key ring's spent and reserved amounts. 0 = go on (or no option).
int openSpendRecords(const Args& a, const std::string& command) {
    g_spendRecords.reset();
    g_spendCommand = command;
    if (!a.v.count("spend-records")) return 0;
    if (g_cli) {  // the CLI chain has no prices and books nothing, so its file would stay empty
        std::fprintf(stderr, "%s: cost records are not written for --backend cli (it books no cost); leave out --spend-records; nothing was sent\n",
                     ai::kSpendRecordsCliBackendCode);
        return 2;
    }
    const QString file = QDir::cleanPath(QFileInfo(a.get("spend-records")).absoluteFilePath());
    const QString out = a.get("out").isEmpty() ? QString() : QDir::cleanPath(QFileInfo(a.get("out")).absoluteFilePath());
#if defined(_WIN32)
    const Qt::CaseSensitivity cs = Qt::CaseInsensitive;
#else
    const Qt::CaseSensitivity cs = Qt::CaseSensitive;
#endif
    if (out.isEmpty() || !file.startsWith(out + "/", cs)) {
        std::fprintf(stderr, "%s: the cost record file must lie inside the run's --out folder; nothing was sent\n", ai::kSpendRecordsPathOutsideRunCode);
        return 2;
    }
    if (QFileInfo::exists(file)) {
        std::fprintf(stderr, "%s: the cost record file already exists; records are never added to an earlier run's file; nothing was sent\n",
                     ai::kSpendRecordsExistsCode);
        return 2;
    }
    if (g_share.amountsUnread) return 0;  // MG-5229: the first line holds amounts of the key ring, and a dry run has no answer to record
    // MG-4538: production has no --provider and --model; its opening line names the prices of the lane that is paid.
    const bool production = command == "production";
    const std::string provider = production ? "claude" : a.get("provider", "local").toStdString();
    const std::string model = production ? a.get("claude-model", kProductionClaudeModel).toStdString()
                                         : a.get("model", provider == "local" ? kQwenModel : "claude-opus-5-5").toStdString();
    const auto tariff = ai::spendTariffFromPrices(driverPrices(provider, model), model);
    ai::KeyRingLedger ledger;
    if (g_ring) ledger = g_ring->snapshot();
    else if (g_share.ring) {
        auto l = ai::loadKeyRingLedger(g_share.ledgerPath.toStdString());
        if (!l.ok()) {
            std::fprintf(stderr, "%s: the key ring could not be read for the opening line (%s); nothing was sent\n", ai::kSpendRecordsWriteFailedCode,
                         l.error().code.c_str());
            return 3;
        }
        ledger = l.value();
    }
    QDir().mkpath(QFileInfo(file).absolutePath());
    auto opened = ai::SpendRecordFile::open(std::filesystem::path(file.toStdWString()),
                                            ai::spendOpeningFromLedger(ledger, g_share.share, tariff.ok() ? ai::spendTariffSha256(tariff.value()) : std::string()));
    if (!opened.ok()) {
        std::fprintf(stderr, "%s: %s; nothing was sent\n", opened.error().code.c_str(), opened.error().message.c_str());
        return opened.error().code == ai::kSpendRecordsExistsCode ? 2 : 3;
    }
    g_spendRecords = opened.value();
    return 0;
}
// MG-1337: at the end of a run (or its stop) FILE.summary.json; a failed summary is reported and the records stay as written.
void closeSpendRecords() {
    if (!g_spendRecords) return;
    const auto file = std::move(g_spendRecords);
    g_spendRecords.reset();
    if (const Status s = file->writeSummary(); !s.ok())
        std::fprintf(stderr, "%s: %s; the cost records are kept as written\n", s.error().code.c_str(), s.error().message.c_str());
}

[[noreturn]] void killSelf(const char* why) {
    std::fprintf(stdout, "real_validation: deliberate kill (%s)\n", why);
    std::fflush(stdout);
    mg::platform::terminateNow(99);
}

std::shared_ptr<WireState> makeWire(const Args& a, const std::string& provider, const std::string& model, const QString& outDir) {
    auto w = std::make_shared<WireState>();
    w->provider = provider;
    w->model = model;
    w->target = a.get("target", "run").toStdString();
    w->wireLog = QDir(outDir).filePath("wire.jsonl");
    (void)a;
    w->spendFile = g_share.spendFile;  // chore C15: the share's spend file on the key-ring route
    w->cap = g_share.cap;              // clamped to the share (key ring) or to kHardCapUsd (legacy mock runs)
    if (provider == "claude") w->price = claudePrice(model);
    return w;
}

// ---------------- MG-494 resume ----------------
constexpr const char* kResumeRole = "bass_specialist";
constexpr const char* kResumeLoop = "real-resume";
constexpr const char* kResumeBudget = "real-resume";

ai::StructuredRequest resumeRequest(const std::string& model, int maxTokens) {
    ai::StructuredRequest r;
    r.model = model;
    r.system =
        "You are the bass specialist of MidiGenesis. You work on the song in the project through the offered tools only. "
        "First call song_read to read the song. Then answer in two or three sentences how the bass line of the verse "
        "(bars 5-12) could be tightened. Do not stage a proposal unless it is small; any proposal stays a draft for the person.";
    r.turns = {{"user", "Look at the bass line of the verse and suggest how to tighten it.", {}, {}}};
    r.maxTokens = maxTokens;
    return r;
}

int cmdResume(const Args& a) {
    const QString db = a.get("db"), outDir = a.get("out");
    const std::string provider = a.get("provider", "local").toStdString();
    const std::string model = a.get("model", provider == "local" ? kQwenModel : "claude-opus-5-5").toStdString();
    if (db.isEmpty() || outDir.isEmpty()) return 2;
    QDir().mkpath(outDir);
    const QString idsFile = db + ".ids.json";
    const bool fresh = !QFileInfo::exists(db);
    auto opened = ws::SqliteWorkspaceStore::open(db.toStdString());
    if (!opened.ok()) {
        std::fprintf(stderr, "open: %s\n", opened.error().code.c_str());
        return 4;
    }
    std::unique_ptr<ws::SqliteWorkspaceStore> store = std::move(opened).take();
    ws::IdGenerator ids;
    ws::TaskId task;
    if (fresh) {
        auto svc = ws::WorkspaceService::create(*store, "real resume", ids);
        if (!svc.ok()) return 4;
        auto person = ws::DocumentBridge::attach(svc.value());
        if (!person.ok() || !person.value().edit(mgtest::modeSong(), "seed").ok()) return 4;
        auto head = svc.value().snapshot("main");
        if (!head.ok()) return 4;
        auto tx = std::move(store->write()).take();
        const ws::UtcTime t = ws::utcNow();
        ws::WorkspaceSessionRecord s{ids.next<ws::IdKind::Session>().value(), head->branch.id, ws::SessionMode::Guided, std::nullopt, "{}",
                                     ws::SessionStatus::Active, t, t};
        ws::TaskRecord tr;
        tr.id = ids.next<ws::IdKind::Task>().value();
        tr.session = s.id;
        tr.role = kResumeRole;
        tr.baseRevision = head->revision.id;
        tr.providerProfile = provider == "claude" ? "pp_c1a0de00c1a0de00" : "pp_0a3e000000000027";
        tr.createdAt = tr.updatedAt = t;
        if (!tx->insertSession(s).ok() || !tx->insertTask(tr).ok() || !tx->commit().ok()) return 4;
        tx.reset();
        task = tr.id;
        ws::BudgetLimitValues lim;
        lim.maxCostMicros = static_cast<std::int64_t>(g_share.cap * 1e6);
        if (!ws::ProviderBudgetLedger(*store, ids).openSession(kResumeBudget, lim).ok()) return 4;
        Json j = Json::object();
        j["task"] = task.str();
        writeFile(idsFile, j.dump());
    } else {
        QFile f(idsFile);
        if (!f.open(QIODevice::ReadOnly)) return 4;
        auto j = Json::parse(f.readAll().toStdString());
        if (!j.ok()) return 4;
        auto t = ws::TaskId::parse(j.value()["task"].asString());
        if (!t.ok()) return 4;
        task = t.value();
    }
    auto svcR = ws::WorkspaceService::open(*store, ids);
    if (!svcR.ok()) return 4;
    ws::WorkspaceService svc = std::move(svcR).take();

    ChainBuilder cb;
    cb.provider = provider;
    cb.model = model;
    cb.maxTokens = a.num("max-tokens", provider == "local" ? 8192 : 1024);
    cb.effort = a.get("effort", provider == "claude" ? "low" : "");
    cb.timeoutSeconds = a.num("timeout", provider == "local" ? 900 : 300);
    cb.wire = makeWire(a, provider, model, outDir);
    if (!cb.init(a.get("key-file"))) {
        std::fprintf(stderr, "blocked: %s\n", cb.error.c_str());
        return 3;
    }
    const double remaining = cb.wire->cap - (provider == "claude" ? spendTotal(cb.wire->spendFile) : 0.0);
    auto chain = cb.build(remaining, store.get(), kResumeBudget, kResumeRole);
    if (!chain.ok()) {
        std::fprintf(stderr, "chain: %s\n", chain.error().code.c_str());
        return 3;
    }
    const int killSend = a.num("kill-send", 0), killMs = a.num("kill-ms", 3000), killTool = a.num("kill-tool", 0);
    if (killSend > 0)
        cb.wire->beforeSend = [killSend, killMs](int idx) {
            if (idx != killSend) return;
            std::thread([killMs] {
                std::this_thread::sleep_for(std::chrono::milliseconds(killMs));
                killSelf("request in flight");
            }).detach();
        };

    mcp::ToolRegistry reg = mcp::inAppRegistry();
    mcp::RoleToolRun run;
    auto toolsR = mcp::buildRoleClientTools(reg, kResumeRole, svc, run);
    if (!toolsR.ok()) {
        std::fprintf(stderr, "tools: %s\n", toolsR.error().code.c_str());
        return 4;
    }
    auto tools = toolsR.value();
    auto handlerCalls = std::make_shared<std::atomic<int>>(0);
    auto toolRuns = std::make_shared<std::map<std::string, int>>();
    for (auto& t : tools) {
        auto inner = t.handler;
        const std::string name = t.definition.name;
        t.handler = [inner, name, handlerCalls, toolRuns, killTool](const Json& in) {
            const int n = ++*handlerCalls;
            ++(*toolRuns)[name];
            if (killTool > 0 && n == killTool) killSelf("inside a tool handler after tool_started");
            return inner(in);
        };
    }
    std::vector<std::string> offered;
    for (const auto& t : tools) offered.push_back(t.definition.name);

    ws::DurableLoopOptions lo;
    lo.loop.maxIterations = a.num("max-iterations", 6);
    lo.rerunSafe = [](std::string_view tool) { return tool != "song_propose"; };
    const auto req = resumeRequest(model, cb.maxTokens);
    const auto before = qt::transportCounters();
    auto r = ws::runDurableToolLoop(*store, task, kResumeLoop, *chain.value(), req, tools, lo, ids);
    const auto after = qt::transportCounters();
    Json out = Json::object();
    out["command"] = "resume";
    out["approval"] = approvalText();
    out["phase"] = a.get("target").toStdString();
    out["provider"] = provider;
    out["model"] = model;
    out["max_tokens"] = cb.maxTokens;
    out["effort"] = cb.effort.toStdString();
    out["role"] = kResumeRole;
    Json off = Json::array();
    for (const auto& n : offered) off.push(Json(n));
    out["offered_tools"] = off;
    out["request_digest"] = ws::loopRequestDigest(req, tools);
    if (!r.ok()) {
        out["error"] = r.error().code;
    } else {
        const auto& d = r.value();
        out["status"] = std::string(ws::loopStatusName(d.status));
        out["provider_calls"] = d.providerCalls;
        out["replayed_turns"] = d.replayedTurns;
        out["replayed_tool_results"] = d.replayedToolResults;
        out["lost_tool_results"] = d.lostToolResults;
        out["resent_after_unknown"] = d.resentAfterUnknown;
        out["loop_ok"] = d.result.ok;
        out["loop_failure"] = d.result.failure.code;
        out["loop_iterations"] = d.result.iterations;
        out["tool_calls_executed"] = d.result.toolCallsExecuted;
        out["final_text_bytes"] = static_cast<std::int64_t>(d.result.text.size());
        out["transcript_turns"] = static_cast<std::int64_t>(d.result.transcript.size());
    }
    Json tr = Json::object();
    for (const auto& [k, v] : *toolRuns) tr[k] = v;
    out["handlers_run_this_process"] = tr;
    Json calls = Json::array();
    for (const auto& c : run.calls) calls.push(Json(c));
    out["role_tool_calls"] = calls;
    out["staged_proposals"] = static_cast<std::int64_t>(run.proposals.size());
    if (auto info = ws::loopStatus(*store, task, kResumeLoop); info.ok()) {
        Json i = Json::object();
        i["status"] = std::string(ws::loopStatusName(info.value().status));
        i["turns_answered"] = info.value().turnsAnswered;
        i["tool_results"] = info.value().toolResults;
        i["sends_recorded"] = info.value().sends;
        i["unknown_turn"] = info.value().unknownTurn ? Json(*info.value().unknownTurn) : Json();
        i["finish_code"] = info.value().finishCode;
        out["loop_status_after"] = i;
    }
    out["transport_attempts_delta"] = static_cast<std::int64_t>(after.attempts - before.attempts);
    out["host_lookups_delta"] = static_cast<std::int64_t>(after.hostLookups - before.hostLookups);
    if (const auto* pa = chain.value()->persistentAudit()) {
        out["persistent_audit_failures"] = pa->auditFailures();
        if (auto e = pa->lastAuditError()) out["persistent_audit_error"] = e->code + ": " + e->message;
    }
    if (const auto u = chain.value()->unsettledAttempt()) out["unsettled_attempt"] = u->id.str() + ": " + u->code;  // FR-030
    out["wire"] = wireSummary(*cb.wire);
    out["reply_diagnosis"] = replyDiagnosis(cb.wire->wireLog, out);  // MG-4907
    const std::string text = out.dump();
    writeFile(QDir(outDir).filePath("result.json"), text);
    std::printf("%s\n", text.c_str());
    return 0;
}

int cmdResolve(const Args& a) {
    const QString db = a.get("db"), outDir = a.get("out");
    if (db.isEmpty() || outDir.isEmpty()) return 2;
    QDir().mkpath(outDir);
    auto opened = ws::SqliteWorkspaceStore::open(db.toStdString());
    if (!opened.ok()) return 4;
    auto store = std::move(opened).take();
    QFile f(db + ".ids.json");
    if (!f.open(QIODevice::ReadOnly)) return 4;
    auto j = Json::parse(f.readAll().toStdString());
    if (!j.ok()) return 4;
    auto task = ws::TaskId::parse(j.value()["task"].asString());
    if (!task.ok()) return 4;
    ws::IdGenerator ids;
    const std::string choice = a.get("choice", "retry").toStdString();
    const bool ack = a.get("ack", "no") == "yes";
    const bool billable = a.get("billable", "yes") == "yes";
    const auto before = qt::transportCounters();
    Json out = Json::object();
    out["command"] = "resolve";
    out["choice"] = choice;
    out["acknowledge_possible_duplicate_charge"] = ack;
    out["billable"] = billable;
    // A decision without the acknowledgement first (must be refused for a billable retry).
    if (choice == "retry" && billable && !ack) {
        auto s = ws::resolveUnknownTurn(*store, task.value(), kResumeLoop, ws::Resolution::Retry, ws::Actor::user(), false, true, ids);
        out["result"] = s.ok() ? std::string("ok") : s.error().code;
    } else {
        auto s = ws::resolveUnknownTurn(*store, task.value(), kResumeLoop, choice == "abandon" ? ws::Resolution::Abandon : ws::Resolution::Retry,
                                        a.get("actor", "user") == "agent" ? ws::Actor::agent("bass_specialist") : ws::Actor::user(), ack, billable, ids);
        out["result"] = s.ok() ? std::string("ok") : s.error().code;
    }
    if (auto info = ws::loopStatus(*store, task.value(), kResumeLoop); info.ok()) {
        out["status_after"] = std::string(ws::loopStatusName(info.value().status));
        out["sends_recorded"] = info.value().sends;
    }
    const auto after = qt::transportCounters();
    out["transport_attempts_delta"] = static_cast<std::int64_t>(after.attempts - before.attempts);
    const std::string text = out.dump();
    writeFile(QDir(outDir).filePath("result.json"), text);
    std::printf("%s\n", text.c_str());
    return 0;
}

// ---------------- MG-375 full song ----------------
// The harness system text of one window (MG-375; MG-1145 also builds the census request from it).
std::string windowSystemText(const Composition& reference_, const orch::StudyWindow& w) {
    const auto& tm = reference_.timeMap;
    const Tick barTicks = tm.barToTick(1) - tm.barToTick(0);
    const Tick from = tm.barToTick(w.fromBar - 1), to = tm.barToTick(w.toBar);
    const auto& sec = reference_.sections[static_cast<std::size_t>(w.section)];
    bool drums = false;
    for (const auto& t : reference_.tracks)
        if (t.name == w.track) drums = t.role == TrackRole::Drums;
    orch::NotePatch example;
    example.add.push_back(orch::NoteAdd{w.track, drums ? 36 : 62, from, barTicks / 4, 96});
    std::string s = "You are the " + w.role + " of MidiGenesis. You compose one 8-bar window of an original five-minute, seven-track "
                    "progressive trance study in D minor at 128 BPM, 4/4 time, " + std::to_string(barTicks / 4) +
                    " ticks per quarter note (" + std::to_string(barTicks) + " ticks per bar). Tracks: ";
    for (std::size_t i = 0; i < reference_.tracks.size(); ++i) s += (i ? ", " : "") + reference_.tracks[i].name;
    s += ". This window: track \"" + w.track + "\", section \"" + (sec.label.empty() ? std::string("section") : sec.label) + "\" (bars " +
         std::to_string(sec.startBar + 1) + "-" + std::to_string(sec.startBar + sec.bars) + "), bars " + std::to_string(w.fromBar) + "-" +
         std::to_string(w.toBar) + " = ticks [" + std::to_string(from) + ", " + std::to_string(to) + ").";
    if (drums) s += " This is a drum track: use General MIDI percussion pitches.";
    s += " Add notes for this track only. Every note must start at a tick in [" + std::to_string(from) + ", " + std::to_string(to) +
         ") and end by tick " + std::to_string(to) + "; pitch 0-127, velocity 1-127, duration > 0; do not modify or remove notes. "
         "Answer with exactly one JSON document and nothing else (no prose, no code fences) that matches this JSON schema: " +
         orch::roleResultSchema().dump() + " Example (one note): " + orch::roleResultDocument("one note", {}, example).dump();
    return s;
}

// MG-1133 (FS-B): a pinned study brief (file mg.fullsong.brief/1 + --brief-sha256 + --brief-id + --seed) chooses the
// song request; the workflow, the harness windows and the system text all use that one request.
struct StudyBrief {
    gen::ComposeRequest request;
    std::string prompt, id, sha256, briefHash, path;
    std::uint64_t seed = 0;
    double durationSeconds = 300;
    QByteArray bytes;
};
inline constexpr const char* kFullsongCheckShared =
    "Before answering: draft the window, check the draft against the rules above, fix the problems you find, then give the final answer.";
inline constexpr const char* kFullsongCheckToolsOnly =
    "Tools are offered: window_check_draft runs the same validation as the final answer and measures metrics; the evaluation and score "
    "tools show the song you are writing against.";

std::string keyLabel(const KeySignature& k) {
    static const char* names[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
    return std::string(names[((k.tonic % 12) + 12) % 12]) + " " + k.scale;
}
std::string bpmLabel(double bpm) {
    const double r = std::round(bpm * 100.0) / 100.0;
    std::string t = std::to_string(r);
    while (!t.empty() && t.back() == '0') t.pop_back();
    if (!t.empty() && t.back() == '.') t.pop_back();
    return t;
}

// The study-mode window text: the same contract as windowSystemText, with the song facts read from the composed brief
// request (preset, key, tempo, meter, tracks) and the brief prompt quoted unchanged.
std::string studyWindowSystemText(const Composition& song, const StudyBrief& b, const orch::StudyWindow& w) {
    const auto& tm = song.timeMap;
    const Tick barTicks = tm.barToTick(1) - tm.barToTick(0);
    const Tick from = tm.barToTick(w.fromBar - 1), to = tm.barToTick(w.toBar);
    const auto& sec = song.sections[static_cast<std::size_t>(w.section)];
    const auto meter = tm.meterAtBar(0);
    const double bpm = tm.tempos().empty() ? 120.0 : tm.tempos().front().bpm();
    int bars = 0;
    for (const auto& x : song.sections) bars = std::max(bars, x.startBar + x.bars);
    bool drums = false;
    for (const auto& t : song.tracks)
        if (t.name == w.track) drums = t.role == TrackRole::Drums;
    orch::NotePatch example;
    example.add.push_back(orch::NoteAdd{w.track, drums ? 36 : 62, from, barTicks / meter.numerator, 96});
    std::string s = "You are the " + w.role + " of MidiGenesis. You compose one window of an original " + std::to_string(bars) + "-bar, " +
                    std::to_string(song.tracks.size()) + "-track " + b.request.preset + " song in " + keyLabel(song.key) + " at " + bpmLabel(bpm) +
                    " BPM, " + std::to_string(meter.numerator) + "/" + std::to_string(meter.denominator) + " time, " +
                    std::to_string(tm.ppq()) + " ticks per quarter note (" + std::to_string(barTicks) + " ticks per bar). Brief: " + b.prompt +
                    "\nTracks: ";
    for (std::size_t i = 0; i < song.tracks.size(); ++i) s += (i ? ", " : "") + song.tracks[i].name;
    s += ". This window: track \"" + w.track + "\", section \"" + (sec.label.empty() ? std::string("section") : sec.label) + "\" (bars " +
         std::to_string(sec.startBar + 1) + "-" + std::to_string(sec.startBar + sec.bars) + "), bars " + std::to_string(w.fromBar) + "-" +
         std::to_string(w.toBar) + " = ticks [" + std::to_string(from) + ", " + std::to_string(to) + ").";
    if (drums) s += " This is a drum track: use General MIDI percussion pitches.";
    s += " Add notes for this track only. Every note must start at a tick in [" + std::to_string(from) + ", " + std::to_string(to) +
         ") and end by tick " + std::to_string(to) + "; pitch 0-127, velocity 1-127, duration > 0; do not modify or remove notes. "
         "Answer with exactly one JSON document and nothing else (no prose, no code fences) that matches this JSON schema: " +
         orch::roleResultSchema().dump() + " Example (one note): " + orch::roleResultDocument("one note", {}, example).dump();
    return s;
}

// Adds the role contract the harness supplies for every window (identical in both variants): the study context, the
// window's tick range and the published mg.role.result/1 schema with a one-note example.
class WindowContextProvider : public ai::ModelProvider {
public:
    WindowContextProvider(std::unique_ptr<ai::ModelProvider> owned, ai::ModelProvider* shared, const Composition& reference,
                          const std::vector<orch::StudyWindow>& windows, std::string model)
        : owned_(std::move(owned)), p_(owned_ ? owned_.get() : shared), reference_(reference), windows_(windows), model_(std::move(model)) {}
    std::string name() const override { return p_->name(); }
    bool isMock() const override { return p_->isMock(); }
    ai::ProviderCapabilities capabilities() const override { return p_->capabilities(); }
    void cancel() override { p_->cancel(); }
    ai::StructuredResponse send(const ai::StructuredRequest& in) override {
        ai::StructuredRequest req = in;
        req.model = model_;
        auto j = Json::parse(req.turns.front().text);
        const std::string key = j.ok() ? planKeyOf(j.value()["task"].asString()) : std::string();
        for (const auto& w : windows_)
            if (w.key == key) req.system = systemFor(w) + systemSuffix_;
        return p_->send(req);
    }
    std::string systemSuffix_;  // e.g. " /no_think" (Qwen3 soft switch), identical for every window and variant
    const StudyBrief* study_ = nullptr;  // MG-1133: study mode (brief-built text); null = the fixed study text

private:
    std::string systemFor(const orch::StudyWindow& w) const {
        return study_ ? studyWindowSystemText(reference_, *study_, w) : windowSystemText(reference_, w);
    }
    std::unique_ptr<ai::ModelProvider> owned_;
    ai::ModelProvider* p_;
    const Composition& reference_;
    const std::vector<orch::StudyWindow>& windows_;
    std::string model_;
};

// ---------------- MG-375 effort-medium run (owner, 2026-12-02): curated per-window read/analyze tools ----------------
// The registry's score.* and evaluate.* tools address an MCP file-workspace session (session_id + project_id of an opened
// .mgl project) and cannot read a workflow draft branch, so the score readers below are harness tools with the same
// meaning, bound to the window job's base snapshot (read only). metrics_catalog is the registry tool itself (no target).
// window_check_draft runs the workflow's own ingestion check (orch::ingestRoleResultJson) on a draft and measures one
// metric family on base + draft. No write, propose, shell, network or file tool.
Json strictObject(std::vector<std::pair<std::string, Json>> props) {
    Json p = Json::object();
    Json req = Json::array();
    for (auto& [k, v] : props) {
        p[k] = v;
        req.push(Json(k));
    }
    Json s = Json::object();
    s["type"] = "object";
    s["properties"] = p;
    s["required"] = req;
    s["additionalProperties"] = false;
    return s;
}
Json typed(const char* type, const char* description) {
    Json j = Json::object();
    j["type"] = type;
    j["description"] = description;
    return j;
}
ai::ToolOutcome toolJson(const Json& j) { return ai::ToolOutcome{true, j.dump()}; }
ai::ToolOutcome toolError(const std::string& m) { return ai::ToolOutcome{false, m}; }

int barOf(const Composition& c, Tick t) { return c.timeMap.tickToBar(t).bar + 1; }

// MG-1145: declared behaviour versions of the harness window tools below (handler digest = sha256 of source, entry and
// this version; the census records them, MG-1147 replay checks the behaviour against them).
constexpr int kScoreSummaryBehaviourVersion = 1;
constexpr int kScoreSectionsBehaviourVersion = 1;
constexpr int kScoreNotesBehaviourVersion = 1;
constexpr int kScoreHarmonyBehaviourVersion = 1;
constexpr int kScoreMotifsBehaviourVersion = 1;
constexpr int kWindowCheckDraftBehaviourVersion = 3;  // MG-1144: issue lines in the shared sorted order; MG-3820: with positions
// MG-1144 (FR-008): `metric` false = window_check_draft without its metric part (`--check-draft-metric no`).
// MG-3819: the registry's melody generator as a window tool. Offered by the mock script fsd_generator_and_tool only; no
// study route offers a generator.
std::optional<ai::ClientTool> melodyGeneratorTool(const mcp::ToolRegistry& registry) {
    const mcp::ToolSpec* spec = registry.find("generator.melody");
    if (!spec) return std::nullopt;
    auto schema = mcp::strictProjection(spec->inputSchema, {"start_bar", "bars"});
    if (!schema.ok()) return std::nullopt;
    return ai::ClientTool{{"generator_melody", spec->description, schema.value(), true}, [&registry](const Json& in) {
                              mcp::ToolContext ctx;
                              auto out = registry.call("generator.melody", in, ctx);
                              if (!out) return toolError("unknown tool");
                              return ai::ToolOutcome{!out->isError, out->structured.dump()};
                          }, {}};
}
std::vector<ai::ClientTool> windowTools(const mcp::ToolRegistry& registry, std::shared_ptr<const Composition> base, const orch::StudyWindow& w,
                                        const orch::IngestScope& scope, bool metric = true) {
    std::vector<ai::ClientTool> tools;
    tools.push_back({{"score_summary",
                      "Summarize the current song version this window is written against: key, tempo, meter, bars, sections and per "
                      "track name, role, program, note count and pitch range (read only).",
                      strictObject({}), true},
                     [base](const Json&) {
                         const Composition& c = *base;
                         Json j = Json::object();
                         j["key_tonic_pc"] = c.key.tonic;
                         j["key_scale"] = c.key.scale;
                         j["bpm"] = c.timeMap.bpmAt(0);
                         j["meter"] = std::to_string(c.timeMap.meterAtBar(0).numerator) + "/" + std::to_string(c.timeMap.meterAtBar(0).denominator);
                         j["ppq"] = c.timeMap.ppq();
                         j["bars"] = c.totalBars();
                         j["sections"] = static_cast<std::int64_t>(c.sections.size());
                         Json tr = Json::array();
                         for (const auto& t : c.tracks) {
                             Json x = Json::object();
                             x["name"] = t.name;
                             x["role"] = roleName(t.role);
                             x["program"] = t.program;
                             x["notes"] = static_cast<std::int64_t>(t.notes.size());
                             int lo = 128, hi = -1;
                             for (const auto& n : t.notes) {
                                 lo = std::min(lo, n.pitch);
                                 hi = std::max(hi, n.pitch);
                             }
                             x["low"] = hi < 0 ? -1 : lo;
                             x["high"] = hi;
                             tr.push(x);
                         }
                         j["tracks"] = tr;
                         return toolJson(j);
                     }});
    tools.push_back({{"score_sections", "List the sections of the current song version: label, type, 1-based start bar, bars, energy, tension (read only).",
                      strictObject({}), true},
                     [base](const Json&) {
                         Json a = Json::array();
                         for (const auto& s : base->sections) {
                             Json x = Json::object();
                             x["label"] = s.label;
                             x["type"] = s.type;
                             x["start_bar"] = s.startBar + 1;
                             x["bars"] = s.bars;
                             x["energy"] = s.energy;
                             x["tension"] = s.tension;
                             a.push(x);
                         }
                         Json j = Json::object();
                         j["sections"] = a;
                         return toolJson(j);
                     }});
    tools.push_back({{"score_notes",
                      "List the notes of one track of the current song version that start in a 1-based inclusive bar range: start tick, "
                      "duration, bar, pitch, velocity; at most 200 notes (read only).",
                      strictObject({{"track", typed("string", "track name as in score_summary")},
                                    {"from_bar", typed("integer", "first bar (1-based)")},
                                    {"to_bar", typed("integer", "last bar (1-based, inclusive)")}}),
                      true},
                     [base](const Json& in) {
                         const Composition& c = *base;
                         const auto fb = in["from_bar"].asInt(), tb = in["to_bar"].asInt();
                         if (fb < 1 || tb < fb || tb > c.totalBars() + 1) return toolError("bar range must satisfy 1 <= from_bar <= to_bar <= bars");
                         const Tick t0 = c.timeMap.barToTick(static_cast<int>(fb) - 1), t1 = c.timeMap.barToTick(static_cast<int>(tb));
                         for (const auto& t : c.tracks) {
                             if (t.name != in["track"].asString()) continue;
                             Json a = Json::array();
                             std::size_t n = 0;
                             bool truncated = false;
                             for (const auto& note : t.notes) {
                                 if (note.start < t0 || note.start >= t1) continue;
                                 if (n++ >= 200) {
                                     truncated = true;
                                     break;
                                 }
                                 Json x = Json::object();
                                 x["start"] = note.start;
                                 x["duration"] = note.duration;
                                 x["bar"] = barOf(c, note.start);
                                 x["pitch"] = note.pitch;
                                 x["velocity"] = note.velocity;
                                 a.push(x);
                             }
                             Json j = Json::object();
                             j["track"] = t.name;
                             j["notes"] = a;
                             j["truncated"] = truncated;
                             return toolJson(j);
                         }
                         return toolError("unknown track; see score_summary");
                     }});
    tools.push_back({{"score_harmony",
                      "List the chords of the current song version in a 1-based inclusive bar range: bar, start tick, duration, symbol, "
                      "roman numeral, pitch classes (read only).",
                      strictObject({{"from_bar", typed("integer", "first bar (1-based)")}, {"to_bar", typed("integer", "last bar (1-based, inclusive)")}}),
                      true},
                     [base](const Json& in) {
                         const Composition& c = *base;
                         const auto fb = in["from_bar"].asInt(), tb = in["to_bar"].asInt();
                         if (fb < 1 || tb < fb) return toolError("bar range must satisfy 1 <= from_bar <= to_bar");
                         const Tick t0 = c.timeMap.barToTick(static_cast<int>(fb) - 1), t1 = c.timeMap.barToTick(static_cast<int>(tb));
                         Json a = Json::array();
                         for (const auto& ch : c.chords) {
                             if (ch.start + ch.duration <= t0 || ch.start >= t1) continue;
                             Json x = Json::object();
                             x["bar"] = barOf(c, ch.start);
                             x["start"] = ch.start;
                             x["duration"] = ch.duration;
                             x["symbol"] = ch.symbol;
                             x["roman"] = ch.roman;
                             Json pcs = Json::array();
                             for (int pc : ch.pitchClasses) pcs.push(Json(pc));
                             x["pitch_classes"] = pcs;
                             a.push(x);
                         }
                         Json j = Json::object();
                         j["chords"] = a;
                         return toolJson(j);
                     }});
    tools.push_back({{"score_motifs", "List the motif definitions of the current song version: id, scale degrees, durations in ticks (read only).",
                      strictObject({}), true},
                     [base](const Json&) {
                         Json a = Json::array();
                         for (const auto& m : base->motifs) {
                             Json x = Json::object();
                             x["id"] = m.id;
                             Json d = Json::array();
                             for (int v : m.degrees) d.push(Json(v));
                             x["degrees"] = d;
                             Json du = Json::array();
                             for (Tick v : m.durations) du.push(Json(static_cast<std::int64_t>(v)));
                             x["durations"] = du;
                             a.push(x);
                         }
                         Json j = Json::object();
                         j["motifs"] = a;
                         return toolJson(j);
                     }});
    if (const mcp::ToolSpec* spec = registry.find("metrics.catalog")) {
        auto schema = mcp::strictProjection(spec->inputSchema, {"family", "kind"});
        if (schema.ok())
            tools.push_back({{"metrics_catalog", spec->description, schema.value(), true}, [&registry](const Json& in) {
                                 mcp::ToolContext ctx;
                                 auto out = registry.call("metrics.catalog", in, ctx);
                                 if (!out) return toolError("unknown tool");
                                 return ai::ToolOutcome{!out->isError, out->text.empty() ? out->structured.dump() : out->text};
                             }});
    }
    const std::string checkText = "Check a draft answer for this window before giving it: runs the same validation the workflow applies to the final "
                                  "answer (schema, track, tick range, pitch, velocity, duration, scope)";
    tools.push_back({{"window_check_draft",
                      metric ? checkText + " and, when the draft is accepted, measures one metric family on the song with the draft added, "
                                           "next to the song without it (read only; nothing is stored)."
                             : checkText + " (read only; nothing is stored).",
                      metric ? strictObject({{"draft", typed("string", "the complete mg.role.result/1 JSON document as text")},
                                             {"family", typed("string", "metric family to measure, e.g. pitch, rhythm, harmony, melody, groove")}})
                             : strictObject({{"draft", typed("string", "the complete mg.role.result/1 JSON document as text")}}),
                      true},
                     [base, scope, metric](const Json& in) {
                         auto parsed = Json::parse(in["draft"].asString());
                         Json j = Json::object();
                         if (!parsed.ok()) {
                             j["accepted"] = false;
                             j["issues"] = Json(JsonArray{Json(orch::formatUnparsableDraftLine())});  // MG-1144 D1
                             return toolJson(j);
                         }
                         const orch::IngestResult r = orch::ingestRoleResultJson(*base, scope, parsed.value());
                         j["accepted"] = r.ok();
                         j["outcome"] = std::string(orch::ingestOutcomeName(r.outcome));
                         Json is = Json::array();
                         for (const auto& line : orch::formatIssueLinesWithPositions(*base, parsed.value(), r.issues)) is.push(Json(line));
                         j["issues"] = is;
                         if (!metric) return toolJson(j);  // MG-1144: accepted, outcome and issues only
                         j["notes_added"] = static_cast<std::int64_t>(r.patch.add.size());
                         if (r.candidate) {
                             const std::string family = in["family"].asString();
                             std::map<std::string, double> before;
                             for (const auto& v : analysis::computeSymbolicMetrics(*base)) {
                                 const auto* s = analysis::findMetricSpec(v.id);
                                 if (s && s->family == family && !v.unknown && std::isfinite(v.value)) before[v.id] = v.value;
                             }
                             Json ms = Json::array();
                             for (const auto& v : analysis::computeSymbolicMetrics(*r.candidate)) {
                                 const auto* s = analysis::findMetricSpec(v.id);
                                 if (!s || s->family != family) continue;
                                 Json x = Json::object();
                                 x["id"] = v.id;
                                 if (!v.unknown && std::isfinite(v.value)) x["with_draft"] = v.value;
                                 if (auto it = before.find(v.id); it != before.end()) x["without_draft"] = it->second;
                                 x["unknown"] = v.unknown;
                                 ms.push(x);
                             }
                             j["family"] = family;
                             j["metrics"] = ms;
                             j["aesthetic_judgement"] = false;
                         }
                         return toolJson(j);
                     }});
    (void)w;
    // MG-1145: identity for the GEN census (never sent). Harness handlers declare their behaviour version here, beside
    // the handlers above; bump a constant whenever that handler's behaviour changes. metrics_catalog is the registry tool.
    for (auto& t : tools) {
        const std::string& n = t.definition.name;
        if (n == "metrics_catalog") {
            const mcp::ToolSpec* spec = registry.find("metrics.catalog");
            t.identity = {"registry", "metrics.catalog", spec ? spec->version : 0, "analyze", "stateless"};
        } else if (n == "score_summary") t.identity = {"harness", n, kScoreSummaryBehaviourVersion, "read", "validated_snapshot"};
        else if (n == "score_sections") t.identity = {"harness", n, kScoreSectionsBehaviourVersion, "read", "validated_snapshot"};
        else if (n == "score_notes") t.identity = {"harness", n, kScoreNotesBehaviourVersion, "read", "validated_snapshot"};
        else if (n == "score_harmony") t.identity = {"harness", n, kScoreHarmonyBehaviourVersion, "read", "validated_snapshot"};
        else if (n == "score_motifs") t.identity = {"harness", n, kScoreMotifsBehaviourVersion, "read", "validated_snapshot"};
        else if (n == "window_check_draft") {
            // MG-1146: the ingestion rules it enforces, stated byte for byte in the shared facts (kGenSharedFacts).
            t.identity = {"harness", n, kWindowCheckDraftBehaviourVersion, "analyze", "validated_snapshot"};
            t.identity.constraints = {{"window.track_only", "Add notes for this track only."}, {"window.no_modify", "do not modify or remove notes."}};
        }
    }
    return tools;
}

// MG-3518: the comparison tool set: only the read-only score readers of windowTools (declared side effect "read"), in
// offer order; no evaluation, metric, draft-check or ranking tool. `planted` (mock script comparison_planted, tests only)
// keeps window_check_draft (last in windowTools, so after the readers) so that the check below can be shown to refuse it.
std::vector<ai::ClientTool> comparisonTools(const mcp::ToolRegistry& registry, std::shared_ptr<const Composition> score, const orch::StudyWindow& w,
                                            const orch::IngestScope& scope, bool planted) {
    std::vector<ai::ClientTool> out;
    for (auto& t : windowTools(registry, score, w, scope)) {
        if (t.identity.sideEffect == "read") out.push_back(std::move(t));
        else if (planted && t.definition.name == "window_check_draft") out.push_back(std::move(t));
    }
    return out;
}
// MG-3518 FR-003: the tools of a list that a comparison run must not offer (scores, measures or ranks), in offer order.
std::vector<std::string> comparisonRefused(const std::vector<ai::ClientTool>& tools) {
    std::vector<std::string> refused;
    for (const auto& t : tools) {
        const std::string& n = t.definition.name;
        const bool scoring = t.identity.sideEffect != "read" || n.rfind("evaluate_", 0) == 0 || n.rfind("metrics_", 0) == 0 ||
                             n == "window_check_draft" || n.find("rank") != std::string::npos;
        if (scoring) refused.push_back(n);
    }
    return refused;
}

// Holds a pre-built chain (built on the main thread, used by one worker at a time).
class ForwardProvider : public ai::ModelProvider {
public:
    explicit ForwardProvider(ai::ModelProvider& p) : p_(p) {}
    std::string name() const override { return p_.name(); }
    bool isMock() const override { return p_.isMock(); }
    ai::ProviderCapabilities capabilities() const override { return p_.capabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override { return p_.send(req); }
    void cancel() override { p_.cancel(); }

private:
    ai::ModelProvider& p_;
};

// chore C33: the bench cells send requests without a model id; the MG-871 key-ring layer prices each request by its
// model and refuses an unpriced one (keyring.unreservable). On the key-ring route the bench fills in the run's model.
class ModelFillProvider : public ai::ModelProvider {
public:
    ModelFillProvider(ai::ModelProvider& p, std::string model) : p_(p), model_(std::move(model)) {}
    std::string name() const override { return p_.name(); }
    bool isMock() const override { return p_.isMock(); }
    ai::ProviderCapabilities capabilities() const override { return p_.capabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        if (!req.model.empty()) return p_.send(req);
        ai::StructuredRequest r = req;
        r.model = model_;
        return p_.send(r);
    }
    void cancel() override { p_.cancel(); }

private:
    ai::ModelProvider& p_;
    std::string model_;
};

// A chain (owned) behind the optional checkpoint replay layer.
class ChainWithReplay : public ai::ModelProvider {
public:
    ChainWithReplay(std::unique_ptr<ai::ModelProvider> chain, std::shared_ptr<Checkpoint> cp, std::shared_ptr<WireState> wire,
                    std::function<std::string(const ai::StructuredRequest&)> keyOf)
        : chain_(std::move(chain)) {
        if (cp) replay_ = std::make_unique<ReplayProvider>(*chain_, std::move(cp), std::move(wire), std::move(keyOf));
    }
    std::string name() const override { return chain_->name(); }
    bool isMock() const override { return chain_->isMock(); }
    ai::ProviderCapabilities capabilities() const override { return chain_->capabilities(); }
    void cancel() override { chain_->cancel(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override { return replay_ ? replay_->send(req) : chain_->send(req); }

private:
    std::unique_ptr<ai::ModelProvider> chain_;
    std::unique_ptr<ReplayProvider> replay_;
};

std::string windowKeyOf(const ai::StructuredRequest& req) {
    if (req.turns.empty()) return "unknown";
    auto j = Json::parse(req.turns.front().text);
    return j.ok() ? planKeyOf(j.value()["task"].asString()) : std::string("unknown");
}

// MG-1134: what the fullsong workflow's windows sent and received (requests and tool calls), for the record blocks.
struct FullsongRecorder {
    std::mutex m;
    std::filesystem::path toolLog;
    std::string cell;
    orch::TrackRoles roles;
    int toolOrder = 0, localIds = 0, truncated = 0;
    bool toolLogFailed = false, allReported = true;
    std::map<std::string, int> loops;  // tool loops started per window (= its attempts)
    std::vector<orch::RequestRecord> requests;
    std::vector<std::string> texts;  // the answer text of each request, for the records folder only
    ai::TokenUsage usage;
    std::int64_t totalMs = 0, maxMs = 0;

    // One answered or failed request; a refusal before the send is no request.
    void request(const std::string& window, const std::string& id, const std::string& text, bool ok, ai::StopReason stop, const std::string& stopRaw,
                 const ai::ProviderFailure& failure, const ai::TokenUsage& u, std::int64_t ms, bool fromCheckpoint) {
        if (!ok && ai::failedBeforeSending(failure)) return;
        std::lock_guard<std::mutex> lk(m);
        orch::RequestRecord q;
        q.window = window;
        q.requestId = id.empty() ? "local-" + std::to_string(++localIds) : ai::boundedRedacted(id, ai::kRecordIdBytes);
        q.textSha256 = sha256Hex(text);
        q.stopReason = ai::boundedRedacted(stopRaw, ai::kRecordIdBytes);
        q.failureCode = ok ? std::string() : failure.code;
        q.success = ok;
        q.fromCheckpoint = fromCheckpoint;
        q.usageReported = u.reported;  // MG-3313: unknown usage is written as not reported, never as 0
        q.inputTokens = u.inputTokens;
        q.outputTokens = u.outputTokens;
        q.wallMs = ms;
        requests.push_back(std::move(q));
        texts.push_back(text);
        if (stop == ai::StopReason::MaxTokens || failure.code == "response.truncated") ++truncated;
        allReported = allReported && u.reported;
        usage.inputTokens += u.inputTokens;
        usage.outputTokens += u.outputTokens;
        usage.cacheCreationInputTokens += u.cacheCreationInputTokens;
        usage.cacheReadInputTokens += u.cacheReadInputTokens;
        usage.reasoningTokens += u.reasoningTokens;
        totalMs += ms;
        maxMs = std::max(maxMs, ms);
    }
    // The tools of one loop, each call writing one tool_result row before its result goes back to the model.
    static std::vector<ai::ClientTool> logged(const std::shared_ptr<FullsongRecorder>& self, const std::string& window, const std::string& track,
                                              std::vector<ai::ClientTool> tools) {
        int attempt = 0;
        {
            std::lock_guard<std::mutex> lk(self->m);
            attempt = self->loops[window]++;
        }
        for (auto& t : tools) {
            orch::ToolCallSite site;
            site.cell = self->cell;
            site.window = window;
            site.windowTrack = track;
            site.attempt = attempt;
            site.tool = t.definition.name;
            if (!t.identity.handlerEntry.empty())
                site.handlerDigest = ai::handlerDigest(t.identity.source, t.identity.handlerEntry, t.identity.behaviourVersion);
            t.handler = [self, site, inner = t.handler](const Json& in) {
                const ai::ToolOutcome out = inner(in);
                std::lock_guard<std::mutex> lk(self->m);
                orch::ToolCallSite here = site;
                here.order = ++self->toolOrder;
                if (!orch::appendToolResultRow(self->toolLog, orch::toolResultRow(here, in, out.ok, out.content, self->roles)).ok()) {
                    self->toolLogFailed = true;  // FR-020: named at once, and no further request is sent
                    noteRecordFailure(QString::fromStdWString(self->toolLog.wstring()), "a row could not be written");
                }
                return out;
            };
        }
        return tools;
    }
};

// MG-1134: outermost layer of a fullsong window's provider; notes every request for the records.
class RequestLogProvider : public ai::ModelProvider {
public:
    RequestLogProvider(std::unique_ptr<ai::ModelProvider> inner, std::shared_ptr<FullsongRecorder> rec) : inner_(std::move(inner)), rec_(std::move(rec)) {}
    std::string name() const override { return inner_->name(); }
    bool isMock() const override { return inner_->isMock(); }
    ai::ProviderCapabilities capabilities() const override { return inner_->capabilities(); }
    void cancel() override { inner_->cancel(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        t_fromCheckpoint = false;
        const auto t0 = std::chrono::steady_clock::now();
        ai::StructuredResponse r = inner_->send(req);
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
        rec_->request(windowKeyOf(req), r.requestId, r.text, r.ok, r.stopReason, r.stopReasonRaw, r.failure, r.usage, static_cast<std::int64_t>(ms),
                      t_fromCheckpoint);
        return r;
    }

private:
    std::unique_ptr<ai::ModelProvider> inner_;
    std::shared_ptr<FullsongRecorder> rec_;
};

Json checkpointSummary(const std::shared_ptr<Checkpoint>& cp) {
    Json j = Json::object();
    j["enabled"] = static_cast<bool>(cp);
    if (cp) {
        j["answers_saved_before_this_process"] = static_cast<std::int64_t>(cp->saved.size());
        j["replayed_this_process"] = cp->replayed;
        j["uncertain_not_resent_this_process"] = cp->uncertain;
        j["replay_refused_this_process"] = cp->refused;
    }
    return j;
}

void plantedDryRunSend();  // MG-1078 planted defect (tests only), defined after the scripted mock adapter

void installMockAdapters(qt::ProviderFactory& factory, const std::string& script, std::shared_ptr<const Composition> reference = nullptr);

// ---------------- MG-1145 GEN route: G1 census and G2 caps ----------------
// The tools study's T arm (`--tool-subset gen-t`, a stand-in for MG-1133's selector; plan.md divergence note) offers the
// three MG-374 evaluation tools and the harness window tools above. `gen-census` lists them per (role, stage) with the
// digests of the request as serialized for the wire; a GEN run checks every request with the same ai::checkGenRequest
// before it leaves the window (GenRequestGate). Contract: specs/1145-mg-1145-gen-adapter-a-g1-census-g2-caps/contracts/.
struct GenTestHooks {
    std::function<std::vector<ai::ClientTool>(const std::string& role)> tools;  // planted T-arm set (tests only)
    QString binaryPath;                                                          // census binary (tests only)
    std::optional<QString> tokenDir;                                             // build-tokens folder (tests only)
} g_genHooks;
struct GenRunState {
    std::mutex m;
    std::vector<std::string> refusals;  // the gate's refusal codes, in order (each one is that attempt's stop reason)
    std::int64_t adapterSendsAtFirstRefusal = -1;
} g_genRun;

struct GenSettings {
    std::string toolSubset = "gen-t";
    ai::GenCaps caps;
    // MG-1146: the guard-family list, pinned by path and sha256 (loaded by loadGuardList before any provider exists).
    QString guardPath;
    std::string guardSha256;
    std::set<std::string> deniedFamilies;
};
// MG-1146: the shared facts both arms receive, as far as the GEN tools need them (MG-1133 stand-in, plan.md divergence
// note): the constraint section whose texts the window system text states word for word. Tests may replace it.
constexpr const char* kGenSharedFacts =
    "constraints:\nwindow.track_only: Add notes for this track only.\nwindow.no_modify: do not modify or remove notes.\n";
std::optional<std::string> g_genSharedFactsOverride;
const char* kGenMockNote = "GEN mock F16 run (scripted mock, no transport): not a real model result, never real evidence";  // mgrv::testing::setGenSharedFacts (tests only)
std::string genSharedFacts() { return g_genSharedFactsOverride ? *g_genSharedFactsOverride : std::string(kGenSharedFacts); }

// A strict integer option: absent gives def; anything but a plain integer in [lo, hi] is a usage error (nullopt).
std::optional<std::int64_t> strictRange(const Args& a, const std::string& key, std::int64_t def, std::int64_t lo, std::int64_t hi) {
    if (!a.v.count(key)) return def;
    bool ok = false;
    const QString v = a.get(key);
    const qlonglong n = v.toLongLong(&ok);
    if (ok && v == QString::number(n) && n >= lo && n <= hi) return static_cast<std::int64_t>(n);
    std::fprintf(stderr, "usage: --%s takes an integer in %lld..%lld (got '%s')\n", key.c_str(), static_cast<long long>(lo), static_cast<long long>(hi),
                 v.toStdString().c_str());
    return std::nullopt;
}

// The GEN options: outer nullopt = usage error (printed); inner nullopt = no GEN route (fullsong without --tool-subset).
std::optional<std::optional<GenSettings>> genSettingsFrom(const Args& a, bool census) {
    // MG-1133: --tool-turns is the general T-arm bound (FullsongOptions), so it alone does not select the GEN route.
    const bool any = a.v.count("tool-subset") || a.v.count("request-bytes") || a.v.count("tool-result-bytes") || a.v.count("guard-families") ||
                     a.v.count("guard-families-sha256");
    if (!census && !any) return std::optional<GenSettings>();
    if (!census && !a.v.count("tool-subset")) {
        std::fprintf(stderr, "usage: --request-bytes, --tool-result-bytes and --guard-families need --tool-subset gen-t\n");
        return std::nullopt;
    }
    GenSettings g;
    g.toolSubset = a.get("tool-subset", "gen-t").toStdString();
    if (g.toolSubset != "gen-t") {
        std::fprintf(stderr, "usage: --tool-subset gen-t (got '%s')\n", g.toolSubset.c_str());
        return std::nullopt;
    }
    const auto turns = strictRange(a, "tool-turns", ai::kGenTurnBoundDefault, 1, 32);
    const auto request = strictRange(a, "request-bytes", ai::kGenRequestBytesDefault, 1024, 8388608);
    const auto result = strictRange(a, "tool-result-bytes", ai::kGenResultBytesDefault, ai::kGenResultBytesMin, ai::kGenResultBytesMax);
    if (!turns || !request || !result) return std::nullopt;
    g.caps.turnBound = static_cast<int>(*turns);
    g.caps.requestBytes = *request;
    g.caps.resultBytes = *result;
    // MG-1146: the guard-family list is required on the GEN route and for the census (usage when missing or empty).
    g.guardPath = a.get("guard-families");
    g.guardSha256 = a.get("guard-families-sha256").toStdString();
    if (g.guardPath.isEmpty() || g.guardSha256.empty()) {
        std::fprintf(stderr, "usage: the GEN route needs --guard-families PATH and --guard-families-sha256 HEX\n");
        return std::nullopt;
    }
    static_assert(ai::kGenToolsPerRole == static_cast<int>(orch::kMaxRoleTools), "one request carries one role's tools");
    return std::optional<GenSettings>(g);
}

// The main checkout of the git checkout that contains `start` (a linked worktree resolves through its commondir).
QString mainCheckoutFrom(const QString& start) {
    QDir d(QFileInfo(start).absoluteFilePath());
    for (int i = 0; i < 64; ++i) {
        const QFileInfo gi(d.filePath(".git"));
        if (gi.isDir()) return d.absolutePath();
        if (gi.isFile()) {
            QFile f(gi.absoluteFilePath());
            if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return {};
            const QString line = QString::fromUtf8(f.readLine()).trimmed();
            if (!line.startsWith("gitdir:")) return {};
            const QString gitdir = QDir::cleanPath(d.absoluteFilePath(line.mid(7).trimmed()));
            QString common = gitdir;
            QFile cd(QDir(gitdir).filePath("commondir"));
            if (cd.open(QIODevice::ReadOnly | QIODevice::Text)) common = QDir::cleanPath(QDir(gitdir).absoluteFilePath(QString::fromUtf8(cd.readLine()).trimmed()));
            return QFileInfo(common).absolutePath();
        }
        if (!d.cdUp()) break;
    }
    return {};
}
std::vector<QString> genTokenDirs() {
    if (g_genHooks.tokenDir) return {*g_genHooks.tokenDir};
    std::vector<QString> dirs;
    for (const QString& start : {QDir::currentPath(), QCoreApplication::applicationDirPath()}) {
        const QString main = mainCheckoutFrom(start);
        if (main.isEmpty()) continue;
        const QString dir = QDir(main).filePath(".claude/worktrees/build-tokens");
        if (std::find(dirs.begin(), dirs.end(), dir) == dirs.end()) dirs.push_back(dir);
    }
    return dirs;
}
// The canonical form of a path that may not exist yet: the nearest existing ancestor resolved, the rest appended.
QString resolvedPath(const QString& p) {
    QString abs = QDir::cleanPath(QFileInfo(p).absoluteFilePath());
    QString rest;
    while (!abs.isEmpty() && !QFileInfo::exists(abs)) {
        const QFileInfo fi(abs);
        rest = rest.isEmpty() ? fi.fileName() : fi.fileName() + "/" + rest;
        const QString parent = fi.absolutePath();
        if (parent == abs) break;
        abs = parent;
    }
    const QString canon = QFileInfo(abs).canonicalFilePath();
    const QString base = canon.isEmpty() ? abs : canon;
    return rest.isEmpty() ? base : QDir::cleanPath(base + "/" + rest);
}
// Under a protected root (case-insensitive everywhere: a false match refuses, it never lets a run through).
bool underRoot(const QString& path, const QString& root) {
    const QString p = resolvedPath(path), r = resolvedPath(root);
    return p.compare(r, Qt::CaseInsensitive) == 0 || p.startsWith(r.endsWith('/') ? r : r + "/", Qt::CaseInsensitive);
}
// Refusal before anything is written (FR-005): quiet window or protected path; empty = allowed.
std::string genRunRefusal(const QString& out) {
    const auto dirs = genTokenDirs();
    for (const QString& d : dirs) {
        const QString marker = QDir(d).filePath("quiet-window");
        if (QFileInfo::exists(marker)) return "gen.quiet_window: " + marker.toStdString() + "; nothing was run";
    }
    if (!qEnvironmentVariable("MG_QUIET_WINDOW").isEmpty()) return "gen.quiet_window: MG_QUIET_WINDOW (test override); nothing was run";
    std::vector<QString> roots;
    if (qEnvironmentVariableIsSet("MG_PROTECTED_ROOTS")) {
        for (const QString& r : qEnvironmentVariable("MG_PROTECTED_ROOTS").split(';', Qt::SkipEmptyParts)) roots.push_back(r.trimmed());
    } else {
        for (const QString& d : dirs)
            for (const char* name : {"quiet-window", "protected-roots.txt"}) {
                QFile f(QDir(d).filePath(name));
                if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) continue;
                while (!f.atEnd()) {
                    const QString line = QString::fromUtf8(f.readLine()).trimmed();
                    if (!line.isEmpty() && !line.startsWith('#') && QDir::isAbsolutePath(line)) roots.push_back(line);
                }
            }
    }
    const QString exe = g_genHooks.binaryPath.isEmpty() ? QCoreApplication::applicationFilePath() : g_genHooks.binaryPath;
    for (const QString& r : roots) {
        if (!out.isEmpty() && underRoot(out, r)) return "gen.protected_path: --out is under a protected root; nothing was run";
        if (underRoot(exe, r)) return "gen.protected_path: the running executable is under a protected root; nothing was run";
    }
    return {};
}

// MG-1146: every MetricSpec::family of the metric registry (the names a guard-family list may use).
std::set<std::string> registeredMetricFamilies() {
    std::set<std::string> f;
    for (const auto& s : analysis::metricRegistry()) f.insert(s.family);
    return f;
}
// MG-1146: loads the pinned guard-family list; "" = loaded, else the gen.guard_list_invalid message (exit 7).
std::string loadGuardList(GenSettings& g) {
    QFile f(g.guardPath);
    if (!f.open(QIODevice::ReadOnly)) return "gen.guard_list_invalid: the guard-family list cannot be read; nothing was sent";
    const QByteArray bytes = f.readAll();
    auto r = ai::parseGuardFamilyList(std::string_view(bytes.constData(), static_cast<std::size_t>(bytes.size())), g.guardSha256,
                                      registeredMetricFamilies());
    if (!r.ok()) return r.error().code + ": " + r.error().message + "; nothing was sent";
    g.deniedFamilies = r.value();
    return {};
}

const mcp::ToolRegistry& genRegistry() {
    static const mcp::ToolRegistry registry = mcp::inAppRegistry();
    return registry;
}
// The T arm's tools for one window, in the order the workflow offers them (the MG-374 evaluation tools, then the window
// tools); a planted set replaces them in tests.
// MG-1146: the validated snapshot of one window job (MG-1133 stand-in): cell = the GEN arm and the window, the job's base
// revision, its score (immutable) and the shared facts.
std::shared_ptr<const ai::GenContext> genWindowContext(std::shared_ptr<const Composition> score, const std::string& revisionHash,
                                                       const orch::StudyWindow& w) {
    auto snap = std::make_shared<ai::ValidatedSnapshot>();
    snap->cellId = "fullsong.gen-t." + w.key;
    snap->windowIndex = w.index;
    snap->revisionHash = revisionHash;
    snap->score = std::move(score);
    snap->sharedFacts = genSharedFacts();
    auto ctx = std::make_shared<ai::GenContext>();
    ctx->record = ai::validationRecordOf(*snap);  // validated at window start
    ctx->snapshot = snap;
    return ctx;
}
// The T arm's tools for one window: the harness window tools read the validated snapshot (MG-1146: no MG-374 evaluation
// tool and no metrics_catalog, so no metric leaves a GEN call), each wrapped by the context check and the read-only
// guard; a planted set replaces them in tests (wrapped the same way).
std::vector<ai::ClientTool> genArmTools(std::shared_ptr<const ai::GenContext> ctx, const orch::StudyWindow& w, const orch::IngestScope& scope,
                                        const std::set<std::string>& denied) {
    std::vector<ai::ClientTool> tools;
    if (g_genHooks.tools) tools = g_genHooks.tools(w.role);
    else
        for (auto& t : windowTools(genRegistry(), ctx->snapshot->score, w, scope))
            if (t.definition.name != "metrics_catalog") tools.push_back(std::move(t));
    for (auto& t : tools) t = ai::guardedGenTool(std::move(t), ctx, denied);
    return tools;
}
std::string hexSha256(const QByteArray& bytes) { return QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex().toStdString(); }

// The census of one build and setting (data-model.md "Census"); null Json on an internal error.
Json buildGenCensus(const GenSettings& gs, const std::string& model, const std::string& effort, int maxTokens) {
    auto refR = orch::offlineReference();
    if (!refR.ok()) return Json();
    const auto base = std::make_shared<const Composition>(refR.value());
    const auto windows = orch::studyWindows(*base);
    std::map<std::string, orch::StudyWindow> firstByRole;  // the fixed census window of each role: its first window
    for (const auto& w : windows) firstByRole.emplace(w.role, w);
    Json entries = Json::array(), notOffer = Json::array(), failed = Json::array();
    auto fail = [&](const std::string& code, const std::string& limit, std::int64_t count, std::int64_t cap, const std::string& role,
                    const std::string& stage, const std::string& tool) {
        Json f = Json::object();
        f["code"] = code;
        f["limit"] = limit;
        f["count"] = count;
        f["cap"] = cap;
        f["role"] = role;
        f["stage"] = stage;
        if (!tool.empty()) f["tool"] = tool;
        failed.push(f);
    };
    std::vector<ai::ClientTool> offeredAll;  // MG-1146: every offered tool, for the hidden-constraint check
    for (const auto& [role, w] : firstByRole) {
        const orch::IngestScope scope = orch::windowScope(*base, w);
        const auto ctx = genWindowContext(base, edit::canonicalEventHash(*base), w);
        for (const char* stage : {"critique", "draft", "repair"}) {  // sorted; the same tools at every stage (plan.md note)
            const std::string st = stage;
            const std::string text = st == "draft"    ? orch::windowRequestText(*base, w, 0)
                                     : st == "repair" ? orch::windowRequestText(*base, w, 1, {"ingest.json"})
                                                      : orch::windowRequestText(*base, w, 1, {"critique.finding"});
            const auto tools = genArmTools(ctx, w, scope, gs.deniedFamilies);
            std::set<std::string> names;
            std::vector<const ai::ClientTool*> offer;
            for (const auto& t : tools) {
                std::string reason;
                if (!names.insert(t.definition.name).second) reason = "duplicate_name";
                else if (std::string r = ai::genNotOfferableReason(t); !r.empty()) reason = r;  // MG-1146
                else if (t.definition.strict) {
                    const auto rep = ai::checkProviderSchema(t.definition.inputSchema);
                    if (!rep.ok) reason = "not_projectable: " + rep.problems.front();
                }
                if (reason.empty()) {
                    offer.push_back(&t);
                    offeredAll.push_back(t);
                    continue;
                }
                Json n = Json::object();
                n["role"] = role;
                n["stage"] = st;
                n["name"] = t.definition.name;
                n["reason"] = reason;
                notOffer.push(n);
                fail("gen.not_offerable", "offerable", 1, 0, role, st, t.definition.name);
            }
            ai::StructuredRequest req;
            req.model = model;
            req.system = windowSystemText(*base, w);
            req.turns = {{"user", text, {}, {}}};
            req.maxTokens = maxTokens;
            for (const auto* t : offer) req.tools.push_back(t->definition);
            const QByteArray body = qt::buildMessagesBody(req, QString::fromStdString(model), false, QString::fromStdString(effort));
            const QJsonArray qtools = QJsonDocument::fromJson(body).object().value("tools").toArray();
            auto parsed = Json::parse(body.toStdString());
            if (!parsed.ok() || qtools.size() != static_cast<qsizetype>(offer.size())) return Json();
            const Json& mbody = parsed.value();
            const auto counts = ai::countGenRequest(mbody, body.size());
            Json rows = Json::array();
            for (std::size_t i = 0; i < offer.size(); ++i) {
                const QJsonObject qt = qtools[static_cast<qsizetype>(i)].toObject();
                const Json& schema = mbody["tools"].asArray()[i]["input_schema"];
                const auto rep = ai::checkProviderSchema(schema);
                const ai::ToolIdentity& id = offer[i]->identity;
                Json r = Json::object();
                r["name"] = qt.value("name").toString().toStdString();
                r["source"] = id.source;
                r["handler_entry"] = id.handlerEntry;
                r["behaviour_version"] = id.behaviourVersion;
                r["projected_schema_sha256"] = hexSha256(QJsonDocument(qt.value("input_schema").toObject()).toJson(QJsonDocument::Compact));
                r["description_sha256"] = hexSha256(qt.value("description").toString().toUtf8());
                r["handler_digest"] = ai::handlerDigest(id.source, id.handlerEntry, id.behaviourVersion);
                r["side_effect"] = id.sideEffect;
                r["snapshot_read"] = id.snapshotRead;
                r["required_parameters"] = static_cast<std::int64_t>(schema["required"].isArray() ? schema["required"].size() : 0);
                r["optional_parameters"] = rep.optionalParameters;
                r["union_parameters"] = rep.unionParameters;
                Json fams = Json::array();  // MG-1146 declarations
                for (const auto& f : id.metricFamilies) fams.push(Json(f));
                r["metric_families"] = fams;
                Json cons = Json::array();
                for (const auto& [cid, ctext] : id.constraints) {
                    Json c = Json::object();
                    c["id"] = cid;
                    c["text_sha256"] = hexSha256(QByteArray::fromStdString(ctext));
                    cons.push(c);
                }
                r["constraints"] = cons;
                rows.push(r);
            }
            Json c = Json::object();
            c["tools"] = counts.tools;
            c["strict_tools"] = counts.strictTools;
            c["optional_parameters"] = counts.optionalParameters;
            c["union_parameters"] = counts.unionParameters;
            c["request_bytes"] = counts.requestBytes;
            Json e = Json::object();
            e["role"] = role;
            e["stage"] = st;
            e["counts"] = c;
            e["tools"] = rows;
            entries.push(e);
            for (const auto& f : ai::genCapFailures(counts, gs.caps)) fail(f.code, f.limit, f.count, f.cap, role, st, "");
        }
    }
    // MG-1146 FR-007: every declared constraint is stated byte for byte in the shared facts.
    const auto hidden = ai::hiddenConstraints(offeredAll, genSharedFacts());
    std::set<std::pair<std::string, std::string>> hiddenSeen;
    for (const auto& [tool, cid] : hidden) {
        if (!hiddenSeen.insert({tool, cid}).second) continue;
        Json f = Json::object();
        f["code"] = "gen.hidden_constraint";
        f["limit"] = "shared_facts";
        f["count"] = 1;
        f["cap"] = 0;
        f["role"] = "";
        f["stage"] = "";
        f["tool"] = tool;
        f["constraint"] = cid;
        failed.push(f);
    }
    Json settings = Json::object();
    settings["variant"] = "tool_use";
    settings["tool_subset"] = gs.toolSubset;
    settings["tool_turns"] = gs.caps.turnBound;
    settings["tool_result_bytes"] = gs.caps.resultBytes;
    settings["request_bytes"] = gs.caps.requestBytes;
    settings["model"] = model;
    settings["effort"] = effort;
    settings["max_tokens"] = maxTokens;
    settings["guard_families_sha256"] = gs.guardSha256;
    Json caps = Json::object();
    caps["tools_per_role"] = gs.caps.toolsPerRole;
    caps["strict_tools"] = gs.caps.strictTools;
    caps["optional_parameters"] = gs.caps.optionalParameters;
    caps["union_parameters"] = gs.caps.unionParameters;
    caps["result_bytes"] = gs.caps.resultBytes;
    caps["request_bytes"] = gs.caps.requestBytes;
    caps["turn_bound"] = gs.caps.turnBound;
    QFile exe(g_genHooks.binaryPath.isEmpty() ? QCoreApplication::applicationFilePath() : g_genHooks.binaryPath);
    if (!exe.open(QIODevice::ReadOnly)) return Json();
    QCryptographicHash h(QCryptographicHash::Sha256);
    if (!h.addData(&exe)) return Json();
    Json doc = Json::object();
    doc["schema"] = "mg.gen.census/1";
    doc["binary_sha256"] = h.result().toHex().toStdString();
    doc["settings"] = settings;
    doc["caps"] = caps;
    doc["entries"] = entries;
    doc["not_offerable"] = notOffer;
    doc["failed_conditions"] = failed;
    // MG-1146 header: the guard list's file name (no folder: the census holds no path, MG-1145 FR-013) and hash, the
    // hidden-constraint verdict and the documented residual limits (research D3, D7).
    doc["guard_families_path"] = QFileInfo(gs.guardPath).fileName().toStdString();
    doc["guard_families_sha256"] = gs.guardSha256;
    doc["hidden_constraint_check"] = hidden.empty() ? "pass" : "fail";
    doc["notes"] = "residual limits: a handler that re-implements a metric formula with its own code, and a constraint a handler "
                   "enforces without declaring it, are not seen by the run-time guard or the hidden-constraint check (MG-1146 research D3, "
                   "D7); the handler digest and research's per-tool read cover them";
    doc["census_sha256"] = ai::censusSha256(doc);
    return doc;
}

// `real_validation gen-census --out FILE [--tool-subset gen-t] [--tool-turns N] [--request-bytes N]
// [--tool-result-bytes N] [--model ID]`: no key, no chain, no send. Exit 0 written and every limit met, 5 written with a
// failed condition, 7 refused before start (nothing written), 2 usage, 1 internal error (MG-1023 table).
int cmdGenCensus(const Args& a) {
    const QString out = a.get("out");
    if (out.isEmpty()) {
        std::fprintf(stderr, "usage: real_validation gen-census --out FILE [--tool-subset gen-t] [--tool-turns N] [--request-bytes N] "
                             "[--tool-result-bytes N] [--model ID]\n");
        return 2;
    }
    auto gs = genSettingsFrom(a, true);
    if (!gs) return 2;
    if (const std::string refusal = genRunRefusal(out); !refusal.empty()) {
        std::fprintf(stderr, "%s\n", refusal.c_str());
        return 7;
    }
    if (const std::string bad = loadGuardList(**gs); !bad.empty()) {
        std::fprintf(stderr, "%s\n", bad.c_str());
        return 7;
    }
    const std::string model = a.get("model", "claude-opus-5-5").toStdString();
    const Json doc = buildGenCensus(**gs, model, "low", 3000);
    if (!doc.isObject()) {
        std::fprintf(stderr, "gen.internal: the census request could not be built\n");
        return 1;
    }
    QDir().mkpath(QFileInfo(out).absolutePath());
    if (!writeFile(out, doc.dump() + "\n")) {
        std::fprintf(stderr, "gen.internal: %s could not be written\n", out.toStdString().c_str());
        return 1;
    }
    const auto& failed = doc["failed_conditions"].asArray();
    std::printf("gen-census: %zu entries, %zu failed conditions, census_sha256 %s; nothing was sent\n", doc["entries"].size(), failed.size(),
                doc["census_sha256"].asString().c_str());
    for (const auto& f : failed)
        std::printf("  %s: %s %lld > %lld (role %s, stage %s)\n", f["code"].asString().c_str(), f["limit"].asString().c_str(),
                    static_cast<long long>(f["count"].asInt()), static_cast<long long>(f["cap"].asInt()), f["role"].asString().c_str(),
                    f["stage"].asString().c_str());
    return failed.empty() ? 0 : 5;
}

// GEN request gate (G2): serializes each request with the adapter's own body builder, checks it with
// ai::checkGenRequest and refuses before the inner send. A request with only the first user turn starts a new attempt
// (the window loop's first request), which resets the request index.
class GenRequestGate : public ai::ModelProvider {
public:
    GenRequestGate(std::unique_ptr<ai::ModelProvider> owned, ai::ModelProvider* shared, ai::GenCaps caps, std::string effort)
        : owned_(std::move(owned)), p_(owned_ ? owned_.get() : shared), caps_(caps), effort_(std::move(effort)) {}
    std::string name() const override { return p_->name(); }
    bool isMock() const override { return p_->isMock(); }
    ai::ProviderCapabilities capabilities() const override { return p_->capabilities(); }
    void cancel() override { p_->cancel(); }
    void beginAttempt() { index_ = 0; }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        if (req.turns.size() <= 1) beginAttempt();
        ++index_;
        std::string role = "unknown", stage = "draft";
        if (!req.turns.empty())
            if (auto j = Json::parse(req.turns.front().text); j.ok() && j.value().isObject()) {
                if (j.value()["role"].isString()) role = j.value()["role"].asString();
                if (j.value().contains("repair")) stage = "repair";
            }
        const QByteArray body = qt::buildMessagesBody(req, QString::fromStdString(req.model), false, QString::fromStdString(effort_));
        auto parsed = Json::parse(body.toStdString());
        std::optional<ai::ProviderFailure> f =
            parsed.ok() ? ai::checkGenRequest(parsed.value(), body.size(), caps_, role, stage, index_)
                        : std::optional<ai::ProviderFailure>(ai::makeFailure(ai::FailureKind::InvalidRequest, "gen.request_bytes", "the serialized request could not be read"));
        if (f) {
            std::lock_guard<std::mutex> lk(g_genRun.m);
            g_genRun.refusals.push_back(f->code);
            if (g_genRun.adapterSendsAtFirstRefusal < 0) g_genRun.adapterSendsAtFirstRefusal = g_spy.adapterSends.load();
            return ai::failedResponse(*this, *f);
        }
        return p_->send(req);
    }

private:
    std::unique_ptr<ai::ModelProvider> owned_;
    ai::ModelProvider* p_;
    ai::GenCaps caps_;
    std::string effort_;
    int index_ = 0;
};

// MG-1147 (G5): `gen-replay --run DIR [--out FILE]` reruns every logged GEN tool call of a run from its receipt against
// the run's snapshot store and compares the output sha256 (contract specs/1147-.../contracts/gen-replay-cli.md). No
// provider, no key, no transport. Exit 0 equal, 5 mismatch, 7 guard refusal or unreadable log, 2 usage.
int cmdGenReplay(const Args& a) {
    const QString runDir = a.get("run");
    const QString outFile = a.get("out", runDir.isEmpty() ? QString() : QDir(runDir).filePath("gen-replay.json"));
    if (runDir.isEmpty()) {
        std::fprintf(stderr, "usage: real_validation gen-replay --run DIR [--out FILE]\n");
        return 2;
    }
    for (const QString& p : {runDir, outFile})
        if (const std::string refusal = genRunRefusal(p); !refusal.empty()) {
            std::fprintf(stderr, "%s\n", refusal.c_str());
            return 7;
        }
    const auto runPath = std::filesystem::path(runDir.toStdWString());
    auto rows = orch::readReceipts(runPath / orch::kGenToolResultLog);
    if (!rows.ok()) {
        std::fprintf(stderr, "%s: %s\n", rows.error().code.c_str(), rows.error().message.c_str());
        return 7;
    }
    const auto rec = orch::replayReceipts(rows.value(), orch::genF16Tools(), orch::GenSnapshotStore(runPath), static_cast<std::size_t>(ai::kGenResultBytesDefault));
    Json out = rec.toJson();
    out["note"] = "replay of logged GEN tool calls (no provider, no send)";
    const std::string text = out.dump();
    writeFile(outFile, text);
    std::printf("%s\n", text.c_str());
    for (const auto& [order, code] : rec.mismatches) std::fprintf(stderr, "%s: receipt %d\n", code.c_str(), order);
    return rec.ok() ? 0 : 5;
}

// MG-1378 (AC-2): `dry-compare --dry DIR --run DIR [--out FILE]` sets a mock aisong run's reported usage beside the
// whole-number bounds of the dry run of the same brief (contract specs/1378-.../contracts/dry-compare.md). Reads
// <dry>/dry-run.json, <run>/result.json and the result events of <run>/wire.jsonl; writes only --out (default: stdout).
// No authorization, share, key, chain or provider. Exit 0 written, 2 usage, 3 real.compare_read, 7 real.compare_not_mock or
// real.compare_mismatch (nothing written). Only reported token counts are copied: no charge of the wire log is read.
std::optional<Json> readCompareJson(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return std::nullopt;
    auto j = Json::parse(f.readAll().toStdString());
    if (!j.ok() || !j.value().isObject()) return std::nullopt;
    return j.value();
}
std::string folderName(const QString& dir) { return QFileInfo(QDir::cleanPath(dir)).fileName().toStdString(); }

int cmdDryCompare(const Args& a) {
    const QString dryDir = a.get("dry"), runDir = a.get("run"), outFile = a.get("out");
    if (dryDir.isEmpty() || runDir.isEmpty()) {
        std::fprintf(stderr, "real.usage: real_validation dry-compare --dry DIR --run DIR [--out FILE]\n");
        return 2;
    }
    const auto dry = readCompareJson(QDir(dryDir).filePath("dry-run.json"));
    const auto run = readCompareJson(QDir(runDir).filePath("result.json"));
    QFile wire(QDir(runDir).filePath("wire.jsonl"));
    if (!dry || !run || !wire.open(QIODevice::ReadOnly | QIODevice::Text)) {
        std::fprintf(stderr, "real.compare_read: %s cannot be read or parsed; nothing was written\n",
                     !dry ? "dry-run.json" : !run ? "result.json" : "wire.jsonl");
        return 3;
    }
    const Json& d = *dry;
    const Json& r = *run;
    const Json* planCell = nullptr;
    const Json* roleCell = nullptr;
    for (const auto& c : d["cells"].asArray()) {
        const std::string name = c["cell"].asString();
        if (name.size() >= 5 && name.compare(name.size() - 5, 5, "|plan") == 0) planCell = &c;
        if (name.size() >= 6 && name.compare(name.size() - 6, 6, "|roles") == 0) roleCell = &c;
    }
    if (d["schema"].asString() != "mg.real.dry_run/1" || !planCell || !roleCell) {
        std::fprintf(stderr, "real.compare_read: dry-run.json is not an aisong dry run (mg.real.dry_run/1 with a plan and a roles cell); nothing was written\n");
        return 3;
    }
    if (!r["mock"].asBool(false) || !r.contains("mock_adapter_calls")) {
        std::fprintf(stderr, "real.compare_not_mock: the run is not a mock run; only a mock run is compared; nothing was written\n");
        return 7;
    }
    Json dryId = Json::object();
    dryId["command"] = d["command"];
    dryId["brief_hash"] = d["brief_hash"];
    dryId["seed"] = d["seed"];
    dryId["provider"] = d["provider"];
    dryId["model"] = d["model"];
    dryId["max_tokens"] = (*roleCell)["max_tokens"];
    dryId["plan_max_tokens"] = (*planCell)["max_tokens"];
    dryId["max_calls"] = (*roleCell)["requests"];
    Json runId = Json::object();
    runId["command"] = r["command"];
    runId["brief_hash"] = r["brief"]["hash"];
    runId["seed"] = r.contains("seed") ? r["seed"] : Json(std::int64_t(1));  // the aisong default seed is 1
    runId["provider"] = r["provider"];
    runId["model"] = r["model"];
    runId["max_tokens"] = r["max_tokens"];
    runId["plan_max_tokens"] = r["plan_max_tokens"];
    runId["max_calls"] = r["generation"]["max_calls"];
    std::string differ;
    for (const auto& [k, v] : dryId.asObject())
        if (!(v == runId[k]) || v.isNull()) differ += (differ.empty() ? "" : ", ") + k;
    if (!differ.empty()) {
        std::fprintf(stderr, "real.compare_mismatch: the dry run and the run differ in %s; nothing was written\n", differ.c_str());
        return 7;
    }
    // The stages: request number n of a stage is bounded by its cell (input F + n x (M + kDryTurnReturnTokens), output M).
    struct Stage {
        const Json* cell;
        std::string name;
        std::int64_t first, maxTokens, requests;
        std::int64_t count = 0, input = 0, output = 0, reported = 0, missing = 0;
        bool within = true;
    };
    Stage stages[2] = {{planCell, "plan", (*planCell)["first_input_tokens"].asInt(), (*planCell)["max_tokens"].asInt(), (*planCell)["requests"].asInt()},
                       {roleCell, "roles", (*roleCell)["first_input_tokens"].asInt(), (*roleCell)["max_tokens"].asInt(), (*roleCell)["requests"].asInt()}};
    std::vector<std::string> roleOrder;
    std::map<std::string, Json> byRole;
    std::int64_t within = 0, over = 0, missing = 0, lineNumber = 0;
    while (!wire.atEnd()) {
        const QByteArray line = wire.readLine().trimmed();
        ++lineNumber;
        if (line.isEmpty()) continue;
        auto p = Json::parse(line.toStdString());
        if (!p.ok() || !p.value().isObject()) {  // a skipped line would move every later request number
            std::fprintf(stderr, "real.compare_read: line %lld of wire.jsonl cannot be read or parsed; nothing was written\n",
                         static_cast<long long>(lineNumber));
            return 3;
        }
        if (p.value()["event"].asString() != "result") continue;
        const Json& o = p.value();
        const std::string role = o["role"].isString() && !o["role"].asString().empty() ? o["role"].asString() : std::string("unlabelled");
        Stage& s = stages[role == "plan" ? 0 : 1];
        const std::int64_t n = s.count++;
        const std::int64_t boundIn = s.first + n * (s.maxTokens + kDryTurnReturnTokens), boundOut = s.maxTokens;
        const bool reported = o["usage_reported"].asBool(false) && o["input_tokens"].isInt() && o["output_tokens"].isInt() &&
                              o["input_tokens"].asInt() >= 0 && o["output_tokens"].asInt() >= 0;
        Json q = Json::object();
        q["stage"] = s.name;
        q["n"] = n;
        Json bound = Json::object();
        bound["input_tokens"] = boundIn;
        bound["output_tokens"] = boundOut;
        q["bound"] = bound;
        std::string mark = "missing";
        if (reported) {
            const std::int64_t in = o["input_tokens"].asInt(), out = o["output_tokens"].asInt();
            q["input_tokens"] = in;
            q["output_tokens"] = out;
            s.input += in;
            s.output += out;
            ++s.reported;
            mark = n < s.requests && in <= boundIn && out <= boundOut ? "within" : "over";
        } else {
            q["input_tokens"] = "missing";
            q["output_tokens"] = "missing";
            ++s.missing;
            if (n >= s.requests) mark = "over";  // beyond the stage's request count, reported or not
        }
        q["mark"] = mark;
        if (mark == "over") s.within = false;
        (mark == "within" ? within : mark == "over" ? over : missing) += 1;
        if (!byRole.count(role)) {
            roleOrder.push_back(role);
            byRole[role] = Json::array();
        }
        byRole[role].push(q);
    }
    Json stageList = Json::array();
    for (const auto& s : stages) {
        Json e = Json::object();
        e["cell"] = (*s.cell)["cell"];
        e["bound_total"] = (*s.cell)["bounds"].isObject() ? (*s.cell)["bounds"]["total"] : Json();
        Json t = Json::object();
        t["input_tokens"] = s.input;
        t["output_tokens"] = s.output;
        t["requests_reported"] = s.reported;
        t["requests_missing"] = s.missing;
        e["reported_total"] = t;
        e["within"] = !s.within ? Json(false) : s.missing > 0 ? Json("missing") : Json(true);  // unknown while a request has no usage
        stageList.push(e);
    }
    Json roles = Json::array();
    for (const auto& name : roleOrder) {
        Json e = Json::object();
        e["role"] = name;
        e["requests"] = byRole[name];
        roles.push(e);
    }
    const Json& planRes = (*planCell)["bounds"]["total"]["reservation_micros"];
    const Json& roleRes = (*roleCell)["bounds"]["total"]["reservation_micros"];
    Json money = Json::object();
    money["reservation_micros"] = planRes.isInt() && roleRes.isInt() ? Json(planRes.asInt() + roleRes.asInt()) : Json();
    money["mock_micros"] = std::int64_t(0);
    money["money_source"] = "mock";
    Json side = Json::object();
    side["path_name"] = folderName(dryDir);
    side["identity"] = dryId;
    Json runSide = Json::object();
    runSide["path_name"] = folderName(runDir);
    runSide["identity"] = runId;
    Json out = Json::object();
    out["schema"] = "mg.real.dry_compare/1";
    out["dry"] = side;
    out["run"] = runSide;
    out["stages"] = stageList;
    out["roles"] = roles;
    out["money"] = money;
    const std::string text = out.dump();
    if (outFile.isEmpty()) {
        std::printf("%s\n", text.c_str());
    } else {
        if (!writeFile(outFile, text)) {
            std::fprintf(stderr, "real.compare_read: %s cannot be written\n", folderName(outFile).c_str());
            return 3;
        }
        std::printf("dry-compare: %lld within, %lld over, %lld missing; nothing was sent\n", static_cast<long long>(within),
                    static_cast<long long>(over), static_cast<long long>(missing));
    }
    std::fflush(stdout);
    return 0;
}

// MG-1147 (G6): the scripted GEN mock F16 run of `fullsong --mock yes --variant tool_use --tool-subset gen-t
// --mock-script gen_f16 | gen_f16_fail_window --mock-fail-window K` (contract mock-f16-verdict.md; MG-1133 F16 stand-in:
// the 16 synthetic windows of orch::genF16SyntheticWindows). Exit 0 complete, 5 incomplete / gen.input_ceiling /
// gen.receipt_count, 7 guard refusal.
int genF16MockRun(const QString& outDir, GenSettings& gen, const std::string& script, int failWindow) {
    if (const std::string refusal = genRunRefusal(outDir); !refusal.empty()) {
        std::fprintf(stderr, "%s\n", refusal.c_str());
        return 7;
    }
    if (const std::string bad = loadGuardList(gen); !bad.empty()) {
        std::fprintf(stderr, "%s\n", bad.c_str());
        return 7;
    }
    orch::GenF16Options o;
    o.script = script;
    o.failWindow = failWindow;
    o.inputCeilingBytes = static_cast<std::size_t>(gen.caps.requestBytes);
    o.resultBoundBytes = static_cast<std::size_t>(gen.caps.resultBytes);
    o.sendsReal = [] {
        const auto c = mgrv::transportSpy();
        return static_cast<int>(c.wireSends + c.transportAttempts);
    };
    const auto runPath = std::filesystem::path(outDir.toStdWString());
    const auto run = orch::runGenF16Mock(orch::genF16SyntheticWindows(o.cellId), runPath, o);
    Json out = run.result;
    out["note"] = kGenMockNote;
    const std::string text = out.dump();
    writeFile(QDir(outDir).filePath("result.json"), text);
    std::printf("%s\n", text.c_str());
    if (!run.complete) std::fprintf(stderr, "%s; failed windows: %s\n", run.failure.c_str(), run.result["gen_f16"]["failed_windows"].dump().c_str());
    return run.complete ? 0 : 5;
}

// MG-1127 FR-006: every fullsong option value, checked once before anything is built or written (exit 2 on a bad,
// unknown or conflicting value). Defaults are the values the command used before (FR-008).
struct FullsongOptions {
    orch::WorkflowVariant variant = orch::WorkflowVariant::PlanOnly;
    std::string variantName = "plan_only";
    int repairs = 2, critique = 1, workers = 1, maxTokens = 3000, timeout = 300;
    bool checkDraft = false, richTools = false, noThink = false, mock = false, dryRun = false;
    bool comparison = false;  // MG-3518: the writer is offered read-only tools only
    QString windows = "all";
    std::set<std::string> keys;  // --windows keys:...
    std::string mockScript = "ok";
    std::optional<std::int64_t> songCapMicros;
    int toolTurns = 8;  // MG-1133 FR-005: requests per T attempt (1..32)
    QString briefFile, briefSha256;
    std::string briefId;
    std::uint64_t seed = 0;
    bool study = false;  // MG-1133: all four brief options given
    int killSend = 0, killMs = 0;  // MG-1134 FR-008a
    QString pauseFile;             // MG-1134 FR-015
    std::string issueTextPin;      // MG-1144 FR-004: --issue-text-sha256 (empty = not pinned)
    bool checkDraftMetric = true;  // MG-1144 FR-008: --check-draft-metric
    bool fsd = false;              // MG-1144 FR-010: study mode (plan_feedback or a new option given)
    std::optional<bool> repairTurnLocation;  // MG-3817: --repair-turn-location (not given = off and not recorded)
    bool acceptOnCheck = false;    // MG-1342: --accept-on-check
};
const std::set<std::string>& fullsongMockScripts() {
    static const std::set<std::string> k = {"ok", "local_fail", "gen_f16", "gen_f16_fail_window", "window_ok", "window_repair", "window_tools", "window_loop",
                                            "window_uncertain", "comparison_planted",
                                            "fsd_invalid_then_valid", "fsd_25_issues", "fsd_all_invalid",  // MG-1144
                                            "fsd_check_tool",  // MG-3820
                                            "fsd_repair_changes_note", "fsd_generator_and_tool",  // MG-3818, MG-3819
                                            "accept_on_check"};  // MG-1342
    return k;
}
std::optional<FullsongOptions> fullsongOptions(const Args& a, const std::string& provider) {
    FullsongOptions o;
    const bool local = provider == "local";
    auto usage = [](const std::string& m) -> std::optional<FullsongOptions> {
        std::fprintf(stderr, "usage: %s; nothing was done\n", m.c_str());
        return std::nullopt;
    };
    // MG-1144 (FR-007, FR-004, FR-008): the three strict FS-D options, checked first (contracts/cli-fullsong-fsd.md).
    o.variantName = a.get("variant", "plan_only").toStdString();
    if (o.variantName == "tool_use") o.variant = orch::WorkflowVariant::ToolUse;
    else if (o.variantName == "offline") o.variant = orch::WorkflowVariant::Offline;
    else if (o.variantName == "plan_feedback") o.variant = orch::WorkflowVariant::PlanFeedback;
    else if (o.variantName != "plan_only") {
        std::fprintf(stderr, "fullsong: --variant must be one of plan_only, plan_feedback, tool_use, offline\n");
        return std::nullopt;
    }
    if (a.v.count("issue-text-sha256")) {
        o.issueTextPin = a.get("issue-text-sha256").toStdString();
        bool hex = o.issueTextPin.size() == 64;
        for (const char c : o.issueTextPin) hex = hex && ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'));
        if (!hex) {
            std::fprintf(stderr, "fullsong: --issue-text-sha256 must be 64 lower-case hex digits\n");
            return std::nullopt;
        }
    }
    if (a.v.count("check-draft-metric")) {
        const QString m = a.get("check-draft-metric");
        if (m != "yes" && m != "no") {
            std::fprintf(stderr, "fullsong: --check-draft-metric must be yes or no\n");
            return std::nullopt;
        }
        o.checkDraftMetric = m == "yes";
    }
    if (a.v.count("repair-turn-location")) {
        const QString m = a.get("repair-turn-location");
        if (m != "yes" && m != "no") {
            std::fprintf(stderr, "fullsong: --repair-turn-location must be yes or no\n");
            return std::nullopt;
        }
        o.repairTurnLocation = m == "yes";
    }
    o.fsd = o.variant == orch::WorkflowVariant::PlanFeedback || a.v.count("issue-text-sha256") || a.v.count("check-draft-metric") ||
            o.repairTurnLocation.has_value();
    const auto range = [&](const char* name, int def, int lo, int hi, int& into) {
        const auto v = strictRange(a, name, def, lo, hi);
        if (!v) return false;
        into = static_cast<int>(*v);
        return true;
    };
    if (!range("repairs", 2, 0, 4, o.repairs) || !range("critique", 1, 0, 3, o.critique) || !range("workers", 1, 1, 16, o.workers) ||
        !range("max-tokens", local ? 8192 : 3000, 1, 128000, o.maxTokens) || !range("timeout", local ? 900 : 300, 1, 3600, o.timeout))
        return std::nullopt;
    for (auto [name, into] : {std::pair<const char*, bool*>{"check-draft", &o.checkDraft}, {"rich-tools", &o.richTools}, {"no-think", &o.noThink},
                              {"mock", &o.mock}, {"dry-run", &o.dryRun}, {"comparison", &o.comparison}, {"accept-on-check", &o.acceptOnCheck}}) {
        const auto v = strictYesNo(a, name, false);
        if (!v) return std::nullopt;
        *into = *v;
    }
    if (o.richTools && o.variant != orch::WorkflowVariant::ToolUse) return usage("--rich-tools yes needs --variant tool_use");
    // MG-3518: a comparison run of the tool-use arm; the GEN route keeps its own frozen guarded set (MG-1145/MG-1146).
    if (o.comparison && o.variant != orch::WorkflowVariant::ToolUse) return usage("--comparison yes needs --variant tool_use");
    if (o.comparison)
        for (const char* gen : {"tool-subset", "request-bytes", "tool-result-bytes", "guard-families", "guard-families-sha256"})
            if (a.v.count(gen))
                return usage("--comparison yes cannot be used with the GEN route options (--tool-subset, --request-bytes, "
                             "--tool-result-bytes, --guard-families, --guard-families-sha256)");
    // MG-1342: only where window_check_draft is offered and the run can stop between tool turns.
    if (o.acceptOnCheck && (!o.richTools || o.comparison)) return usage("--accept-on-check yes needs --variant tool_use --rich-tools yes and no --comparison yes");
    if (o.acceptOnCheck && a.v.count("tool-subset")) return usage("--accept-on-check yes cannot be used with --tool-subset");
    if (o.acceptOnCheck && g_cli) return usage("--accept-on-check yes needs the API backend: the CLI backend runs the whole tool loop as one process");
    o.windows = a.get("windows", "all");
    if (o.windows.startsWith("keys:")) {  // known keys are checked once the song is known (fullsongCheckKeys)
        for (const auto& k : o.windows.mid(5).split(',', Qt::SkipEmptyParts)) o.keys.insert(k.toStdString());
        if (o.keys.empty()) return usage("--windows keys: needs at least one window key");
    } else if (o.windows != "all" && o.windows != "first-window-per-track") {
        return usage("--windows all|first-window-per-track|keys:K1,K2,... (got '" + o.windows.toStdString() + "')");
    }
    o.mockScript = a.get("mock-script", "ok").toStdString();
    if (!fullsongMockScripts().count(o.mockScript)) return usage("--mock-script names an unknown script '" + o.mockScript + "'");
    if (a.v.count("mock-script") && !o.mock) return usage("--mock-script needs --mock yes");
    if (o.mockScript == "comparison_planted" && !o.comparison) return usage("--mock-script comparison_planted needs --comparison yes");
    if (a.v.count("song-cap-usd")) {
        o.songCapMicros = ai::parseUsdMicros(a.get("song-cap-usd").toStdString());
        if (!o.songCapMicros || *o.songCapMicros <= 0) return usage("--song-cap-usd USD (> 0, a decimal with at most six fraction digits)");
        if (provider != "claude" || o.variant == orch::WorkflowVariant::Offline)
            return usage("--song-cap-usd applies to a Claude run of plan_only or tool_use only");
    }
    // MG-1133 FR-005: the per-attempt request bound of the T arm (GEN or not).
    // MG-1144 FR-006: the same bound N per P+ attempt.
    if (a.v.count("tool-turns") && o.variant != orch::WorkflowVariant::ToolUse && o.variant != orch::WorkflowVariant::PlanFeedback)
        return usage("--tool-turns N needs --variant tool_use");
    const auto turns = strictRange(a, "tool-turns", ai::kGenTurnBoundDefault, 1, 32);
    if (!turns) return std::nullopt;
    o.toolTurns = static_cast<int>(*turns);
    // MG-1133 FR-001: the four brief options together or not at all.
    const int given = int(a.v.count("brief-file")) + int(a.v.count("brief-sha256")) + int(a.v.count("brief-id")) + int(a.v.count("seed"));
    if (given != 0 && given != 4) return usage("--brief-file PATH --brief-sha256 HEX --brief-id ID --seed N go together");
    if (given == 4) {
        o.study = true;
        o.briefFile = a.get("brief-file");
        o.briefSha256 = a.get("brief-sha256").toLower();
        bool hex = o.briefSha256.size() == 64;
        for (const QChar c : o.briefSha256) hex = hex && ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'));
        if (!hex) return usage("--brief-sha256 needs 64 hex digits");
        const QString id = a.get("brief-id");
        bool ok = !id.isEmpty() && id.size() <= 64 && id.at(0).isLetterOrNumber();
        for (const QChar c : id) ok = ok && c.unicode() < 128 && (c.isLetterOrNumber() || c == '_' || c == '-');
        if (!ok) return usage("--brief-id ID (letters, digits, '_' and '-', at most 64)");
        o.briefId = id.toStdString();
        const QString sv = a.get("seed");
        bool sok = !sv.isEmpty() && sv.size() <= 16;
        for (const QChar c : sv) sok = sok && c >= '0' && c <= '9';
        const qulonglong n = sok ? sv.toULongLong(&sok) : 0;
        if (!sok || n > (1ull << 53) - 1) return usage("--seed N (decimal, 0..9007199254740991)");
        o.seed = n;
    }
    // MG-1134: the planted stop (tests only) and the pause file.
    auto conflict = [](const char* m) -> std::optional<FullsongOptions> {
        std::fprintf(stderr, "real.option_conflict: %s; nothing was done\n", m);
        return std::nullopt;
    };
    const bool checkpointed = !a.get("checkpoint").isEmpty();
    if (a.v.count("kill-send") || a.v.count("kill-ms")) {
        if (!a.v.count("kill-send") || !o.mock || !checkpointed) return conflict("--kill-send N [--kill-ms M] needs --mock yes and --checkpoint");
        if (!range("kill-send", 0, 1, 100000, o.killSend) || !range("kill-ms", 0, 0, 60000, o.killMs)) return std::nullopt;
    }
    if (a.v.count("pause-file")) {
        o.pauseFile = a.get("pause-file");
        if (o.pauseFile.isEmpty() || !checkpointed || g_cli) return conflict("--pause-file PATH needs --checkpoint and the API backend");
    }
    return o;
}

// MG-1133 FR-002: read, pin and check the study brief; nullopt = refused (message printed, exit 4, nothing written).
std::optional<StudyBrief> loadStudyBrief(const FullsongOptions& o) {
    auto bad = [](const std::string& m) -> std::optional<StudyBrief> {
        std::fprintf(stderr, "brief: %s; nothing was written or sent\n", m.c_str());
        return std::nullopt;
    };
    QFile f(o.briefFile);
    if (!f.open(QIODevice::ReadOnly)) return bad("cannot read " + o.briefFile.toStdString());
    StudyBrief b;
    b.bytes = f.readAll();
    b.sha256 = QCryptographicHash::hash(b.bytes, QCryptographicHash::Sha256).toHex().toStdString();
    if (b.sha256 != o.briefSha256.toStdString()) return bad("sha256 " + b.sha256 + " does not match --brief-sha256");
    auto parsed = Json::parse(b.bytes.toStdString());
    if (!parsed.ok() || !parsed.value().isObject()) return bad("not one JSON object");
    const Json& j = parsed.value();
    static const std::set<std::string> keys = {"schema", "prompt", "genre", "tempo", "key", "form", "roles", "title", "duration_seconds"};
    for (const auto& [k, v] : j.asObject())
        if (!keys.count(k)) return bad("unknown field '" + k + "'");
    if (!j["schema"].isString() || j["schema"].asString() != "mg.fullsong.brief/1") return bad("schema must be mg.fullsong.brief/1");
    if (!j["prompt"].isString() || j["prompt"].asString().empty() || j["prompt"].asString().size() > 4000) return bad("prompt: 1..4000 bytes");
    b.prompt = j["prompt"].asString();
    gen::ComposeRequest req = orch::referenceStudyRequest();
    composer::SongBrief hashed;
    hashed.prompt = b.prompt;
    if (j.contains("genre")) {  // the song.compose_draft rule: the preset's own roles, tempo, key and meter
        if (!j["genre"].isString() || !gen::findGenreProfile(j["genre"].asString()).ok() || !gen::findPreset(j["genre"].asString()).ok())
            return bad("genre: a known genre profile that is also a preset");
        req.preset = j["genre"].asString();
        req.roles.clear();
        req.tempo.reset();
        req.key.reset();
        req.meterNumerator = 4;
        req.meterDenominator = 4;
        if (auto gp = gen::findGenreProfile(req.preset); gp.ok()) {
            const auto pr = gen::profileRequest(gp.value(), req.seed);
            req.meterNumerator = pr.meterNumerator;
            req.meterDenominator = pr.meterDenominator;
        }
        hashed.genre = req.preset;
    }
    if (j.contains("tempo")) {
        if (!j["tempo"].isNumber() || j["tempo"].asDouble() < 40 || j["tempo"].asDouble() > 200) return bad("tempo: 40..200");
        req.tempo = j["tempo"].asDouble();
        hashed.tempo = *req.tempo;
    }
    if (j.contains("key")) {
        if (!j["key"].isString()) return bad("key: NOTE[:scale]");
        const std::string k = j["key"].asString();
        const auto colon = k.find(':');
        auto tonic = theory::pitchClassFromName(k.substr(0, colon));
        if (!tonic.ok()) return bad("key: NOTE[:scale], e.g. A:minor");
        req.key = KeySignature{tonic.value(), colon == std::string::npos ? "major" : k.substr(colon + 1)};
    }
    if (j.contains("form")) {
        if (!j["form"].isString() || j["form"].asString().empty()) return bad("form: a template id or label:bars,...");
        req.form = j["form"].asString();
    }
    if (j.contains("roles")) {
        if (!j["roles"].isArray() || j["roles"].asArray().empty() || j["roles"].asArray().size() > 16) return bad("roles: 1..16 role names");
        req.roles.clear();
        for (const auto& r : j["roles"].asArray()) {
            auto role = r.isString() ? roleFromName(r.asString()) : Result<TrackRole>::fail("x", "x");
            if (!role.ok() || std::find(req.roles.begin(), req.roles.end(), role.value()) != req.roles.end())
                return bad("roles: known role names, no repeats");
            req.roles.push_back(role.value());
        }
    }
    if (j.contains("title")) {
        if (!j["title"].isString() || j["title"].asString().empty() || j["title"].asString().size() > 120) return bad("title: 1..120 bytes");
        req.title = j["title"].asString();
    }
    if (j.contains("duration_seconds")) {
        if (!j["duration_seconds"].isNumber() || j["duration_seconds"].asDouble() < 2 || j["duration_seconds"].asDouble() > 1200)
            return bad("duration_seconds: 2..1200");
        b.durationSeconds = j["duration_seconds"].asDouble();
    }
    hashed.durationSeconds = b.durationSeconds;
    req.seed = o.seed;
    auto song = gen::composeSong(req);
    if (!song.ok()) return bad("the song request does not compose: " + song.error().code);
    b.request = req;
    b.id = o.briefId;
    b.seed = o.seed;
    b.path = o.briefFile.toStdString();
    b.briefHash = composer::briefHash(hashed);
    return b;
}

Json studyBriefRecord(const StudyBrief& b) {
    Json j = Json::object();
    j["id"] = b.id;
    j["sha256"] = b.sha256;
    j["brief_hash"] = b.briefHash;
    j["path"] = b.path;
    j["duration_seconds"] = b.durationSeconds;
    return j;
}

// MG-3820: the hash of the issue text in use, beside the hash of the text without positions. Runs whose first hash differs
// told the model different text and are never pooled.
Json issueTextRecord() {
    Json f = Json::object();
    f["issue_text_sha256"] = orch::issueTextWithPositionsSha256();
    f["issue_text_without_positions_sha256"] = orch::issueTextFormatSha256();
    return f;
}

// MG-3818 (contracts/repair-record.md): what each repaired answer did to the notes no issue named; numbers and field names only.
Json repairRecords(const std::vector<orch::RepairComparison>& repairs) {
    const auto entries = [](const std::vector<orch::AnswerEntry>& list, bool withFields) {
        Json out = Json::array();
        for (const auto& e : list) {
            Json j = Json::object();
            j["kind"] = e.kind;
            j["number"] = static_cast<std::int64_t>(e.number);
            if (withFields) {
                j["fields"] = Json::array();
                for (const auto& f : e.fields) j["fields"].push(Json(f));
            }
            out.push(j);
        }
        return out;
    };
    Json out = Json::array();
    for (const auto& r : repairs) {
        Json j = Json::object();
        j["from_check"] = static_cast<std::int64_t>(r.fromCheck);
        j["to_check"] = static_cast<std::int64_t>(r.toCheck);
        j["base_revision_kept"] = r.baseRevisionKept;
        j["issues_cut"] = r.issuesCut;
        j["unchanged"] = entries(r.unchanged, false);
        j["changed"] = entries(r.changed, true);
        j["removed"] = entries(r.removed, false);
        out.push(j);
    }
    return out;
}

// MG-3819 (contracts/note-origins.md): the origin of each note the accepted answer adds; numbers and tool names only.
Json originRecord(const orch::NoteOrigins& o) {
    const auto list = [](const auto& items) {
        Json out = Json::array();
        for (const auto& i : items) {
            if constexpr (std::is_same_v<std::decay_t<decltype(i)>, std::string>) out.push(Json(i));
            else out.push(Json(static_cast<std::int64_t>(i)));
        }
        return out;
    };
    Json j = Json::object();
    j["generator"] = list(o.generator);
    j["generator_tools"] = list(o.generatorTools);
    j["tool_selection"] = list(o.toolSelection);
    j["selection_tools"] = list(o.selectionTools);
    j["answer"] = list(o.answer);
    j["all_tool_calls_seen"] = o.allToolCallsSeen;
    return j;
}

// MG-1144 (contracts/result-fsd.md): the fsd block of result.json, study mode only. Validator lines, codes, counts,
// hashes and the quoted constants only (FR-013).
Json fsdRecord(const FullsongOptions& fo, const orch::FullSongReport* rep) {
    Json f = issueTextRecord();
    f["issue_text_pinned"] = fo.issueTextPin.empty() ? Json() : Json(fo.issueTextPin);
    f["check_draft_metric"] = fo.checkDraftMetric ? "yes" : "no";
    if (fo.repairTurnLocation) {  // MG-3817
        f["repair_turn_location"] = *fo.repairTurnLocation ? "yes" : "no";
        if (*fo.repairTurnLocation) f["repair_turn_text_sha256"] = orch::repairIssueTextSha256();
    }
    Json c = Json::object();
    c["shared_check_sentence"] = kFullsongCheckShared;
    c["t_only_sentence"] = kFullsongCheckToolsOnly;
    c["plan_feedback_sentence"] = orch::kPlanFeedbackSentence;
    f["constants"] = c;
    Json ws = Json::array();
    if (rep)
        for (const auto& w : rep->fsdWindows) {
            Json j = Json::object();
            j["key"] = w.key;
            j["native"] = w.native;
            j["drafts"] = w.drafts;
            j["validation_calls"] = w.validationCalls;
            j["issues_total"] = static_cast<std::int64_t>(w.issuesTotal);
            Json checks = Json::array();
            for (const auto& check : w.checks) {
                Json x = Json::object();
                x["outcome"] = check.outcome;
                Json is = Json::array();
                for (const auto& line : check.lines) is.push(Json(line));
                x["issues"] = is;
                checks.push(x);
            }
            j["checks"] = checks;
            j["base_revisions"] = Json::array();  // MG-3818: one per check
            for (const auto& hash : w.baseRevisions) j["base_revisions"].push(Json(hash));
            j["repairs"] = repairRecords(w.repairs);
            j["note_origins"] = originRecord(w.origins);  // MG-3819
            ws.push(j);
        }
    f["windows"] = ws;
    return f;
}

Json formRecord(const Composition& song, std::size_t windows) {
    int bars = 0;
    for (const auto& x : song.sections) bars = std::max(bars, x.startBar + x.bars);
    Json f = Json::object();
    f["tracks"] = static_cast<std::int64_t>(song.tracks.size());
    f["bars"] = static_cast<std::int64_t>(bars);
    f["sections"] = static_cast<std::int64_t>(song.sections.size());
    f["windows"] = static_cast<std::int64_t>(windows);
    return f;
}

// The study song (brief request) or the MG-060 reference.
Result<Composition> fullsongReference(const std::optional<StudyBrief>& study) {
    return study ? gen::composeSong(study->request) : orch::offlineReference();
}

bool fullsongCheckKeys(const FullsongOptions& o, const std::vector<orch::StudyWindow>& windows) {
    std::set<std::string> known;
    for (const auto& w : windows) known.insert(w.key);
    for (const auto& k : o.keys)
        if (!known.count(k)) {
            std::fprintf(stderr, "usage: --windows keys: names an unknown window '%s'; nothing was done\n", k.c_str());
            return false;
        }
    return true;
}

// MG-1127 FR-003: the first request of one provider window exactly as the run builds it (system text + suffix, user turn,
// max tokens, and in T the offered tool definitions), for the dry run's worst case.
ai::StructuredRequest fullsongFirstRequest(const Composition& reference, const Composition& skeleton, const orch::StudyWindow& w, const FullsongOptions& o,
                                           const std::string& model, const std::string& systemSuffix, const std::optional<GenSettings>& gen,
                                           const StudyBrief* study) {
    static const mcp::ToolRegistry registry = mcp::inAppRegistry();
    ai::StructuredRequest req;
    req.model = model;
    req.maxTokens = o.maxTokens;
    req.system = (study ? studyWindowSystemText(reference, *study, w) : windowSystemText(reference, w)) + systemSuffix;
    req.turns = {{"user", orch::windowRequestText(skeleton, w), {}, {}}};
    if (o.variant == orch::WorkflowVariant::ToolUse) {
        const auto score = std::make_shared<const Composition>(skeleton);
        const orch::IngestScope scope = orch::windowScope(reference, w);
        std::vector<ai::ClientTool> tools;
        if (gen) {
            for (auto& t : genArmTools(genWindowContext(score, std::string(), w), w, scope, gen->deniedFamilies))
                if (ai::genNotOfferableReason(t).empty()) tools.push_back(std::move(t));
        } else if (o.comparison) {  // MG-3518: the same set as the run
            tools = comparisonTools(registry, score, w, scope, o.mockScript == "comparison_planted");
        } else {
            tools = orch::critiqueClientTools(orch::CritiqueToolContext{score.get(), nullptr});
            if (o.richTools) {
                auto more = windowTools(registry, score, w, scope, o.checkDraftMetric);
                tools.insert(tools.end(), std::make_move_iterator(more.begin()), std::make_move_iterator(more.end()));
            }
        }
        for (const auto& t : tools) req.tools.push_back(t.definition);
    }
    return req;
}

std::string fullsongSystemSuffix(const FullsongOptions& o) {
    std::string systemSuffix = o.noThink ? std::string(" /no_think") : std::string();
    if (o.study) {  // MG-1133 FR-006: the frozen matched sentences (the arms differ by the T-only sentence and the tools)
        if (o.checkDraft) systemSuffix += std::string(" ") + kFullsongCheckShared;
        if (o.checkDraft && o.variant == orch::WorkflowVariant::ToolUse && !o.comparison)
            systemSuffix += std::string(" ") + kFullsongCheckToolsOnly;
        return systemSuffix;
    }
    // Owner, 2026-12-02: tell the model to check its draft; the same instruction in both variants, minus the tools.
    // MG-3518: a comparison run offers no draft-check tool, so it gets the plain sentence.
    if (o.checkDraft && o.variant == orch::WorkflowVariant::ToolUse && !o.comparison)
        systemSuffix += " Before answering: draft the window, check the draft with the tools (window_check_draft runs the same validation "
                        "as the final answer and measures metrics; the evaluation and score tools show the song you are writing against), "
                        "fix the problems the tools report, then give the final answer.";
    else if (o.checkDraft)
        systemSuffix += " Before answering: draft the window, check your draft against the rules above, fix the problems you find, then "
                        "give the final answer.";
    return systemSuffix;
}

// MG-1134 FR-001: the settings of one fullsong checkpoint, in the order they are compared. Canonical text only: no path,
// no key, no prompt text. The mock script is left out: it describes the simulated provider, not the requests.
// MG-3817: a repair turn with as many issues as the check keeps, each with a long message and the longest place, for the dry
// run's worst case.
std::string longestRepairTurn(const Composition& reference, const orch::StudyWindow& w) {
    orch::NotePatch patch;
    std::vector<orch::IngestIssue> issues;
    for (std::size_t i = 0; i < orch::kMaxIngestIssues; ++i) {
        patch.add.push_back({"unknown track", 60, reference.timeMap.barToTick(w.toBar - 1), 1, 90});
        issues.push_back({"ingest.instrument_range", "/patch/add/" + std::to_string(i) + "/duration", std::string(120, 'm')});
    }
    Json draft = Json::object();
    draft["patch"] = orch::notePatchToJson(patch);
    const auto lines = orch::formatRepairIssueLines(reference, draft, issues, {w.section, w.track, w.fromBar, w.toBar, w.trackId});
    return orch::windowRequestText(reference, w, 1, std::vector<std::string>(issues.size(), issues.front().code), lines);
}

std::vector<std::pair<std::string, Json>> fullsongSettings(const Args& a, const FullsongOptions& fo, const std::optional<GenSettings>& gen) {
    const auto num = [](std::int64_t v) { return Json(std::to_string(v)); };
    const auto flag = [](bool v) { return Json(v ? "yes" : "no"); };
    const auto text = [](const QString& v) { return v.isEmpty() ? Json() : Json(v.toStdString()); };
    const auto given = [&a](const char* key) { return a.get(key).isEmpty() ? Json() : Json(a.get(key).toStdString()); };
    const std::string provider = a.get("provider", "local").toStdString();
    std::vector<std::pair<std::string, Json>> v = {{"provider", Json(provider)},
            {"model", Json(a.get("model", provider == "local" ? kQwenModel : "claude-opus-5-5").toStdString())},
            {"variant", Json(fo.variantName)},
            {"windows", Json(fo.windows.toStdString())},
            {"repairs", num(fo.repairs)},
            {"critique", num(fo.critique)},
            {"workers", num(fo.workers)},
            {"max_tokens", num(fo.maxTokens)},
            {"effort", text(a.get("effort", provider == "claude" ? "low" : ""))},
            {"timeout", num(fo.timeout)},
            {"check_draft", flag(fo.checkDraft)},
            {"rich_tools", flag(fo.richTools)},
            {"no_think", flag(fo.noThink)},
            {"mock", flag(fo.mock)},
            {"target", given("target")},
            {"tool_subset", given("tool-subset")},
            {"tool_turns", num(fo.toolTurns)},
            {"loop_turn_budget", given("loop-turn-budget")},
            {"cell_time_cap", given("cell-time-cap")},
            {"request_bytes", gen ? num(gen->caps.requestBytes) : Json()},
            {"tool_result_bytes", gen ? num(gen->caps.resultBytes) : Json()},
            {"guard_families_sha256", gen ? Json(gen->guardSha256) : Json()},
            {"song_cap_usd", fo.songCapMicros ? Json(usd6(static_cast<double>(*fo.songCapMicros) / 1e6)) : Json()},
            {"share", given("share")},
            {"budget_profile_sha256", a.get("budget-profile").isEmpty() ? Json() : Json(fileSha(a.get("budget-profile")))},
            {"brief_id", fo.study ? Json(fo.briefId) : Json()},
            {"brief_sha256", fo.study ? Json(fo.briefSha256.toStdString()) : Json()},
            {"seed", fo.study ? Json(std::to_string(fo.seed)) : Json()},
            {"system_suffix_sha256", Json(sha256Hex(fullsongSystemSuffix(fo)))},
            // MG-4717: one run never holds requests of two texts; a checkpoint from before this setting is refused too
            {"window_request_text_sha256", Json(orch::windowRequestTextSha256())}};
    // MG-3518: a comparison run adds its flag at the end (a run without it keeps the settings it had).
    if (fo.comparison) v.push_back({"comparison", Json("yes")});
    if (fo.acceptOnCheck) v.push_back({"accept_on_check", Json("yes")});  // MG-1342: likewise
    if (fo.fsd) {  // MG-1144: a study-mode run adds its FS-D options at the end (a run without them keeps its settings)
        v.push_back({"issue_text_sha256", fo.issueTextPin.empty() ? Json() : Json(fo.issueTextPin)});
        v.push_back({"check_draft_metric", flag(fo.checkDraftMetric)});
    }
    // MG-3820: a run that sends issue text resumes only on a build with the same text
    if (fo.fsd || fo.richTools) v.push_back({"issue_text_in_use_sha256", Json(orch::issueTextWithPositionsSha256())});
    if (fo.repairTurnLocation) {  // MG-3817: only a run that gives the option has these settings
        v.push_back({"repair_turn_location", flag(*fo.repairTurnLocation)});
        if (*fo.repairTurnLocation) v.push_back({"repair_turn_text_sha256", Json(orch::repairIssueTextSha256())});
    }
    return v;
}
constexpr const char* kCheckpointSchema = "mg.fullsong_checkpoint/1";

// MG-1134 FR-022: a run that can pay for answers keeps them in a checkpoint; without one a restart would pay again.
// 0 = go on, 2 = refused.
int paidCheckpointGate(const Args& a, const QString& cmd) {
    if (cmd != "fullsong" && cmd != "bench" && cmd != "aisong") return 0;
    const bool unpaid = a.get("mock") == "yes" || a.get("dry-run") == "yes" || a.get("preflight") == "yes" || g_cli ||
                      (cmd == "fullsong" && a.get("variant") == "offline");
    if (unpaid || a.get("provider") != "claude" || !a.get("checkpoint").isEmpty()) return 0;
    std::fprintf(stderr, "usage: a paid %s run needs --checkpoint FILE, which keeps a request from being sent twice; nothing was done\n",
                 cmd.toUtf8().constData());
    return 2;
}

// MG-1134 FR-002: an existing checkpoint belongs to one set of settings. Runs before the authorization, the share, the
// ledger, any chain and any file of the run; the checkpoint is only read. 0 = go on, 2 = refused.
int fullsongCheckpointGate(const Args& a) {
    const QString path = a.get("checkpoint");
    if (path.isEmpty() || a.get("dry-run") == "yes" || a.get("preflight") == "yes") return 0;
    const QFileInfo info(path);
    if (!info.exists() || info.size() == 0) return 0;  // new or empty: the settings line is written at the start
    auto refuse = [](const std::string& code, const std::string& why) {
        std::fprintf(stderr, "%s: %s; nothing was done and the checkpoint is unchanged\n", code.c_str(), why.c_str());
        return 2;
    };
    const auto fo = fullsongOptions(a, a.get("provider", "local").toStdString());
    if (!fo) return 2;
    const auto gen = genSettingsFrom(a, false);
    if (!gen) return 2;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return refuse("real.checkpoint_settings_invalid", "the checkpoint cannot be read");
    const QByteArray first = f.readLine();
    const auto parsed = Json::parse(first.trimmed().toStdString());
    if (!first.endsWith('\n') || !parsed.ok() || !parsed.value().isObject())
        return refuse("real.checkpoint_settings_invalid", "the first line of the checkpoint is torn or not readable");
    const Json& have = parsed.value();
    if (have["event"].asString() != "settings")
        return refuse("real.checkpoint_settings_missing",
                      "the checkpoint has no settings line; start again with a new checkpoint file, the old one stays as it is");
    if (have["schema"].asString() != kCheckpointSchema) return refuse("real.checkpoint_settings_invalid", "the settings line has another schema");
    while (!f.atEnd()) {
        const auto line = Json::parse(f.readLine().trimmed().toStdString());
        if (line.ok() && line.value()["event"].asString() == "settings")
            return refuse("real.checkpoint_settings_invalid", "the checkpoint has more than one settings line");
    }
    for (const auto& [name, value] : fullsongSettings(a, *fo, *gen))
        if (!have.contains(name) || !(have[name] == value))
            return refuse("real.checkpoint_settings_mismatch", "this run's " + name + " differs from the checkpoint's");
    return 0;
}

// The settings line of a new checkpoint, on disk before the first request. false = the file cannot be written.
bool writeFullsongSettings(const Args& a, const FullsongOptions& fo, const std::optional<GenSettings>& gen) {
    const QString path = a.get("checkpoint");
    if (path.isEmpty() || QFileInfo(path).size() > 0) return true;
    QDir().mkpath(QFileInfo(path).absolutePath());
    Json line = Json::object();
    for (const auto& [name, value] : fullsongSettings(a, fo, gen)) line[name] = value;
    line["event"] = "settings";
    line["schema"] = kCheckpointSchema;
    return recordLine(path, line);
}

// MG-1134 FR-014, FR-023: a request whose usage row is missing (the process stopped with the request outstanding, or the
// row could not be written or was cut off). The next run in that folder adds the row: the reserved bound, and the usage
// of the request log's result line when the answer arrived. false = the file cannot be written.
bool addOutstandingUsageRows(const WireState& w) {
    auto linesOf = [](const QString& path) {
        QFile f(path);
        return f.open(QIODevice::ReadOnly) ? f.readAll().split('\n') : QList<QByteArray>();
    };
    const QString usagePath = QString::fromStdWString(w.usageFile.wstring());
    const qsizetype columns = QByteArray(orch::kUsageHeader).count('\t');
    std::set<std::string> written;
    QList<QByteArray> usageLines = linesOf(usagePath);
    if (!usageLines.isEmpty()) usageLines.removeLast();  // what follows the last line end is empty or a cut-off row
    for (const QByteArray& line : usageLines)
        if (line.count('\t') == columns) written.insert(line.left(line.indexOf('\t')).toStdString());
    std::vector<Json> dispatched;
    std::map<std::string, Json> results;
    for (const QByteArray& line : linesOf(w.wireLog)) {
        const auto j = Json::parse(line.trimmed().toStdString());
        if (!j.ok()) continue;
        const std::string event = j.value()["event"].asString();
        if (event == "dispatch") dispatched.push_back(j.value());
        else if (event == "result") results[j.value()["id"].asString()] = j.value();
    }
    std::string rows;
    for (const Json& d : dispatched) {
        const std::string id = d["id"].asString();
        const Json result = results.count(id) ? results[id] : Json();
        if (result["failure_code"].asString() == "real.record_write") continue;  // never sent: its lines were not on disk
        if (!written.insert(id).second) continue;
        ai::TokenUsage usage;  // not reported unless the result line says so
        if (result["usage_reported"].asBool()) {
            usage.reported = true;
            usage.inputTokens = result["input_tokens"].asInt();
            usage.outputTokens = result["output_tokens"].asInt();
            usage.cacheCreationInputTokens = result["cache_creation_tokens"].asInt();
            usage.cacheReadInputTokens = result["cache_read_tokens"].asInt();
        }
        rows += orch::usageRow(id, w.usageLane, worstMicrosOf(d["worst_usd"].asDouble()), usage);
    }
    return rows.empty() || appendUsageRows(w.usageFile, rows);
}

Json metricsSummary(const Composition& c);

// MG-1982: writes `flags`, and `flagged` true when one of them keeps the song out of the success count. Nothing is written
// for a song without flags, so its record keeps its bytes.
void addSongFlags(Json& record, const std::vector<mgl::SongFlag>& flags) {
    if (flags.empty()) return;
    record["flags"] = mgl::songFlagsJson(flags);
    if (mgl::countsApart(flags)) record["flagged"] = true;
}

// MG-1134: one finished fullsong run, as its record blocks need it.
struct FullsongRun {
    const FullsongOptions& fo;
    QString outDir;
    std::string model, effort, songArm, recordArm;
    orch::RunIdentity identity;
    std::shared_ptr<FullsongRecorder> rec;
    std::shared_ptr<Checkpoint> checkpoint;
    std::shared_ptr<WireState> wire;
    const Composition& reference;  // the song form the run started from
};
// After a workflow error there is no report: the windows that sent a request, with the answers they received, so that
// the records folder still holds them (MG-1134 FR-011). None of them was merged.
std::vector<orch::WindowReport> windowsOfRequests(const FullsongRun& x, const std::string& errorCode) {
    std::vector<orch::WindowReport> out;
    for (const auto& w : orch::studyWindows(x.reference)) {
        orch::WindowReport report;
        report.window = w;
        report.provider = true;
        report.errorCode = errorCode;
        for (std::size_t i = 0; i < x.rec->requests.size(); ++i) {
            if (x.rec->requests[i].window != w.key) continue;
            orch::WindowAttempt a;
            a.text = x.rec->texts[i];
            a.failureCode = x.rec->requests[i].failureCode;
            report.attempts.push_back(a);
        }
        if (!report.attempts.empty()) out.push_back(report);
    }
    return out;
}
// The stop code of a halted run, in the words of its refusal.
std::string haltCode(const WireState& w) {
    if (w.haltReason == "song_cap") return "real.song_cap";
    if (w.haltReason == "credit_gate") return "budget.credit_gate";
    return w.haltReason.empty() ? std::string("real.halted") : w.haltReason;
}

// Adds cell_id, generation, final, window_outcomes, pause and records to `out`, keeps the song and writes the records
// folder (FR-004..FR-007, FR-011..FR-016). Returns 0, or 3 when the run paused or a song or its records are missing.
int addFullsongRecords(const FullsongRun& x, const Result<orch::FullSongReport>& r, ws::WorkspaceService& svc, Json& out) {
    const bool offline = x.fo.variant == orch::WorkflowVariant::Offline;
    const FullsongRecorder& rec = *x.rec;
    out["cell_id"] = rec.cell;
    const std::vector<orch::WindowReport> windows = r.ok() ? r.value().windows : std::vector<orch::WindowReport>();
    int selected = 0, accepted = 0, ended = 0;
    std::string firstFailure, plan;
    for (const auto& w : windows) {
        if (!offline && !w.provider) continue;  // engine windows beside a provider selection do not count
        ++selected;
        if (orch::windowClass(w) != "paused") ++ended;
        if (!orch::windowAccepted(w)) {
            if (firstFailure.empty()) firstFailure = w.errorCode.empty() ? orch::windowClass(w) : w.errorCode;
            continue;
        }
        ++accepted;
        for (const auto& att : w.attempts)
            if (att.passed)
                if (const auto doc = Json::parse(att.text); doc.ok()) plan += doc.value().dump() + "\n";
    }
    std::optional<ws::Snapshot> head;
    if (r.ok())
        if (auto s = svc.snapshot(r.value().finalBranch); s.ok()) head = s.value();
    const bool committed = accepted > 0 && head;
    const bool paused = x.checkpoint && x.checkpoint->paused;
    const bool halted = x.wire->halted || recordFailed();

    std::string error;
    if (recordFailed()) error = "real.record_write";
    else if (!r.ok()) error = r.error().code;
    else if (halted) error = haltCode(*x.wire);
    else if (paused) error = "real.paused";
    else if (accepted < selected || !committed) error = firstFailure.empty() ? std::string("real.no_song") : firstFailure;

    Json fin = Json::object();
    fin["revision"] = committed ? Json(head->revision.id.str()) : Json();
    fin["score_hash"] = committed ? Json(head->revision.scoreHash) : Json();
    fin["metrics"] = committed ? metricsSummary(head->envelope.score) : Json::object();
    if (committed) addSongFlags(fin, mgl::songFlags(head->envelope.score));  // MG-1982
    SongKeeper::Kept kept;
    bool songKept = false;
    if (committed) {
        songKept = g_songs.keep(x.songArm, x.fo.study ? x.fo.briefId : std::string("fullsong"), x.fo.study ? x.fo.seed : 0, x.model, head->envelope.score, plan, &kept);
        if (!songKept && error.empty()) error = "real.record_write";
    }
    fin["song_kept"] = songKept;
    fin["songs_folder"] = committed ? g_songs.songsFolder() : std::string();
    if (songKept) {
        fin["song_file"] = kept.rel.toStdString();
        fin["song_sha256"] = kept.midSha;
    }

    Json g = Json::object();
    g["status"] = !committed ? "failed" : accepted == selected && !halted ? "completed" : "partial";
    g["provider_calls"] = static_cast<std::int64_t>(rec.requests.size());
    g["tool_calls"] = r.ok() ? r.value().toolCalls : std::int64_t(0);
    Json u = Json::object();
    u["reported"] = !rec.requests.empty() && rec.allReported;
    u["input_tokens"] = rec.usage.inputTokens;
    u["output_tokens"] = rec.usage.outputTokens;
    u["cache_creation_tokens"] = rec.usage.cacheCreationInputTokens;
    u["cache_read_tokens"] = rec.usage.cacheReadInputTokens;
    u["reasoning_tokens"] = rec.usage.reasoningTokens;
    g["usage"] = u;
    g["effort"] = x.effort.empty() ? std::string("provider_default") : x.effort;
    Json ms = Json::object();
    ms["total"] = rec.totalMs;
    ms["max"] = rec.maxMs;
    g["latency_ms"] = ms;
    g["truncated"] = rec.truncated;
    g["replayed"] = x.checkpoint ? x.checkpoint->replayed + x.checkpoint->loopsReplayed : 0;
    g["uncertain"] = x.checkpoint ? x.checkpoint->uncertain + x.checkpoint->loopsUncertain : 0;
    if (!error.empty()) g["error"] = error;
    out["generation"] = g;
    out["final"] = fin;
    // MG-3020: each window's attempt state and the recorded response it came from
    out["window_outcomes"] = orch::windowOutcomesJson(windows, rec.requests, r.ok() && r.value().timeStop ? &*r.value().timeStop : nullptr);
    if (!x.fo.pauseFile.isEmpty()) {
        Json p = Json::object();
        p["paused"] = paused;
        p["restart_window"] = paused ? Json(x.checkpoint->restartWindow) : Json();
        p["windows_done"] = ended;
        out["pause"] = p;
    }

    Json records = Json::object();
    std::string recordsError = r.ok() && !head ? std::string("real.record_write") : std::string();
    if (recordsError.empty()) {
        orch::RecordsInput in;
        in.cellId = rec.cell;
        in.arm = x.recordArm;
        in.model = x.model;
        in.identity = x.identity;
        in.identity.actualRunLabel = x.identity.runLabel;
        in.identity.actualBinaryIdentity = fileSha(QCoreApplication::applicationFilePath());
        in.windows = r.ok() ? windows : windowsOfRequests(x, r.error().code);
        in.song = head ? head->envelope.score : orch::studySkeleton(x.reference);
        in.songCommitted = committed;
        in.requests = rec.requests;
        std::error_code ec;
        if (std::filesystem::exists(rec.toolLog, ec)) {
            auto rows = orch::readToolResultRows(rec.toolLog);
            if (rows.ok()) in.toolRows = rows.value();
            else recordsError = rows.error().code;
        }
        if (rec.toolLogFailed) recordsError = "real.record_write";
        const auto written = orch::writeFullsongRecords(std::filesystem::path(x.outDir.toStdWString()) / orch::kRecordsFolder, in, kept.rel.toStdString(), kept.midSha);
        if (!written.ok()) {
            recordsError = written.error().code;
        } else {
            records["folder"] = orch::kRecordsFolder;
            records["manifest_sha256"] = written.value().manifestSha256;
            records["unattributed_notes"] = written.value().unattributedNotes;
            if (songKept && !g_songs.addSource(kept, ".records.json", written.value().manifest)) recordsError = "real.record_write";
        }
    }
    if (!recordsError.empty()) records["error"] = recordsError;
    out["records"] = records;
    return paused || (committed && !songKept) || !recordsError.empty() ? 3 : 0;
}

// MG-1134 FR-017: the summary of a batch of fullsong runs. Reads the listed run folders, writes --out, sends nothing.
int cmdFullsongSummary(const Args& a) {
    const QString cellsFile = a.get("cells"), outFile = a.get("out"), songs = a.get("songs-root");
    if (cellsFile.isEmpty() || outFile.isEmpty()) {
        std::fprintf(stderr, "usage: real_validation fullsong-summary --cells FILE --out FILE [--songs-root DIR]\n");
        return 2;
    }
    QFile f(cellsFile);
    if (!f.open(QIODevice::ReadOnly)) {
        std::fprintf(stderr, "real.cell_list_invalid: the cell list cannot be read; nothing was written\n");
        return 2;
    }
    const auto cells = orch::parseCellList(f.readAll().toStdString(), std::filesystem::path(QFileInfo(cellsFile).absolutePath().toStdWString()));
    if (!cells.ok()) {
        std::fprintf(stderr, "%s: %s; nothing was written\n", cells.error().code.c_str(), cells.error().message.c_str());
        return 2;
    }
    std::optional<std::filesystem::path> songsRoot;
    if (!songs.isEmpty()) songsRoot = std::filesystem::path(songs.toStdWString());
    const Json out = orch::fullsongSummary(cells.value(), songsRoot);
    const std::string text = out.dump(1) + "\n";
    if (!writeFile(outFile, text)) {
        std::fprintf(stderr, "the summary cannot be written\n");
        return 4;
    }
    std::printf("%s", text.c_str());
    for (const auto& c : out["cells"].asArray())
        if (c.contains("check") && c["check"].asString() != "ok")
            std::fprintf(stderr, "%s: cell %s %s\n", c["check"].asString().c_str(), c["cell"].asString().c_str(), c["check_detail"].asString().c_str());
    return out["check_failures"].asInt() > 0 ? 5 : 0;
}

// MG-1127 FR-005: the credit-gate row of a ring run (spent + reserved of the key ring against 800 USD).
Json creditGateRow(double runWorst, Json& reasons) {
    Json g = Json::object();
    g["gate_usd"] = static_cast<double>(kFullsongCreditGateMicros) / 1e6;
    if (g_share.amountsUnread) {  // MG-5229
        if (const std::string why = aloneAbove("budget.credit_gate", runWorst, kFullsongCreditGateMicros, "800 USD credit gate"); !why.empty()) reasons.push(Json(why));
        return g;
    }
    auto l = ai::loadKeyRingLedger(g_share.ledgerPath.toStdString());
    if (!l.ok()) {
        g["key_ring_error"] = l.error().code;
        return g;
    }
    const std::int64_t used = l.value().combinedSpentMicros() + l.value().combinedReservedMicros();
    g["used_usd"] = static_cast<double>(used) / 1e6;
    g["room_usd"] = static_cast<double>(std::max<std::int64_t>(0, kFullsongCreditGateMicros - used)) / 1e6;
    if (used + worstMicrosOf(runWorst) > kFullsongCreditGateMicros)
        reasons.push(Json("budget.credit_gate: the key ring's " + usd6(static_cast<double>(used) / 1e6) + " USD plus the run's worst case " + usd6(runWorst) +
                          " USD exceeds the 800 USD credit gate"));
    return g;
}

int cmdFullSong(const Args& a) {
    const QString outDir = a.get("out");
    const std::string provider = a.get("provider", "local").toStdString();
    const std::string model = a.get("model", provider == "local" ? kQwenModel : "claude-opus-5-5").toStdString();
    if (outDir.isEmpty()) return 2;
    const auto parsed = fullsongOptions(a, provider);  // MG-1127: strict, before anything is built or written
    if (!parsed) return 2;
    const FullsongOptions& fo = *parsed;
    // MG-1144 FR-004: a pinned issue-text format hash that differs from this build's refuses the run before anything else.
    if (!fo.issueTextPin.empty() && fo.issueTextPin != orch::issueTextWithPositionsSha256()) {
        std::fprintf(stderr, "fullsong: issue-text format hash mismatch (build %s, pinned %s)\n", orch::issueTextWithPositionsSha256().c_str(),
                     fo.issueTextPin.c_str());
        return 7;
    }
    std::optional<StudyBrief> study;  // MG-1133: before the output folder or anything else is written
    if (fo.study) {
        study = loadStudyBrief(fo);
        if (!study) return 4;
    }
    const StudyBrief* studyPtr = study ? &*study : nullptr;
    if (!fo.keys.empty()) {  // known window keys of this song, still before anything is written
        auto song = fullsongReference(study);
        if (!song.ok()) return 4;
        if (!fullsongCheckKeys(fo, orch::studyWindows(song.value()))) return 2;
    }
    const std::string variantName = fo.variantName;
    const orch::WorkflowVariant variant = fo.variant;
    QDir().mkpath(outDir);
    if (study) {  // MG-1133 FR-007: the brief bytes as read, before the store, the chain or any request
        QFile bf(QDir(outDir).filePath("brief.json"));
        if (!bf.open(QIODevice::WriteOnly) || bf.write(study->bytes) != study->bytes.size()) return 4;
        bf.close();
        if (bf.error() != QFileDevice::NoError) return 4;
    }
    // MG-1078 T030: --mock yes runs over the scripted adapters (never a transport); --mock-script ok | local_fail.
    const bool mock = fo.mock;
    const std::string mockScript = fo.mockScript;
    const bool genF16 = mockScript == "gen_f16" || mockScript == "gen_f16_fail_window";  // MG-1147
    // MG-1145: the GEN route (T arm of the tools study) only with --tool-subset gen-t on the tool_use variant.
    const auto genOpt = genSettingsFrom(a, false);
    if (!genOpt) return 2;
    std::optional<GenSettings> gen = *genOpt;
    if (gen && variant != orch::WorkflowVariant::ToolUse) {
        std::fprintf(stderr, "usage: --tool-subset gen-t needs --variant tool_use\n");
        return 2;
    }
    // MG-1147: the GEN mock F16 scripts only with --mock yes on the GEN route; --mock-fail-window 1..16 only (and always)
    // with gen_f16_fail_window.
    if (genF16 || a.v.count("mock-fail-window")) {
        const auto k = strictRange(a, "mock-fail-window", 0, 1, 16);
        if (!genF16 || !mock || !gen || !k || (mockScript == "gen_f16_fail_window") != (*k > 0)) {
            std::fprintf(stderr, "usage: --mock-script gen_f16 | gen_f16_fail_window --mock-fail-window K needs --mock yes and --tool-subset gen-t\n");
            return 2;
        }
        return genF16MockRun(outDir, *gen, mockScript, static_cast<int>(*k));
    }
    const bool claudeRun = provider == "claude" && variant != orch::WorkflowVariant::Offline;
    const double shareRoom = g_share.cap - (provider == "claude" ? spendTotal(g_share.spendFile) : 0.0);
    const std::string systemSuffix = fullsongSystemSuffix(fo);
    const int iterationBound = fo.toolTurns;  // MG-1133: the same bound on the GEN route and the plain T arm

    // MG-1078 (W01): --dry-run prices every provider window and stops before the workspace store, the checkpoint, the
    // chain and the wire log; nothing is sent (it was ignored before). MG-1127 FR-003: each cell is priced from the
    // window's real first request.
    if (fo.dryRun) {
        auto refDry = fullsongReference(study);
        if (!refDry.ok()) return 4;
        const Composition skeleton = orch::studySkeleton(refDry.value());
        const auto all = orch::studyWindows(refDry.value());
        if (!fullsongCheckKeys(fo, all)) return 2;
        const QString sel = fo.windows;
        Json reasons = Json::array();
        const auto price = provider == "claude" ? claudePrice(model) : std::optional<Price>(Price{});
        if (!price) reasons.push(Json("no confirmed official price for " + model + ": the price table refuses an unknown model id"));
        const int maxTokens = fo.maxTokens;
        const int repairs = fo.repairs, critique = fo.critique;
        const bool toolUse = variant == orch::WorkflowVariant::ToolUse;
        // MG-1216: on the CLI backend each request (plan_only) or tool loop (tool_use) is one CLI process of max_turns turns.
        // MG-1133: the API default per T attempt is --tool-turns (iterationBound); --loop-turn-budget or the CLI sets the loop budget.
        // MG-1144: a plan_feedback attempt sends up to the same bound of single requests (each its own process on the CLI).
        const bool planFeedback = variant == orch::WorkflowVariant::PlanFeedback;
        const int processes = (1 + repairs) * (1 + critique) * (planFeedback ? iterationBound : 1);
        const int loopBudget = std::clamp(g_loopBudget.value_or(g_cli && gen ? gen->caps.turnBound : iterationBound), 1, 32);
        const int maxTurns = toolUse ? loopBudget : 1;
        const int requests = processes * (toolUse ? (g_loopBudget || g_cli ? loopBudget : iterationBound) : 1);
        Json cellTools = Json::array();
        if (g_cli && toolUse) {
            static const Composition kNoScore;
            std::vector<std::string> names;
            if (fo.comparison) {  // MG-3518: the comparison set, as the run offers it
                static const mcp::ToolRegistry dryRegistry = mcp::inAppRegistry();
                const auto score = std::make_shared<const Composition>(skeleton);
                for (const auto& t : comparisonTools(dryRegistry, score, all.front(), orch::windowScope(refDry.value(), all.front()),
                                                     fo.mockScript == "comparison_planted"))
                    names.push_back(t.definition.name);
            } else {
                for (const auto& t : orch::critiqueClientTools(orch::CritiqueToolContext{&kNoScore, nullptr})) names.push_back(t.definition.name);
            }
            cellTools = cliToolNames(names);
        }
        const int timeoutSeconds = fo.timeout;
        Json cells = Json::array();
        double runWorst = 0;
        if (variant != orch::WorkflowVariant::Offline)
            for (const auto& w : all) {
                if (sel == "first-window-per-track" && !(w.section == 0 && w.index == 0)) continue;
                if (sel.startsWith("keys:") && !fo.keys.count(w.key)) continue;
                auto req = fullsongFirstRequest(refDry.value(), skeleton, w, fo, model, systemSuffix, gen, studyPtr);
                std::int64_t first = ai::estimateInputTokensUpperBound(req) + 400;  // the wire guard's margin
                if (fo.repairTurnLocation.value_or(false) && repairs > 0) {  // MG-3817: the longest repair turn is the longer request
                    req.turns.front().text = longestRepairTurn(refDry.value(), w);
                    first = std::max(first, ai::estimateInputTokensUpperBound(req) + 400);
                }
                const double worst = price ? dryCellUsd(first, requests, maxTokens, *price) : 0.0;
                runWorst += worst;
                Json c = Json::object();
                c["cell"] = w.key;
                c["requests"] = requests;
                c["first_input_tokens"] = first;
                c["worst_usd"] = worst;
                if (g_cli) {  // MG-1216: the per-cell bounds of the CLI plan
                    c["processes"] = processes;
                    c["max_turns"] = maxTurns;
                    c["output_cap_tokens"] = maxTokens;
                    c["timeout_seconds"] = timeoutSeconds;
                    c["time_cap_seconds"] = g_cli->timeCap.value_or(timeoutSeconds);  // MG-1217
                    if (toolUse) {
                        c["tools"] = cellTools;
                        if (gen || a.get("rich-tools") == "yes") c["tools_extra"] = gen ? "gen-t (listed per window in the run's census)" : "rich (listed per window at run time)";
                    }
                }
                cells.push(c);
            }
        Json j = Json::object();
        j["command"] = "fullsong";
        j["provider"] = provider;
        j["model"] = model;
        j["variant"] = variantName;
        j["max_tokens"] = maxTokens;
        j["repairs"] = repairs;
        j["critique"] = critique;
        j["iteration_bound"] = toolUse || planFeedback ? iterationBound : 1;
        j["song_cap_usd"] = fo.songCapMicros ? Json(static_cast<double>(*fo.songCapMicros) / 1e6) : Json();
        if (study) {  // MG-1133 FR-007
            j["brief"] = studyBriefRecord(*study);
            j["seed"] = static_cast<std::int64_t>(study->seed);
        }
        j["form"] = formRecord(refDry.value(), all.size());
        if (price) {
            Json pj = Json::object();
            pj["input_per_mtok_max"] = std::max(price->in, price->cacheWrite);
            pj["output_per_mtok"] = price->out;
            j["price"] = pj;
        }
        j["price_source"] = provider == "claude" ? std::string(kPriceSource) : std::string("local model, no price");
        if (fo.songCapMicros && g_share.ring && usdMicros(shareRoom) < *fo.songCapMicros)
            reasons.push(Json(std::string("budget.song_cap_over_room: the song cap is above the share's ") + (g_share.amountsUnread ? "cap of " : "room of ") +
                              usd6(shareRoom) + " USD"));
        if (provider == "claude" && g_share.ring) j["credit_gate"] = creditGateRow(runWorst, reasons);
        j["backend"] = g_backend;  // MG-1215
        if (g_cli) j["cli_plan"] = cliDryPlan(model, a.get("effort"), toolUse, loopBudget);  // MG-1216
        announceBackend({});
        if (g_spy.plantDryRunSend) plantedDryRunSend();
        return finishDryRun(outDir, j, cells, runWorst, reasons, g_cli ? std::string("claude-cli") : provider, mock);
    }
    // MG-1127 FR-002 / FR-004: start refusals before the workspace, the checkpoint and any chain.
    if (claudeRun && mock && !g_cli && !g_share.ring) {  // MG-1215: the CLI backend never uses the key ring
        std::fprintf(stderr, "usage: a Claude mock fullsong run uses the mock key ring: give --share and --key-ring-ledger (no key file); nothing was done\n");
        return 2;
    }
    if (claudeRun && g_share.ring && !fo.songCapMicros) {
        std::fprintf(stderr, "usage: a Claude fullsong run on the key ring needs --song-cap-usd USD; nothing was done\n");
        return 2;
    }
    if (fo.songCapMicros && g_share.ring && usdMicros(shareRoom) < *fo.songCapMicros) {
        std::fprintf(stderr, "budget.song_cap_over_room: the song cap %s USD is above the share's room of %s USD; nothing was sent\n",
                     usd6(static_cast<double>(*fo.songCapMicros) / 1e6).c_str(), usd6(shareRoom).c_str());
        return 3;
    }

    // MG-1145: a GEN run never starts in a quiet window or under a protected root (nothing written), and stops before its
    // first send when its own census breaks a cap (FR-006: exit 7, no retry, no narrowed set).
    Json genRecord;
    if (gen) {
        if (const std::string refusal = genRunRefusal(outDir); !refusal.empty()) {
            std::fprintf(stderr, "%s\n", refusal.c_str());
            return 7;
        }
        if (const std::string bad = loadGuardList(*gen); !bad.empty()) {  // MG-1146: before any provider is built
            std::fprintf(stderr, "%s\n", bad.c_str());
            return 7;
        }
        {
            std::lock_guard<std::mutex> lk(g_genRun.m);
            g_genRun.refusals.clear();
            g_genRun.adapterSendsAtFirstRefusal = -1;
        }
        const Json census = buildGenCensus(*gen, model, a.get("effort", provider == "claude" ? "low" : "").toStdString(),
                                           fo.maxTokens);
        if (!census.isObject()) return 1;
        genRecord = Json::object();
        genRecord["settings"] = census["settings"];
        genRecord["census_sha256"] = census["census_sha256"];
        if (!census["failed_conditions"].asArray().empty()) {
            const Json& f = census["failed_conditions"].asArray().front();
            std::fprintf(stderr, "%s: %s %lld > %lld (role %s, stage %s); the run stopped before its first send\n", f["code"].asString().c_str(),
                         f["limit"].asString().c_str(), static_cast<long long>(f["count"].asInt()), static_cast<long long>(f["cap"].asInt()),
                         f["role"].asString().c_str(), f["stage"].asString().c_str());
            Json out = Json::object();
            out["command"] = "fullsong";
            out["variant"] = variantName;
            out["error"] = f["code"];
            genRecord["failed_conditions"] = census["failed_conditions"];
            out["gen"] = genRecord;
            if (!orch::rotateExisting(std::filesystem::path(outDir.toStdWString()) / "result.json").ok()) {
                std::fprintf(stderr, "real.record_write: the earlier result.json cannot be renamed; nothing was sent; %s\n", kRecordNextStep);
                return 4;
            }
            writeFile(QDir(outDir).filePath("result.json"), out.dump());
            return 7;
        }
    }

    // The study project is rebuilt by every process (a resumed run replays the saved answers into a fresh project).
    const QString workDir = a.get("work", outDir);
    QDir().mkpath(workDir);
    const QString dbPath = QDir(workDir).filePath("study.sqlite");
    if (!writeRunMark(workDir, kStudyMark, a)) return 4;
    for (const QString& f : {dbPath, dbPath + "-wal", dbPath + "-shm", dbPath + "-journal"})
        if (QFileInfo::exists(f)) QFile::remove(f);
    auto opened = ws::SqliteWorkspaceStore::open(dbPath.toStdString());
    if (!opened.ok()) return 4;
    // MG-1134: the settings line comes first in a new checkpoint; the tool log of an earlier run is kept under another name.
    if (!writeFullsongSettings(a, fo, gen)) {
        std::fprintf(stderr, "checkpoint: the settings line cannot be written; nothing was sent\n");
        return 4;
    }
    const std::filesystem::path runFolder(outDir.toStdWString());
    for (const char* earlier : {orch::kToolResultLog, "result.json"})
        if (!orch::rotateExisting(runFolder / earlier).ok()) {
            std::fprintf(stderr, "real.record_write: the earlier %s cannot be renamed; nothing was sent; %s\n", earlier, kRecordNextStep);
            return 4;
        }
    const auto checkpoint = makeCheckpoint(a);
    if (checkpoint) {
        checkpoint->killSend = fo.killSend;
        checkpoint->killMs = fo.killMs;
        checkpoint->pauseFile = fo.pauseFile;
    }
    if (checkpoint && checkpoint->backend != g_backend) {  // MG-1218 (owner Q4)
        std::fprintf(stderr, "real.checkpoint_backend: the checkpoint belongs to the %s backend, this run is %s; a backend switch is a new "
                             "attempt in a new folder; nothing was started\n", checkpoint->backend.c_str(), g_backend.c_str());
        return 2;
    }
    g_cliCheckpoint = g_cli ? checkpoint : nullptr;
    auto store = std::move(opened).take();
    auto svcR = ws::WorkspaceService::create(*store, "real full song");
    if (!svcR.ok()) return 4;
    ws::WorkspaceService svc = std::move(svcR).take();
    auto refR = fullsongReference(study);
    if (!refR.ok()) return 4;
    const Composition reference = refR.value();
    const auto windows = orch::studyWindows(reference);
    g_planKeys.clear();
    for (const auto& w : windows) {
        const std::string task = orch::windowSentTask(reference, w);
        if (orch::windowOfSentTask(reference, windows, task) == &w) g_planKeys[task] = w.key;
    }
    if (!fullsongCheckKeys(fo, windows)) return 2;
    const QString selection = fo.windows;

    ChainBuilder cb;
    cb.provider = provider;
    cb.model = model;
    cb.maxTokens = fo.maxTokens;
    cb.effort = a.get("effort", provider == "claude" ? "low" : "");
    cb.timeoutSeconds = fo.timeout;
    cb.wire = makeWire(a, g_cli ? std::string("claude-cli") : provider, model, outDir);  // MG-1215: claude-cli books no spend
    cb.wire->songCapMicros = fo.songCapMicros;               // MG-1127 FR-004
    cb.wire->creditGate = claudeRun && g_share.ring;         // MG-1127 FR-005
    cb.consentDenied = a.get("consent") == "denied";
    if (claudeRun && !g_cli) {  // MG-1134 FR-014
        cb.wire->usageFile = runFolder / orch::kUsageFile;
        cb.wire->usageLane = g_songs.experiment.toStdString();
        if (!addOutstandingUsageRows(*cb.wire)) {
            std::fprintf(stderr, "real.record_write: the usage rows cannot be written; nothing was sent; %s\n", kRecordNextStep);
            return 4;
        }
    }
    // MG-1134: the run's recorder. CLI songs and cells have their own arm (owner Q5: never pooled with API ones).
    const std::string recordArm = gen ? "GEN" : variant == orch::WorkflowVariant::PlanOnly ? "P+" : variantName;
    auto recorder = std::make_shared<FullsongRecorder>();
    recorder->toolLog = runFolder / orch::kToolResultLog;
    recorder->cell = orch::fullsongCellId(g_songs.experiment.toStdString(), fo.study ? fo.briefId : std::string("fullsong"), fo.study ? fo.seed : 0,
                                          recordArm + (g_cli ? "-cli" : ""));
    recorder->roles = orch::trackRoles(reference, windows);
    orch::RunIdentity identity;
    identity.runLabel = variant == orch::WorkflowVariant::Offline ? "offline" : mock ? "mock" : "real";
    identity.binaryIdentity = fileSha(QCoreApplication::applicationFilePath());
    announceBackend(cb.wire->wireLog);
    // MG-1215: a CLI mock runs the fake claude instead of the scripted adapters
    if (mock && !g_cli) installMockAdapters(cb.factory, mockScript, study ? std::make_shared<const Composition>(reference) : nullptr);
    if (variant != orch::WorkflowVariant::Offline && !cb.init(QString())) {  // MG-1127: never a key file on fullsong
        std::fprintf(stderr, "blocked: %s\n", cb.error.c_str());
        return 3;
    }
    const double remaining = cb.wire->cap - (provider == "claude" ? spendTotal(cb.wire->spendFile) : 0.0);
    std::unique_ptr<qt::ProviderChain> sharedChain;
    std::unique_ptr<ReplayProvider> sharedReplay;
    std::mutex buildMutex;
    std::atomic<int> buildFailures{0};
    orch::FullSongOptions o;
    o.variant = variant;
    o.providersAreMocks = false;
    o.workers = fo.workers;  // LM Studio failed parallel requests (speculative batch error), so one at a time
    const bool checkDraft = fo.checkDraft;
    static const mcp::ToolRegistry registry = mcp::inAppRegistry();
    const bool richTools = fo.richTools;
    o.maxRepairs = fo.repairs;
    o.repairTurnLocation = fo.repairTurnLocation.value_or(false);
    o.critiqueRounds = fo.critique;
    if (study) o.request = study->request;  // MG-1133 FR-003: the workflow composes the brief's song
    if (variant == orch::WorkflowVariant::ToolUse || variant == orch::WorkflowVariant::PlanFeedback)
        o.toolLoop.maxIterations = fo.toolTurns;  // MG-1133 FR-005; MG-1144 FR-006: the same N per P+ attempt
    o.maxOutputTokens = cb.maxTokens;
    o.inputTokenEstimate = 4000;
    if (fo.acceptOnCheck)
        o.acceptedDraftOf = [](const ai::ToolCall& call, const ai::ToolOutcome& result) -> std::optional<std::string> {
            if (call.name != "window_check_draft" || !result.ok) return std::nullopt;
            const auto said = Json::parse(result.content);
            if (!said.ok() || !said.value()["accepted"].asBool()) return std::nullopt;
            return call.input["draft"].asString();
        };
    if (selection == "first-window-per-track") o.providerWindows = [](const orch::StudyWindow& w) { return w.section == 0 && w.index == 0; };
    // windows=keys:<comma-separated window keys> (a matched subset: the same windows in both variants)
    if (selection.startsWith("keys:")) {
        auto keys = std::make_shared<std::set<std::string>>();
        for (const auto& k : selection.mid(5).split(',', Qt::SkipEmptyParts)) keys->insert(k.toStdString());
        o.providerWindows = [keys](const orch::StudyWindow& w) { return keys->count(w.key) > 0; };
    }
    if (richTools || gen)
        o.extraWindowTools = [metric = fo.checkDraftMetric, generator = mock && mockScript == "fsd_generator_and_tool"](
                                 const ws::Snapshot& b, const orch::StudyWindow& w, const orch::IngestScope& scope) {
            auto tools = windowTools(registry, std::make_shared<const Composition>(b.envelope.score), w, scope, metric);
            if (generator)  // MG-3819: this scripted model alone is offered a generator
                if (auto tool = melodyGeneratorTool(registry)) tools.push_back(std::move(*tool));
            return tools;
        };
    // MG-1147 (G7): receipts of the GEN route (run folder, per-window call counts in window order).
    struct GenRouteReceipts {
        std::filesystem::path run;
        std::mutex m;
        int next = 0;
        std::map<std::string, int> calls, builds;
        std::vector<std::string> order;
    };
    auto genReceipts = std::make_shared<GenRouteReceipts>();
    genReceipts->run = std::filesystem::path(outDir.toStdWString());
    if (gen) {  // MG-1145: the turn bound and the result-byte bound of the GEN route
        o.toolLoop.maxIterations = gen->caps.turnBound;
        o.toolLoop.resultBoundBytes = static_cast<std::size_t>(gen->caps.resultBytes);
        // MG-1146: the guarded read-only set over the job's validated snapshot; one worker, so the process-wide guard
        // scope of a call never sees another window job's writes.
        const std::set<std::string> denied = gen->deniedFamilies;
        const std::size_t bound = static_cast<std::size_t>(gen->caps.resultBytes);
        o.windowToolSet = [denied, bound, genReceipts](const ws::Snapshot& b, const orch::StudyWindow& w, const orch::IngestScope& scope) {
            auto ctx = genWindowContext(std::make_shared<const Composition>(b.envelope.score), b.revision.envelopeHash, w);
            auto all = genArmTools(ctx, w, scope, denied);
            // MG-1147 (G7): the exact validated snapshot goes to the run's snapshot store; every call writes one receipt.
            Json snap = Json::object();
            snap["cell_id"] = ctx->snapshot->cellId;
            snap["window"] = w.key;
            snap["window_index"] = w.index;
            snap["revision_hash"] = ctx->snapshot->revisionHash;
            snap["shared_facts"] = ctx->snapshot->sharedFacts;
            snap["score"] = toJson(*ctx->snapshot->score);
            const std::string snapBytes = snap.dump();
            auto sha = orch::GenSnapshotStore(genReceipts->run).put(snapBytes);
            int attempt = 0;
            {
                std::lock_guard<std::mutex> lk(genReceipts->m);
                attempt = genReceipts->builds[w.key]++;
                genReceipts->calls.emplace(w.key, 0);
                if (std::find(genReceipts->order.begin(), genReceipts->order.end(), w.key) == genReceipts->order.end()) genReceipts->order.push_back(w.key);
            }
            std::vector<ai::ClientTool> offered;  // a tool the census lists not offerable is never offered on the run
            for (auto& t : all) {
                if (!ai::genNotOfferableReason(t).empty()) continue;
                auto inner = t.handler;
                const std::string schema = hexSha256(QByteArray::fromStdString(t.definition.inputSchema.dump()));
                const std::string digest = ai::handlerDigest(t.identity.source, t.identity.handlerEntry, t.identity.behaviourVersion);
                const std::string name = t.definition.name, cell = ctx->snapshot->cellId, snapSha = sha.ok() ? sha.value() : std::string();
                t.handler = [inner, schema, digest, name, cell, snapSha, attempt, bound, key = w.key, rec = genReceipts](const Json& in) {
                    const ai::ToolOutcome out = inner(in);
                    orch::GenReceipt r;
                    {
                        std::lock_guard<std::mutex> lk(rec->m);
                        r.order = ++rec->next;
                        ++rec->calls[key];
                    }
                    r.cell = cell;
                    r.window = key;
                    r.attempt = attempt;
                    r.requestIndex = 0;  // not known inside the workflow's loop on this route (divergence note)
                    r.tool = name;
                    r.callId = "call-" + std::to_string(r.order);
                    r.schemaSha256 = schema;
                    r.handlerDigest = digest;
                    r.snapshotSha256 = snapSha;
                    r.argsJson = in.dump();
                    r.argsSha256 = hexSha256(QByteArray::fromStdString(r.argsJson));
                    r = orch::dispatchOutcome(std::move(r), out, bound);
                    (void)orch::appendReceipt(rec->run / orch::kGenToolResultLog, r);
                    return out;
                };
                offered.push_back(std::move(t));
            }
            return offered;
        };
        o.workers = 1;
    }
    // MG-1215: one loop turn budget on both backends (the GEN route keeps its turn bound; a differing --loop-turn-budget is
    // recorded as a not-comparable pair on every CLI loop).
    if (g_loopBudget && !gen) o.toolLoop.maxIterations = *g_loopBudget;
    if (g_cli && variant == orch::WorkflowVariant::ToolUse) {
        auto cliWire = cb.wire;
        const int cliTimeout = cb.timeoutSeconds;
        o.toolLoopRunner = [cliWire, model, cliTimeout, &reference, &windows, systemSuffix](ai::ModelProvider&, const ai::StructuredRequest& in,
                                                                                        const std::vector<ai::ClientTool>& tools, const ai::ToolLoopOptions& opts) {
            ai::StructuredRequest req = in;
            req.model = model;
            const std::string key = windowKeyOf(req);
            for (const auto& w : windows)
                if (w.key == key) req.system = windowSystemText(reference, w) + systemSuffix;
            return runCliLoopCell(key, req, tools, opts, cliWire, model, cliTimeout);
        };
    }
    // MG-1134 FR-010: every tool call writes one row (the GEN route writes its gen_receipt rows above). A CLI loop is one
    // process, so it gives one request record per loop.
    if (variant == orch::WorkflowVariant::ToolUse) {
        const bool logTools = !gen;
        const bool cliLoop = static_cast<bool>(o.toolLoopRunner);
        auto run = o.toolLoopRunner;
        if (!run)
            run = [](ai::ModelProvider& p, const ai::StructuredRequest& req, const std::vector<ai::ClientTool>& tools, const ai::ToolLoopOptions& opts) {
                return ai::runToolLoop(p, req, tools, opts);
            };
        o.toolLoopRunner = [run, recorder, logTools, cliLoop, &windows, cp = checkpoint](ai::ModelProvider& p, const ai::StructuredRequest& req,
                                                                                       const std::vector<ai::ClientTool>& tools, const ai::ToolLoopOptions& opts) {
            const std::string key = windowKeyOf(req);
            std::string track;
            for (const auto& w : windows)
                if (w.key == key) track = w.track;
            const int replayedBefore = cp ? cp->loopsReplayed : 0;
            const auto start = std::chrono::steady_clock::now();
            ai::ToolLoopResult lr = run(p, req, logTools ? FullsongRecorder::logged(recorder, key, track, tools) : tools, opts);
            if (cliLoop)
                recorder->request(key, std::string(), lr.text, lr.ok, lr.stopReason, lr.stopReasonRaw,
                                  lr.failure, lr.usage,
                                  std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count(),
                                  cp && cp->loopsReplayed > replayedBefore);
            return lr;
        };
    }
    // MG-3518: a comparison run offers each window only the read-only score readers (the whole set: no MG-374 evaluation
    // tools, no extra tools), and the outermost loop runner refuses any scoring or ranking tool before anything is sent,
    // on the API and the CLI backend alike.
    if (fo.comparison && variant == orch::WorkflowVariant::ToolUse) {
        const bool planted = fo.mockScript == "comparison_planted";
        o.windowToolSet = [planted](const ws::Snapshot& b, const orch::StudyWindow& w, const orch::IngestScope& scope) {
            return comparisonTools(registry, std::make_shared<const Composition>(b.envelope.score), w, scope, planted);
        };
        auto inner = o.toolLoopRunner;
        o.toolLoopRunner = [inner](ai::ModelProvider& p, const ai::StructuredRequest& req, const std::vector<ai::ClientTool>& tools,
                                   const ai::ToolLoopOptions& opts) {
            const auto refused = comparisonRefused(tools);
            if (!refused.empty()) {
                std::string names;
                for (const auto& n : refused) names += (names.empty() ? "" : ", ") + n;
                ai::ToolLoopResult r;
                r.ok = false;
                r.failure = ai::makeFailure(ai::FailureKind::PolicyRefused, "comparison.scoring_tool",
                                            "a comparison run offers no scoring or ranking tool; refused: " + names);
                return r;
            }
            return inner ? inner(p, req, tools, opts) : ai::runToolLoop(p, req, tools, opts);
        };
    }
    const std::string genEffort = cb.effort.toStdString();
    auto gated = [&](std::unique_ptr<ai::ModelProvider> owned, ai::ModelProvider* shared) -> std::unique_ptr<ai::ModelProvider> {
        if (!gen) return owned;
        return std::make_unique<GenRequestGate>(std::move(owned), shared, gen->caps, genEffort);
    };
    if (variant != orch::WorkflowVariant::Offline) {
        if (provider == "claude") {
            auto c = cb.build(remaining);
            if (!c.ok()) {
                std::fprintf(stderr, "chain: %s\n", c.error().code.c_str());
                return 3;
            }
            sharedChain = std::move(c).take();
            if (checkpoint) sharedReplay = std::make_unique<ReplayProvider>(*sharedChain, checkpoint, cb.wire, windowKeyOf);
            o.workers = 1;  // one pre-built chain (consent store is main-thread only), used by one worker at a time
            o.providers = [&]() -> std::unique_ptr<ai::ModelProvider> {
                ai::ModelProvider* p = sharedReplay ? static_cast<ai::ModelProvider*>(sharedReplay.get()) : sharedChain.get();
                auto g = gated(nullptr, p);
                auto w = g ? std::make_unique<WindowContextProvider>(std::move(g), nullptr, reference, windows, model)
                           : std::make_unique<WindowContextProvider>(nullptr, p, reference, windows, model);
                w->systemSuffix_ = systemSuffix;
                w->study_ = studyPtr;
                return std::make_unique<RequestLogProvider>(std::move(w), recorder);
            };
        } else {
            o.providers = [&]() -> std::unique_ptr<ai::ModelProvider> {
                std::lock_guard<std::mutex> lk(buildMutex);
                auto c = cb.build(0);
                if (!c.ok()) {
                    ++buildFailures;
                    return nullptr;
                }
                std::unique_ptr<ai::ModelProvider> owned = std::make_unique<ChainWithReplay>(std::move(c).take(), checkpoint, cb.wire, windowKeyOf);
                auto w = std::make_unique<WindowContextProvider>(gated(std::move(owned), nullptr), nullptr, reference, windows, model);
                w->systemSuffix_ = systemSuffix;
                w->study_ = studyPtr;
                return std::make_unique<RequestLogProvider>(std::move(w), recorder);
            };
        }
    }
    const auto before = qt::transportCounters();
    const auto t0 = std::chrono::steady_clock::now();
    auto r = orch::runFullSongWorkflow(svc, o);
    const auto wall = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
    const auto after = qt::transportCounters();
    Json out = Json::object();
    out["command"] = "fullsong";
    out["approval"] = approvalText();
    out["provider"] = provider;
    out["model"] = model;
    out["variant"] = variantName;
    out["windows"] = selection.toStdString();
    out["max_tokens"] = cb.maxTokens;
    out["effort"] = cb.effort.toStdString();
    out["workers"] = o.workers;
    out["system_suffix"] = systemSuffix;
    out["check_draft_instruction"] = checkDraft;
    out["comparison"] = fo.comparison;  // MG-3518
    if (fo.comparison && variant == orch::WorkflowVariant::ToolUse) {
        Json names = Json::array();
        for (const auto& t : comparisonTools(registry, std::make_shared<const Composition>(reference), windows.front(),
                                             orch::windowScope(reference, windows.front()), fo.mockScript == "comparison_planted"))
            names.push(Json(t.definition.name));
        out["offered_tools"] = names;
    } else if (richTools) {
        Json names = Json::array();
        for (const char* n : {"evaluate_metrics", "evaluate_diagnose", "evaluate_compare"}) names.push(Json(n));
        for (const auto& t : windowTools(registry, std::make_shared<const Composition>(reference), windows.front(), orch::windowScope(reference, windows.front()),
                                         fo.checkDraftMetric))
            names.push(Json(t.definition.name));
        out["offered_tools"] = names;
    }
    out["repairs"] = o.maxRepairs;
    out["critique_rounds"] = o.critiqueRounds;
    out["wall_ms"] = static_cast<std::int64_t>(wall);
    out["chain_build_failures"] = buildFailures.load();
    out["backend"] = g_backend;  // MG-1215
    out["attempt"] = g_attempt;  // MG-1218
    if (variant == orch::WorkflowVariant::ToolUse) {
        out["loop_turn_budget"] = std::clamp(o.toolLoop.maxIterations, 1, 32);
        out["turns_counted_by"] = g_cli ? "cli" : "api";
    }
    if (g_cli) out["cli"] = cliRunJson();
    out["price_source"] = provider == "claude" ? std::string(kPriceSource) : std::string("local model, no price");
    if (!r.ok()) {
        out["error"] = r.error().code;
        out["error_message"] = ai::boundedRedacted(r.error().message, ai::kRecordTextBytes);  // MG-1080 T009
    } else {
        orch::FullSongReport rep = r.value();
        rep.realRun = variant == orch::WorkflowVariant::Offline ? std::string("offline (no provider)")
                                                                : (mock ? std::string("mock run: stand-ins answered, no provider")
                                                                        : "performed: real provider, " + approvalText());
        Json rj = rep.toJson();
        out["report"] = rj;
    }
    out["transport_attempts_delta"] = static_cast<std::int64_t>(after.attempts - before.attempts);
    out["wire"] = wireSummary(*cb.wire);
    out["wire_log_totals"] = wireLogTotals(cb.wire->wireLog);
    out["checkpoint"] = checkpointSummary(checkpoint);
    bool genCapBeforeFirstSend = false, genReceiptMismatch = false;
    if (gen) {  // MG-1145: the gate's refusals are the stop reasons of their attempts
        std::lock_guard<std::mutex> lk(g_genRun.m);
        Json refusals = Json::array();
        for (const auto& c : g_genRun.refusals) refusals.push(Json(c));
        genRecord["refusals"] = refusals;
        // MG-1147 (FR-009): receipts per window against the calls made; a mismatch fails the run (exit 5).
        std::vector<std::pair<std::string, int>> perWindow;
        Json wins = Json::array();
        int total = 0;
        {
            std::lock_guard<std::mutex> lk2(genReceipts->m);
            for (const auto& k : genReceipts->order) {
                perWindow.push_back({k, genReceipts->calls[k]});
                total += genReceipts->calls[k];
                Json wj = Json::object();
                wj["id"] = k;
                wj["tool_calls"] = genReceipts->calls[k];
                wins.push(wj);
            }
        }
        genRecord["windows"] = wins;
        auto rows = orch::readReceipts(genReceipts->run / orch::kGenToolResultLog);
        std::optional<std::string> countIssue;
        if (total > 0 && !rows.ok()) countIssue = "gen.receipt_count: the tool-result log cannot be read";
        else countIssue = orch::checkReceiptCounts(rows.ok() ? rows.value() : std::vector<orch::GenReceipt>{}, perWindow);
        if (!countIssue && r.ok() && r.value().toolCalls != total)
            countIssue = "gen.receipt_count: " + std::to_string(total) + " receipts for " + std::to_string(r.value().toolCalls) + " tool calls";
        if (countIssue) {
            genRecord["receipt_count"] = *countIssue;
            genReceiptMismatch = true;
        }
        out["gen"] = genRecord;
        genCapBeforeFirstSend = !g_genRun.refusals.empty() && g_genRun.refusals.front() == "gen.cap_exceeded" && g_genRun.adapterSendsAtFirstRefusal == 0;
    }
    // MG-1127 FR-009: the spend-path fields (mock label, song cap, this process's charge, credit gate, stop reason).
    // MG-1133 FR-007: the study inputs.
    if (study) {
        out["brief"] = studyBriefRecord(*study);
        out["seed"] = static_cast<std::int64_t>(study->seed);
        out["instruction_shared"] = fo.checkDraft ? std::string(kFullsongCheckShared) : std::string();
        out["instruction_tools_only"] = fo.checkDraft && variant == orch::WorkflowVariant::ToolUse ? std::string(kFullsongCheckToolsOnly) : std::string();
    }
    out["form"] = formRecord(reference, windows.size());
    if (variant == orch::WorkflowVariant::ToolUse) out["tool_turns"] = fo.toolTurns;
    if (fo.acceptOnCheck) out["accept_on_check"] = true;  // MG-1342
    if (fo.fsd) out["fsd"] = fsdRecord(fo, r.ok() ? &r.value() : nullptr);  // MG-1144 FR-010 (study mode only)
    else if (fo.richTools) out["issue_text"] = issueTextRecord();  // MG-3820: window_check_draft sends issue text too
    out["final_turn_without_tools"] = false;
    out["mock"] = mock;
    out["song_cap_usd"] = fo.songCapMicros ? Json(static_cast<double>(*fo.songCapMicros) / 1e6) : Json();
    out["charged_usd"] = cb.wire->chargedThisRun;
    out["credit_gate_usd"] = cb.wire->creditGate ? Json(static_cast<double>(kFullsongCreditGateMicros) / 1e6) : Json();
    out["stop_reason"] = cb.wire->halted ? (cb.wire->haltReason.empty() ? std::string("halted") : cb.wire->haltReason) : std::string("none");
    if (recordFailed()) out["stop_reason"] = "real.record_write";  // MG-1134 FR-020
    // MG-1134: the aisong-shaped blocks, the kept song and the records folder.
    const FullsongRun finished{fo, outDir, model, cb.effort.toStdString(), variantName + (g_cli ? "-cli" : ""), recordArm, identity, recorder, checkpoint, cb.wire, reference};
    const int recordsCode = addFullsongRecords(finished, r, svc, out);
    if (recordFailed()) out["stop_reason"] = "real.record_write";  // FR-020: also the kept song and records written just above
    out["reply_diagnosis"] = replyDiagnosis(cb.wire->wireLog, out);  // MG-4907
    const std::string text = out.dump();
    writeFile(QDir(outDir).filePath("result.json"), text);
    std::printf("%s\n", text.c_str());
    if (genCapBeforeFirstSend) return 7;
    if (genReceiptMismatch) return 5;
    if (recordsCode != 0) return recordsCode;
    return r.ok() && !cb.wire->halted ? 0 : 3;
}

// Mocks for `--mock yes` (tests only; every result of such a run is labelled mock and never counts as real evidence).
struct MockAdapterState {
    std::string script = "ok";  // ok | plan_fail | plan_no_notes | plan_always (bench: every request without tools gets the plan) | local_fail
                                // | MG-1128 plan_cut, plan_cut_twice, plan_cut_uncertain
                                // | MG-1141 role_cut, role_cut_empty, role_context (the first role request is cut)
                                // | MG-3475 role_refused, role_empty (the first role request is declined or answered with nothing)
                                // | MG-1127 fullsong window scripts (window_ok, window_repair, window_tools, window_loop,
                                // window_uncertain)
    std::atomic<int> calls{0};
    std::mutex m;
    bool planSent = false;
    bool roleCut = false;  // MG-1141
    std::string cutRole;
    std::shared_ptr<const Composition> reference;  // MG-1127: the offline reference (window answers), built once
};

std::function<void(int)> g_mockSendHook;  // mgrv::testing::setMockSendHook (tests only)

std::string mockPlanMgl() {
    for (const auto& e : mgl::modelExamples())
        if (e.id == "minimal_form") return e.text;
    return {};
}

// Scripted tool-capable adapter: the first request without tools gets the MGL plan (plan_fail: every request without
// tools gets text without a plan); a request offering song_summary gets one song_summary call, the follow-up with the
// tool result an end turn.
class MockAdapter : public ai::ModelProvider {
public:
    MockAdapter(ai::ProviderKind kind, std::shared_ptr<MockAdapterState> s) : kind_(kind), s_(std::move(s)) {}
    std::string name() const override { return kind_ == ai::ProviderKind::Claude ? "scripted-claude-mock" : "scripted-local-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        auto c = kind_ == ai::ProviderKind::Claude ? ai::claudeCapabilities() : ai::localCompatibleCapabilities(false);
        c.toolUse = true;
        return c;
    }
    void cancel() override {}
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        ++g_spy.adapterSends;
        recordRequest(r);
        if (kind_ == ai::ProviderKind::Claude) ++g_spy.cloudAdapterSends;
        ++s_->calls;
        if (g_mockSendHook) g_mockSendHook(s_->calls.load());  // MG-1134 (tests only)
        std::lock_guard<std::mutex> lk(s_->m);
        ai::StructuredResponse out;
        out.providerName = name();
        out.providerKind = kind_;
        out.isMock = true;
        out.model = g_mockAnswerModel.empty() ? r.model : g_mockAnswerModel;
        out.requestId = "mock-" + std::to_string(s_->calls.load());
        if (s_->script.rfind("window_", 0) == 0 || s_->script.rfind("fsd_", 0) == 0 || s_->script == "accept_on_check")
            return windowAnswer(r, std::move(out));  // MG-1127, MG-1144, MG-1342
        if (s_->script == "local_fail" && kind_ != ai::ProviderKind::Claude) {  // MG-1078 T030: the local provider fails
            out.failure = ai::makeFailure(ai::FailureKind::ServerError, "http.500", "scripted local failure (mock)", 500);
            return out;
        }
        out.ok = true;
        out.usage.inputTokens = 100;
        out.usage.outputTokens = 20;
        out.usage.reported = true;
        out.stopReason = ai::StopReason::EndTurn;
        out.stopReasonRaw = "end_turn";
        if (r.tools.empty() && s_->script.rfind("plan_cut", 0) == 0 && !s_->planSent) {
            // MG-1128: plan_cut: the first plan reply stops at max_tokens with half the plan and the continuation
            // finishes it; plan_cut_twice: the continuation stops at max_tokens too; plan_cut_uncertain: the
            // continuation times out after its dispatch (outcome unknown).
            const std::string mgl = mockPlanMgl();
            const bool continuation = !r.turns.empty() && r.turns.back().role == "user" && r.turns.back().text == orch::kPlanContinueText;
            if (!continuation) {
                out.text = mgl.substr(0, mgl.size() / 2);
                out.stopReason = ai::StopReason::MaxTokens;
                out.stopReasonRaw = "max_tokens";
                out.usage.outputTokens = r.maxTokens;
                return out;
            }
            s_->planSent = true;
            if (s_->script == "plan_cut_uncertain") {
                out = ai::StructuredResponse{};
                out.providerName = name();
                out.providerKind = kind_;
                out.isMock = true;
                out.failure = ai::makeFailure(ai::FailureKind::Timeout, "transport.timeout", "scripted timeout after dispatch (mock)");
                return out;
            }
            out.text = mgl.substr(mgl.size() / 2);
            if (s_->script == "plan_cut_twice") {
                out.stopReason = ai::StopReason::MaxTokens;
                out.stopReasonRaw = "max_tokens";
            }
            return out;
        }
        if (s_->script.rfind("role_", 0) == 0 && !s_->roleCut && !r.role.empty() && r.role != "plan") {
            // MG-1141: the first role request stops at the output limit (role_cut: half an answer; role_cut_empty: no
            // text) or at the context window (role_context); the role falls back to its offline part, announced.
            s_->roleCut = true;
            s_->cutRole = r.role;
            const std::string half = R"({"commentary":"Checked the song)";
            if (s_->script == "role_context") {
                out.stopReason = ai::StopReason::ContextWindowExceeded;
                out.stopReasonRaw = "model_context_window_exceeded";
            } else if (s_->script == "role_refused") {  // MG-3475: the model declines
                out.stopReason = ai::StopReason::Refusal;
                out.stopReasonRaw = "refusal";
            } else if (s_->script == "role_empty") {  // MG-3475: a finished answer with no text (end_turn)
                out.text.clear();
            } else {
                out.text = s_->script == "role_cut" ? half : std::string();
                out.stopReason = ai::StopReason::MaxTokens;
                out.stopReasonRaw = "max_tokens";
                out.usage.outputTokens = r.maxTokens;
            }
            return out;
        }
        const bool followUp = !r.turns.empty() && !r.turns.back().toolResults.empty();
        bool offersSummary = false;
        for (const auto& t : r.tools) offersSummary = offersSummary || t.name == "song_summary";
        if (r.tools.empty() && s_->script == "plan_fail") {
            out.text = "No plan from this scripted mock.";
        } else if (r.tools.empty() && (!s_->planSent || s_->script == "plan_always")) {
            s_->planSent = true;
            // MG-1982: plan_no_notes answers with a valid plan that has no track.
            out.text = s_->script == "plan_no_notes" ? "MGL 1\nCOMPOSITION \"Made up\"\nKEY A_MINOR\nTEMPO 96\nMETER 4/4\nSECTION A 4 BARS\nHARMONY main { Am | F | C | G }\n"
                                                     : mockPlanMgl();
        } else if (offersSummary && !followUp) {
            out.toolCalls = {ai::ToolCall{"call-" + std::to_string(s_->calls.load()), "song_summary", Json::object()}};
            out.stopReason = ai::StopReason::ToolUse;
            out.stopReasonRaw = "tool_use";
        } else {
            out.text = R"({"commentary":"Checked the song with the studio tools (scripted mock)."})";
        }
        return out;
    }

private:
    // MG-1127 FR-001: a fullsong window request (its first user turn names the window in `task`) is answered with the
    // native engine's patch of that window, so the answer always passes ingestion. window_repair: the first attempt (no
    // `repair` field) gets non-JSON text; window_tools: with tools offered and no tool result yet, one call of the first
    // offered tool; window_loop: with tools offered, always a call; window_uncertain: the run's second adapter request
    // fails with a timeout after its dispatch (outcome unknown). Any other request gets a valid commentary document.
    ai::StructuredResponse windowAnswer(const ai::StructuredRequest& r, ai::StructuredResponse out) {
        if (s_->script == "window_uncertain" && s_->calls.load() == 2) {
            out.failure = ai::makeFailure(ai::FailureKind::Timeout, "transport.timeout", "scripted timeout after dispatch (mock)");
            return out;
        }
        out.ok = true;
        out.usage.inputTokens = 100;
        out.usage.outputTokens = 20;
        out.usage.reported = true;
        out.usage.serviceTier = "standard";  // MG-1134: as the API reports it
        out.stopReason = ai::StopReason::EndTurn;
        out.stopReasonRaw = "end_turn";
        Json task;
        if (!r.turns.empty())
            if (auto j = Json::parse(r.turns.front().text); j.ok() && j.value().isObject()) task = j.value();
        const bool followUp = !r.turns.empty() && !r.turns.back().toolResults.empty();
        const bool callTool = !r.tools.empty() && ((s_->script == "window_tools" && !followUp) || s_->script == "window_loop");
        if (callTool) {
            // The first offered tool, called with the smallest input its schema accepts (the response check refuses
            // arguments that do not match the offered schema).
            const auto& tool = r.tools.front();
            Json input = Json::object();
            if (tool.inputSchema.contains("required"))
                for (const auto& req : tool.inputSchema["required"].asArray()) {
                    const std::string k = req.asString();
                    const Json prop = tool.inputSchema["properties"][k];
                    const std::string type = prop["type"].isString() ? prop["type"].asString() : std::string("string");
                    if (prop.contains("enum") && !prop["enum"].asArray().empty()) input[k] = prop["enum"].asArray().front();
                    else if (type == "integer") input[k] = std::int64_t(prop.contains("minimum") ? prop["minimum"].asInt() : 1);
                    else if (type == "number") input[k] = prop.contains("minimum") ? prop["minimum"].asDouble() : 1.0;
                    else if (type == "boolean") input[k] = false;
                    else if (type == "array") input[k] = Json::array();
                    else if (type == "object") input[k] = Json::object();
                    else input[k] = std::string("pitch");
                }
            out.toolCalls = {ai::ToolCall{"call-" + std::to_string(s_->calls.load()), tool.name, input}};
            out.stopReason = ai::StopReason::ToolUse;
            out.stopReasonRaw = "tool_use";
            return out;
        }
        if (s_->script == "window_repair" && task.isObject() && !task.contains("repair")) {
            out.text = "not a JSON document (scripted mock, first attempt)";
            return out;
        }
        if (!s_->reference) {
            auto ref = orch::offlineReference();
            if (ref.ok()) s_->reference = std::make_shared<const Composition>(ref.value());
        }
        if (s_->reference && task.isObject())
            for (const auto& w : orch::studyWindows(*s_->reference))
                if (w.key == planKeyOf(task["task"].asString())) {
                    orch::NotePatch patch = orch::windowPatch(*s_->reference, w);
                    // MG-1144: the fsd_* scripts answer the first draft of a window (first attempt, first request) with planted
                    // issues and later drafts validly; fsd_all_invalid plants them in every draft. fsd_invalid_then_valid
                    // plants an unknown track before an out-of-range pitch (validator order differs from the sorted order);
                    // fsd_25_issues plants 25 out-of-range pitches. MG-3820: fsd_check_tool is fsd_invalid_then_valid, but
                    // where window_check_draft is offered the first draft goes to that tool instead of being the answer.
                    const bool firstDraft = !task.contains("repair") && r.turns.size() == 1;
                    if (s_->script == "fsd_generator_and_tool") return generatorAndTool(r, w, std::move(out));
                    // MG-3818: the repaired answer also changes the first note's pitch and leaves the last note out
                    if (s_->script == "fsd_repair_changes_note" && !firstDraft && patch.add.size() >= 2) {
                        patch.add.front().pitch += patch.add.front().pitch < 127 ? 1 : -1;
                        patch.add.pop_back();
                    }
                    if ((s_->script.rfind("fsd_", 0) == 0 || s_->script == "accept_on_check") && (firstDraft || s_->script == "fsd_all_invalid")) {
                        const Tick at = s_->reference->timeMap.barToTick(w.fromBar - 1);
                        if (s_->script == "fsd_25_issues") {
                            for (int i = 0; i < 25; ++i) patch.add.push_back({w.track, 200, at + i, 60, 90});
                        } else {
                            patch.add.push_back({"no_such_track", 60, at, 60, 90});
                            patch.add.push_back({w.track, 200, at, 60, 90});
                        }
                    }
                    out.text = orch::roleResultDocument("scripted mock window", {}, patch).dump();
                    const bool checkOffered = std::any_of(r.tools.begin(), r.tools.end(), [](const auto& t) { return t.name == "window_check_draft"; });
                    // MG-1342: a rejected draft goes to the check, then an accepted one with unusual spacing, then another answer.
                    const bool secondCheck = s_->script == "accept_on_check" && !task.contains("repair") && r.turns.size() == 3;
                    if (secondCheck) out.text = "  " + out.text + " \n";
                    else if (s_->script == "accept_on_check" && !firstDraft) out.text = orch::roleResultDocument("a later answer", {}, patch).dump();
                    if (checkOffered && ((s_->script == "fsd_check_tool" && firstDraft) || (s_->script == "accept_on_check" && (firstDraft || secondCheck)))) {
                        Json input = Json::object();
                        input["draft"] = out.text;
                        out.text.clear();
                        out.toolCalls = {ai::ToolCall{"call-" + std::to_string(s_->calls.load()), "window_check_draft", input}};
                        out.stopReason = ai::StopReason::ToolUse;
                        out.stopReasonRaw = "tool_use";
                    }
                    return out;
                }
        out.text = R"({"commentary":"scripted mock, not a window request"})";
        return out;
    }

    // MG-3819: runs the melody generator, reads the lead's notes with score_notes, then answers with three generator notes, two
    // notes of the lead and one note of its own, in this order. Without tools it answers with its own note only.
    ai::StructuredResponse generatorAndTool(const ai::StructuredRequest& r, const orch::StudyWindow& w, ai::StructuredResponse out) const {
        const bool offered = std::any_of(r.tools.begin(), r.tools.end(), [](const auto& t) { return t.name == "generator_melody"; });
        const Tick from = s_->reference->timeMap.barToTick(w.fromBar - 1), to = s_->reference->timeMap.barToTick(w.toBar);
        if (offered && r.turns.size() == 1) {
            std::string lead;
            for (const auto& other : orch::studyWindows(*s_->reference))
                if (other.kind == orch::TaskKind::Motif && other.fromBar == w.fromBar) lead = other.track;
            Json compose = Json::object(), read = Json::object();
            compose["seed"] = 7;
            compose["start_bar"] = w.fromBar;
            compose["bars"] = w.toBar - w.fromBar + 1;
            read["track"] = lead;
            read["from_bar"] = w.fromBar;
            read["to_bar"] = w.toBar;
            const std::string id = "call-" + std::to_string(s_->calls.load());
            out.toolCalls = {ai::ToolCall{id + "-a", "generator_melody", compose}, ai::ToolCall{id + "-b", "score_notes", read}};
            out.stopReason = ai::StopReason::ToolUse;
            out.stopReasonRaw = "tool_use";
            return out;
        }
        orch::NotePatch patch;
        std::size_t take = 3;  // of the generator, then 2 of the lead
        for (const auto& result : r.turns.back().toolResults) {
            const auto parsed = Json::parse(result.content);
            if (!parsed.ok()) continue;
            std::size_t taken = 0;
            for (const Json& n : parsed.value()["notes"].asArray()) {
                const Tick start = n["start"].asInt(), duration = n["duration"].asInt();
                if (taken == take || start < from || start + duration > to) continue;
                patch.add.push_back({w.track, static_cast<int>(n["pitch"].asInt()), start, duration, static_cast<int>(n["velocity"].asInt())});
                ++taken;
            }
            take = 2;
        }
        patch.add.push_back({w.track, 36, from, 61, 33});  // below the generator and the lead, so no note doubles it
        out.text = orch::roleResultDocument("scripted mock window", {}, patch).dump();
        return out;
    }

    ai::ProviderKind kind_;
    std::shared_ptr<MockAdapterState> s_;
};

// MG-1078 T030: a mock fullsong run builds its provider chains over the scripted adapters (never a transport).
void installMockAdapters(qt::ProviderFactory& factory, const std::string& script, std::shared_ptr<const Composition> reference) {
    auto state = std::make_shared<MockAdapterState>();
    state->script = script;
    state->reference = std::move(reference);  // MG-1133: the study song's windows (null = the MG-060 reference)
    factory.setAdapterBuilder([state](const qt::AdapterSpec& s) -> std::unique_ptr<ai::ModelProvider> { return std::make_unique<MockAdapter>(s.kind, state); });
}

// MG-1215/1219: the CLI backend's mock answers come from the same scripted mock as the API backend's (one state per run),
// so a mock CLI run and a mock API run get the same answers in the same order (parity proof, MG-1219).
void installCliMocks(CliBackend& c, const std::string& script) {
    auto state = std::make_shared<MockAdapterState>();
    state->script = script;
    auto shadow = std::make_shared<MockAdapter>(ai::ProviderKind::Claude, state);
    c.mockSingle = [shadow](const ai::StructuredRequest& r) { return shadow->send(r).text; };
    c.mockLoop = [shadow](const ai::StructuredRequest& req, const std::vector<ai::ClientTool>& tools, int budget) {
        ai::StructuredRequest cur = req;
        cur.tools.clear();
        for (const auto& t : tools) cur.tools.push_back(t.definition);
        Json turns = Json::array();
        std::string final;
        for (int i = 0; i < budget; ++i) {
            const ai::StructuredResponse r = shadow->send(cur);
            if (r.toolCalls.empty()) {
                final = r.text;
                break;
            }
            Json calls = Json::array();
            ai::ChatTurn at;
            at.role = "assistant";
            at.text = r.text;
            at.toolCalls = r.toolCalls;
            ai::ChatTurn ut;
            ut.role = "user";
            for (const auto& call : r.toolCalls) {
                Json cj = Json::object();
                cj["name"] = call.name;
                cj["input"] = call.input;
                calls.push(cj);
                ut.toolResults.push_back(ai::ToolResult{call.id, "ok", false});
            }
            Json turn = Json::object();
            turn["calls"] = calls;
            turns.push(turn);
            cur.turns.push_back(at);
            cur.turns.push_back(ut);
        }
        Json s = Json::object();
        s["session"] = "mock-cli-loop";
        s["turns"] = turns;
        s["final"] = final;
        if (!g_mockAnswerModel.empty()) s["model"] = g_mockAnswerModel;
        return s;
    };
}

void plantedDryRunSend() {
    MockAdapter m(ai::ProviderKind::LocalCompatible, std::make_shared<MockAdapterState>());
    ai::StructuredRequest req;
    req.turns = {{"user", "planted dry-run send (mock)", {}, {}}};
    (void)m.send(req);
}

const char* kMockNote = "mock run (scripted adapter / model list / loopback mock server): not a real model result, never real evidence";
const char* kRealNote = "real providers (owner-approved run)";

// ---------------- MG-286 real-model arms ----------------
// One cell as the report serializes it (the merge step in compare_tool reads these lines back).
Json cellJson(const bench::Cell& c) {
    bench::BenchReport one;
    one.cells.push_back(c);
    Json j = bench::reportToJson(one)["cells"].asArray().front();
    j["millis"] = std::round(c.millis);
    return j;
}

std::vector<std::uint64_t> parseSeedList(const QString& s) {
    std::vector<std::uint64_t> v;
    for (const auto& part : s.split(',', Qt::SkipEmptyParts)) v.push_back(part.trimmed().toULongLong());
    return v;
}

int cmdBench(const Args& a) {
    const QString outDir = a.get("out");
    const std::string provider = a.get("provider", "local").toStdString();
    const std::string model = a.get("model", provider == "local" ? kQwenModel : "claude-opus-5-5").toStdString();
    if (outDir.isEmpty()) return 2;
    // chore C33: strict new options (absent: the run is unchanged)
    const auto dryRun = strictYesNo(a, "dry-run", false);
    const bool mock = a.get("mock") == "yes";
    if (!dryRun) return 2;
    const QString keepCopy = a.get("keep-copy");
    if (a.v.count("keep-copy") && keepCopy.isEmpty()) {
        std::fprintf(stderr, "usage: --keep-copy DIR\n");
        return 2;
    }
    QString effort = provider == "claude" ? "low" : "";
    if (a.v.count("effort")) {
        if (provider != "claude") {
            std::fprintf(stderr, "usage: --effort is a Claude setting; provider %s takes none\n", provider.c_str());
            return 2;
        }
        auto e = qt::validateEffort(a.get("effort"));
        if (!e.ok()) {
            std::fprintf(stderr, "usage: --effort low|medium|high|xhigh|max (got '%s')\n", a.get("effort").toStdString().c_str());
            return 2;
        }
        effort = e.value();
    }
    QDir().mkpath(outDir);
    std::vector<std::string> arms;
    for (const auto& s : a.get("arms").split(',', Qt::SkipEmptyParts)) {
        const auto* ra = bench::findRealArm(s.toStdString());
        if (!ra || ra->provider != provider) {
            std::fprintf(stderr, "arm %s is not a real arm of provider %s\n", s.toStdString().c_str(), provider.c_str());
            return 2;
        }
        arms.push_back(ra->id);
    }
    if (arms.empty()) return 2;
    QFile pf(QDir(a.get("repo", ".")).filePath("docs/lab/engineering/protocol/prompts/tuning.json"));
    if (!pf.open(QIODevice::ReadOnly)) return 4;
    auto set = bench::loadPromptSet(pf.readAll().toStdString(), "", bench::PromptMode::Development);
    if (!set.ok()) {
        std::fprintf(stderr, "prompts: %s\n", set.error().code.c_str());
        return 4;
    }
    bench::BenchConfig cfg;
    cfg.critiqueBudget = a.num("critique-budget", 24);
    const auto seeds = parseSeedList(a.get("seeds", "2026,7,99"));
    const int maxPrompts = a.num("prompts", 0);
    bench::RealArmBudget budget;
    budget.maxTokens = a.num("max-tokens", 8192);
    budget.maxRepairs = a.num("repairs", 2);
    budget.maxToolIterations = a.num("tool-iterations", 6);
    if (auto st = bench::validateRealBudget(budget); !st) return 2;
    const bool a4 = a.get("a4", "yes") == "yes" && provider == "claude";
    const std::size_t n = maxPrompts > 0 ? std::min<std::size_t>(static_cast<std::size_t>(maxPrompts), set.value().prompts.size()) : set.value().prompts.size();

    if (*dryRun) {
        // chore C33: per-cell and per-run worst case from the price table and the caps; no chain, no key, nothing sent.
        Json reasons = Json::array();
        const auto price = provider == "claude" ? claudePrice(model) : std::optional<Price>(Price{});
        if (!price) reasons.push(Json("no confirmed official price for " + model + ": the price table refuses an unknown model id"));
        Json cells = Json::array();
        double runWorst = 0;
        for (std::size_t i = 0; i < n; ++i) {
            const auto& prompt = set.value().prompts[i];
            for (auto seed : seeds)
                for (const auto& arm : arms) {
                    const auto* ra = bench::findRealArm(arm);
                    ai::StructuredRequest req;
                    req.system = bench::realArmSystemPrompt();
                    req.turns = {{"user", bench::realArmUserText(prompt), {}, {}}};
                    req.maxTokens = budget.maxTokens;
                    if (ra->mode == bench::RealArmMode::ToolLoop)
                        for (const auto& t : bench::realArmTools(seed)) req.tools.push_back(t.definition);
                    const int requests = (1 + budget.maxRepairs) * (ra->mode == bench::RealArmMode::ToolLoop ? budget.maxToolIterations : 1);
                    const std::int64_t first = ai::estimateInputTokensUpperBound(req) + 400;
                    const double worst = price ? dryCellUsd(first, requests, budget.maxTokens, *price) : 0.0;
                    runWorst += worst;
                    Json c = Json::object();
                    c["cell"] = arm + "|" + prompt.id + "|" + std::to_string(seed);
                    c["arm"] = arm;
                    c["prompt"] = prompt.id;
                    c["seed"] = static_cast<std::int64_t>(seed);
                    c["requests"] = requests;
                    c["first_input_tokens"] = first;
                    c["worst_usd"] = worst;
                    cells.push(c);
                }
        }
        Json j = Json::object();
        j["command"] = "bench";
        j["provider"] = provider;
        j["model"] = model;
        j["effort"] = effort.toStdString();
        j["max_tokens"] = budget.maxTokens;
        j["repairs"] = budget.maxRepairs;
        j["tool_iterations"] = budget.maxToolIterations;
        j["price_source"] = provider == "claude" ? std::string(kPriceSource) : std::string("local model, no price");
        return finishDryRun(outDir, j, cells, runWorst, reasons, provider, mock);
    }
    QDir().mkpath(QDir(outDir).filePath("mgl"));
    if (mock) budget.allowMock = true;  // chore C33: scripted mock cells are marked mock and never a result

    ChainBuilder cb;
    cb.provider = provider;
    cb.model = model;
    cb.maxTokens = budget.maxTokens;
    cb.effort = effort;
    cb.timeoutSeconds = a.num("timeout", provider == "local" ? 900 : 300);
    cb.wire = makeWire(a, provider, model, outDir);
    auto mockState = std::make_shared<MockAdapterState>();
    mockState->script = "plan_always";
    if (mock)
        cb.factory.setAdapterBuilder([mockState](const qt::AdapterSpec& s) -> std::unique_ptr<ai::ModelProvider> {
            return std::make_unique<MockAdapter>(s.kind, mockState);
        });
    if (!cb.init(a.get("key-file"))) {
        std::fprintf(stderr, "blocked: %s\n", cb.error.c_str());
        return 3;
    }
    const double remaining = cb.wire->cap - (provider == "claude" ? spendTotal(cb.wire->spendFile) : 0.0);
    auto chainR = cb.build(remaining);
    if (!chainR.ok()) {
        std::fprintf(stderr, "chain: %s\n", chainR.error().code.c_str());
        return 3;
    }
    std::unique_ptr<qt::ProviderChain> chain = std::move(chainR).take();
    const auto checkpoint = makeCheckpoint(a);
    std::string currentKey;
    std::unique_ptr<ReplayProvider> replay;
    if (checkpoint) replay = std::make_unique<ReplayProvider>(*chain, checkpoint, cb.wire, [&currentKey](const ai::StructuredRequest&) { return currentKey; });
    ai::ModelProvider& inner = replay ? static_cast<ai::ModelProvider&>(*replay) : static_cast<ai::ModelProvider&>(*chain);
    ModelFillProvider filled(inner, model);
    ai::ModelProvider& p = g_share.ring ? static_cast<ai::ModelProvider&>(filled) : inner;  // legacy route unchanged
    const auto price = claudePrice(model);

    // finished cells (durable): a restarted run skips them
    const QString cellsPath = QDir(outDir).filePath("cells.jsonl");
    std::set<std::string> done;
    {
        QFile f(cellsPath);
        if (f.open(QIODevice::ReadOnly | QIODevice::Text))
            while (!f.atEnd()) {
                const QByteArray line = f.readLine().trimmed();
                auto j = Json::parse(line.toStdString());
                if (j.ok() && j.value().isObject())
                    done.insert(j.value()["arm"].asString() + "|" + j.value()["prompt"].asString() + "|" + std::to_string(j.value()["seed"].asInt()));
            }
    }
    int ran = 0, skipped = 0;
    std::vector<CopyRow> copyRows;
    std::string stopReason;
    const auto before = qt::transportCounters();
    const auto t0 = std::chrono::steady_clock::now();
    for (std::size_t i = 0; i < n && stopReason.empty(); ++i) {
        const auto& prompt = set.value().prompts[i];
        for (auto seed : seeds) {
            if (!stopReason.empty()) break;
            for (const auto& arm : arms) {
                const std::string key = arm + "|" + prompt.id + "|" + std::to_string(seed);
                if (done.count(key)) {
                    ++skipped;
                    continue;
                }
                currentKey = key;
                bench::Cell cell;
                std::string mgl;
                // MG-1354: the saved answers the checkpoint serves while this cell runs (0 without a checkpoint)
                auto replayedNow = [&checkpoint] {
                    if (!checkpoint) return 0;
                    std::lock_guard<std::mutex> lock(checkpoint->m);
                    return checkpoint->replayed;
                };
                const int replayedBefore = replayedNow();
                auto comp = bench::generateRealArm(arm, prompt, seed, cfg, budget, p, &cell, &mgl);
                // refused before sending (cap, halted run, uncertain earlier request): not a result, stop here
                // (also a refusal by the chain's own budget layer, e.g. budget.cost: nothing of the cell was answered)
                const bool refusedBeforeAnything = cell.requests == 0 && !cell.error.empty() && cell.error.rfind("bench.", 0) != 0;
                if ((cell.error.rfind("real.", 0) == 0 || refusedBeforeAnything) && cell.error != "real.uncertain") {
                    stopReason = cell.error;
                    break;
                }
                if (price)
                    cell.usd = (static_cast<double>(cell.inputTokens) * price->in + static_cast<double>(cell.outputTokens) * price->out +
                                static_cast<double>(cell.cacheWriteTokens) * price->cacheWrite + static_cast<double>(cell.cacheReadTokens) * price->cacheRead) /
                               1e6;
                if (!mgl.empty()) writeFile(QDir(outDir).filePath("mgl/" + QString::fromStdString(arm + "_" + prompt.id + "_" + std::to_string(seed)) + ".mgl"), mgl);
                if (comp.ok()) {
                    SongKeeper::Kept kept;
                    if (g_songs.keep(arm, prompt.id, seed, cell.model.empty() ? model : cell.model, comp.value(), mgl, &kept) && !keepCopy.isEmpty()) {
                        const auto pos = std::find(seeds.begin(), seeds.end(), seed) - seeds.begin();
                        copyRows.push_back(CopyRow{kept, std::to_string(pos + 1), usd6(cell.usd)});
                    }
                }
                Json row = cellJson(cell);
                row["replayed_requests"] = static_cast<std::int64_t>(replayedNow() - replayedBefore);
                if (g_share.mock) row["mock"] = true;  // MG-4538: a real run never counts it as done
                recordLine(cellsPath, row);
                done.insert(key);
                ++ran;
                if (a4 && arm == "claude-direct-mgl" && comp.ok()) {
                    bench::Cell c4;
                    bench::refineToA4(comp.value(), prompt, seed, cfg, cell, &c4);
                    Json row4 = cellJson(c4);
                    row4["replayed_requests"] = std::int64_t{0};  // MG-1354: A4 sends no request
                    if (g_share.mock) row4["mock"] = true;
                    recordLine(cellsPath, row4);
                }
                std::printf("%s %s %s requests %d tokens %lld/%lld %s\n", key.c_str(), cell.status.c_str(), cell.error.c_str(), cell.requests,
                            static_cast<long long>(cell.inputTokens), static_cast<long long>(cell.outputTokens), cell.model.c_str());
                std::fflush(stdout);
                if (cb.wire->halted) {
                    stopReason = cb.wire->haltReason;
                    break;
                }
            }
        }
    }
    const auto wall = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
    const auto after = qt::transportCounters();
    Json out = Json::object();
    out["command"] = "bench";
    out["approval"] = approvalText();
    out["provider"] = provider;
    out["model"] = model;
    Json al = Json::array();
    for (const auto& x : arms) al.push(Json(x));
    out["arms"] = al;
    out["a4_from_claude_direct_mgl"] = a4;
    out["prompts"] = static_cast<std::int64_t>(n);
    Json sl = Json::array();
    for (auto s : seeds) sl.push(static_cast<std::int64_t>(s));
    out["seeds"] = sl;
    Json bj = Json::object();
    bj["max_tokens"] = budget.maxTokens;
    bj["repairs"] = budget.maxRepairs;
    bj["tool_iterations"] = budget.maxToolIterations;
    bj["critique_budget_a4"] = cfg.critiqueBudget;
    bj["effort"] = cb.effort.toStdString();
    bj["system_prompt_sha256"] = sha256Hex(bench::realArmSystemPrompt());
    bj["system_prompt_chars"] = static_cast<std::int64_t>(bench::realArmSystemPrompt().size());
    out["budget"] = bj;
    out["cells_run_this_process"] = ran;
    out["cells_already_done"] = skipped;
    out["stopped"] = stopReason;
    out["wall_ms_this_process"] = static_cast<std::int64_t>(wall);
    out["price_source"] = provider == "claude" ? std::string(kPriceSource) : std::string("local model, no price");
    out["transport_attempts_delta"] = static_cast<std::int64_t>(after.attempts - before.attempts);
    out["wire"] = wireSummary(*cb.wire);
    out["wire_log_totals"] = wireLogTotals(cb.wire->wireLog);
    out["checkpoint"] = checkpointSummary(checkpoint);
    if (mock) {
        out["mock"] = true;
        out["note"] = kMockNote;
        out["mock_adapter_calls"] = mockState->calls.load();
    }
    out["reply_diagnosis"] = replyDiagnosis(cb.wire->wireLog, out);  // MG-4907
    writeFile(QDir(outDir).filePath("result.json"), out.dump());
    std::printf("done: ran %d, skipped %d, stopped '%s'\n", ran, skipped, stopReason.c_str());
    int code = stopReason.empty() ? 0 : 3;
    if (!keepCopy.isEmpty()) {
        // the run's record in out/, read back after the run: cost per cell (cells.jsonl) and candidate number (seeds)
        std::map<std::string, std::string> usdOf;
        QFile cf(cellsPath);
        if (cf.open(QIODevice::ReadOnly | QIODevice::Text))
            while (!cf.atEnd()) {
                auto j = Json::parse(cf.readLine().trimmed().toStdString());
                if (j.ok() && j.value().isObject())
                    usdOf[j.value()["arm"].asString() + "|" + j.value()["prompt"].asString() + "|" + std::to_string(j.value()["seed"].asInt())] =
                        usd6(j.value()["usd"].asDouble());
            }
        const Json rec = readJsonAt(QDir(outDir).filePath("result.json"));
        std::map<std::string, std::pair<std::string, std::string>> expected;
        for (const auto& r : copyRows) {
            std::string d;
            const auto& recSeeds = rec["seeds"].asArray();
            for (std::size_t i = 0; i < recSeeds.size(); ++i)
                if (static_cast<std::uint64_t>(recSeeds[i].asInt()) == r.kept.seed) d = std::to_string(i + 1);
            const auto u = usdOf.find(r.kept.arm + "|" + r.kept.unit + "|" + std::to_string(r.kept.seed));
            expected[r.kept.rel.toStdString()] = {u == usdOf.end() ? std::string("missing") : u->second, d};
        }
        const int kc = finishKeepCopy(keepCopy, outDir, copyRows, expected);
        if (code == 0) code = kc;
    }
    return code;
}

// ---------------- MG-607 real provider connect check ----------------
// Scripted model list (mock connect): a newer Sonnet first, then two Opus entries; the newest Opus is mock-8.
qt::GuardedHttpResult mockModelsReply(const qt::GuardedHttpRequest&, const std::atomic<bool>&) {
    auto entry = [](const char* id, const char* name, const char* created, const char* line) {
        return std::string("{\"id\":\"") + id + "\",\"display_name\":\"" + name + "\",\"created_at\":\"" + created + "\",\"line\":\"" + line +
               "\",\"lifecycle\":\"active\",\"max_input_tokens\":200000,\"max_tokens\":64000,\"type\":\"model\"}";
    };
    qt::GuardedHttpResult r;
    r.decision.allowed = true;
    r.decision.code = "net.ok_allowlisted";
    r.status = 200;
    r.body = QByteArray::fromStdString("{\"data\":[" + entry("claude-sonnet-mock-9", "Claude Sonnet Mock 9", "2026-11-25T00:00:00Z", "sonnet") + "," +
                                       entry("claude-opus-mock-8", "Claude Opus Mock 8", "2026-11-20T00:00:00Z", "opus") + "," +
                                       entry("claude-opus-mock-7", "Claude Opus Mock 7", "2026-06-01T00:00:00Z", "opus") +
                                       "],\"has_more\":false,\"first_id\":\"claude-sonnet-mock-9\",\"last_id\":\"claude-opus-mock-7\"}");
    return r;
}


Json listedModelJson(const ai::ListedClaudeModel& m) {
    Json j = Json::object();
    j["id"] = m.id;
    j["display_name"] = m.displayName;
    j["line"] = m.line;
    j["created_at"] = m.createdAt;
    j["lifecycle"] = m.lifecycle;
    j["max_input_tokens"] = m.maxInputTokens;
    j["max_tokens"] = m.maxTokens;
    return j;
}

// The port of a loopback URL such as http://127.0.0.1:1234 (default 1234).
int localPortOf(const QString& url) {
    const QUrl u(url);
    return u.port(qt::kLmStudioDefaultPort);
}

// A practice run reads ring keys only from a planted test vault.
bool testVaultPrefix(const QString& p) { return p.startsWith("MidiGenesis/test/") && p.endsWith('/') && p.size() > 17; }

int cmdConnect(const Args& a) {
    const QString outDir = a.get("out");
    if (outDir.isEmpty()) return 2;
    QDir().mkpath(outDir);
    const bool mock = a.get("mock") == "yes";
    const bool doClaude = a.get("claude", "yes") != "no";
    const bool doLocal = a.get("local", "yes") != "no";
    if (g_share.ring && a.v.count("key-file")) {  // MG-3452: one key source only; the ring never reads a key file
        std::fprintf(stderr, "usage: connect takes its key from the key ring with --share; drop --key-file\n");
        return 2;
    }
    const QString testVault = a.get("vault-prefix");  // MG-4882: with it a mock run reads its key as a real run does
    if (!testVault.isEmpty() && !(g_share.ring && g_share.mock && testVaultPrefix(testVault))) {
        std::fprintf(stderr, "usage: --vault-prefix MidiGenesis/test/<name>/ is for connect with --share and --mock yes only\n");
        return 2;
    }
    const auto before = qt::transportCounters();
    Json out = Json::object();
    out["command"] = "connect";
    out["approval"] = approvalText();
    out["mock"] = mock;
    out["note"] = mock ? kMockNote : kRealNote;
    bool failed = false;

    if (doClaude) {
        Json c = Json::object();
        c["requests"] = 0;
        std::string key;
        if (g_share.ring) {
            // MG-3452: the key ring route of bench and aisong (chore C15). The key file is never read; only the label,
            // length and masked tail are recorded. Listing models books nothing to the ring or the share.
            std::string error;
            if (!ensureRing(error)) {
                c["error_code"] = "keyring.unavailable";
                c["error_message"] = error;
                failed = true;
            } else {
                std::function<std::optional<QString>()> credential;
                if (g_share.mock && testVault.isEmpty()) {
                    g_ring->setCredentialCheck([](const std::string&) { return true; });
                    const std::string label = g_ring->activeLabel();
                    if (!label.empty()) key = "sk-ant-mock-c15-" + label + std::string(24, '0');  // MOCK key, never real
                } else {
                    auto vault = std::make_shared<qt::CredentialKeyVault>(
                        credentialStore(g_share.mock), testVault.isEmpty() ? QString::fromLatin1(qt::kKeyRingCredentialPrefix) : testVault);
                    g_ring->setKeyStore(vault);
                    credential = qt::makeKeyRingCredentialSource(vault, g_ring);
                    const ai::KeyRingLedger ringNow = g_ring->snapshot();
                    const ai::RingKey* active = ringNow.find(ringNow.active);
                    if (const auto own = active ? ai::ownKeyStored(*active, *vault) : okStatus(); !own.ok()) {  // MG-4882
                        c["error_code"] = own.error().code;
                        c["error_message"] = own.error().message;
                    } else if (auto k = credential()) {
                        key = k->toStdString();
                        k->fill(QChar(u'x'));
                    }
                }
                if (key.empty()) {
                    if (!c.contains("error_code")) c["error_code"] = "keyring.no_usable_key";
                    failed = true;
                } else {
                    ai::registerSessionSecret(key);
                    Json k = Json::object();
                    k["masked"] = ai::maskApiKey(key);
                    k["length"] = static_cast<std::int64_t>(key.size());
                    k["label"] = g_ring->activeLabel();
                    k["source"] = "key ring";
                    out["key"] = k;
                }
            }
        } else if (auto kf = readKeyFile(a.get("key-file")); !kf || kf.value().accounts.empty()) {
            c["error_code"] = kf ? std::string("keyfile.no_account") : kf.error().code;
            failed = true;
        } else {
            const auto& acct = kf.value().accounts.front();  // the first account only
            ai::registerSessionSecret(acct.key);
            ai::registerSessionSecret(acct.email);
            key = acct.key;
            Json k = Json::object();
            k["masked"] = acct.masked();
            k["length"] = static_cast<std::int64_t>(acct.key.size());
            k["source"] = "first account of --key-file";
            out["key"] = k;
        }
        if (!key.empty()) {
            QTemporaryDir tmp;
            const QString target = QStringLiteral("MidiGenesis/test/mg-607-connect-%1-%2")
                                       .arg(QCoreApplication::applicationPid())
                                       .arg(QDateTime::currentMSecsSinceEpoch());
            const auto store = credentialStore(mock);
            auto consent = std::make_shared<qt::ConsentStore>(tmp.filePath("consent.ini"));  // never the studio's
            qt::StudioConnectCommitPort commit(store, consent, tmp.filePath("settings.ini"), target);
            qt::ClaudeModelsHttpConfig mc;
            if (mock) {
                mc.transport = mockModelsReply;
                mc.transportIsMock = true;
            }
            qt::HttpClaudeModelsPort models(mc);
            ai::ClaudeConnector connector(models, commit);
            // --pin-model <id> (fix 2026-12-03): connect to exactly this listed model instead of the newest Opus.
            const std::string pin = a.get("pin-model").trimmed().toStdString();
            connector.setPinnedModel(pin);
            c["pinned_model"] = pin;  // empty = the newest-Opus default
            std::atomic<bool> cancel{false};
            const auto t0 = std::chrono::steady_clock::now();
            commit.noteYes();  // MG-5303, as the window does
            const auto v = connector.validate(key, true, cancel);
            ai::ConnectResult res;
            if (v.ok) res = connector.commit(key, v);
            c["wall_ms"] = static_cast<std::int64_t>(
                std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count());
            c["requests"] = v.requests;
            c["pages"] = v.pages;
            c["models_listed"] = static_cast<std::int64_t>(v.models.size());
            c["mock_transport"] = v.mockTransport;
            c["connected"] = res.connected;
            c["model_id_used"] = res.connected ? res.model.id : std::string();  // the id written to the profile
            if (!v.ok) {
                c["error_code"] = v.error.code;
                c["error_kind"] = ai::connectErrorName(v.error.kind);
                c["error_message"] = ai::redactKey(v.error.message, key);
                c["http_status"] = v.error.httpStatus;
            } else if (!res.connected) {
                c["error_code"] = res.error.code;
                c["error_kind"] = ai::connectErrorName(res.error.kind);
                c["error_message"] = ai::redactKey(res.error.message, key);
            }
            if (v.selection.found) {
                Json s = listedModelJson(v.selection.model);
                s["is_opus"] = v.selection.isOpus;
                s["pinned"] = v.selection.pinned;
                s["reason"] = v.selection.reason;
                c["selected"] = s;
                auto d = ai::deriveParameters(ai::metadataFromListedModel(v.selection.model));
                if (d.ok()) c["derived"] = ai::derivedToJson(d.value());
                else c["derived_error"] = d.error().code;
                c["price_confirmed"] = claudePrice(v.selection.model.id).has_value();
            }
            Json notes = Json::array();
            for (const auto& n : res.notices) notes.push(Json(n));
            c["notices"] = notes;
            c["status_text"] = ai::redactKey(res.statusText, key);
            c["consent_recorded"] = res.connected;  // recordConsent is the commit's second step (temporary consent store)
            // Credential: the commit stored the key under the test-scoped target; remove it and verify with a fresh read.
            Json cr = Json::object();
            cr["target_scope"] = "test";
            cr["target"] = target.toStdString();
            const bool stored = store->read(target).has_value();
            cr["stored"] = stored;
            auto removed = store->remove(target);
            cr["deleted"] = removed.ok() && (removed.value() || !stored);
            const bool absent = !credentialStore(mock)->read(target).has_value();
            cr["verified_absent"] = absent;
            c["credential"] = cr;
            if (!res.connected || !absent) failed = true;
        }
        ai::wipeString(key);
        out["claude"] = c;
    }

    if (doLocal) {
        Json l = Json::object();
        const QString url = a.get("local-url", "http://127.0.0.1:1234");
        const int port = localPortOf(url);
        l["url"] = QStringLiteral("http://127.0.0.1:%1").arg(port).toStdString();
        qt::LocalDetectOptions o;
        o.trigger = qt::ProbeTrigger::AiSettingsOpened;  // the person opened the AI settings (no start-screen gate)
        o.ports = {port};                                // only this loopback port (never another host or port)
        o.configuredEndpoint = qt::detectBaseUrl(port);
        std::atomic<bool> cancel{false};
        const auto r = qt::detectLocalModels(o, cancel);
        l["state"] = qt::detectStateName(r.state).toStdString();
        l["state_text"] = qt::detectStateText(r.state).toStdString();
        l["requests"] = r.requests;
        l["elapsed_ms"] = static_cast<std::int64_t>(r.elapsedMs);
        Json probed = Json::array();
        for (const auto& p : r.probed) probed.push(Json(p.toStdString()));
        l["probed"] = probed;
        Json notOffered = Json::array();
        for (const auto& m : r.models) {
            if (r.offer && m.id == r.offer->model.id) continue;
            Json x = Json::object();
            x["id"] = m.id.toStdString();
            x["type"] = m.type.toStdString();
            x["chat"] = m.chat;
            x["note"] = m.note.toStdString();
            notOffered.push(x);
        }
        l["not_offered"] = notOffered;
        if (r.offer) {
            const auto& m = r.offer->model;
            Json x = Json::object();
            x["id"] = m.id.toStdString();
            x["display_name"] = m.displayName.toStdString();
            x["type"] = m.type.toStdString();
            x["loaded_context"] = m.loadedContextTokens;
            x["max_context"] = m.maxContextTokens;
            if (m.toolUse) x["tool_use"] = *m.toolUse;
            if (m.reasoning) x["reasoning"] = *m.reasoning;
            x["source"] = qt::listSourceName(m.source).toStdString();
            x["label"] = r.offer->label.toStdString();
            l["offer"] = x;
            const auto& p = r.offer->params;
            Json d = Json::object();
            d["context"] = p.contextTokens;
            d["max_output"] = p.maxOutputTokens;
            d["timeout"] = p.timeoutSeconds;
            d["tools"] = p.supportsTools;
            d["structured_output"] = p.supportsStructuredOutput;
            d["origin"] = p.origin.toStdString();
            l["derived_local"] = d;
            auto dp = ai::deriveParameters(ai::metadataFromLocalModel(m.id.toStdString(), m.loadedContextTokens, m.toolUse, std::nullopt, m.reasoning));
            if (dp.ok()) l["derived"] = ai::derivedToJson(dp.value());
        } else {
            failed = true;
        }
        if (!r.detail.isEmpty()) l["detail"] = r.detail.toStdString();
        out["local"] = l;
    }
    const auto after = qt::transportCounters();
    out["transport_attempts_delta"] = static_cast<std::int64_t>(after.attempts - before.attempts);
    out["utc"] = nowUtc();
    const std::string text = out.dump();
    writeFile(QDir(outDir).filePath("result.json"), text);
    std::printf("%s\n", text.c_str());
    return failed ? 3 : 0;
}

// The checkpoint key of an aisong request: "single" (plan and single role requests) or "tools" (tool loop turns); the
// n-th request of a kind is keyed n (the run is deterministic for the same answers).
std::string aisongKeyOf(const ai::StructuredRequest& req) { return req.tools.empty() ? "single" : "tools"; }

// MG-1128: shapes the requests of one stage of aisong: an empty role label becomes `role` (`plan` for the plan stage),
// and a positive `capTokens` caps every request's output limit and the reported capability (the role limit, so a
// raised plan limit never raises role requests). A label only: never sent or hashed.
class StageShaper : public ai::ModelProvider {
public:
    StageShaper(ai::ModelProvider& inner, std::string role, int capTokens) : inner_(inner), role_(std::move(role)), cap_(capTokens) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ai::ProviderCapabilities capabilities() const override {
        auto c = inner_.capabilities();
        if (cap_ > 0) c.maxOutputTokens = c.maxOutputTokens > 0 ? std::min(c.maxOutputTokens, cap_) : cap_;
        return c;
    }
    void cancel() override { inner_.cancel(); }
    void resetCancel() override { inner_.resetCancel(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        ai::StructuredRequest r = req;
        if (r.role.empty()) r.role = role_;
        if (cap_ > 0 && r.maxTokens > cap_) r.maxTokens = cap_;
        return inner_.send(r);
    }

private:
    ai::ModelProvider& inner_;
    std::string role_;
    int cap_;
};

// MG-1128: the known output limit of the aisong model (the provider settings' 64000 for Claude, the local request
// limit for the local model) and the plan limit default (16000 for Claude; the local plan keeps the role limit, so a
// local plan is never lowered from its earlier default).
constexpr int kAisongClaudeOutputLimit = 64000;
constexpr int kAisongClaudePlanDefault = 16000;

Json compositionCounts(const Composition& c) {
    Json j = Json::object();
    j["bars"] = c.totalBars();
    j["tracks"] = static_cast<std::int64_t>(c.tracks.size());
    std::int64_t notes = 0;
    for (const auto& t : c.tracks) notes += static_cast<std::int64_t>(t.notes.size());
    j["notes"] = notes;
    j["sections"] = static_cast<std::int64_t>(c.sections.size());
    j["chords"] = static_cast<std::int64_t>(c.chords.size());
    return j;
}

Json metricsSummary(const Composition& c) {
    std::int64_t known = 0, unknown = 0;
    std::map<std::string, std::int64_t> families;
    Json values = Json::object();
    for (const auto& v : analysis::computeSymbolicMetrics(c)) {
        if (v.unknown || !std::isfinite(v.value)) {
            ++unknown;
            continue;
        }
        ++known;
        if (const auto* s = analysis::findMetricSpec(v.id)) ++families[s->family];
        values[v.id] = v.value;
    }
    Json j = Json::object();
    j["known"] = known;
    j["unknown"] = unknown;
    Json f = Json::object();
    for (const auto& [k, n] : families) f[k] = n;
    j["families"] = f;
    j["values"] = values;
    j["aesthetic_judgement"] = false;
    return j;
}

// chore C33: --seed N (the coordinator seed; decimal digits, 0..2^53-1; default 1), --brief-id ID (letters, digits, '_' and
// '-', at most 64; without --brief it names a prompt of the bench tuning set, whose text becomes the brief; the kept song
// is named <ID>_s<seed>), --hints yes|no (default no; yes needs a tuning-set brief and fills the brief's genre and tempo
// from the prompt's bench hints, the genre only when it is a known genre profile, as the brief requires).
struct AiSongOptions {
    std::uint64_t seed = 1;
    std::string briefId;
    std::optional<bench::Prompt> prompt;  // from the tuning set
    bool hints = false;
    QString keepCopy;
    bool dryRun = false;
};
int aisongOptions(const Args& a, AiSongOptions& o) {
    if (a.v.count("seed")) {
        const QString v = a.get("seed");
        bool ok = !v.isEmpty() && v.size() <= 16;
        for (const QChar c : v) ok = ok && c >= '0' && c <= '9';
        const qulonglong n = ok ? v.toULongLong(&ok) : 0;
        if (!ok || n > (1ull << 53) - 1) {
            std::fprintf(stderr, "usage: --seed N (decimal, 0..9007199254740991; got '%s')\n", v.toStdString().c_str());
            return 2;
        }
        o.seed = n;
    }
    if (a.v.count("brief-id")) {
        const QString v = a.get("brief-id");
        bool ok = !v.isEmpty() && v.size() <= 64 && v.at(0).isLetterOrNumber();
        for (const QChar c : v) ok = ok && c.unicode() < 128 && (c.isLetterOrNumber() || c == '_' || c == '-');
        if (!ok) {
            std::fprintf(stderr, "usage: --brief-id ID (letters, digits, '_' and '-', at most 64; got '%s')\n", v.toStdString().c_str());
            return 2;
        }
        o.briefId = v.toStdString();
        if (!a.v.count("brief")) {
            QFile pf(QDir(a.get("repo", ".")).filePath("docs/lab/engineering/protocol/prompts/tuning.json"));
            if (!pf.open(QIODevice::ReadOnly)) return 4;
            auto set = bench::loadPromptSet(pf.readAll().toStdString(), "", bench::PromptMode::Development);
            if (!set.ok()) {
                std::fprintf(stderr, "prompts: %s\n", set.error().code.c_str());
                return 4;
            }
            for (const auto& p : set.value().prompts)
                if (p.id == o.briefId) o.prompt = p;
            if (!o.prompt) {
                std::fprintf(stderr, "usage: --brief-id %s is not a prompt of the tuning set (give --brief TEXT to label your own brief)\n", o.briefId.c_str());
                return 2;
            }
        }
    }
    const auto hints = strictYesNo(a, "hints", false);
    const auto dry = strictYesNo(a, "dry-run", false);
    if (!hints || !dry) return 2;
    o.hints = *hints;
    o.dryRun = *dry;
    if (o.hints && !o.prompt) {
        std::fprintf(stderr, "usage: --hints yes takes the bench hints of a tuning-set prompt: give --brief-id ID without --brief\n");
        return 2;
    }
    o.keepCopy = a.get("keep-copy");
    if (a.v.count("keep-copy") && o.keepCopy.isEmpty()) {
        std::fprintf(stderr, "usage: --keep-copy DIR\n");
        return 2;
    }
    return 0;
}

int cmdAiSong(const Args& a) {
    const QString outDir = a.get("out"), workDir = a.get("work");
    const std::string provider = a.get("provider", "local").toStdString();
    AiSongOptions opt;
    if (const int code = aisongOptions(a, opt); code != 0) return code;
    if (outDir.isEmpty() || (workDir.isEmpty() && !opt.dryRun) || (provider != "claude" && provider != "local")) return 2;
    const std::string model = a.get("model", provider == "local" ? kQwenModel : "claude-opus-5-5").toStdString();
    const bool mock = a.get("mock") == "yes";
    // 1a. The brief (saved before any request below; the dry run only prices it).
    composer::SongBrief brief;
    brief.prompt = opt.prompt && !a.v.count("brief") ? opt.prompt->text
                                                     : a.get("brief", "A short, bright pop song with a warm bass line, a simple drum groove and a singable melody.").toStdString();
    brief.durationSeconds = a.dbl("duration", 60.0);
    if (opt.hints) {
        if (opt.prompt->genreHint)  // only a known genre profile (the brief's own rule, composer.brief.genre otherwise)
            for (const auto& g : gen::genrePresets())
                if (QString::fromStdString(g.id).compare(QString::fromStdString(*opt.prompt->genreHint), Qt::CaseInsensitive) == 0) brief.genre = g.id;
        if (opt.prompt->tempoHint) brief.tempo = *opt.prompt->tempoHint;
    }
    const int maxTokensOpt = a.num("max-tokens", provider == "local" ? ai::kLocalMaxRequestOutputTokens : 8192);
    // MG-1128: the plan stage's own output limit (every plan request: first, continuation, repair); the role requests
    // keep --max-tokens. A value outside 1..the model's known limit is refused before anything is sent.
    const int modelOutputLimit = provider == "local" ? ai::kLocalMaxRequestOutputTokens : kAisongClaudeOutputLimit;
    const int planMax = a.num("plan-max-tokens", provider == "local" ? maxTokensOpt : kAisongClaudePlanDefault);
    if (planMax < 1 || planMax > modelOutputLimit) {
        std::fprintf(stderr, "real.plan_limit: --plan-max-tokens %d is outside 1..%d, the known output limit of %s; nothing was sent\n", planMax,
                     modelOutputLimit, provider.c_str());
        return 2;
    }
    const std::string unstated = a.get("unstated-values", "program").toStdString();
    if (unstated != "program" && unstated != "plan") {
        std::fprintf(stderr, "real.unstated_values: --unstated-values must be program or plan; nothing was sent\n");
        return 2;
    }
    const bool planDecides = unstated == "plan";  // MG-1280 amendment 001
    const bool planContinuation = !g_cli;  // MG-1128: the CLI backend sends single-turn plan requests (no continuation)
    if (opt.dryRun) {
        // chore C33: the plan requests (MG-593 planner: the first request and at most one repair) and every coordinator
        // call of the session (--max-calls, at most 32) at their worst case; no workspace, no chain, nothing sent.
        QDir().mkpath(outDir);
        Json reasons = Json::array();
        const auto price = provider == "claude" ? claudePrice(model) : std::optional<Price>(Price{});
        if (!price) reasons.push(Json("no confirmed official price for " + model + ": the price table refuses an unknown model id"));
        const int calls = std::clamp(a.num("max-calls", 32), 0, 32);
        const auto planReq = orch::llmPlanRequest(composer::planDraftFromBrief(brief), model, planMax, {});
        const std::int64_t planFirst = ai::estimateInputTokensUpperBound(planReq) + 400;
        const int planRequests = 1 + orch::kMaxLlmPlanRepairTurns + (planContinuation ? orch::kMaxLlmPlanContinuationTurns : 0);  // MG-1128
        const double planWorst = price ? dryCellUsd(planFirst, planRequests, planMax, *price) : 0.0;
        const double roleWorst = price ? dryCellUsd(kDryRoleFixedTokens + 400, calls, maxTokensOpt, *price) : 0.0;
        const std::string unit = opt.briefId.empty() ? std::string("aisong") : opt.briefId;
        Json cells = Json::array();
        Json pc = Json::object();
        pc["cell"] = unit + "|s" + std::to_string(opt.seed) + "|plan";
        pc["requests"] = planRequests;
        pc["first_input_tokens"] = planFirst;
        pc["max_tokens"] = planMax;
        pc["worst_usd"] = planWorst;
        // MG-1378 (AC-2): whole-number bounds per request number beside the decimal worst case (additive; existing fields unchanged)
        const std::optional<Price> boundPrice = provider == "claude" ? price : std::optional<Price>();
        const std::string noPrice = provider == "claude" ? "no confirmed official price for " + model : std::string("local model, no price");
        pc["bounds"] = dryRequestBounds(planFirst, planRequests, planMax, boundPrice, noPrice);
        cells.push(pc);
        Json rc = Json::object();
        rc["cell"] = unit + "|s" + std::to_string(opt.seed) + "|roles";
        rc["requests"] = calls;
        rc["first_input_tokens"] = kDryRoleFixedTokens + 400;
        rc["max_tokens"] = maxTokensOpt;
        rc["worst_usd"] = roleWorst;
        rc["bounds"] = dryRequestBounds(kDryRoleFixedTokens + 400, calls, maxTokensOpt, boundPrice, noPrice);  // MG-1378 (AC-2)
        const int aiTimeout = a.num("timeout", provider == "local" ? 900 : 300);
        const int roleTurns = std::clamp(g_loopBudget.value_or(orch::RoleToolPolicy{}.turns()), 2, 8);
        if (g_cli) {  // MG-1216: the per-cell bounds of the CLI plan; role loops list each role's tools
            pc["processes"] = planRequests;
            pc["max_turns"] = 1;
            pc["output_cap_tokens"] = planMax;
            pc["timeout_seconds"] = aiTimeout;
            pc["time_cap_seconds"] = g_cli->timeCap.value_or(aiTimeout);  // MG-1217
            rc["processes"] = calls;
            rc["max_turns"] = roleTurns;
            rc["output_cap_tokens"] = maxTokensOpt;
            rc["timeout_seconds"] = aiTimeout;
            rc["time_cap_seconds"] = g_cli->timeCap.value_or(aiTimeout);
            Json roles = Json::array();
            for (const auto& set : orch::roleToolSets()) {
                std::vector<std::string> names;
                for (const auto& e : set.tools) names.push_back(mcp::providerToolName(e.tool));
                if (names.empty()) continue;
                Json r = Json::object();
                r["role"] = set.role;
                r["tools"] = cliToolNames(names);
                roles.push(r);
            }
            rc["role_tools"] = roles;
            cells.mutArray()[0] = pc;
        }
        cells.push(rc);
        Json j = Json::object();
        j["command"] = "aisong";
        j["provider"] = provider;
        j["model"] = model;
        j["seed"] = static_cast<std::int64_t>(opt.seed);
        j["brief_id"] = opt.briefId;
        j["hints"] = opt.hints;
        j["brief_hash"] = composer::briefHash(brief);
        j["price_source"] = provider == "claude" ? std::string(kPriceSource) : std::string("local model, no price");
        j["backend"] = g_backend;  // MG-1215
        if (g_cli) j["cli_plan"] = cliDryPlan(model, a.get("effort"), true, roleTurns);  // MG-1216
        announceBackend({});
        return finishDryRun(outDir, j, cells, planWorst + roleWorst, reasons, g_cli ? std::string("claude-cli") : provider, mock);
    }
    QDir().mkpath(outDir);
    QDir().mkpath(workDir);
    // A fresh workspace per process (a resumed run replays the saved answers from --checkpoint into it). MG-4538: runFolderGate has
    // refused a folder with another run's project; the mark says whose project this one is.
    if (!writeRunMark(workDir, kSongMark, a)) return 4;
    const QString dbPath = QDir(workDir).filePath("aisong.sqlite");
    for (const QString& f : {dbPath, dbPath + "-wal", dbPath + "-shm", dbPath + "-journal"})
        if (QFileInfo::exists(f)) QFile::remove(f);
    auto opened = ws::SqliteWorkspaceStore::open(dbPath.toStdString());
    if (!opened.ok()) return 4;
    auto store = std::move(opened).take();
    ws::IdGenerator ids;
    auto songR = ws::WorkspaceService::create(*store, "MG-607 AI song", ids);
    if (!songR.ok()) return 4;
    ws::WorkspaceService song = std::move(songR).take();

    Args wa = a;
    if (wa.get("target").isEmpty()) wa.v["target"] = QString::fromStdString("MG-607/aisong/" + provider + (mock ? "/mock" : ""));
    ChainBuilder cb;
    cb.provider = provider;
    cb.model = model;
    // As the studio derives it (MG-588): Claude a modest 8192; a local reasoning model with a large loaded context gets
    // up to 32768, since its hidden reasoning spends most of the output (the first Qwen run was cut off at 4096).
    // MG-1128: the chain admits the larger of the two limits (consent and adapter); role requests are capped at
    // --max-tokens by the coordinator's StageShaper, plan requests carry --plan-max-tokens.
    cb.maxTokens = std::max(maxTokensOpt, planMax);
    cb.effort = a.get("effort", provider == "claude" ? "medium" : "");
    cb.timeoutSeconds = a.num("timeout", provider == "local" ? 900 : 300);
    cb.localEndpoint = QStringLiteral("http://127.0.0.1:%1/v1").arg(localPortOf(a.get("local-url", "http://127.0.0.1:1234")));
    cb.wire = makeWire(wa, g_cli ? std::string("claude-cli") : provider, model, outDir);  // MG-1215: claude-cli books no spend
    cb.consentDenied = a.get("consent") == "denied";
    announceBackend(cb.wire->wireLog);
    auto mockState = std::make_shared<MockAdapterState>();
    mockState->script = a.get("mock-script", "ok").toStdString();
    if (mock && !g_cli)  // MG-1215: a CLI mock runs the fake claude instead
        cb.factory.setAdapterBuilder([mockState](const qt::AdapterSpec& s) -> std::unique_ptr<ai::ModelProvider> {
            return std::make_unique<MockAdapter>(s.kind, mockState);
        });
    Json out = Json::object();
    out["command"] = "aisong";
    out["approval"] = approvalText();
    out["mock"] = mock;
    out["note"] = mock ? kMockNote : kRealNote;
    out["provider"] = provider;
    out["model"] = model;
    out["max_tokens"] = maxTokensOpt;
    out["schema"] = "mg.real.aisong/1";  // MG-1128: additive fields only, no existing field changed
    out["plan_max_tokens"] = planMax;
    out["plan_continuations"] = 0;
    out["budget_tokens_refusals"] = 0;
    out["role_loops"] = Json::array();
    auto budgetTokensRefusals = std::make_shared<std::int64_t>(0);
    out["effort"] = cb.effort.toStdString();
    out["cap_usd"] = cb.wire->cap;
    out["price_source"] = provider == "claude" ? std::string(kPriceSource) : std::string("local model, no price");
    out["backend"] = g_backend;  // MG-1215
    out["attempt"] = g_attempt;  // MG-1218
    auto finish = [&](int code) {
        if (g_cli) out["cli"] = cliRunJson();
        out["budget_tokens_refusals"] = *budgetTokensRefusals;  // MG-1128
        out["wire"] = wireSummary(*cb.wire);
        out["wire_log_totals"] = wireLogTotals(cb.wire->wireLog);
        if (mock) out["mock_adapter_calls"] = mockState->calls.load();
        out["reply_diagnosis"] = replyDiagnosis(cb.wire->wireLog, out);  // MG-4907
        out["utc"] = nowUtc();
        const std::string text = out.dump();
        writeFile(QDir(outDir).filePath("result.json"), text);
        std::printf("%s\n", text.c_str());
        return code;
    };
    if (!cb.init(a.get("key-file"))) {
        out["error"] = "blocked: " + cb.error;
        return finish(3);
    }
    const double remaining = cb.wire->cap - (provider == "claude" ? spendTotal(cb.wire->spendFile) : 0.0);
    out["committed_before_usd"] = provider == "claude" ? spendTotal(cb.wire->spendFile) : 0.0;
    auto chainR = cb.build(remaining);
    if (!chainR.ok()) {
        out["error"] = "chain: " + chainR.error().code;
        return finish(3);
    }
    std::unique_ptr<qt::ProviderChain> chain = std::move(chainR).take();
    Json layers = Json::array();
    for (const auto& l : chain->layers()) layers.push(Json(l));
    out["chain_layers"] = layers;
    const auto checkpoint = makeCheckpoint(a);
    if (checkpoint && checkpoint->backend != g_backend) {  // MG-1218 (owner Q4)
        std::fprintf(stderr, "real.checkpoint_backend: the checkpoint belongs to the %s backend, this run is %s; a backend switch is a new "
                             "attempt in a new folder; nothing was started\n", checkpoint->backend.c_str(), g_backend.c_str());
        return 2;
    }
    g_cliCheckpoint = g_cli ? checkpoint : nullptr;
    std::unique_ptr<ReplayProvider> replay;
    if (checkpoint) replay = std::make_unique<ReplayProvider>(*chain, checkpoint, cb.wire, aisongKeyOf);
    ai::ModelProvider& p = replay ? static_cast<ai::ModelProvider&>(*replay) : static_cast<ai::ModelProvider&>(*chain);

    const auto before = qt::transportCounters();
    const auto t0 = std::chrono::steady_clock::now();
    auto wallNow = [&] {
        return static_cast<std::int64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count());
    };
    auto done = [&](int code) {
        out["wall_ms"] = wallNow();
        out["transport_attempts_delta"] = static_cast<std::int64_t>(qt::transportCounters().attempts - before.attempts);
        out["checkpoint"] = checkpointSummary(checkpoint);
        return finish(code);
    };

    // 1. Brief (saved before any request, as the studio's flow does).
    auto ticket = composer::saveForDispatch(song, "main", brief);
    if (!ticket.ok()) {
        out["error"] = "brief: " + ticket.error().code;
        return done(4);
    }
    Json bj = Json::object();
    bj["prompt"] = ai::boundedRedacted(brief.prompt, ai::kRecordTextBytes);  // MG-1080 T009: the record keeps the redacted brief
    bj["duration_seconds"] = *brief.durationSeconds;
    bj["hash"] = ticket.value().hash;
    if (!opt.briefId.empty()) bj["id"] = opt.briefId;  // chore C33 (absent without --brief-id)
    if (opt.hints) {
        Json h = Json::object();
        if (brief.genre) h["genre"] = *brief.genre;
        if (brief.tempo) h["tempo"] = *brief.tempo;
        bj["hints"] = h;
    }
    out["brief"] = bj;
    if (a.v.count("seed")) out["seed"] = static_cast<std::int64_t>(opt.seed);

    // 2. LLM plan through the MG-593 planner (at most one repair turn; never the offline planner here).
    orch::SongSessionPlanner planner(song, ids);
    // MG-1280 amendment 001: the registered runs keep the program's tempo and metre when nobody chose one; with
    // --unstated-values plan the plan decides, as in the studio.
    orch::PlanDraft base = composer::planDraftFromBrief(brief);
    base.defaults.planDecides = planDecides;
    if (planDecides) out["unstated_values"] = "plan";
    if (planContinuation) {
        // MG-1128: one continuation of a cut plan; its worst case (input with margin and the plan limit at the output
        // price) must fit the share cap and the run allowance before it is recorded and sent (the wire guard then
        // reserves it durably at the send); a shortfall refuses with budget.tokens and nothing is sent.
        orch::PlanContinuationOptions co;
        co.enabled = true;
        auto wire = cb.wire;
        co.reserve = [wire, budgetTokensRefusals](const ai::StructuredRequest& req) -> std::optional<std::string> {
            if (wire->provider != "claude" || !wire->price) return std::nullopt;
            std::lock_guard<std::mutex> lk(wire->m);
            const std::int64_t worst = worstMicrosOf(wireWorstUsd(*wire->price, minimisedRequest(req)));
            bool over = spendTotalMicros(wire->spendFile) + wire->inflightMicros + worst > usdMicros(wire->cap);
            {
                std::lock_guard<std::mutex> rl(g_runSpend.m);
                if (g_share.allowanceMicros && g_runSpend.reservedMicros + g_runSpend.spentMicros + worst > *g_share.allowanceMicros) over = true;
            }
            if (!over) return std::nullopt;
            ++*budgetTokensRefusals;
            return "the continuation's worst case of " + usd6(static_cast<double>(worst) / 1e6) + " USD does not fit the cap; nothing was sent";
        };
        planner.setContinuation(std::move(co));
    }
    StageShaper planProvider(p, "plan", 0);
    auto planned = planner.run(planProvider, base, ticket.value().hash, model, planMax);  // MG-1128: the plan limit
    Json pj = Json::object();
    pj["offline_fallback_used"] = false;
    if (!planned.ok()) {
        pj["status"] = "error";
        pj["error"] = planned.error().code;
        pj["real_path"] = "failed";
        out["plan"] = pj;
        return done(3);
    }
    const orch::LlmPlanOutcome& plan = planned.value();
    pj["status"] = std::string(orch::llmPlanStatusName(plan.status));
    pj["attempt"] = plan.attempt;
    pj["provenance"] = plan.provenance.toJson();
    out["plan_continuations"] = plan.provenance.continuationTurns;  // MG-1128
    pj["sections"] = static_cast<std::int64_t>(plan.draft.sections.size());
    if (!plan.failureCode.empty()) {
        pj["failure_kind"] = plan.failureKind;
        pj["failure_code"] = plan.failureCode;
    }
    Json reasons = Json::array();
    for (const auto& r : plan.reasons) reasons.push(Json(r.code + (r.where.empty() ? "" : " (" + r.where + ")")));
    pj["reasons"] = reasons;
    if (!plan.refusedMgl.empty()) {
        // MG-624: the refused text is kept in the song workspace (a local-only draft) beside these reasons.
        pj["refused_mgl_hash"] = ws::contentHash(ws::BlobKind::Draft, plan.refusedMgl);
        pj["refused_mgl_bytes"] = static_cast<std::int64_t>(plan.refusedMgl.size());
    }
    const bool planOk = plan.status == orch::LlmPlanStatus::Proposed && plan.provenance.source == orch::kPlanSourceModel;
    pj["real_path"] = planOk ? "ok" : "failed";
    addSongFlags(pj, plan.flags);  // MG-1982: real_path stays "ok" (the plan is a real model's and is used)
    out["plan"] = pj;
    if (!planOk) return done(3);

    // 3. Approval: the generation plan must validate, then adopt and start the durable session (guided, main).
    auto planText = composer::generationPlanText(plan.mgl, plan.draft);
    if (!planText.ok()) {
        out["error"] = "generation plan: " + planText.error().code;
        return done(3);
    }
    orch::SessionService sessions(song.store(), ids);
    orch::DurableSessionConfig dcfg;
    dcfg.mode = ws::SessionMode::Guided;
    dcfg.branch = "main";
    auto adopted = planner.adoptAndStart(plan.attempt, plan.draft, dcfg, sessions, orch::TaskActor::user(), true);
    if (!adopted.ok()) {
        out["error"] = "adopt: " + adopted.error().code;
        return done(3);
    }
    const ws::SessionId sessionId = adopted.value().start.session.record.id;
    Json aj = Json::object();
    aj["session"] = sessionId.str();
    aj["readied"] = static_cast<std::int64_t>(adopted.value().readied.size());
    out["adoption"] = aj;

    // 4. Generation: the coordinator over the compiled plan with the MG-611 role tool loop on.
    auto parsed = mgl::parseText(planText.value());
    if (!parsed.ok()) {
        out["error"] = "generation plan does not parse";
        return done(3);
    }
    mgl::Project project;
    project.plan = *parsed.document;
    auto compiled = mgl::compile(project.plan);
    if (!compiled.ok()) {
        out["error"] = "generation plan does not compile";
        return done(3);
    }
    project.score = *compiled.composition;
    auto created = orch::CompositionState::create(std::move(project));
    if (!created.ok()) {
        out["error"] = "state: " + created.error.code;
        return done(4);
    }
    orch::CompositionState& state = *created.state;
    static const mcp::ToolRegistry registry = mcp::inAppRegistry();
    auto policy = std::make_shared<orch::RoleToolPolicy>();
    auto resolve = mcp::registryToolResolver(registry);
    policy->registryTool = [resolve](const orch::RoleToolEntry& e) { return resolve(e); };
    policy->loopLabel = "durably on the AI song session's task of the role (in memory when the role has no task)";
    auto toolNames = std::make_shared<std::map<std::string, int>>();
    auto loops = std::make_shared<int>(0);
    auto durableLoops = std::make_shared<int>(0);
    auto loopFailures = std::make_shared<std::vector<std::string>>();
    // MG-1128: every role loop's role, turns used and outcome (success included), in run order.
    auto roleLoops = std::make_shared<std::vector<Json>>();
    auto noteLoop = [roleLoops, budgetTokensRefusals](std::string_view role, const ai::ToolLoopResult& r) {
        Json j = Json::object();
        j["role"] = std::string(role);
        j["turns"] = static_cast<std::int64_t>(r.iterations);
        j["outcome"] = r.ok ? std::string("success") : r.failure.code;
        roleLoops->push_back(j);
        if (!r.ok && r.failure.code == "budget.tokens") ++*budgetTokensRefusals;
    };
    ws::WorkspaceStore* storePtr = &song.store();
    policy->runner = [storePtr, sessionId, toolNames, loops, durableLoops, loopFailures, noteLoop](std::string_view role, ai::ModelProvider& provider,
                                                                                         const ai::StructuredRequest& req, const std::vector<ai::ClientTool>& offered,
                                                                                         const ai::ToolLoopOptions& opts) {
        ++*loops;
        std::vector<ai::ClientTool> tools = offered;
        for (auto& t : tools) {
            auto inner = t.handler;
            const std::string name = t.definition.name;
            t.handler = [inner, name, toolNames](const Json& in) {
                ++(*toolNames)[name];
                return inner(in);
            };
        }
        auto note = [&](const ai::ToolLoopResult& r) {
            if (!r.ok) loopFailures->push_back(std::string(role) + ": " + r.failure.code);
            noteLoop(role, r);
            return r;
        };
        auto view = orch::SessionService(*storePtr).load(sessionId);
        const orch::SessionTaskView* task = nullptr;
        if (view.ok())
            for (const auto& t : view.value().tasks)
                if (t.assignment.role == role || t.record.role == role) {
                    task = &t;
                    break;
                }
        if (!task) return note(ai::runToolLoop(provider, req, tools, opts));
        ws::DurableLoopOptions o;
        o.loop = opts;
        o.rerunSafe = [](std::string_view tool) { return tool != orch::songToolProviderName(orch::kSessionProposeTool); };
        const std::string loopId = "mg607-" + std::to_string(*loops);
        auto r = ws::runDurableToolLoop(*storePtr, task->record.id, loopId, provider, req, tools, o);
        if (!r.ok()) {
            ai::ToolLoopResult failed;
            failed.ok = false;
            failed.failure = ai::makeFailure(ai::FailureKind::InvalidRequest, r.error().code, r.error().message);
            return note(failed);
        }
        ++*durableLoops;
        return note(r.value().result);
    };
    if (g_loopBudget) policy->maxTurnsPerRole = *g_loopBudget;  // MG-1215: one loop turn budget (aisong 2..8)
    out["loop_turn_budget"] = policy->turns();
    out["turns_counted_by"] = g_cli ? "cli" : "api";
    if (g_cli) {
        // MG-1215: every role loop runs as one Claude Code process with the tool bridge (MG-1212); not turn-replayable,
        // so the durable MG-494 journal is not used on this backend (recorded divergence).
        auto cliWire = cb.wire;
        const int cliTimeout = cb.timeoutSeconds;
        policy->loopLabel = "one Claude Code process per role loop (CLI backend; not turn-replayable)";
        policy->runner = [cliWire, model, cliTimeout, toolNames, loops, loopFailures, noteLoop](std::string_view role, ai::ModelProvider&, const ai::StructuredRequest& req,
                                                                                    const std::vector<ai::ClientTool>& offered, const ai::ToolLoopOptions& opts) {
            ++*loops;
            std::vector<ai::ClientTool> tools = offered;
            for (auto& t : tools) {
                auto inner = t.handler;
                const std::string name = t.definition.name;
                t.handler = [inner, name, toolNames](const Json& in) {
                    ++(*toolNames)[name];
                    return inner(in);
                };
            }
            ai::StructuredRequest r = req;
            r.model = model;
            auto res = runCliLoopCell(std::string(role), r, tools, opts, cliWire, model, cliTimeout);
            if (!res.ok) loopFailures->push_back(std::string(role) + ": " + res.failure.code);
            noteLoop(role, res);
            return res;
        };
    }
    orch::SessionConfig cfg;
    cfg.seed = opt.seed;  // chore C33: --seed (default 1)
    cfg.budget.maxSteps = 16;
    cfg.budget.providerCallsPerSession = std::clamp(a.num("max-calls", 32), 0, 32);  // the AI song flow default (MG-607 follow-up)
    StageShaper roleProvider(p, "", maxTokensOpt);  // MG-1128: role requests keep --max-tokens
    cfg.provider = &roleProvider;
    cfg.privateMarks = song.privateMarksSource();
    cfg.model = model;
    cfg.tools = policy;
    if (auto bad = orch::validateSessionConfig(cfg)) {
        out["error"] = "session config: " + *bad;
        return done(4);
    }
    orch::Coordinator coord(state, cfg);
    const auto status = coord.run();
    Json g = Json::object();
    g["status"] = orch::sessionStatusName(status);
    g["error"] = coord.error();
    g["max_calls"] = cfg.budget.providerCallsPerSession;
    g["steps"] = coord.usage().steps;
    g["provider_calls"] = coord.usage().providerCalls;
    g["role_activity"] = coord.usage().roleActivity();
    Json usage = Json::object();
    usage["reported"] = coord.usage().tokensReported;
    usage["input_tokens"] = coord.usage().inputTokens;
    usage["output_tokens"] = coord.usage().outputTokens;
    g["usage"] = usage;
    Json roles = Json::array();
    for (const auto& r : coord.roleOrder()) roles.push(Json(r));
    g["role_order"] = roles;
    std::map<std::string, std::int64_t> perRole;
    Json toolLog = Json::array();
    for (const auto& e : coord.log().entries()) {
        if (e.event == "provider") perRole[e.role] += std::atoll(e.message.c_str());
        if (e.event == "tools") toolLog.push(Json(e.role + ": " + e.message));
    }
    Json pr = Json::object();
    for (const auto& [k, n] : perRole) pr[k] = n;
    g["per_role_calls"] = pr;
    g["tool_decisions"] = toolLog;
    Json tn = Json::object();
    std::int64_t toolCalls = 0;
    for (const auto& [k, n] : *toolNames) {
        tn[k] = n;
        toolCalls += n;
    }
    g["tool_calls_by_name"] = tn;
    g["tool_calls"] = toolCalls;
    g["tool_loops"] = *loops;
    g["tool_loops_durable"] = *durableLoops;
    Json lf = Json::array();
    for (const auto& f : *loopFailures) lf.push(Json(f));
    g["tool_loop_failures"] = lf;
    Json rl = Json::array();
    for (const auto& j : *roleLoops) rl.push(j);
    out["role_loops"] = rl;  // MG-1128
    // MG-1141: one outcome per role step; per-role truncation and fallback counts; the song is model-written only when no
    // role fell back and every outcome came from a real model (mocks never count). Every fallback is announced once.
    Json outcomes = Json::array();
    Json warnings = Json::array();
    std::map<std::string, std::int64_t> truncByRole, fbByRole;
    std::int64_t rolesTruncated = 0, rolesFallback = 0;
    const bool allModel = mgrv::allRolesModelWritten(coord.roleOutcomes());  // MG-3475 (rule 2)
    for (const auto& o : coord.roleOutcomes()) {
        outcomes.push(orch::roleOutcomeToJson(o));
        if (o.truncatedResponses > 0) {
            ++rolesTruncated;
            ++truncByRole[o.role];
        }
        if (o.fallback) {
            ++rolesFallback;
            ++fbByRole[o.role];
            warnings.push(Json("offline fallback (announced): role " + o.role + ": " + orch::RunLog::sanitize(o.fallbackReason)));
        }
    }
    Json tbr = Json::object(), fbr = Json::object();
    for (const auto& [k, n] : truncByRole) tbr[k] = n;
    for (const auto& [k, n] : fbByRole) fbr[k] = n;
    g["role_outcomes"] = outcomes;
    g["truncated_by_role"] = tbr;
    g["fallback_by_role"] = fbr;
    g["roles_truncated"] = rolesTruncated;
    g["roles_fallback"] = rolesFallback;
    g["all_roles_answered"] = rolesFallback == 0;
    g["all_roles_model_written"] = allModel;
    Json offlineByDesign = Json::array();
    for (const auto& r : mgrv::offlineByDesignRoles()) offlineByDesign.push(Json(r));
    g["roles_offline_by_design"] = offlineByDesign;  // MG-3475
    g["model_written_rule"] = static_cast<std::int64_t>(mgrv::kModelWrittenRule);
    g["fallback_announced"] = rolesFallback > 0 && static_cast<std::int64_t>(warnings.size()) == rolesFallback;
    g["role_summary"] = orch::roleRunSummary(coord.roleOutcomes(), allModel);  // MG-2826
    g["work"] = orch::roleWorkRecord(cfg.roles, coord.roleOutcomes());       // MG-2826
    out["warnings"] = warnings;
    // 5. Approval of every staged proposal (the person's decision for this run), refreshed after each approval.
    std::int64_t staged = 0, approved = 0, refused = 0;
    std::map<std::string, std::int64_t> decisions;
    for (const auto& prop : coord.proposals()) {
        ++decisions[orch::mergeDecisionName(prop.decision)];
        staged += prop.decision == orch::MergeDecision::Kept && !prop.pendingId.empty() ? 1 : 0;
    }
    std::set<std::string> tried;
    Json refusals = Json::array();
    for (int guard = 0; guard < 128; ++guard) {
        std::optional<orch::SessionProposal> next;
        for (const auto& prop : coord.proposals())
            if (!prop.pendingId.empty() && !tried.count(prop.pendingId) &&
                (prop.status == orch::ProposalStatus::Staged || prop.status == orch::ProposalStatus::Restaged)) {
                next = prop;
                break;
            }
        if (!next) break;
        tried.insert(next->pendingId);
        std::string baseRev;
        for (const auto& info : state.pending())
            if (info.id == next->pendingId) baseRev = info.baseRevision;
        const auto res = state.approve({next->pendingId, baseRev, orch::kUserAuthor});
        if (res.ok()) ++approved;
        else {
            ++refused;
            refusals.push(Json(next->id + " (" + next->role + "): " + res.error.code));
        }
        coord.refresh();
    }
    Json props = Json::object();
    props["total"] = static_cast<std::int64_t>(coord.proposals().size());
    props["staged"] = staged;
    props["approved"] = approved;
    props["refused"] = refused;
    props["refusals"] = refusals;
    Json dj = Json::object();
    for (const auto& [k, n] : decisions) dj[k] = n;
    props["merge_decisions"] = dj;
    std::map<std::string, std::int64_t> statuses;
    for (const auto& prop : coord.proposals()) ++statuses[orch::proposalStatusName(prop.status)];
    Json sj = Json::object();
    for (const auto& [k, n] : statuses) sj[k] = n;
    props["final_status"] = sj;
    g["proposals"] = props;
    out["generation"] = g;

    // 6. Final song: one version of the durable workspace (the person's approved result).
    const Composition finalScore = state.current()->project.score;
    Json fj = compositionCounts(finalScore);
    auto bridge = ws::DocumentBridge::attach(song, "main");
    if (bridge.ok()) {
        auto committed = bridge.value().edit(finalScore, "MG-607 AI song: approved proposals");
        fj["committed"] = committed.ok();
        if (!committed.ok()) fj["commit_note"] = committed.error().code;
    }
    if (auto head = song.snapshot("main"); head.ok()) {
        fj["revision"] = head.value().revision.id.str();
        fj["score_hash"] = head.value().revision.scoreHash;
    }
    fj["metrics"] = metricsSummary(finalScore);
    addSongFlags(fj, mgl::songFlags(finalScore));  // MG-1982
    SongKeeper::Kept kept;
    // MG-1219: CLI songs in their own arm (owner Q5, never pooled with the API arm)
    const std::string songArm = g_cli && !(provider.size() >= 4 && provider.compare(provider.size() - 4, 4, "-cli") == 0) ? provider + "-cli" : provider;
    const bool songKept = g_songs.keep(songArm, opt.briefId.empty() ? std::string("aisong") : opt.briefId, opt.seed, model, finalScore, planText.value(), &kept);
    fj["song_kept"] = songKept;
    if (songKept) {  // MG-1219: the kept files' hashes on both backends (absent when nothing was kept)
        fj["song_sha256"] = kept.midSha;
        if (!kept.mglSha.empty()) fj["plan_sha256"] = kept.mglSha;
    }
    fj["songs_folder"] = g_songs.songsFolder();
    fj["all_roles_model_written"] = allModel;  // MG-1141
    out["final"] = fj;
    const bool ok = status != orch::SessionStatus::Failed && !cb.wire->halted;
    const int code = done(ok ? 0 : 3);
    if (opt.keepCopy.isEmpty()) return code;
    // chore C33: copy the kept song after result.json is written, then verify it against out/ (cost: the run's charge).
    std::vector<CopyRow> rows;
    if (songKept) rows.push_back(CopyRow{kept, std::string(), usd6(cb.wire->chargedThisRun)});
    std::map<std::string, std::pair<std::string, std::string>> expected;
    const Json rec = readJsonAt(QDir(outDir).filePath("result.json"));
    for (const auto& r : rows) expected[r.kept.rel.toStdString()] = {usd6(rec["wire"]["charged_usd_this_run"].asDouble()), std::string()};
    const int kc = finishKeepCopy(opt.keepCopy, outDir, rows, expected);
    return code != 0 ? code : kc;
}


// ---------------- MG-642 real song production check ----------------
// One brief through the research song stages (docs/lab/production-strategy.md sections 3 and 7) on the MG-633 campaign:
// a Claude lane and a Qwen lane (each a full MG-482 chain with the wire guard innermost, the persistent budget bound to
// the campaign budget and the lane's role), offline stages for lint, compile, guards, revision and export. Preflight
// first (worst case of every Claude request from bounded inputs, hard cap, 80% stop line of the run allowance, album
// bible decision); --dry-run yes stops there. Resume = the campaign's own write-ahead events in --work; a request
// dispatched without a stored result stays held (never resent) until the person resolves it with --resolve.
namespace prod {

constexpr std::size_t kSpecBound = 6000;      // S0 spec text inside the S1 prompt
constexpr std::size_t kPlanBound = orch::kS5aPlanBound;  // canonical plan text (S1, S2, revised); MG-1196 shared
constexpr std::size_t kCritiqueBound = 4000;  // S5a critique text inside the S5b prompt
constexpr std::size_t kFactBound = orch::kS5aFactBound;  // one guard fact (MG-1196 shared)
constexpr std::size_t kMaxFacts = orch::kS5aMaxFacts;
constexpr std::size_t kJudgeFactsBound = 4000;  // one candidate's facts in the judge prompt (< orch::kMaxJudgeFactsBytes)
constexpr std::size_t kJudgeBriefBound = 280;
constexpr double kStopShare = 0.8;            // owner stop rule: stop when 80% of the run allowance is reserved
constexpr double kDefaultBudgetUsd = 3.0;
constexpr const char* kBriefId = "b1";
constexpr const char* kPromptVersion = "mg642.stage-prompts/1";
constexpr const char* kDefaultBrief =
    "Driving, bright synth-pop instrumental in D major at 116 BPM, the energetic opener of an EP about a lighthouse night. "
    "Verses on I-V-vi-IV with a four-on-the-floor beat, choruses on I-V-bVI-bVII with a rock beat, a singable saw-lead hook "
    "that returns in every chorus, square arpeggio on top, warm pad and polysynth ostinato in the choruses, a bridge, about "
    "three minutes twenty.";

// S0 song spec (after the lab prompt kit K3, docs/lab/prompt-kit/03-s0-song-spec.md, project-authored).
constexpr const char* kS0System =
    "You write the song spec for one original instrumental song in MidiGenesis. A spec is words and numbers, not notes or "
    "MGL. Answer with one JSON object matching the contract and nothing else. Never imitate an artist or an existing song.\n"
    "Rules: sections play in order from bar 1; every section is at least 8 bars except INTRO and OUTRO (4 allowed); every "
    "section type uses one 4-bar harmony loop and section lengths are multiples of 4; contrast comes from harmony, register "
    "and density; registers are planned for the whole mix; the hook is described in words (contour, rhythm feel, peak "
    "position) and the chorus peak is higher than the verse.\n"
    "Contract: {\"schema\":\"mg.lab.song_spec/1\",\"title\":string,\"mood\":[string],\"tempo\":int,\"key\":\"TONIC_MODE\","
    "\"meter\":\"4/4\",\"form\":[{\"name\":string,\"type\":string,\"bars\":int,\"energy\":number,\"texture_change\":string}],"
    "\"harmony\":[{\"section_type\":string,\"loop\":string,\"bars\":4}],\"hook_words\":string,"
    "\"parts\":[{\"part\":string,\"role\":string,\"engine\":string,\"register\":string,\"program\":int}]}";
constexpr const char* kS2System =
    "You write an alternative hook for one original instrumental song in MidiGenesis. You get an approved MGL 1 plan. Rewrite "
    "only the THEME statements that carry the hook: keep their names and their length in bars, put strong beats on chord "
    "tones of the harmony they play over, move mostly by step, and make the chorus peak higher than the verse. Keep every "
    "other statement exactly as it is. Reply with the complete plan only, as plain text starting with the line `MGL 1`, no "
    "prose, no code fences. Never imitate an artist or an existing song.";
constexpr const char* kS5aSystem = orch::kS5aSystem;  // MG-1196: one source with studio critique s5a

enum class Kind { Claude, Qwen };

struct Settings {
    std::string brief = kDefaultBrief;
    double durationSeconds = 200.0;
    std::string claudeModel = "claude-opus-5-5";
    std::string qwenModel = kQwenModel;
    int qwenMaxTokens = ai::kLocalMaxRequestOutputTokens;
    int seeds = 2;
    QString outDir;
};

std::vector<orch::CampaignStage> stageTable(bool album, int qwenTokens) {
    using L = orch::CampaignLane;
    std::vector<orch::CampaignStage> s = {
        {"S0", "Brief to song spec", L::Claude, 4096, 1},
        {"S1", "Plan with hook (MGL)", L::Claude, 16384, 1},
        {"S1.5", "Offline plan lint", L::Offline, 2048, 0},
        {"S2", "Alternative hook (Qwen)", L::Qwen, qwenTokens, 0},
        {"S3", "Compile seeds", L::Offline, 2048, 0},
        {"S4", "Measure guards", L::Offline, 2048, 0},
        {"S5a", "First critique (Qwen, tool facts)", L::Qwen, qwenTokens, 0},
        {"S5b", "Final critique as an MGL diff (Claude)", L::Claude, 8192, 1},
        {"S6", "Apply the diff, rank the candidates", L::Offline, 2048, 0},
        {"S7a", "Judge, first candidate shown first (Qwen)", L::Qwen, qwenTokens, 0},
        {"S7b", "Judge, second candidate shown first (Qwen)", L::Qwen, qwenTokens, 0},
        {"S8", "Export the selected song", L::Offline, 2048, 0},
    };
    // MG-1079b FR-008: the album-bible output limit from the budget profile (4096 otherwise); the request and the
    // worst-case pricing both read it from this table.
    const int abTokens = g_profile && g_profile->albumBibleMaxTokens ? static_cast<int>(*g_profile->albumBibleMaxTokens)
                                                                     : static_cast<int>(ai::kDefaultAlbumBibleMaxTokens);
    if (album) s.push_back({"AB", "Album bible (Claude)", L::Claude, abTokens, 0});
    return s;
}

std::string bounded(std::string s, std::size_t n) { return orch::boundedText(std::move(s), n); }
[[maybe_unused]] std::string jsonDump(const Json& j) { return j.dump(); }
Json parseOr(std::string_view text) {
    auto p = Json::parse(std::string(text));
    return p.ok() ? p.value() : Json();
}
// The first top-level JSON object in a reply (models sometimes wrap it in prose or a code fence).
std::optional<Json> extractJsonObject(std::string_view reply) {
    const auto b = reply.find('{');
    const auto e = reply.rfind('}');
    if (b == std::string_view::npos || e == std::string_view::npos || e < b) return std::nullopt;
    auto p = Json::parse(std::string(reply.substr(b, e - b + 1)));
    if (!p.ok() || !p.value().isObject()) return std::nullopt;
    return p.value();
}
std::string canonicalMgl(const std::string& text) {
    auto f = mgl::formatSource(text, mgl::OutputForm::Text);
    return f.ok() ? *f.text : text;
}

// The MG-593 plan base the S1/S2 plans are checked against: the brief plus the approved S0 spec.
orch::PlanDraft planBase(const Settings& st, const std::string& spec) {
    composer::SongBrief b;
    b.prompt = st.brief + "\n\nApproved song spec (JSON): " + bounded(spec, kSpecBound);
    b.durationSeconds = st.durationSeconds;
    orch::PlanDraft base = composer::planDraftFromBrief(b);
    base.defaults.planDecides = false;  // MG-1280 amendment 001: the registered campaign keeps its rule
    return base;
}

// Repair reasons travel through the campaign as bounded strings "code | where | message".
std::string reasonString(const orch::PlanReason& r) { return bounded(r.code + " | " + r.where + " | " + r.message, 200); }
std::vector<orch::PlanReason> planReasons(const std::vector<std::string>& in) {
    std::vector<orch::PlanReason> out;
    for (const auto& s : in) {
        orch::PlanReason r;
        const auto a = s.find(" | ");
        const auto b = a == std::string::npos ? std::string::npos : s.find(" | ", a + 3);
        if (a == std::string::npos || b == std::string::npos) {
            r.code = s;
        } else {
            r.code = s.substr(0, a);
            r.where = s.substr(a + 3, b - a - 3);
            r.message = s.substr(b + 3);
        }
        out.push_back(std::move(r));
    }
    return out;
}

// ---------------- guards (alarms, not quality judgements) ----------------
// MG-1196: the guard measurement lives in the prompt kit (one source with studio critique facts).
using GuardSet = orch::GuardMeasure;
GuardSet measure(const Composition& c, double targetSeconds) { return orch::measureGuards(c, targetSeconds); }

// ---------------- critic diff application (whole statements of the canonical plan) ----------------
std::vector<std::string> statements(const std::string& text) {
    std::vector<std::string> out;
    std::string cur;
    int depth = 0;
    std::size_t start = 0;
    while (start <= text.size()) {
        auto nl = text.find('\n', start);
        const std::string line = text.substr(start, nl == std::string::npos ? std::string::npos : nl - start);
        cur += (cur.empty() ? "" : "\n") + line;
        for (char ch : line) depth += ch == '{' ? 1 : ch == '}' ? -1 : 0;
        if (depth <= 0) {
            if (!cur.empty()) out.push_back(cur);
            cur.clear();
            depth = 0;
        }
        if (nl == std::string::npos) break;
        start = nl + 1;
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}
std::string statementKey(const std::string& stmt) {
    std::istringstream in(stmt);
    std::string a, b;
    in >> a >> b;
    if (!b.empty() && b.back() == '{') b.pop_back();
    return a + " " + b;
}
Result<std::string> applyDiff(const std::string& plan, const std::vector<orch::CriticDiffChange>& changes) {
    auto st = statements(plan);
    for (const auto& c : changes) {
        auto it = std::find_if(st.begin(), st.end(), [&](const std::string& s) { return statementKey(s) == c.statement; });
        if (c.op == "add") {
            const std::string kw = c.statement.substr(0, c.statement.find(' '));
            auto last = st.end();
            for (auto i = st.begin(); i != st.end(); ++i)
                if (i->rfind(kw + " ", 0) == 0) last = i;
            st.insert(last == st.end() ? st.end() : last + 1, c.newText);
        } else if (it == st.end()) {
            return Result<std::string>::fail("mg642.diff.statement", "the diff names a statement the plan does not have: " + c.statement);
        } else if (c.op == "remove") {
            st.erase(it);
        } else {
            *it = c.newText;
        }
    }
    std::string out;
    for (const auto& s : st) out += s + "\n";
    return out;
}

// ---------------- shared run state (the handler, the mock and the wire targets) ----------------
struct State {
    Settings st;
    std::string stage;  // the stage whose request is being built (wire targets, mock routing)
    std::shared_ptr<WireState> claudeWire, qwenWire;
    std::string targetPrefix;
    std::optional<Composition> exported;  // the song S8 wrote in this process
    std::string exportedFrom;
    std::vector<std::pair<std::string, std::string>> truncated;  // MG-1079: (stage, ab.truncated | stage.truncated)
};

// MG-1079 FR-012: a reply cut at the output limit (stop reason max_tokens or context window exceeded, or the chain's
// response.truncated / context.exhausted failure) is never a stage output, even when the cut text parses: it fails with
// ab.truncated (album bible) or stage.truncated before any check reads it. The wire guard inside has already recorded
// the charge; nothing is repaired or resent here.
class TruncationGuard : public ai::ModelProvider {
public:
    TruncationGuard(ai::ModelProvider& inner, State& s) : inner_(inner), s_(s) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ai::ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    void cancel() override { inner_.cancel(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        ai::StructuredResponse r = inner_.send(req);
        const bool cut = r.ok ? (r.stopReason == ai::StopReason::MaxTokens || r.stopReason == ai::StopReason::ContextWindowExceeded)
                              : (r.failure.code == "response.truncated" || r.failure.code == "context.exhausted");
        if (!cut) return r;
        const std::string code = s_.stage == "AB" ? "ab.truncated" : "stage.truncated";
        s_.truncated.emplace_back(s_.stage, code);
        r.ok = false;
        r.text.clear();
        r.toolCalls.clear();
        r.failure = ai::makeFailure(ai::FailureKind::LimitExceeded, code,
                                    "the reply stopped at the output limit (" + r.stopReasonRaw + "); a cut reply is never accepted", 200);
        return r;
    }

private:
    ai::ModelProvider& inner_;
    State& s_;
};

std::vector<orch::CriticFact> factsFromS4(const Json& s4) { return orch::criticFactsFromJson(s4); }  // MG-1196 shared
// The plan of a candidate id ("claude/s1", "qwen/s2", "revised/s1"): its plan text from the stage outputs.
std::string planOf(const std::map<std::string, std::string>& outputs, const std::string& plan) {
    auto get = [&](const char* k) {
        auto it = outputs.find(k);
        return it == outputs.end() ? std::string() : it->second;
    };
    if (plan == "claude") return get("S1");
    if (plan == "qwen") return parseOr(get("S2"))["mgl"].asString();
    if (plan == "revised") return parseOr(get("S6"))["revised"]["mgl"].asString();
    return {};
}
std::string basePlanForCritique(const std::map<std::string, std::string>& outputs) {
    auto it = outputs.find("S4");
    const std::string best = it == outputs.end() ? std::string("claude") : parseOr(it->second)["best_plan"].asString();
    std::string p = planOf(outputs, best.empty() ? "claude" : best);
    if (p.empty()) p = planOf(outputs, "claude");
    return bounded(p, kPlanBound);
}
orch::JudgePair judgePair(const State& s, const std::map<std::string, std::string>& outputs) {
    auto it = outputs.find("S6");
    const Json s6 = it == outputs.end() ? Json() : parseOr(it->second);
    orch::JudgePair p;
    p.id = "song";
    p.brief = bounded(s.st.brief, kJudgeBriefBound);
    const auto& top = s6["top"].asArray();
    auto cand = [&](std::size_t i) {
        orch::JudgeCandidate c;
        c.id = i < top.size() ? top[i]["id"].asString() : "none-" + std::to_string(i);
        c.facts = i < top.size() ? bounded(top[i]["facts"].asString(), kJudgeFactsBound) : std::string("no compiled candidate");
        if (c.facts.empty()) c.facts = "no facts";
        return c;
    };
    p.a = cand(0);
    p.b = cand(1);
    if (p.a.id == p.b.id) p.b.id += "-2";
    return p;
}
orch::JudgeOrder orderOf(const std::string& stage) { return stage == "S7a" ? orch::JudgeOrder::AFirst : orch::JudgeOrder::BFirst; }
constexpr std::uint64_t kJudgeLabelSeed = 642;

ai::StructuredRequest simple(const std::string& model, std::string system, std::string user, int maxTokens) {
    ai::StructuredRequest r;
    r.model = model;
    r.system = std::move(system);
    r.turns.push_back(ai::ChatTurn{"user", std::move(user), {}, {}});
    r.maxTokens = maxTokens;
    return r;
}

ai::StructuredRequest buildRequest(State& s, const orch::CampaignStepContext& c) {
    s.stage = c.stage.key;
    const bool claude = c.stage.lane == orch::CampaignLane::Claude;
    const std::string model = claude ? s.st.claudeModel : s.st.qwenModel;
    if (s.claudeWire) s.claudeWire->target = s.targetPrefix + "/claude/" + c.stage.key;
    if (s.qwenWire) s.qwenWire->target = s.targetPrefix + "/qwen/" + c.stage.key;
    auto out = [&](const char* k) {
        auto it = c.outputs.find(k);
        return it == c.outputs.end() ? std::string() : it->second;
    };
    std::string repair;
    if (c.turn > 1) {
        repair = "\n\nYour previous reply was not accepted:\n";
        for (const auto& r : c.repairReasons) repair += "- " + r + "\n";
        repair += "Fix exactly these problems and reply in the same format.";
    }
    ai::StructuredRequest r;
    const std::string& k = c.stage.key;
    if (k == "S0") {
        r = simple(model, kS0System,
                   "Brief: " + c.brief.text + "\nTarget length: " + std::to_string(static_cast<int>(s.st.durationSeconds)) +
                       " seconds.\nReply with the song spec JSON only." + repair,
                   c.stage.maxOutputTokens);
    } else if (k == "S1") {
        orch::PlanPromptOptions po;
        po.version = orch::kPlanPromptVersionKit;
        po.reasoning = claude ? std::string() : std::string(orch::kDefaultPlanReasoning);
        r = orch::llmPlanRequest(planBase(s.st, out("S0")), model, c.stage.maxOutputTokens, planReasons(c.repairReasons), po);
    } else if (k == "S2") {
        r = simple(model, kS2System, "Approved plan:\n" + bounded(out("S1"), kPlanBound) + "\nReply with the complete plan only.", c.stage.maxOutputTokens);
    } else if (k == "S5a") {
        const auto facts = factsFromS4(parseOr(out("S4")));
        r = simple(model, kS5aSystem, orch::s5aUserText(basePlanForCritique(c.outputs), facts), c.stage.maxOutputTokens);
    } else if (k == "S5b") {
        const auto facts = factsFromS4(parseOr(out("S4")));
        r = orch::criticDiffRequest(basePlanForCritique(c.outputs), "s4", facts, {}, model, c.stage.maxOutputTokens);
        const std::string first = bounded(parseOr(out("S5a"))["text"].asString(), kCritiqueBound);
        if (!r.turns.empty()) {
            if (!first.empty()) r.turns.front().text += "\n\nFirst critique from the local model (unverified, may be wrong):\n" + first;
            r.turns.front().text += repair;
        }
    } else if (k == "S7a" || k == "S7b") {
        const auto pair = judgePair(s, c.outputs);
        const auto order = orderOf(k);
        r = orch::judgeRequest(pair, order, orch::judgeLabels(pair.id, order, kJudgeLabelSeed), model, c.stage.maxOutputTokens);
    } else if (k == "AB") {
        r = orch::albumBibleRequest("An EP of 4 original instrumental tracks; this song is its opener: " + c.brief.text, 4, "", model,
                                    c.stage.maxOutputTokens);
    }
    r.model = model;
    r.maxTokens = c.stage.maxOutputTokens;
    if (!claude) r.reasoning = orch::kDefaultPlanReasoning;  // local reasoning budget (pilot P1a F-P1-3)
    return r;
}

// ---------------- stage checks ----------------
orch::StageCheck usable(Json j) {
    orch::StageCheck sc;
    sc.ok = true;
    j["usable"] = true;
    sc.output = j.dump();
    return sc;
}
orch::StageCheck unusable(const std::vector<std::string>& reasons) {
    orch::StageCheck sc;
    sc.ok = true;  // optional stage: stored as unusable, the song continues
    Json j = Json::object();
    j["usable"] = false;
    Json rs = Json::array();
    for (std::size_t i = 0; i < reasons.size() && i < orch::kMaxCampaignReasons; ++i) rs.push(Json(bounded(reasons[i], 200)));
    j["reasons"] = rs;
    sc.output = j.dump();
    return sc;
}
orch::StageCheck refused(const std::vector<std::string>& reasons) {
    orch::StageCheck sc;
    sc.ok = false;
    for (std::size_t i = 0; i < reasons.size() && i < orch::kMaxCampaignReasons; ++i) sc.reasons.push_back(bounded(reasons[i], 200));
    if (sc.reasons.empty()) sc.reasons.push_back("not accepted");
    return sc;
}
// Plan check of S1 (required) and S2 (optional): the product's MG-593/625 check with lint errors refusing, then the
// canonical text within its bound.
std::pair<std::optional<std::string>, std::vector<std::string>> checkPlan(const State& s, const std::string& spec, std::string_view reply) {
    orch::PlanCheckOptions o;
    o.lintErrorsRefuse = true;
    const auto chk = orch::checkLlmPlanReply(reply, planBase(s.st, spec), o);
    std::vector<std::string> reasons;
    if (!chk.ok) {
        for (const auto& r : chk.reasons) reasons.push_back(reasonString(r));
        return {std::nullopt, reasons};
    }
    const std::string canon = canonicalMgl(chk.mgl);
    if (canon.size() > kPlanBound) return {std::nullopt, {"mg642.plan.too_large |  | the canonical plan is over 48000 bytes"}};
    return {canon, {}};
}

void writeStageEvidence(const State& s, const std::string& stage, const std::string& output) {
    if (s.st.outDir.isEmpty()) return;
    const QString dir = QDir(s.st.outDir).filePath("stages");
    QDir().mkpath(dir);
    writeFile(QDir(dir).filePath(QString::fromStdString(stage) + ".json"), output);
}

orch::StageCheck checkReply(State& s, const orch::CampaignStepContext& c, std::string_view reply) {
    const std::string& k = c.stage.key;
    const bool lastTurn = c.turn > c.stage.repairTurns;
    auto out = [&](const char* key) {
        auto it = c.outputs.find(key);
        return it == c.outputs.end() ? std::string() : it->second;
    };
    orch::StageCheck sc;
    if (k == "S0") {
        auto j = extractJsonObject(reply);
        std::vector<std::string> why;
        if (!j) why.push_back("s0.not_json | | the reply is not one JSON object");
        else {
            const auto& o = *j;
            if (!o["tempo"].isNumber() || o["tempo"].asDouble() < 40 || o["tempo"].asDouble() > 240) why.push_back("s0.tempo | tempo | 40..240 BPM required");
            if (!o["key"].isString() || o["key"].asString().empty()) why.push_back("s0.key | key | a key such as D_MAJOR is required");
            if (!o["form"].isArray() || o["form"].asArray().empty()) why.push_back("s0.form | form | a non-empty form is required");
        }
        if (why.empty() && j->dump().size() > kSpecBound) why.push_back("s0.too_large | | the spec is over 6000 bytes");
        sc = why.empty() ? orch::StageCheck{true, j->dump(), {}} : refused(why);
    } else if (k == "S1") {
        auto [plan, why] = checkPlan(s, out("S0"), reply);
        sc = plan ? orch::StageCheck{true, *plan, {}} : refused(why);
    } else if (k == "S2") {
        auto [plan, why] = checkPlan(s, out("S0"), reply);
        if (plan) {
            Json j = Json::object();
            j["mgl"] = *plan;
            sc = usable(j);
        } else {
            sc = unusable(why);
        }
    } else if (k == "S5a") {
        const std::string text = bounded(std::string(reply), kCritiqueBound);
        auto j = extractJsonObject(reply);
        if (text.empty()) sc = unusable({"s5a.empty | | no critique"});
        else {
            Json o = Json::object();
            o["text"] = text;
            o["parsed"] = j.has_value() && (*j)["findings"].isArray();
            sc = usable(o);
        }
    } else if (k == "S5b") {
        const auto facts = factsFromS4(parseOr(out("S4")));
        auto j = extractJsonObject(reply);
        std::vector<std::string> why;
        orch::CriticDiffCheck chk;
        if (!j) why.push_back("s5b.not_json | | the reply is not the diff JSON object");
        else {
            chk = orch::checkCriticDiff(*j, basePlanForCritique(c.outputs), "s4", facts, {});
            if (!chk.ok) why = chk.reasons;
        }
        if (why.empty()) {
            Json o = Json::object();
            Json cs = Json::array();
            for (const auto& ch : chk.changes) {
                Json x = Json::object();
                x["op"] = ch.op;
                x["statement"] = ch.statement;
                x["new"] = ch.newText;
                Json ev = Json::array();
                for (const auto& e : ch.evidence) ev.push(Json(e));
                x["evidence"] = ev;
                x["expected"] = ch.expected;
                cs.push(x);
            }
            o["changes"] = cs;
            sc = usable(o);
        } else {
            sc = lastTurn ? unusable(why) : refused(why);
        }
    } else if (k == "S7a" || k == "S7b") {
        const auto pair = judgePair(s, c.outputs);
        const auto order = orderOf(k);
        const auto labels = orch::judgeLabels(pair.id, order, kJudgeLabelSeed);
        const auto v = orch::checkJudgeReply(reply, order, labels);
        Json o = Json::object();
        o["order"] = std::string(orch::judgeOrderName(order));
        o["pick"] = std::string(orch::judgePickName(v.pick));
        o["picked_first_shown"] = v.pickedFirstShown;
        o["confidence"] = v.confidence;
        o["decisive_fact"] = v.decisiveFact;
        o["invalid_code"] = v.invalidCode;
        o["reply_hash"] = v.replyHash;
        o["candidates"] = Json::array();
        o["candidates"].push(Json(pair.a.id));
        o["candidates"].push(Json(pair.b.id));
        sc = usable(o);
    } else if (k == "AB") {
        auto j = extractJsonObject(reply);
        if (j && (*j)["schema"].asString() == orch::kAlbumBibleSchema) {
            Json o = Json::object();
            o["bible"] = *j;
            sc = usable(o);
            if (sc.output.size() > orch::kMaxCampaignOutputBytes) sc = unusable({"ab.too_large | | the album bible is over 64 KiB"});
        } else {
            sc = unusable({"ab.schema | | the reply is not an mg.album.bible/1 object"});
        }
    } else {
        sc = refused({"mg642.stage | | unknown provider stage " + k});
    }
    if (sc.ok && sc.output.size() > orch::kMaxCampaignOutputBytes) sc = unusable({"mg642.output.too_large | | the checked output is over 64 KiB"});
    if (sc.ok) {
        writeStageEvidence(s, k, sc.output);
    } else {
        // Refused turn: the bounded check reasons only (never the reply), so a failed real run can be diagnosed.
        Json r = Json::object();
        r["stage"] = k;
        r["turn"] = static_cast<std::int64_t>(c.turn);
        r["refused"] = true;
        Json rs = Json::array();
        for (const auto& x : sc.reasons) rs.push(Json(x));
        r["reasons"] = rs;
        writeStageEvidence(s, k + ".turn" + std::to_string(c.turn) + ".refused", r.dump());
    }
    return sc;
}

// ---------------- offline stages ----------------
using Compiled = orch::CompiledPlan;  // MG-1196: one source with studio critique facts
Compiled compilePlan(const std::string& text, std::uint64_t seed) { return orch::compilePlanText(text, seed); }
struct Candidate {
    std::string id, plan;
    std::uint64_t seed = 1;
};
std::vector<Candidate> candidates(const std::map<std::string, std::string>& outputs, int seeds, bool withRevised) {
    std::vector<Candidate> v;
    std::vector<std::string> plans = {"claude"};
    if (!planOf(outputs, "qwen").empty()) plans.push_back("qwen");
    for (const auto& p : plans)
        for (int sd = 1; sd <= seeds; ++sd) v.push_back({p + "/s" + std::to_string(sd), p, static_cast<std::uint64_t>(sd)});
    if (withRevised && !planOf(outputs, "revised").empty()) v.push_back({"revised/s1", "revised", 1});
    return v;
}
Json factsJson(const GuardSet& g) { return orch::guardFactsJson(g); }
// Measures every compiled candidate; ranking by guard score (gate, flags, collisions), ties in candidate order.
Json rank(const std::map<std::string, std::string>& outputs, const std::vector<Candidate>& cands, double target) {
    Json vs = Json::array();
    std::vector<std::pair<double, std::size_t>> order;
    std::vector<GuardSet> guards;
    for (std::size_t i = 0; i < cands.size(); ++i) {
        const auto comp = compilePlan(planOf(outputs, cands[i].plan), cands[i].seed);
        Json x = Json::object();
        x["id"] = cands[i].id;
        x["plan"] = cands[i].plan;
        x["seed"] = static_cast<std::int64_t>(cands[i].seed);
        x["compiled"] = comp.score.has_value();
        guards.emplace_back();
        if (comp.score) {
            guards.back() = measure(*comp.score, target);
            x["guards"] = guards.back().values;
            x["score_hash"] = ws::contentHash(ws::BlobKind::Draft, toJson(*comp.score).dump());
            order.emplace_back(-guards.back().score, i);
        } else {
            Json es = Json::array();
            for (const auto& e : comp.errors) es.push(Json(e));
            x["errors"] = es;
        }
        vs.push(x);
    }
    std::stable_sort(order.begin(), order.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    Json out = Json::object();
    out["candidates"] = vs;
    Json ranking = Json::array();
    for (const auto& [neg, i] : order) {
        Json r = Json::object();
        r["id"] = cands[i].id;
        r["plan"] = cands[i].plan;
        r["seed"] = static_cast<std::int64_t>(cands[i].seed);
        r["score"] = -neg;
        std::string ft;
        for (const auto& [t, flagged] : guards[i].facts) ft += std::string(flagged ? "! " : "  ") + t + "\n";
        r["facts"] = bounded(ft, kJudgeFactsBound);
        ranking.push(r);
    }
    out["ranking"] = ranking;
    if (!order.empty()) {
        out["best"] = cands[order.front().second].id;
        out["best_plan"] = cands[order.front().second].plan;
        out["facts"] = factsJson(guards[order.front().second]);
    }
    return out;
}

Result<std::string> exportSong(State& s, const std::string& planText, std::uint64_t seed, const std::string& from, Json& files) {
    auto comp = compilePlan(planText, seed);
    if (!comp.score) return Result<std::string>::fail("mg642.export.compile", comp.errors.empty() ? "compile failed" : comp.errors.front());
    const QString dir = QDir(s.st.outDir).filePath("song");
    QDir().mkpath(dir);
    auto put = [&](const char* name, const std::string& bytes) {
        writeFile(QDir(dir).filePath(name), bytes);
        Json f = Json::object();
        f["name"] = std::string("song/") + name;
        f["bytes"] = static_cast<std::int64_t>(bytes.size());
        f["sha256"] = sha256Hex(bytes);
        files.push(f);
    };
    put("song.mgl", planText);
    put("song.mgproj", projectText(*comp.score));
    const auto smf = midi::writeSmf(midi::compositionToSmf(*comp.score));
    put("song.mid", std::string(smf.begin(), smf.end()));
    g_songs.keep(from, "production", seed, "", *comp.score, planText);
    s.exported = *comp.score;
    s.exportedFrom = from;
    return std::string("ok");
}

Result<std::string> offlineStage(State& s, const orch::CampaignStepContext& c) {
    const std::string& k = c.stage.key;
    auto out = [&](const char* key) {
        auto it = c.outputs.find(key);
        return it == c.outputs.end() ? std::string() : it->second;
    };
    s.stage = k;
    std::string result;
    if (k == "S1.5") {
        auto parsed = mgl::parseText(out("S1"));
        if (!parsed.ok()) return Result<std::string>::fail("mg642.lint.parse", "the accepted plan does not parse");
        auto rep = mgl::lintPlan(*parsed.document);
        Json j = mgl::lintReportJson(rep);
        while (j.dump().size() > orch::kMaxCampaignOutputBytes / 2 && !rep.findings.empty()) {
            rep.findings.resize(rep.findings.size() / 2);
            j = mgl::lintReportJson(rep);
        }
        result = j.dump();
    } else if (k == "S3") {
        Json vs = Json::array();
        for (const auto& cd : candidates(c.outputs, s.st.seeds, false)) {
            const auto comp = compilePlan(planOf(c.outputs, cd.plan), cd.seed);
            Json x = Json::object();
            x["id"] = cd.id;
            x["compiled"] = comp.score.has_value();
            if (comp.score) {
                Json counts = compositionCounts(*comp.score);
                x["counts"] = counts;
            } else {
                Json es = Json::array();
                for (const auto& e : comp.errors) es.push(Json(e));
                x["errors"] = es;
            }
            vs.push(x);
        }
        Json j = Json::object();
        j["candidates"] = vs;
        result = j.dump();
    } else if (k == "S4") {
        result = rank(c.outputs, candidates(c.outputs, s.st.seeds, false), s.st.durationSeconds).dump();
    } else if (k == "S6") {
        Json rev = Json::object();
        rev["usable"] = false;
        const Json s5b = parseOr(out("S5b"));
        std::map<std::string, std::string> outs = c.outputs;
        if (!s5b["usable"].asBool()) {
            rev["reason"] = "the critic diff was not usable";
        } else if (s5b["changes"].asArray().empty()) {
            rev["reason"] = "the critic diff has no changes";
        } else {
            std::vector<orch::CriticDiffChange> chs;
            for (const auto& x : s5b["changes"].asArray())
                chs.push_back(orch::CriticDiffChange{x["op"].asString(), x["statement"].asString(), x["new"].asString(), {}, x["expected"].asString()});
            auto applied = applyDiff(basePlanForCritique(c.outputs), chs);
            if (!applied.ok()) {
                rev["reason"] = ai::boundedRedacted(applied.error().message, ai::kRecordTextBytes);  // MG-1080 T009
            } else {
                auto [plan, why] = checkPlan(s, out("S0"), applied.value());
                if (plan) {
                    rev["usable"] = true;
                    rev["mgl"] = *plan;
                    rev["changes"] = static_cast<std::int64_t>(chs.size());
                } else {
                    rev["reason"] = why.empty() ? std::string("refused") : why.front();
                }
            }
        }
        Json tmp = Json::object();
        tmp["revised"] = rev;
        outs["S6"] = tmp.dump();
        Json j = rank(outs, candidates(outs, s.st.seeds, true), s.st.durationSeconds);
        j["revised"] = rev;
        Json top = Json::array();
        for (std::size_t i = 0; i < j["ranking"].asArray().size() && i < 2; ++i) top.push(j["ranking"].asArray()[i]);
        j["top"] = top;
        result = j.dump();
    } else if (k == "S8") {
        const Json s6 = parseOr(out("S6"));
        const auto& top = s6["top"].asArray();
        if (top.empty()) return Result<std::string>::fail("mg642.export.none", "no compiled candidate to export");
        auto verdict = [&](const char* key) {
            const Json v = parseOr(out(key));
            orch::OrderVerdict o;
            o.order = orderOf(key);
            o.labels = orch::judgeLabels("song", o.order, kJudgeLabelSeed);
            const std::string p = v["pick"].asString();
            o.pick = p == "a" ? orch::JudgePick::A : p == "b" ? orch::JudgePick::B : p == "tie" ? orch::JudgePick::Tie : orch::JudgePick::Invalid;
            o.pickedFirstShown = v["picked_first_shown"].asBool();
            o.confidence = v["confidence"].asString();
            o.decisiveFact = v["decisive_fact"].asString();
            o.invalidCode = v["invalid_code"].asString();
            if (o.pick == orch::JudgePick::Invalid && o.invalidCode.empty()) o.invalidCode = "orch.judge.reply.empty";
            return o;
        };
        const auto decision = orch::decidePair("song", verdict("S7a"), verdict("S7b"), orch::JudgePolicy{});
        std::size_t pick = 0;
        if (decision.outcome == orch::PairOutcome::WinnerB && top.size() > 1) pick = 1;
        const Json& sel = top[pick];
        Json files = Json::array();
        auto ex = exportSong(s, planOf(c.outputs, sel["plan"].asString()), static_cast<std::uint64_t>(sel["seed"].asInt()), "campaign", files);
        if (!ex.ok()) return Result<std::string>::fail(ex.error().code, ex.error().message);
        Json j = Json::object();
        j["selected"] = sel["id"];
        j["judge_outcome"] = std::string(orch::pairOutcomeName(decision.outcome));
        j["judge_consistent"] = decision.consistent;
        j["judge_flipped"] = decision.flipped;
        j["selection_rule"] = "both judge orders agree -> that candidate; otherwise the guard ranking's first";
        j["files"] = files;
        result = j.dump();
    } else {
        return Result<std::string>::fail("mg642.stage", "unknown offline stage " + k);
    }
    writeStageEvidence(s, k, result);
    return result;
}

// ---------------- preflight ----------------
double worstUsd(const ai::StructuredRequest& req, const Price& p) {
    const double inRate = std::max(p.in, p.cacheWrite);
    const double inTok = static_cast<double>(ai::estimateInputTokensUpperBound(req) + 400);
    return inTok * inRate / 1e6 + static_cast<double>(req.maxTokens) * p.out / 1e6;
}
// Every variable input of every provider stage at its bound (the builders truncate to the same bounds).
std::map<std::string, std::string> boundedOutputs() {
    std::map<std::string, std::string> o;
    o["S0"] = std::string(kSpecBound, 'x');
    o["S1"] = std::string(kPlanBound, 'x');
    Json s2 = Json::object();
    s2["usable"] = true;
    s2["mgl"] = std::string(kPlanBound, 'x');
    o["S2"] = s2.dump();
    Json s4 = Json::object();
    s4["best_plan"] = "claude";
    Json fs = Json::array();
    for (std::size_t i = 0; i < kMaxFacts; ++i) {
        Json f = Json::object();
        f["text"] = std::string(kFactBound, 'x');
        f["flagged"] = true;
        fs.push(f);
    }
    s4["facts"] = fs;
    o["S4"] = s4.dump();
    Json s5a = Json::object();
    s5a["usable"] = true;
    s5a["text"] = std::string(kCritiqueBound, 'x');
    o["S5a"] = s5a.dump();
    Json s6 = Json::object();
    Json top = Json::array();
    for (const char* id : {"claude/s1", "qwen/s1"}) {
        Json t = Json::object();
        t["id"] = id;
        t["facts"] = std::string(kJudgeFactsBound, 'x');
        top.push(t);
    }
    s6["top"] = top;
    o["S6"] = s6.dump();
    return o;
}

struct Preflight {
    Json json = Json::object();
    bool accepted = false;
    bool album = false;
    std::vector<orch::CampaignStage> stages;
    double stopLine = 0;
};
Preflight preflight(State& s, double cap, double committed, double budget, bool albumRequested, std::optional<bool> albumFixed, bool mock) {
    Preflight pf;
    const auto price = claudePrice(s.st.claudeModel);
    const Price pr = price ? *price : Price{};
    const auto all = stageTable(true, s.st.qwenMaxTokens);
    const auto outs = boundedOutputs();
    Json stages = Json::array();
    double song = 0, album = 0;
    std::map<std::string, Json> rows;
    for (const auto& st : all) {
        Json r = Json::object();
        r["key"] = st.key;
        r["title"] = st.title;
        r["lane"] = std::string(orch::campaignLaneName(st.lane));
        r["max_output_tokens"] = st.maxOutputTokens;
        r["repair_turns"] = st.repairTurns;
        double perTurn = 0;
        std::int64_t inputBound = 0;
        if (st.lane != orch::CampaignLane::Offline) {
            orch::CampaignStepContext c;
            c.campaign = "preflight";
            c.brief = orch::CampaignBrief{kBriefId, s.st.brief};
            c.stage = st;
            c.outputs = outs;
            c.turn = 1 + st.repairTurns;
            for (int i = 0; st.repairTurns > 0 && i < static_cast<int>(orch::kMaxCampaignReasons); ++i) c.repairReasons.push_back(std::string(200, 'x'));
            const auto req = buildRequest(s, c);
            inputBound = ai::estimateInputTokensUpperBound(req) + 400;
            if (st.lane == orch::CampaignLane::Claude) perTurn = worstUsd(req, pr);
        }
        r["input_bound_tokens"] = inputBound;
        r["worst_usd_per_turn"] = perTurn;
        const double total = perTurn * (1 + st.repairTurns);
        r["worst_usd"] = total;
        if (st.key == "AB") album = total;
        else song += total;
        rows[st.key] = r;
    }
    const double remaining = std::max(0.0, cap - committed);
    const double allowance = std::min(budget, remaining);
    pf.stopLine = kStopShare * allowance;
    Json reasons = Json::array();
    // MG-1079 T029 (FR-006): every limit decision in integer micro-USD (worst cases rounded up).
    const std::int64_t songM = worstMicrosOf(song), albumM = worstMicrosOf(album), stopM = usdMicros(pf.stopLine), capM = usdMicros(cap),
                       committedM = usdMicros(committed);
    if (!price) reasons.push(Json("no confirmed official price for " + s.st.claudeModel));
    if (songM > stopM)
        reasons.push(Json("the song's worst case " + std::to_string(song) + " USD exceeds the stop line " + std::to_string(pf.stopLine) +
                          " USD (80% of the run allowance " + std::to_string(allowance) + " USD)"));
    if (!g_share.amountsUnread && committedM + songM > capM)  // MG-5229: else dryCaps below, with the other fixed limits
        reasons.push(Json("committed " + std::to_string(committed) + " USD plus the song's worst case " + std::to_string(song) +
                          " USD exceeds the hard cap " + std::to_string(cap) + " USD"));
    Json aj = Json::object();
    aj["requested"] = albumRequested;
    aj["worst_usd"] = album;
    std::string albumReason;
    if (albumFixed) {
        pf.album = *albumFixed;
        albumReason = "decided when the campaign was created (resume)";
    } else if (!albumRequested) {
        albumReason = "switched off (--album no)";
    } else if (songM + albumM > stopM) {
        albumReason = "the song and the album bible together would pass the stop line";
    } else if (committedM + songM + albumM > capM) {
        albumReason = "the song and the album bible together would pass the hard cap";
    } else {
        pf.album = true;
        albumReason = "fits under the stop line and the hard cap" + std::string(g_share.amountsUnread ? ", if enough is left in the share" : "");
    }
    const double runWorst = song + (pf.album ? album : 0.0);
    Json fixedLimits = Json::object();
    if (g_share.amountsUnread) {  // MG-5229 FR-005: no amount is given, also not 0
        fixedLimits = dryCaps("claude", runWorst, mock, reasons);
        if (const std::string why = aboveAllowance(runWorst); !why.empty()) reasons.push(Json(why));
    }
    pf.accepted = reasons.asArray().empty();
    aj["included"] = pf.album;
    aj["reason"] = albumReason;
    pf.stages = stageTable(pf.album, s.st.qwenMaxTokens);
    for (const auto& st : pf.stages) stages.push(rows[st.key]);
    Json& j = pf.json;
    j["schema"] = "mg.real.production.preflight/1";
    j["mock"] = mock;
    j["hard_cap_usd"] = kHardCapUsd;
    j["cap_usd"] = cap;
    if (g_share.amountsUnread) {
        for (const auto& [k, v] : fixedLimits.asObject()) j[k] = v;
        j["allowance_note"] = "at most; less when less is left in the share";  // of allowance_usd and stop_line_usd
    } else {
        j["committed_usd"] = committed;
        j["remaining_usd"] = remaining;
    }
    j["budget_usd"] = budget;
    j["allowance_usd"] = allowance;
    j["stop_line_usd"] = pf.stopLine;
    j["stop_rule"] = "no Claude request is reserved once 80% of the run allowance would be passed; the song is then finished offline";
    j["claude_model"] = s.st.claudeModel;
    j["qwen_model"] = s.st.qwenModel;
    j["price_source"] = kPriceSource;
    j["claude_song_worst_usd"] = song;
    j["claude_worst_usd"] = runWorst;
    j["album"] = aj;
    j["stages"] = stages;
    j["prompt_version"] = kPromptVersion;
    j["verdict"] = pf.accepted ? "accepted" : "refused";
    j["reasons"] = reasons;
    if (g_share.allowanceMicros) j["limits"] = limitReport();  // MG-1079 T026 (FR-005): only with --allowance-usd
    j["utc"] = nowUtc();
    return pf;
}

void printPreflight(const Preflight& pf) {
    const Json& j = pf.json;
    std::printf("MG-642 production preflight%s\n", j["mock"].asBool() ? " (mock)" : "");
    if (j.contains("recorded_amounts"))
        std::printf("  hard cap %.6f USD, cap %.6f; %s\n", j["hard_cap_usd"].asDouble(), j["cap_usd"].asDouble(), j["note"].asString().c_str());
    else
        std::printf("  hard cap %.6f USD, cap %.6f, committed %.6f, remaining %.6f\n", j["hard_cap_usd"].asDouble(), j["cap_usd"].asDouble(),
                    j["committed_usd"].asDouble(), j["remaining_usd"].asDouble());
    const bool unread = j.contains("recorded_amounts");
    std::printf(unread ? "  run allowance at most %.6f USD, stop line (80%%) at most %.6f USD; less when less is left in the share\n"
                       : "  run allowance %.6f USD, stop line (80%%) %.6f USD\n", j["allowance_usd"].asDouble(), j["stop_line_usd"].asDouble());
    std::printf("  %-5s %-7s %7s %6s %12s %12s  %s\n", "stage", "lane", "max_out", "repair", "worst/turn", "worst", "title");
    for (const auto& r : j["stages"].asArray())
        std::printf("  %-5s %-7s %7lld %6lld %12.6f %12.6f  %s\n", r["key"].asString().c_str(), r["lane"].asString().c_str(),
                    static_cast<long long>(r["max_output_tokens"].asInt()), static_cast<long long>(r["repair_turns"].asInt()),
                    r["worst_usd_per_turn"].asDouble(), r["worst_usd"].asDouble(), r["title"].asString().c_str());
    std::printf("  Claude worst case: song %.6f USD, album bible %.6f USD (%s: %s)\n", j["claude_song_worst_usd"].asDouble(),
                j["album"]["worst_usd"].asDouble(), j["album"]["included"].asBool() ? "included" : "left out", j["album"]["reason"].asString().c_str());
    if (j.contains("limits")) {
        const Json& l = j["limits"];
        const std::string spent = l["share_spent_usd"].asString();
        std::printf("  limits: cumulative cap %s USD, allowance %s, share spent %s%s, run spent %s USD, run reserved %s USD\n",
                    l["cap_cumulative_usd"].asString().c_str(), l["allowance_usd"].asString().c_str(), spent.c_str(), g_share.amountsUnread ? "" : " USD",
                    l["run_spent_usd"].asString().c_str(), l["run_reserved_usd"].asString().c_str());
    }
    std::printf("  verdict: %s\n", verdictLine(j["verdict"].asString(), unread).c_str());
    for (const auto& r : j["reasons"].asArray()) std::printf("    - %s\n", r.asString().c_str());
    std::fflush(stdout);
}

// ---------------- scripted mocks (`--mock yes`, tests only; never real evidence) ----------------
const char* kMockPlan = R"MGL(MGL 1
COMPOSITION "Mock lantern opener"
KEY D_MAJOR
TEMPO 116
METER 4/4
SECTION INTRO 4 BARS { TYPE INTRO; ENERGY 0.3; HARMONY verse }
SECTION VERSE 8 BARS { TYPE VERSE; ENERGY 0.5; HARMONY verse }
SECTION CHORUS 8 BARS { TYPE CHORUS; ENERGY 0.8; HARMONY chorus }
SECTION VERSE2 8 BARS { TYPE VERSE; ENERGY 0.55; HARMONY verse }
SECTION CHORUS2 8 BARS { TYPE CHORUS; ENERGY 0.9; HARMONY chorus }
SECTION OUTRO 4 BARS { TYPE OUTRO; ENERGY 0.3; HARMONY chorus }
HARMONY verse { D | A | Bm | G }
HARMONY chorus { G | A | D | D }
THEME HOOK { MOTIF B4 D5 G4 B4 C#5 E5 A4 C#5 D5 F#5 A5 F#5 D5 R; RHYTHM 1/4 1/4 1/4 1/4 1/4 1/4 1/4 1/4 1/4 1/4 1/4 1/4 1/2 1/2 }
TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER E1..E3 }
TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER D3..D5 }
TRACK LEAD { ROLE LEAD; THEME HOOK; SECTIONS CHORUS, CHORUS2; REGISTER G4..A5 }
TRACK DRUMS { ENGINE drums_rock; ROLE DRUMS; IN INTRO { MUTE } }
)MGL";
std::string mockAltPlan() {
    std::string p = kMockPlan;
    const std::string from = "MOTIF B4 D5 G4 B4 C#5 E5 A4 C#5 D5 F#5 A5 F#5 D5 R";
    const std::string to = "MOTIF D5 B4 G4 B4 E5 C#5 A4 C#5 F#5 A5 F#5 D5 D5 R";
    p.replace(p.find(from), from.size(), to);
    return p;
}

struct MockState {
    std::atomic<int> calls{0};
    State* run = nullptr;
    std::string script = "ok";  // ok | ab-truncated | ab-truncated-parsable (MG-1079: the album bible stops at max_tokens)
    std::unique_ptr<ai::ModelProvider> judge = orch::makeMockJudge(orch::MockJudgeKind::Consistent);
};

class MockStageAdapter : public ai::ModelProvider {
public:
    MockStageAdapter(ai::ProviderKind kind, std::shared_ptr<MockState> s) : kind_(kind), s_(std::move(s)) {}
    std::string name() const override { return kind_ == ai::ProviderKind::Claude ? "scripted-claude-mock" : "scripted-local-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        // The real adapters' capabilities (the local adapter has no structured output, as LM Studio's chain).
        return kind_ == ai::ProviderKind::Claude ? ai::claudeCapabilities() : ai::localCompatibleCapabilities(false);
    }
    void cancel() override {}
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        ++g_spy.adapterSends;
        recordRequest(r);
        ++s_->calls;
        const std::string stage = s_->run ? s_->run->stage : std::string();
        ai::StructuredResponse out;
        out.providerName = name();
        out.providerKind = kind_;
        out.isMock = true;
        out.model = r.model;
        out.ok = true;
        out.requestId = "mock-" + std::to_string(s_->calls.load());
        out.usage.inputTokens = 100;
        out.usage.outputTokens = 20;
        out.usage.reported = true;
        out.stopReason = ai::StopReason::EndTurn;
        out.stopReasonRaw = "end_turn";
        const std::string user = r.turns.empty() ? std::string() : r.turns.front().text;
        if (stage == "S0") {
            out.text = R"({"schema":"mg.lab.song_spec/1","title":"Mock lantern opener","mood":["bright"],"tempo":116,"key":"D_MAJOR","meter":"4/4",)"
                       R"("form":[{"name":"INTRO","type":"INTRO","bars":4,"energy":0.3,"texture_change":"pad only"},{"name":"VERSE","type":"VERSE","bars":8,"energy":0.5,"texture_change":"bass enters"},)"
                       R"({"name":"CHORUS","type":"CHORUS","bars":8,"energy":0.8,"texture_change":"hook enters"}],"harmony":[{"section_type":"VERSE","loop":"I | V | vi | IV","bars":4}],)"
                       R"J("hook_words":"rising four-bar hook, scripted mock","parts":[]})J";
        } else if (stage == "S1") {
            out.text = kMockPlan;
        } else if (stage == "S2") {
            out.text = mockAltPlan();
        } else if (stage == "S5a") {
            out.text = R"({"findings":[{"facts":["F1"],"problem":"scripted mock finding","change":"scripted mock change"}]})";
        } else if (stage == "S5b") {
            // Cite the first flagged fact (a "F<n> !" line) with a PAD register move; no flagged fact: no change.
            std::string fact;
            for (std::size_t p = user.find(" ! "); p != std::string::npos && fact.empty(); p = user.find(" ! ", p + 1)) {
                std::size_t b = user.rfind('\n', p);
                b = b == std::string::npos ? 0 : b + 1;
                const std::string id = user.substr(b, p - b);
                if (!id.empty() && id[0] == 'F' && id.size() <= 3) fact = id;
            }
            out.text = fact.empty() ? std::string(R"({"schema":"mg.critic.mgl_diff/1","base_revision":"s4","changes":[]})")
                                    : R"({"schema":"mg.critic.mgl_diff/1","base_revision":"s4","changes":[{"op":"replace","statement":"TRACK PAD",)"
                                      R"("new":"TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER A3..A5 }","evidence":[")" +
                                          fact + R"("],"expected":"scripted mock expectation"}]})";
        } else if (stage == "S7a" || stage == "S7b") {
            auto j = s_->judge->send(r);
            out.text = j.text;
        } else if (stage == "AB") {
            out.text = R"({"schema":"mg.album.bible/1","title":"Mock lantern EP","concept":"scripted mock","tempo_band":[96,124],"key_set":["D_MAJOR"],"motifs":[]})";
            if (s_->script == "ab-truncated" || s_->script == "ab-truncated-parsable") {
                // Cut at the output limit: a plain cut, or a cut after a complete object that still parses.
                if (s_->script == "ab-truncated") out.text = out.text.substr(0, 60);
                out.stopReason = ai::StopReason::MaxTokens;
                out.stopReasonRaw = "max_tokens";
                out.usage.outputTokens = 4096;
            }
        } else {
            out.text = "scripted mock: no script for this stage";
        }
        return out;
    }

private:
    ai::ProviderKind kind_;
    std::shared_ptr<MockState> s_;
};

std::optional<std::pair<orch::CampaignPoint, std::string>> parseStopAt(const QString& v) {
    const int colon = v.indexOf(':');
    if (colon <= 0) return std::nullopt;
    const QString p = v.left(colon);
    orch::CampaignPoint pt;
    if (p == "before_send") pt = orch::CampaignPoint::BeforeSend;
    else if (p == "after_send") pt = orch::CampaignPoint::AfterSend;
    else if (p == "after_result") pt = orch::CampaignPoint::AfterResult;
    else return std::nullopt;
    return std::make_pair(pt, v.mid(colon + 1).toStdString());
}

Json readJsonFile(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return Json();
    return parseOr(f.readAll().toStdString());
}

}  // namespace prod

constexpr const char* kProductionMockNote =
    "mock run (scripted Claude and Qwen adapters through the provider factory's test seam): not a real model result, never "
    "real evidence";

// MG-4538: the person gives up a held request. That needs no approval, no lane and no key, and sends nothing.
bool givesUpHeldRequest(const Args& a) { return !a.get("resolve").isEmpty() && a.get("choice") == "abandon"; }

int recordHeldDecision(orch::BatchCampaign& campaign, const std::string& campaignId, const Args& a) {
    const QString choice = a.get("choice");
    if (choice != "abandon" && choice != "retry") return 2;
    const auto st = campaign.resolve(campaignId, a.get("resolve").toStdString(),
                                     choice == "retry" ? orch::CampaignChoice::Retry : orch::CampaignChoice::Abandon, ws::Actor::user(),
                                     a.get("acknowledge-duplicate-charge") == "yes");
    std::printf("resolve %s: %s\n", qPrintable(choice),
                st.ok() ? "recorded" : ai::boundedRedacted(st.error().code + " " + st.error().message, ai::kRecordTextBytes).c_str());
    return st.ok() ? 0 : 3;
}

int giveUpHeldRequest(const QString& workDir, const Args& a) {
    const Json saved = prod::readJsonFile(QDir(workDir).filePath("production.json"));
    const std::string campaignId = saved.isObject() ? saved["campaign"].asString() : std::string();
    const QString dbPath = QDir(workDir).filePath("song.sqlite");
    if (campaignId.empty() || !QFileInfo::exists(dbPath)) {
        std::fprintf(stderr, "resolve abandon: --work holds no campaign; nothing was changed or sent\n");
        return 3;
    }
    auto opened = ws::SqliteWorkspaceStore::open(dbPath.toStdString());
    if (!opened.ok()) {
        std::fprintf(stderr, "resolve abandon: workspace: %s\n", opened.error().code.c_str());
        return 4;
    }
    const std::unique_ptr<ws::SqliteWorkspaceStore> store = std::move(opened).take();
    ws::IdGenerator ids;
    auto songR = ws::WorkspaceService::open(*store, ids);
    if (!songR.ok()) {
        std::fprintf(stderr, "resolve abandon: workspace: %s\n", songR.error().code.c_str());
        return 4;
    }
    ws::WorkspaceService song = std::move(songR).take();
    ws::DirectBudgetPort port(*store, ids);
    orch::BatchCampaign campaign(song, port, ids);
    return recordHeldDecision(campaign, campaignId, a);
}

int cmdProduction(const Args& a) {
    using namespace prod;
    const QString outDir = a.get("out"), workDir = a.get("work");
    if (outDir.isEmpty() || workDir.isEmpty()) return 2;
    const bool mock = a.get("mock") == "yes";
    const bool dryRun = a.get("dry-run") == "yes";
    // Test seams exist only in mock mode.
    for (const char* seam : {"stop-at", "mock-script", "mock-claude-limit-usd"})
        if (!mock && !a.get(seam).isEmpty()) {
            std::fprintf(stderr, "usage: --%s needs --mock yes (tests only)\n", seam);
            return 2;
        }
    const QString mockScript = a.get("mock-script", "ok");
    if (mock && mockScript != "ok" && mockScript != "ab-truncated" && mockScript != "ab-truncated-parsable") return 2;
    std::optional<std::pair<orch::CampaignPoint, std::string>> stopAt;
    if (!a.get("stop-at").isEmpty()) {
        stopAt = parseStopAt(a.get("stop-at"));
        if (!stopAt) return 2;
    }
    // MG-2519: the person's explicit choice to finish a stopped run offline (only "yes"; nothing is sent for it).
    const bool finishOfflineChosen = a.get("finish-offline") == "yes";
    if (!dryRun && givesUpHeldRequest(a)) return giveUpHeldRequest(workDir, a);  // MG-4538: a used-up cap cannot block it
    QDir().mkpath(outDir);

    auto state = std::make_shared<State>();
    Settings& st = state->st;
    st.brief = a.get("brief", kDefaultBrief).toStdString();
    st.durationSeconds = a.dbl("duration", 200.0);
    st.claudeModel = a.get("claude-model", kProductionClaudeModel).toStdString();
    st.qwenModel = a.get("qwen-model", kQwenModel).toStdString();
    st.seeds = std::clamp(a.num("seeds", 2), 1, 3);
    st.outDir = outDir;
    if (st.brief.empty() || st.brief.size() > orch::kMaxCampaignBriefBytes) return 2;
    const std::string label = a.get("label", "mg642-song").toStdString();
    const QString spendFile = g_share.spendFile;  // chore C15: the share's spend file on the key-ring route
    const double cap = g_share.cap;
    const double budget = std::max(0.0, a.dbl("budget", kDefaultBudgetUsd));
    const bool albumRequested = a.get("album", "auto") != "no";
    state->targetPrefix = std::string("MG-642/production") + (mock ? "/mock" : "");

    const QString statePath = QDir(workDir).filePath("production.json");
    const Json saved = readJsonFile(statePath);
    std::optional<bool> albumFixed;
    if (saved.isObject() && saved["album"].isBool()) albumFixed = saved["album"].asBool();

    const double committedBefore = spendTotal(spendFile);
    Preflight pf = preflight(*state, cap, committedBefore, budget, albumRequested, albumFixed, mock);
    if (dryRun) pf.json["dry_run"] = true;  // MG-5356: a run writes this file too, without the mark
    writeFile(QDir(outDir).filePath("preflight.json"), pf.json.dump());
    printPreflight(pf);
    if (dryRun) return pf.accepted ? 0 : 3;

    Json summary = Json::object();
    summary["schema"] = "mg.real.production.summary/1";
    summary["command"] = "production";
    summary["mock"] = mock;
    summary["note"] = mock ? kProductionMockNote : kRealNote;
    summary["approval"] = approvalText();
    summary["claude_model"] = st.claudeModel;
    summary["qwen_model"] = st.qwenModel;
    summary["cap_usd"] = cap;
    summary["committed_before_usd"] = committedBefore;
    summary["stop_line_usd"] = pf.stopLine;
    summary["preflight_verdict"] = pf.json["verdict"];
    summary["prompt_version"] = kPromptVersion;
    auto mockState = std::make_shared<MockState>();
    mockState->run = state.get();
    mockState->script = mockScript.toStdString();
    auto finishSummary = [&](int code) {
        summary["committed_after_usd"] = spendTotal(spendFile);
        if (mock) summary["mock_adapter_calls"] = mockState->calls.load();
        summary["exit"] = code;
        summary["utc"] = nowUtc();
        writeFile(QDir(outDir).filePath("summary.json"), summary.dump());
        std::printf("production: exit %d (see %s)\n", code, qPrintable(QDir(outDir).filePath("summary.json")));
        return code;
    };
    if (!pf.accepted) {
        summary["error"] = "refused by the preflight; nothing was created or sent";
        return finishSummary(3);
    }

    // Lanes: one chain per provider, wire guard innermost, a wire log per lane.
    Args wa = a;
    ChainBuilder cbClaude;
    cbClaude.provider = "claude";
    cbClaude.model = st.claudeModel;
    cbClaude.maxTokens = 16384;
    cbClaude.effort = a.get("effort", "medium");
    cbClaude.timeoutSeconds = a.num("timeout", 600);
    cbClaude.wire = makeWire(wa, "claude", st.claudeModel, outDir);
    cbClaude.wire->wireLog = QDir(outDir).filePath("wire-claude.jsonl");
    cbClaude.wire->cap = cap;
    ChainBuilder cbQwen;
    cbQwen.provider = "local";
    cbQwen.model = st.qwenModel;
    cbQwen.maxTokens = st.qwenMaxTokens;
    cbQwen.timeoutSeconds = a.num("local-timeout", 900);
    cbQwen.localEndpoint = QStringLiteral("http://127.0.0.1:%1/v1").arg(localPortOf(a.get("local-url", "http://127.0.0.1:1234")));
    cbQwen.wire = makeWire(wa, "local", st.qwenModel, outDir);
    cbQwen.wire->wireLog = QDir(outDir).filePath("wire-qwen.jsonl");
    state->claudeWire = cbClaude.wire;
    state->qwenWire = cbQwen.wire;
    if (mock) {
        auto builder = [mockState](const qt::AdapterSpec& s) -> std::unique_ptr<ai::ModelProvider> { return std::make_unique<MockStageAdapter>(s.kind, mockState); };
        cbClaude.factory.setAdapterBuilder(builder);
        cbQwen.factory.setAdapterBuilder(builder);
    }
    if (!cbClaude.init(a.get("key-file"))) {
        summary["error"] = "blocked: " + cbClaude.error;
        return finishSummary(3);
    }
    if (!cbQwen.init({})) {
        summary["error"] = "blocked: " + cbQwen.error;
        return finishSummary(3);
    }

    // Durable song workspace (campaign events and the budget ledger) in --work.
    QDir().mkpath(workDir);
    const QString dbPath = QDir(workDir).filePath("song.sqlite");
    const bool fresh = !QFileInfo::exists(dbPath);
    if (mock && !saved.isObject()) {  // MG-4538: marked before the campaign exists, so a stop here leaves no unmarked folder
        Json mark = Json::object();
        mark["mock"] = true;
        if (!writeFile(statePath, mark.dump())) return finishSummary(4);
    }
    auto opened = ws::SqliteWorkspaceStore::open(dbPath.toStdString());
    if (!opened.ok()) {
        summary["error"] = "workspace: " + opened.error().code;
        return finishSummary(4);
    }
    std::unique_ptr<ws::SqliteWorkspaceStore> store = std::move(opened).take();
    ws::IdGenerator ids;
    auto songR = fresh ? ws::WorkspaceService::create(*store, "MG-642 real song production", ids) : ws::WorkspaceService::open(*store, ids);
    if (!songR.ok()) {
        summary["error"] = "workspace: " + songR.error().code;
        return finishSummary(4);
    }
    ws::WorkspaceService song = std::move(songR).take();
    const std::string budgetLabel = std::string(orch::kCampaignBudgetPrefix) + label;
    const double remainingUnderCap = cap - committedBefore;
    auto claudeChainR = cbClaude.build(remainingUnderCap, store.get(), budgetLabel, "claude");
    auto qwenChainR = cbQwen.build(0.0, store.get(), budgetLabel, "qwen");
    if (!claudeChainR.ok() || !qwenChainR.ok()) {
        summary["error"] = "chain: " + (claudeChainR.ok() ? qwenChainR.error().code : claudeChainR.error().code);
        return finishSummary(3);
    }
    std::unique_ptr<qt::ProviderChain> claudeChain = std::move(claudeChainR).take();
    std::unique_ptr<qt::ProviderChain> qwenChain = std::move(qwenChainR).take();
    Json layers = Json::array();
    for (const auto& l : claudeChain->layers()) layers.push(Json(l));
    summary["claude_chain_layers"] = layers;
    TruncationGuard claudeCut(*claudeChain, *state), qwenCut(*qwenChain, *state);
    auto bind = [](qt::ProviderChain& ch, ai::ModelProvider& top) {
        orch::CampaignLaneBinding b;
        b.provider = &top;
        b.reservationFor = [&ch](const ai::StructuredRequest& r) { return ch.reservationFor(r); };
        b.adoptReservation = [&ch](const ws::ProviderAttemptId& id) { return ch.adoptReservation(id); };
        b.settlePending = [&ch] { return ch.settlePending(); };
        return b;
    };
    orch::CampaignLanes lanes;
    lanes.claude = bind(*claudeChain, claudeCut);
    lanes.qwen = bind(*qwenChain, qwenCut);
    ws::DirectBudgetPort port(*store, ids);
    orch::BatchCampaign campaign(song, port, ids);

    // Create once (production.json names the campaign), then every process resumes it.
    std::string campaignId = saved.isObject() ? saved["campaign"].asString() : std::string();
    Json workState = saved.isObject() ? saved : Json::object();
    if (campaignId.empty()) {
        orch::CampaignSpec spec;
        spec.label = label;
        spec.briefs = {orch::CampaignBrief{kBriefId, st.brief}};
        spec.stages = pf.stages;
        const double limitUsd = mock && !a.get("mock-claude-limit-usd").isEmpty() ? a.dbl("mock-claude-limit-usd", pf.stopLine) : pf.stopLine;
        spec.limits.maxCostMicros = std::max<std::int64_t>(1, static_cast<std::int64_t>(std::floor(limitUsd * 1e6)));
        spec.claudeLimits = spec.limits;
        auto created = campaign.create(spec);
        if (!created.ok()) {
            summary["error"] = ai::boundedRedacted("campaign: " + created.error().code + " " + created.error().message, ai::kRecordTextBytes);
            return finishSummary(4);
        }
        campaignId = created.value();
        workState = Json::object();
        workState["campaign"] = campaignId;
        if (mock) workState["mock"] = true;  // MG-4538: a file without it belongs to a real run
        workState["label"] = label;
        workState["album"] = pf.album;
        workState["stop_line_usd"] = pf.stopLine;
        workState["limit_usd"] = limitUsd;
        workState["created_utc"] = nowUtc();
        writeFile(statePath, workState.dump());
    }
    summary["campaign_id"] = campaignId;
    summary["campaign_limit_usd"] = workState["limit_usd"];

    // The person's decision to send a held request again (never automatic; giving it up was handled above).
    if (!a.get("resolve").isEmpty()) return recordHeldDecision(campaign, campaignId, a);

    orch::CampaignStageHandler handler;
    handler.request = [state](const orch::CampaignStepContext& c) { return buildRequest(*state, c); };
    handler.check = [state](const orch::CampaignStepContext& c, std::string_view reply) { return checkReply(*state, c, reply); };
    handler.offline = [state](const orch::CampaignStepContext& c) { return offlineStage(*state, c); };
    orch::CampaignStopHook hook;
    if (stopAt) hook = [stopAt](orch::CampaignPoint p, std::string_view step) { return p == stopAt->first && step == stopAt->second; };
    // MG-2519: with the finish-offline choice the run stops at its first before-send point, so nothing is sent or resent.
    if (finishOfflineChosen) hook = [](orch::CampaignPoint p, std::string_view) { return p == orch::CampaignPoint::BeforeSend; };
    const auto before = qt::transportCounters();
    const auto t0 = std::chrono::steady_clock::now();
    auto report = campaign.run(campaignId, lanes, handler, hook);
    summary["wall_ms"] = static_cast<std::int64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count());
    summary["transport_attempts_delta"] = static_cast<std::int64_t>(qt::transportCounters().attempts - before.attempts);
    if (!report.ok()) {
        summary["error"] = ai::boundedRedacted("campaign run: " + report.error().code + " " + report.error().message, ai::kRecordTextBytes);
        return finishSummary(4);
    }
    summary["campaign"] = report.value().toJson();
    const std::string stop = report.value().stop;

    // Campaign view (reservations, per-lane totals), held requests, stage states.
    auto view = campaign.view(campaignId);
    std::string briefState;
    std::map<std::string, std::string> stageState;
    Json held = Json::array();
    if (view.ok()) {
        writeFile(QDir(outDir).filePath("campaign-view.json"), view.value().toJson().dump());
        for (const auto& b : view.value().briefs) {
            briefState = b.state;
            for (const auto& sv : b.steps) stageState[sv.stage] = sv.state;
        }
        for (const auto& p : view.value().pending) {
            Json h = Json::object();
            h["request"] = p.request;
            h["step"] = p.step;
            h["reason"] = p.reason;
            h["dispatched"] = p.dispatched;
            h["billable"] = p.billable;
            h["acknowledgement_required"] = p.acknowledgementRequired;
            h["explanation"] = p.explanation;
            h["resolve"] = "real_validation production ... --resolve " + p.request + " --choice abandon|retry" +
                           (p.acknowledgementRequired ? " (retry needs --acknowledge-duplicate-charge yes)" : "");
            held.push(h);
        }
        Json tot = Json::object();
        auto usageJ = [](const ws::BudgetUsage& u) {
            Json x = Json::object();
            x["requests"] = u.requests;
            x["input_tokens"] = u.inputTokens;
            x["output_tokens"] = u.outputTokens;
            x["known_cost_usd"] = static_cast<double>(u.knownCostMicros) / 1e6;
            x["open"] = u.openAttempts;
            x["uncertain"] = u.uncertainAttempts;
            return x;
        };
        tot["claude"] = usageJ(view.value().claude);
        tot["qwen"] = usageJ(view.value().qwen);
        tot["session"] = usageJ(view.value().session);
        summary["campaign_totals"] = tot;
    }
    summary["brief_state"] = briefState;
    summary["held"] = held;

    // Stage records and guards (from the stage evidence the handler wrote when each output was accepted).
    Json stagesOut = Json::array();
    for (const auto& s : pf.stages) {
        Json x = Json::object();
        x["key"] = s.key;
        x["title"] = s.title;
        x["lane"] = std::string(orch::campaignLaneName(s.lane));
        x["state"] = stageState.count(s.key) ? stageState[s.key] : std::string("pending");
        const Json ev = readJsonFile(QDir(outDir).filePath("stages/" + QString::fromStdString(s.key) + ".json"));
        if (ev.isObject() && ev["usable"].isBool()) x["usable"] = ev["usable"];
        stagesOut.push(x);
    }
    Json stj = Json::object();
    stj["mock"] = mock;
    stj["stages"] = stagesOut;
    const Json s6 = readJsonFile(QDir(outDir).filePath("stages/S6.json"));
    const Json s4 = readJsonFile(QDir(outDir).filePath("stages/S4.json"));
    // Guards per candidate id (from S6 when it ran, else S4).
    Json guardsById = Json::object();
    const Json& cands = s6.isObject() ? s6["candidates"] : s4["candidates"];
    if (cands.isArray())
        for (const auto& c : cands.asArray())
            if (c["id"].isString()) guardsById[c["id"].asString()] = c["guards"];
    stj["guards"] = guardsById;
    stj["guards_note"] = "guards are alarms, not quality judgements; only the owner's blind listening judges quality";
    writeFile(QDir(outDir).filePath("stages.json"), stj.dump());

    // The song: exported by S8, or finished offline from the last accepted plan when the campaign stopped on the budget
    // or the brief is held, failed or abandoned (announced, never silent). An interruption is resumed instead,
    // or finished offline by the person's explicit --finish-offline yes (MG-2519; offered in song.offer).
    Json songJ = Json::object();
    const bool exportedByCampaign = stageState["S8"] == "decided";
    std::string planText;
    if (!exportedByCampaign) {
        QFile plan(QDir(outDir).filePath("stages/S1.json"));
        if (plan.open(QIODevice::ReadOnly)) planText = plan.readAll().toStdString();
    }
    const orch::StopFinish finish = orch::decideStopFinish(
        {stop, briefState, !planText.empty() && stageState["S1"] == "decided", exportedByCampaign, finishOfflineChosen});
    if (finish.source == "campaign") {
        songJ["source"] = "campaign";
        songJ["export"] = readJsonFile(QDir(outDir).filePath("stages/S8.json"));
    } else if (finish.finishOffline) {
        Json files = Json::array();
        auto ex = exportSong(*state, planText, 1, "offline_finish", files);
        if (ex.ok()) {
            songJ["source"] = "offline_finish";
            songJ["files"] = files;
            songJ["announcement"] = finish.announcement;
        } else {
            songJ["source"] = "none";
            songJ["announcement"] = (finish.reason == "run_stopped" ? std::string("The run was stopped and you chose to finish offline")
                                                                     : "The campaign stopped because " + finish.why) +
                                    "; the accepted plan did not compile (" +
                                    ai::boundedRedacted(ex.error().message, ai::kRecordTextBytes) + ").";
        }
    } else {
        songJ["source"] = "none";
        songJ["announcement"] = finish.announcement;
    }
    if (!finish.offer.empty()) songJ["offer"] = finish.offer;
    // One commit of the song into the durable workspace (main); a resume reuses the recorded revision.
    if (songJ["source"].asString() != "none") {
        if (workState["committed_revision"].isString() && workState["committed_source"].asString() == songJ["source"].asString()) {
            songJ["committed_revision"] = workState["committed_revision"];
        } else {
            std::optional<Composition> score = state->exported;
            if (!score) {
                auto loaded = loadProject(QDir(outDir).filePath("song/song.mgproj").toStdString());
                if (loaded.ok()) score = loaded.value();
            }
            auto bridge = ws::DocumentBridge::attach(song, "main");
            if (score && bridge.ok()) {
                auto committed = bridge.value().edit(*score, "MG-642 production: " + songJ["source"].asString() + (mock ? " (mock)" : ""));
                if (!committed.ok()) songJ["commit_note"] = committed.error().code;
            }
            if (auto head = song.snapshot("main"); head.ok()) {
                songJ["committed_revision"] = head.value().revision.id.str();
                songJ["score_hash"] = head.value().revision.scoreHash;
                workState["committed_revision"] = songJ["committed_revision"];
                workState["committed_source"] = songJ["source"];
                writeFile(statePath, workState.dump());
            }
        }
    }
    summary["song"] = songJ;
    if (stj["guards"].isObject()) summary["guards"] = stj["guards"];
    if (!state->truncated.empty()) {
        Json tr = Json::array();
        for (const auto& [stage, code] : state->truncated) {
            Json t = Json::object();
            t["stage"] = stage;
            t["code"] = code;
            tr.push(t);
        }
        summary["truncated"] = tr;
    }
    if (stageState["AB"] == "decided") {
        const Json ab = readJsonFile(QDir(outDir).filePath("stages/AB.json"));
        if (ab["usable"].asBool()) writeFile(QDir(outDir).filePath("album-bible.json"), ab["bible"].dump());
        summary["album_bible"] = ab["usable"].asBool() ? "written to album-bible.json" : "not usable (see stages/AB.json)";
    }
    Json lanesJ = Json::object();
    auto laneJ = [](const WireState& w, const QString& log) {
        Json x = Json::object();
        x["sends"] = w.sends;
        x["charged_usd_this_process"] = w.chargedThisRun;
        x["input_tokens"] = w.input;
        x["output_tokens"] = w.output;
        x["reasoning_tokens"] = w.reasoning;
        x["halted"] = w.halted;
        x["halt_reason"] = w.haltReason;
        x["wire_log_totals"] = wireLogTotals(log);
        return x;
    };
    lanesJ["claude"] = laneJ(*cbClaude.wire, cbClaude.wire->wireLog);
    lanesJ["qwen"] = laneJ(*cbQwen.wire, cbQwen.wire->wireLog);
    summary["lanes"] = lanesJ;
    const bool done = exportedByCampaign && held.asArray().empty() && stop == "completed";
    return finishSummary(done ? 0 : 3);
}

// ---------------- Round 6 shares: argument resolution, run lock, spend-total (chore C15) ----------------
// The studio's key-ring ledger (organisation MidiGenesis, application MidiGenesis Studio; src/cli_ws/studio_host.cpp).
// None with MG_NO_LIVE_CALLS=1 (MG-4741).
QString studioLedgerPath() {
    if (!ai::defaultKeyRingRecordAllowed(qt::kKeyRingCredentialPrefix)) return {};
    const QString base = qEnvironmentVariable("LOCALAPPDATA");
    return base.isEmpty() ? QString() : QDir(base).filePath("MidiGenesis/MidiGenesis Studio/keyring-ledger.json");
}
QString shareFileFor(const QString& ledger, const std::string& share) {
    return QDir(QFileInfo(ledger).absolutePath()).filePath(QString::fromStdString("r6-share-" + share + ".jsonl"));
}
QString balanceFileFor(const QString& ledger) { return QDir(QFileInfo(ledger).absolutePath()).filePath("r6-opening-balance.jsonl"); }
double shareCapOf(const std::string& share) {
    if (g_profile) {  // MG-1079b: a profile's shares replace the compiled research/engineering shares
        const auto it = g_profile->shares.find(share);
        return it == g_profile->shares.end() ? 0.0 : static_cast<double>(it->second.capMicros) / 1e6;
    }
    return share == "research" ? kShareResearchUsd : share == "engineering" ? kShareEngineeringUsd : 0.0;
}

// MG-1079b: reads and parses --budget-profile into g_profile. 0 = none given or accepted; 2 = refused (printed).
int loadBudgetProfile(const Args& a, bool quiet = false) {
    g_profile.reset();
    if (!a.v.count("budget-profile")) return 0;
    QFile f(a.get("budget-profile"));
    if (!f.open(QIODevice::ReadOnly)) {
        if (!quiet) std::fprintf(stderr, "budget.profile_invalid: file: the budget profile cannot be read; nothing was reserved or sent\n");
        g_shareRefusal = "budget.profile_invalid";
        return 2;
    }
    const QByteArray bytes = f.readAll();
    auto p = ai::parseBudgetProfile(std::string_view(bytes.constData(), static_cast<std::size_t>(bytes.size())));
    if (!p.ok()) {
        if (!quiet) std::fprintf(stderr, "%s: %s; nothing was reserved or sent\n", p.error().code.c_str(), p.error().message.c_str());
        g_shareRefusal = "budget.profile_invalid";
        return 2;
    }
    g_profile = std::move(p).take();
    return 0;
}

// MG-4538: a practice run never opens the work folder or the checkpoint of a real run, and a real run never those of a practice
// run; a folder or file without a practice mark counts as real. aisong rebuilds its song project at every start, so a second run
// in the folder must be the same run: the checkpoint that the folder's mark names. Reads only. 0 = go on, 2 = refused.
int runFolderGate(const Args& a, const QString& cmd) {
    if (a.get("dry-run") == "yes" || a.get("preflight") == "yes") return 0;  // these open neither
    const bool mock = a.get("mock") == "yes";
    const QString work = a.get("work", cmd == "fullsong" ? a.get("out") : QString()), checkpoint = a.get("checkpoint");
    auto mixed = [mock](const QString& what, bool practice) {
        if (practice == mock) return false;
        std::fprintf(stderr, "real.practice_mixed: %s belongs to a %s run and this is a %s run; nothing was done. Name another folder or file.\n",
                     what.toStdString().c_str(), practice ? "practice" : "real", mock ? "practice" : "real");
        return true;
    };
    auto firstLine = [](const QString& path) {
        QFile f(path);
        const auto j = f.open(QIODevice::ReadOnly) ? Json::parse(f.readLine().trimmed().toStdString()) : Json::parse("");
        return j.ok() && j.value().isObject() ? j.value() : Json::object();
    };
    if ((cmd == "aisong" || cmd == "bench") && QFileInfo(checkpoint).size() > 0 &&  // fullsong compares all its settings
        mixed(checkpoint, firstLine(checkpoint)["event"].asString() == kPracticeEvent))
        return 2;
    if (cmd == "bench") {
        const QString cells = QDir(a.get("out")).filePath("cells.jsonl");
        if (!a.get("out").isEmpty() && QFileInfo(cells).size() > 0 && mixed(cells, firstLine(cells)["mock"].asBool())) return 2;
    }
    if (work.isEmpty()) return 0;
    const QDir folder(work);
    if (cmd == "production") {
        const QString state = folder.filePath("production.json");
        if (QFileInfo::exists(state) || QFileInfo::exists(folder.filePath("song.sqlite")))
            if (const Json saved = prod::readJsonFile(state); mixed(work, saved.isObject() && saved["mock"].asBool())) return 2;
        return 0;
    }
    const QString project = cmd == "aisong" ? "aisong.sqlite" : cmd == "fullsong" ? "study.sqlite" : "";
    if (project.isEmpty()) return 0;
    bool used = false;
    for (const char* tail : {"", "-wal", "-shm", "-journal"}) used = used || QFileInfo::exists(folder.filePath(project + tail));
    if (!used) return 0;
    const Json mark = prod::readJsonFile(folder.filePath(cmd == "aisong" ? kSongMark : kStudyMark));
    if (mixed(work, mark.isObject() && mark["mock"].asBool())) return 2;
    if (cmd != "aisong") return 0;
    const QString own = mark.isObject() ? QString::fromStdString(mark["checkpoint"].asString()) : QString();
    if (own.isEmpty() || checkpoint.isEmpty() || QFileInfo(checkpoint).size() == 0 || QFileInfo(own) != QFileInfo(checkpoint) ||
        mark["settings"].asString() != songSettings(a)) {
        std::fprintf(stderr, "real.work_folder_used: %s holds the song project of an earlier run, and this start does not continue that run with its "
                             "own --checkpoint and the same song settings; nothing was done. Name a new --work folder; the same --checkpoint replays the saved answers there.\n",
                     work.toStdString().c_str());
        return 2;
    }
    return 0;
}

// MG-5229, MG-5356: a dry run never writes into a folder that holds a run; one with practice answers may use the folder of a practice
// run. A record without a practice mark counts as real. It stands before the backend and the authorization check, which write a refusal
// into the folder. A key check beside the dry run writes result.json, so it needs a folder without any record.
// Reads only. 0 = go on, 2 = refused.
int dryRunFolderGate(const Args& a) {
    const QString outDir = a.get("out");
    if (a.get("dry-run") != "yes" || outDir.isEmpty()) return 0;
    const bool mock = a.get("mock") == "yes" && a.get("preflight") != "yes";
    const QDir folder(outDir);
    bool practiceSeen = false;
    // The request logs come last: they have no mark, so they are practice only beside a record that is.
    for (const char* name : {"result.json", "summary.json", "stages.json", "preflight.json", "cells.jsonl", "cli-cells.jsonl", "cli-usage.jsonl", "study.sqlite",
                             "aisong.sqlite", "wire.jsonl", "wire-claude.jsonl", "wire-qwen.jsonl"}) {
        const QString file = name, path = folder.filePath(file);
        if (!QFileInfo::exists(path)) continue;
        bool practice = practiceSeen;
        if (!file.startsWith("wire")) {
            Json record;
            if (file.endsWith("cells.jsonl") || file == "cli-usage.jsonl") {
                QFile f(path);
                if (f.open(QIODevice::ReadOnly))
                    if (const auto row = Json::parse(f.readLine().trimmed().toStdString()); row.ok()) record = row.value();
            } else {
                record = prod::readJsonFile(file == "study.sqlite" ? folder.filePath(kStudyMark) : file == "aisong.sqlite" ? folder.filePath(kSongMark) : path);
            }
            if (file == "preflight.json" && record.isObject() && (record["dry_run"].asBool() || record["recorded_amounts"].asString() == "not_read"))
                continue;  // the plan of an earlier dry run is no run
            practice = record.isObject() && record["mock"].asBool();
        }
        if (practice && mock) {
            practiceSeen = true;
            continue;
        }
        std::fprintf(stderr, "real.out_holds_run: %s holds the %s of a run; nothing was written. Name another --out folder for the dry run.\n",
                     outDir.toStdString().c_str(), name);
        return 2;
    }
    return 0;
}

// MG-4538: a number that cannot be read is a usage error. It used to become the default: "--prompts 1O" meant every prompt.
// fullsong checks its own numbers, and --seed, --cap and --allowance-usd are checked where they are read.
bool numbersReadable(const Args& a, const QString& cmd) {
    auto bad = [&a](const char* k, const char* want) {
        std::fprintf(stderr, "usage: --%s takes %s (got '%s'); nothing was done\n", k, want, a.get(k).toStdString().c_str());
        return false;
    };
    if (cmd != "fullsong")
        for (const char* k : {"critique-budget", "kill-ms", "kill-send", "kill-tool", "local-timeout", "max-calls", "max-iterations", "max-tokens",
                              "plan-max-tokens", "prompts", "repairs", "timeout", "tool-iterations"})
            if (a.v.count(k) && !strictInt(a, k, 0, 999999999)) return bad(k, "a whole number");
    for (const char* k : {"budget", "duration", "mock-claude-limit-usd"})
        if (a.v.count(k)) {
            bool ok = false;
            const double n = a.get(k).toDouble(&ok);
            if (!ok || !std::isfinite(n) || n < 0) return bad(k, "a number that is not negative");
        }
    if (a.v.count("seeds")) {  // production: how many; bench: a list
        const bool one = cmd == "production";
        const QStringList parts = a.get("seeds").split(',');
        for (const QString& part : parts) {
            const QString p = part.trimmed();
            bool ok = !p.isEmpty() && std::all_of(p.begin(), p.end(), [](QChar c) { return c >= '0' && c <= '9'; });
            if (ok) (void)p.toULongLong(&ok);
            if (!ok || (one && parts.size() != 1)) return bad("seeds", one ? "one whole number" : "whole numbers with commas");
        }
    }
    return true;
}

// 0 = go on; 2 = usage. Resets the per-run state (tests call run() several times in one process).
// MG-1078: the authorization gate. A real (non-mock, non-dry-run, non-offline) run of a command that can
// contact a provider needs --authorization <mg.auth/1 file> matching the command line; a mock run needs one only with
// --require-authorization yes. A given record is always validated (dry runs too) and reported. Exit 3 on refusal,
// before the share, the run lock or any chain. Never prints or copies the approval quote. MG-5239: a real --preflight yes needs a
// record too, since it reads the person's key.
bool g_mayUseClaude = false;  // set by authorizationGate: this command line can lead to a Claude request or reads the Claude key
int authorizationGate(Args& a, const QString& cmd) {
    g_auth = Json();
    g_mayUseClaude = false;
    if (mgrv::contactsNobody(cmd.toStdString())) return 0;  // every other command asks, also one that is added later
    if (mgrv::optionNamesFor(cmd.toStdString()).empty()) return 2;  // not a command
    const auto requireOpt = strictYesNo(a, "require-authorization", false);
    if (!requireOpt) return 2;
    const bool mock = a.get("mock") == "yes";
    // Usage errors come before the authorization: test seams exist only in mock mode (each command refuses them too).
    for (const char* seam : {"stop-at", "mock-script", "mock-claude-limit-usd"})
        if (!mock && !a.get(seam).isEmpty()) return 2;
    for (const char* only : {"now-utc", "vault-prefix", "key-ring-ledger"})  // MG-4538: a real run would pass them over
        if (!mock && a.v.count(only)) {
            std::fprintf(stderr, "usage: --%s is for --mock yes runs only; nothing was done\n", only);
            return 2;
        }
    // MG-1127: a bad --dry-run value is a usage error (exit 2), never read as "not a dry run" (which needs an authorization).
    if (!strictYesNo(a, "dry-run", false)) return 2;
    // MG-4538: provider and model as the command itself reads them. production always builds a Claude lane, from --claude-model;
    // connect contacts Claude unless --claude no.
    const bool production = cmd == "production", connect = cmd == "connect";
    const QString providerArg = a.get("provider", "local");
    if (providerArg != "claude" && providerArg != "local") {  // never counted as local
        std::fprintf(stderr, "usage: --provider claude|local\n");
        return 2;
    }
    // MG-5239: the key check of a real run reads the person's Claude key, whatever else is on the line: a dry run, another provider,
    // --claude no or giving up. So it always needs a Claude record. The CLI backend has no key and no share.
    const bool keyCheck = !mock && !g_cli && a.get("preflight") == "yes";
    const bool claude = keyCheck || production || (connect ? a.get("claude", "yes") != "no" : providerArg == "claude");
    // resolve acts on --choice (default retry): giving up sends nothing; anything else allows the request to be sent again.
    const bool resolve = cmd == "resolve";
    if (resolve && a.get("choice", "retry") != "retry" && a.get("choice") != "abandon") {
        std::fprintf(stderr, "usage: --choice retry|abandon\n");
        return 2;
    }
    if (production && (a.v.count("choice") || a.v.count("resolve"))) {  // both or neither; before any lane is built
        const QString choice = a.get("choice");
        if (a.get("resolve").isEmpty() || (choice != "retry" && choice != "abandon")) {
            std::fprintf(stderr, "usage: --resolve REQUEST-ID --choice retry|abandon\n");
            return 2;
        }
    }
    const bool givesUp = !keyCheck && ((production && givesUpHeldRequest(a)) || (resolve && a.get("choice") == "abandon"));
    const bool dry = a.get("dry-run") == "yes" || a.get("preflight") == "yes" || a.get("variant") == "offline";
    const bool required = keyCheck || (!givesUp && (mock ? *requireOpt : !dry));
    g_mayUseClaude = keyCheck || (claude && !g_cli && !givesUp && !dry);
    const QString file = a.get("authorization");
    auto refuse = [&](const std::string& code, const std::string& field, const std::string& message) {
        g_auth = Json::object();
        g_auth["verdict"] = "refused";
        g_auth["code"] = code;
        g_auth["field"] = field;
        std::fprintf(stderr, "blocked: %s%s%s: %s; nothing was sent\n", code.c_str(), field.empty() ? "" : " ", field.c_str(), message.c_str());
        if (!a.get("out").isEmpty()) {
            QDir().mkpath(a.get("out"));
            Json j = g_auth;
            j["schema"] = "mg.real.authorization_refused/1";
            j["command"] = cmd.toStdString();
            j["utc"] = nowUtc();
            writeFile(QDir(a.get("out")).filePath("authorization-refused.json"), j.dump());
        }
        return 3;
    };
    // US4: --consent denied (the person's answer for the cloud destination) stops a Claude run before any adapter;
    // a local run is unaffected and never falls back to the cloud.
    if (a.get("consent") == "denied" && claude && !givesUp)
        return refuse("consent.denied", "", "cloud consent was denied; no request is sent and no other provider is used");
    if (givesUp) return 0;  // sends nothing, so a record is neither needed nor judged: an expired one must not block it
    if (file.isEmpty()) return required ? refuse("auth.missing", "", "this run needs --authorization FILE (mg.auth/1)") : 0;
    QFile f(file);
    if (!f.open(QIODevice::ReadOnly)) return refuse("auth.malformed", "record", "the file could not be read");
    const QByteArray bytes = f.read(static_cast<qint64>(ai::kAuthMaxBytes) + 1);
    auto rec = ai::parseAuthorization(std::string_view(bytes.constData(), static_cast<std::size_t>(bytes.size())));
    if (!rec) {
        const std::string m = rec.error().message;
        const auto colon = m.find(':');
        return refuse(rec.error().code, colon == std::string::npos ? "" : m.substr(0, colon), "the record was refused");
    }
    ai::AuthorizationRequest q;
    q.provider = claude ? "claude" : "local";
    q.mode = claude ? "paid" : "local_model";
    q.model = a.get("model", claude ? "claude-opus-5-5" : kQwenModel).toStdString();
    if (production) q.model = a.get("claude-model", kProductionClaudeModel).toStdString();
    if (connect && claude) {
        const QString pin = a.get("pin-model").trimmed();
        q.model = pin.isEmpty() ? std::string("newest-opus") : pin.toStdString();
    }
    q.share = claude ? a.get("share").toStdString() : "none";
    if (g_cli) {  // MG-1215 FR-013: a CLI run is authorized by a subscription record only (never a paid one)
        q.provider = "claude-cli";
        q.mode = "subscription";
        q.share = "none";
    }
    q.command = cmd.toStdString();
    std::optional<std::int64_t> now = QDateTime::currentMSecsSinceEpoch();
    if (g_testClock) now = *g_testClock;
    (void)loadBudgetProfile(a, true);  // MG-1079b: a profile's share caps (errors are reported by resolveShare)
    const std::int64_t shareMicros = static_cast<std::int64_t>(std::llround(shareCapOf(q.share) * 1e6));
    const auto v = ai::checkAuthorization(rec.value(), q, now, shareMicros);
    if (!v.ok) return refuse(v.code, v.field, v.message);
    if (q.mode == "paid") {  // effective cap = min(record, --cap, share); the share clamp is applied later as before
        const double recordCap = static_cast<double>(rec.value().capMicros) / 1e6;
        if (!a.v.count("cap") || a.dbl("cap", recordCap) > recordCap) a.v["cap"] = QString::number(recordCap, 'f', 6);
    }
    const QByteArray sha = QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex();
    g_auth = Json::object();
    g_auth["verdict"] = "accepted";
    g_auth["authorization_id"] = rec.value().authorizationId;
    g_auth["sha256"] = sha.toStdString();
    if (production) g_auth["local_model"] = a.get("qwen-model", kQwenModel).toStdString();  // the paid record covers it too
    return 0;
}

// MG-5239 FR-021, ruling 466: a run that may use Claude takes the money lock once, before a key list, a key file or the key store
// is opened. A practice run that books like a paid one needs it too.
int spendLockGate() {
    if (!g_mayUseClaude) return 0;
    const SpendLock lock;
    return lock.held() ? 0 : refuseWithoutSpendLock("no key was read and nothing was sent");
}

// MG-1078: every command's result record (result.json, summary.json) written by this run also carries the transport
// spy, the capability fingerprints (MG-1155 FR-003) and the authorization verdict. Added after the command so each
// command's own fields stay as they were.
void stampRecords(const QString& outDir, const QDateTime& started) {
    if (outDir.isEmpty()) return;
    for (const char* name : {"result.json", "summary.json"}) {
        const QString path = QDir(outDir).filePath(name);
        const QFileInfo fi(path);
        if (!fi.exists() || fi.lastModified().toUTC() < started) continue;
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly)) continue;
        auto j = Json::parse(f.readAll().toStdString());
        f.close();
        if (!j.ok() || !j.value().isObject()) continue;
        Json out = j.value();
        out["transport_spy"] = spyJson();
        out["capability_fingerprints"] = runCapabilityFingerprints();
        if (g_share.allowanceMicros) out["limits"] = limitReport();
        if (g_auth.isObject()) out["authorization"] = g_auth;
        writeFile(path, out.dump());
    }
}

int resolveShare(const Args& a) {
    g_share = ShareConfig{};
    g_shareRefusal.clear();
    g_ring.reset();
    g_ringWire.reset();
    g_openingUsd = 0;
    g_share.mock = a.get("mock") == "yes";
    g_share.spendFile = a.get("spend-file");
    if (g_share.mock) g_share.nowUtcArg = a.get("now-utc").toStdString();
    // MG-1079: --cap (cumulative) and --allowance-usd (this run) are decimal USD strings with at most six fraction digits.
    std::optional<std::int64_t> capMicros;
    if (a.v.count("cap")) {
        capMicros = ai::parseUsdMicros(a.get("cap").toStdString());
        if (!capMicros) {
            std::fprintf(stderr, "usage: --cap USD (cumulative: the share's whole spend; a decimal with at most six fraction digits)\n");
            return 2;
        }
    }
    if (a.v.count("allowance-usd")) {
        g_share.allowanceMicros = ai::parseUsdMicros(a.get("allowance-usd").toStdString());
        if (!g_share.allowanceMicros) {
            std::fprintf(stderr, "usage: --allowance-usd USD (this run's own spend; a decimal with at most six fraction digits)\n");
            return 2;
        }
    }
    const double capArg = capMicros ? static_cast<double>(*capMicros) / 1e6 : -1.0;
    g_share.cap = std::min(capMicros ? capArg : kHardCapUsd, kHardCapUsd);
    if (const int code = loadBudgetProfile(a); code != 0) return code;
    const std::string share = a.get("share").toStdString();
    if (share.empty()) {
        if (g_profile) {
            std::fprintf(stderr, "usage: --budget-profile needs --share NAME (one of the profile's shares)\n");
            return 2;
        }
        return 0;
    }
    if (g_profile) {
        if (!g_profile->shares.count(share)) {
            std::fprintf(stderr, "usage: --share must name one of the budget profile's shares (usage.share)\n");
            return 2;
        }
    } else if (share == "reserve") {
        std::fprintf(stderr, "usage: the 100 USD reserve is owner-only and is never selected by a flag; give --share research|engineering\n");
        return 2;
    }
    if (!g_profile && share != "research" && share != "engineering") {
        std::fprintf(stderr, "usage: --share research|engineering\n");
        return 2;
    }
    if (!g_share.spendFile.isEmpty()) {
        std::fprintf(stderr, "usage: --share keeps its spend beside the key-ring ledger; --spend-file is not used with it\n");
        return 2;
    }
    QString ledger = a.get("key-ring-ledger");
    if (!g_share.mock && !ledger.isEmpty()) {
        std::fprintf(stderr, "usage: a real run always charges the studio's key-ring ledger; --key-ring-ledger is for --mock yes runs\n");
        return 2;
    }
    if (g_share.mock && ledger.isEmpty()) {
        std::fprintf(stderr, "usage: a mock key-ring run needs --key-ring-ledger FILE (never the studio's)\n");
        return 2;
    }
    if (!g_share.mock && a.get("dry-run") == "yes" && a.get("preflight") != "yes") {  // MG-5229: a key check beside it is no dry run
        g_share.ring = g_share.amountsUnread = true;
        g_share.share = share;
        g_share.shareCapUsd = shareCapOf(share);
        g_share.cap = std::min(capMicros ? capArg : g_share.shareCapUsd, g_share.shareCapUsd);
        return 0;
    }
    if (ledger.isEmpty()) ledger = studioLedgerPath();
    if (ledger.isEmpty()) {
        std::fprintf(stderr, "usage: no key-ring ledger location is known (LOCALAPPDATA is not set, or MG_NO_LIVE_CALLS=1 is); give --key-ring-ledger FILE\n");
        return 2;
    }
    g_share.ring = true;
    g_share.share = share;
    g_share.shareCapUsd = shareCapOf(share);
    g_share.ledgerPath = ledger;
    g_share.balanceFile = g_profile ? QString() : balanceFileFor(ledger);
    g_share.spendFile = g_profile ? profileShareFileFor(ledger, g_profile->profileId, share) : shareFileFor(ledger, share);
    g_share.cap = std::min(capMicros ? capArg : g_share.shareCapUsd, g_share.shareCapUsd);
    if (g_profile) {
        // MG-1079b FR-003: an owner-only share opens only through an entry in the profile's own ledger (beside the
        // key-ring ledger) naming this share and this profile's SHA-256. The quote is checked, never copied.
        std::vector<ai::ShareOpening> openings;
        QFile pl(QDir(QFileInfo(ledger).absolutePath()).filePath(QString::fromStdString(g_profile->ledgerName)));
        if (pl.exists()) {
            if (!pl.open(QIODevice::ReadOnly)) {
                g_shareRefusal = "budget.profile_invalid";
                std::fprintf(stderr, "budget.profile_invalid: ledger: the profile ledger cannot be read; nothing was reserved or sent\n");
                return 2;
            }
            const QByteArray lb = pl.readAll();
            auto o = ai::parseShareOpenings(std::string_view(lb.constData(), static_cast<std::size_t>(lb.size())));
            if (!o.ok()) {
                g_shareRefusal = o.error().code;
                std::fprintf(stderr, "%s: %s; nothing was reserved or sent\n", o.error().code.c_str(), o.error().message.c_str());
                return 2;
            }
            openings = std::move(o).take();
        }
        if (const Status st = ai::checkShareOpen(*g_profile, share, openings); !st.ok()) {
            g_shareRefusal = st.error().code;
            std::fprintf(stderr, "%s: %s\n", st.error().code.c_str(), st.error().message.c_str());
            return 2;
        }
        // FR-006: a usable key whose label the profile does not list stops the run before anything is reserved.
        auto rl = ai::loadKeyRingLedger(ledger.toStdString());
        if (rl.ok()) {
            for (const auto& k : rl.value().keys) {
                if (k.removed) continue;
                if (std::find(g_profile->keyLabels.begin(), g_profile->keyLabels.end(), k.label) == g_profile->keyLabels.end()) {
                    g_shareRefusal = "budget.profile_key_label";
                    std::fprintf(stderr, "budget.profile_key_label: the key ring holds key '%s', which the budget profile does not list; nothing was reserved or sent\n",
                                 k.label.c_str());
                    return 2;
                }
            }
        }
    }
    return 0;
}

// One real key-ring run at a time on this machine. The key list has its own lock (holdKeyRing): a person may change it meanwhile.
// Through the platform seam (chore C47a): on Windows the same Local\MidiGenesisRealKeyRingRun mutex, tried without
// waiting (an abandoned mutex counts as acquired).
class RingRunLock {
public:
    RingRunLock() = default;
    RingRunLock(const RingRunLock&) = delete;
    RingRunLock& operator=(const RingRunLock&) = delete;
    bool acquire() { return lock_.acquire(false); }
    // Why acquire() said no (MG-5239 FR-023): `busy`, or that the lock can't be made.
    const char* reason(const char* busy) const {
        return lock_.createFailed() ? "the lock that lets only one paid run at a time use the key list could not be made on this computer" : busy;
    }

private:
    mg::platform::NamedProcessLock lock_{lockName(mgrv::testing::BrokenLock::KeyRingRun, "MidiGenesisRealKeyRingRun")};
};


// Read-only totals: the opening balance (own line), each share, the reserve, the key ring and the combined cap. Labels
// and amounts only; never key material, never a path. MG-1338: each request that a share still holds is listed with its date and next
// step, and what the key ring holds stands apart from them. --key-ring-ledger FILE reads another ledger (tests).
// With --spend-file FILE --reconcile-spend REQUEST it only settles one difference between that file and its journal.
int cmdSpendTotal(const Args& a) {
    if (a.v.count("reconcile-spend")) {
        const QString file = a.get("spend-file"), request = a.get("reconcile-spend");
        if (file.isEmpty() || request.isEmpty()) {
            std::fprintf(stderr, "usage: spend-total --spend-file FILE --reconcile-spend REQUEST (both from the budget.records_disagree message)\n");
            return 2;
        }
        RingRunLock run;
        if (a.get("mock") != "yes" && !run.acquire()) {
            std::fprintf(stderr, "blocked: %s; nothing was changed\n", run.reason("a key-ring run of real_validation is active"));
            return 3;
        }
        return reconcileSpend(file, request.toStdString());
    }
    QString ledger = a.get("key-ring-ledger");
    if (ledger.isEmpty()) ledger = studioLedgerPath();
    if (ledger.isEmpty()) {
        std::fprintf(stderr, "spend-total: no key-ring ledger location is known (LOCALAPPDATA is not set, or MG_NO_LIVE_CALLS=1 is); give --key-ring-ledger FILE\n");
        return 3;
    }
    const OpeningBalance b = readOpeningBalance(balanceFileFor(ledger));
    auto l = ai::loadKeyRingLedger(ledger.toStdString());
    Json out = Json::object();
    out["schema"] = "mg.real.spend_total/1";
    Json lines = Json::array();
    auto line = [&](const std::string& t) {
        std::printf("%s\n", t.c_str());
        lines.push(Json(t));
    };
    Json ob = Json::object();
    ob["amount_usd"] = b.amountUsd;
    ob["source"] = b.source;
    ob["date"] = b.date;
    ob["note"] = b.note;
    ob["entries"] = b.entries;
    ob["recorded"] = b.recorded;
    ob["counts_against_combined_cap"] = false;  // owner 2026-12-07 (chore C32)
    if (!b.error.empty()) ob["error"] = b.error;
    out["opening_balance"] = ob;
    line("opening balance: " + ai::formatMicrosUsd(usdMicros(b.amountUsd)) + " (" + b.source + (b.date.empty() ? "" : ", " + b.date) +
         (b.recorded ? ", recorded in " + std::to_string(b.entries) + " entr" + (b.entries == 1 ? "y" : "ies") : ", not yet recorded: seeded on the first key-ring run") +
         (b.error.empty() ? "" : "; ERROR: " + b.error) + "; outside the combined cap)");
    Json shares = Json::object();
    double sharesSpent = 0;
    std::vector<HeldReservation> allHeld;  // MG-1338
    for (const std::string share : {"research", "engineering"}) {
        const double spent = spendTotal(shareFileFor(ledger, share));
        const std::string fault = readSpendSum(shareFileFor(ledger, share)).fault;  // MG-5239 FR-028
        const double cap = shareCapOf(share);
        sharesSpent += spent;
        Json sj = Json::object();
        sj["cap_usd"] = cap;
        sj["spent_usd"] = spent;
        sj["reserved_usd"] = spendPending(shareFileFor(ledger, share));  // dispatched without a result; included in spent_usd
        sj["remaining_usd"] = std::max(0.0, cap - spent);
        if (!fault.empty()) sj["error"] = "the spend file " + fault;
        const HeldReservations hr = heldShareReservations(shareFileFor(ledger, share));  // MG-1338
        sj["held"] = heldJson(hr.held);
        Json unreadable = Json::array();
        std::string numbers;
        for (const int n : hr.unreadableLines) {
            unreadable.push(Json(n));
            numbers += (numbers.empty() ? "" : ", ") + std::to_string(n);
        }
        sj["unreadable_lines"] = unreadable;
        shares[share] = sj;
        line("share " + share + ": spent " + ai::formatMicrosUsd(usdMicros(spent)) + " of " + ai::formatMicrosUsd(usdMicros(cap)) + ", remaining " +
             ai::formatMicrosUsd(usdMicros(std::max(0.0, cap - spent))) + (fault.empty() ? "" : "; ERROR: the spend file " + fault + ", so more may be spent"));
        for (const auto& h : hr.held)
            line("share " + share + " held: " + h.id + ", " + h.utc + ", " + ai::formatMicrosUsd(h.heldMicros) + (h.role.empty() ? "" : ", role " + h.role) + ", " +
                 h.resolution + ": " + h.nextStep);
        if (!numbers.empty())
            line("share " + share + ": line" + (hr.unreadableLines.size() == 1 ? " " : "s ") + numbers + " of the spend file can't be read");
        allHeld.insert(allHeld.end(), hr.held.begin(), hr.held.end());
    }
    Json rj = Json::object();
    rj["cap_usd"] = kShareReserveUsd;
    rj["selectable"] = false;
    shares["reserve"] = rj;
    out["shares"] = shares;
    line("share reserve: " + ai::formatMicrosUsd(usdMicros(kShareReserveUsd)) + " (owner-only; no flag selects it)");
    const double combinedCap = static_cast<double>(ai::kCombinedCapMicros) / 1e6;
    Json cj = Json::object();
    cj["cap_usd"] = combinedCap;
    cj["opening_balance_included"] = false;  // owner 2026-12-07 (chore C32): the opening balance is outside the cap
    if (l.ok()) {
        const double spent = static_cast<double>(l.value().combinedSpentMicros()) / 1e6;
        const double reserved = static_cast<double>(l.value().combinedReservedMicros()) / 1e6;
        Json kj = Json::object();
        kj["keys"] = static_cast<std::int64_t>(l.value().liveKeys());
        kj["active"] = l.value().active;
        kj["spent_usd"] = spent;
        kj["reserved_usd"] = reserved;
        kj["rollovers"] = static_cast<std::int64_t>(l.value().rollovers.size());
        const RingHeld rh = ringHeld(l.value(), allHeld);  // MG-1338
        Json byKey = Json::array();
        for (const auto& k : l.value().keys) {
            Json one = Json::object();
            one["label"] = k.label;
            one["reserved_micros"] = k.reservedMicros;
            const auto it = rh.byKey.find(k.label);
            one["attributed_micros"] = it == rh.byKey.end() ? std::int64_t{0} : it->second;
            byKey.push(one);
        }
        kj["reserved_by_key"] = byKey;
        kj["held_attributed_micros"] = rh.attributed;
        kj["unattributed_micros"] = rh.unattributed;
        kj["overattributed_micros"] = rh.overattributed;
        Json carry = Json::array();
        for (const auto& c : l.value().carryovers) {
            if (c.state != "open") continue;
            Json one = Json::object();
            one["id"] = c.id;
            one["from"] = c.from;
            one["to"] = c.to;
            one["refused_at"] = c.refusedAt;
            carry.push(one);
        }
        kj["open_carryovers"] = carry;
        out["key_ring"] = kj;
        line("key ring: " + std::to_string(l.value().liveKeys()) + " live key(s), active '" + l.value().active + "', spent " +
             ai::formatMicrosUsd(usdMicros(spent)) + ", reserved " + ai::formatMicrosUsd(usdMicros(reserved)));
        if (rh.attributed != 0 || rh.unattributed != 0)
            line("key ring held: " + ai::formatMicrosUsd(rh.attributed) + " belongs to the requests listed above, " + ai::formatMicrosUsd(rh.unattributed) + " to none of them" +
                 (rh.overattributed != 0 ? ", " + ai::formatMicrosUsd(rh.overattributed) + " more is listed above than the key ring holds" : ""));
        const double total = spent + reserved;
        cj["ring_spent_usd"] = spent;
        cj["ring_reserved_usd"] = reserved;
        cj["total_usd"] = total;
        cj["remaining_usd"] = std::max(0.0, combinedCap - total);
        line("combined: " + ai::formatMicrosUsd(usdMicros(total)) + " of " + ai::formatMicrosUsd(usdMicros(combinedCap)) +
             " (key ring spent + reserved; the opening balance is outside this cap), remaining " +
             ai::formatMicrosUsd(usdMicros(std::max(0.0, combinedCap - total))));
    } else {
        cj["error"] = l.error().code;
        line("key ring: unreadable (" + l.error().code + ")");
    }
    cj["hard_stop"] = std::string(ai::kKeyRingHardStopText);
    cj["hard_stop_utc"] = std::string(ai::kKeyRingHardStopUtc);
    line(std::string("hard stop: ") + ai::kKeyRingHardStopText + " (every key-ring dispatch is refused from then on)");
    cj["shares_spent_usd"] = sharesSpent;
    out["combined"] = cj;
    out["lines"] = lines;
    if (!a.get("out").isEmpty()) writeFile(a.get("out"), out.dump());
    return b.error.empty() && l.ok() ? 0 : 3;
}

// ---------------- chore C27: the no-send real-path probe (--preflight yes) ----------------
// Everything a real key-ring run does before its first dispatch, then STOP: resolve the share, open the key-ring ledger,
// seed the opening balance when missing, check the hard stop, the combined cap and the share's room, and load the active
// key from the secure store (Windows Credential Manager, production prefix). No provider chain is built, nothing is
// dispatched and no adapter is called. The key is held only to prove it loads: the output names the active label and at
// most a masked last 4 characters. Tests pass --mock yes with their own --key-ring-ledger, a planted test vault prefix
// (--vault-prefix MidiGenesis/test/.../, never the production prefix) and, optionally, --now-utc to move the clock.
// Exit 0 ready, 3 blocked (see result.json `blocked`), 2 usage.
int cmdPreflightProbe(const Args& a) {
    const QString outDir = a.get("out");
    if (outDir.isEmpty()) {
        std::fprintf(stderr, "usage: --preflight yes needs --out DIR\n");
        return 2;
    }
    if (!g_share.ring) {
        std::fprintf(stderr, "usage: --preflight yes probes the key-ring route; give --share research|engineering\n");
        return 2;
    }
    QString prefix = QString::fromLatin1(qt::kKeyRingCredentialPrefix);
    const QString testPrefix = a.get("vault-prefix");
    if (g_share.mock) {
        if (!testVaultPrefix(testPrefix)) {
            std::fprintf(stderr, "usage: a mock preflight reads only a planted test vault: give --vault-prefix MidiGenesis/test/<name>/\n");
            return 2;
        }
        prefix = testPrefix;
    } else if (!testPrefix.isEmpty() || !a.get("now-utc").isEmpty()) {
        std::fprintf(stderr, "usage: --vault-prefix and --now-utc are for --mock yes probes only\n");
        return 2;
    }
    QDir().mkpath(outDir);
    const std::string now = g_share.mock && !a.get("now-utc").isEmpty() ? a.get("now-utc").toStdString() : nowUtc();
    Json r = Json::object();
    r["schema"] = "mg.real.preflight_probe/1";
    r["mock"] = g_share.mock;
    r["share"] = g_share.share;
    r["share_cap_usd"] = g_share.shareCapUsd;
    r["cap_usd"] = g_share.cap;
    Json blocked = Json::array();
    std::string error;
    const bool ringOk = ensureRing(error);  // opens the ledger and seeds the opening balance when missing
    r["ledger_ok"] = ringOk;
    if (!ringOk) blocked.push(Json("ledger: " + error));
    r["opening_usd"] = g_openingUsd;
    r["opening_balance_in_combined_cap"] = false;
    const bool stopped = ai::keyRingHardStopReached(now);
    r["hard_stop"] = std::string(ai::kKeyRingHardStopText);
    r["hard_stop_reached"] = stopped;
    if (stopped) blocked.push(Json(std::string("keyring.hard_stop: the hard stop of ") + ai::kKeyRingHardStopText + " has passed"));
    const double shareSpent = spendTotal(g_share.spendFile);
    r["share_spent_usd"] = shareSpent;
    if (shareSpent >= g_share.cap) blocked.push(Json("the share has no room left under its cap"));
    std::string active;
    bool present = false, loaded = false;
    std::string masked;
    if (ringOk) {
        auto vault = std::make_shared<qt::CredentialKeyVault>(credentialStore(g_share.mock), prefix);
        g_ring->setKeyStore(vault);
        const ai::KeyRingLedger l = g_ring->snapshot();
        const double used = static_cast<double>(l.combinedSpentMicros() + l.combinedReservedMicros()) / 1e6;
        r["combined_cap_usd"] = static_cast<double>(ai::kCombinedCapMicros) / 1e6;
        r["combined_used_usd"] = used;
        if (used >= static_cast<double>(ai::kCombinedCapMicros) / 1e6) blocked.push(Json("keyring.combined_cap: the combined cap is used up"));
        // The key a dispatch would use: the active key, else the first usable one (a rollover from none is not recorded).
        const auto d = ai::decideRollover(l, ai::RolloverTrigger::Preflight, 0, [vault](const std::string& label) { return vault->has(label); });
        active = d.action == ai::RolloverDecision::Action::Rollover ? d.to : d.action == ai::RolloverDecision::Action::Stay ? l.active : std::string();
        if (active.empty()) blocked.push(Json("keyring." + ai::rolloverReasonName(d.reason) + ": no key in the ring can be used"));
        if (!active.empty()) {
            present = vault->has(active);
            if (const auto own = ai::ownKeyStored(*l.find(active), *vault); !own.ok()) {  // MG-4882
                blocked.push(Json(own.error().code + ": " + own.error().message));
            } else if (auto key = vault->read(active)) {
                loaded = true;
                std::string k = key->toStdString();
                masked = k.size() >= 4 ? "..." + k.substr(k.size() - 4) : "...";
                ai::wipeString(k);
                key->fill(QChar(u'x'));
            } else {
                blocked.push(Json("the credential of the key to use is missing from secure storage"));
            }
        }
    }
    r["active_label"] = active;
    r["credential_present"] = present;
    r["key_loaded"] = loaded;
    r["key_masked"] = masked;
    r["blocked"] = blocked;
    r["verdict"] = blocked.asArray().empty() ? "ready" : "blocked";
    r["stopped_before_dispatch"] = true;
    r["mock_adapter_calls"] = std::int64_t(0);
    r["wire_log_totals"] = wireLogTotals(QDir(outDir).filePath("wire.jsonl"));  // no wire log is written by the probe
    r["utc"] = now;
    writeFile(QDir(outDir).filePath("result.json"), r.dump());
    std::printf("real_validation preflight (%s, share %s): %s; active key '%s'%s; stopped before dispatch, nothing sent\n",
                g_share.mock ? "mock" : "real", g_share.share.c_str(), r["verdict"].asString().c_str(), active.c_str(),
                loaded ? (" loaded (" + masked + ")").c_str() : " not loaded");
    for (const auto& b : blocked.asArray()) std::printf("  blocked: %s\n", b.asString().c_str());
    return blocked.asArray().empty() ? 0 : 3;
}

}  // namespace

namespace mgrv {
const std::vector<std::string>& offlineByDesignRoles() {
    static const std::vector<std::string> k = {mg::orch::kRevisionSpecialistRole};
    return k;
}

bool allRolesModelWritten(const std::vector<mg::orch::RoleOutcome>& outcomes) {
    if (outcomes.empty()) return false;
    const auto& listed = offlineByDesignRoles();
    for (const auto& o : outcomes) {
        if (o.fallback) return false;
        if (o.source == "model") continue;
        const bool byDesign = std::find(listed.begin(), listed.end(), o.role) != listed.end() && o.source == "offline" && o.calls == 0;
        if (!byDesign) return false;
    }
    return true;
}

// MG-1078 T026: one row per command. kCommonOptions are read on the shared path before dispatch (authorization gate,
// share resolution, preflight probe, song index, record stamping); each row lists the names that command's own code
// reads. The rows were derived from the commands' call graphs; test_real_validation_authz checks that the union of the
// rows covers every name the source reads.
// MG-4538: the shared names, by who reads them. Each command takes only the groups it reads, so an option without effect is
// refused. kApprovalNames: the approval check, the share and the caps, for every command that can lead to a request.
const std::set<std::string> kApprovalNames = {"allowance-usd", "authorization", "backend", "budget-profile", "cap", "consent",
                                              "out", "preflight", "require-authorization", "share", "spend-file",
                                              "spend-records"};  // MG-1337: opened after the approval, before the first send
// Only a command with stand-ins has --mock, and the options that belong to it.
const std::set<std::string> kMockNames = {"key-ring-ledger", "mock", "now-utc", "vault-prefix"};
const std::set<std::string> kModelNames = {"model", "provider"};
// The commands that can write a song.
const std::set<std::string> kSongNames = {"dry-run", "experiment", "songs-root"};
const std::set<std::string>& sharedNamesOf(const std::string& cmd) {
    static const std::map<std::string, std::set<std::string>> k = [] {
        auto join = [](std::initializer_list<const std::set<std::string>*> groups) {
            std::set<std::string> all;
            for (const auto* g : groups) all.insert(g->begin(), g->end());
            return all;
        };
        std::map<std::string, std::set<std::string>> m;
        m["resume"] = m["resolve"] = join({&kApprovalNames, &kModelNames});
        m["connect"] = join({&kApprovalNames, &kMockNames});
        m["bench"] = m["aisong"] = join({&kApprovalNames, &kMockNames, &kModelNames, &kSongNames});
        m["fullsong"] = m["bench"];
        m["fullsong"].insert("variant");
        m["production"] = join({&kApprovalNames, &kMockNames, &kSongNames});
        return m;
    }();
    static const std::set<std::string> none;
    const auto it = k.find(cmd);
    return it == k.end() ? none : it->second;
}
// MG-4538: the commands that never contact a provider. A command that is not named here needs an approval.
bool contactsNobody(const std::string& cmd) {
    static const std::set<std::string> k = {"spend-total", "gen-census", "gen-replay", "fullsong-summary", "dry-compare"};
    return k.count(cmd) != 0;
}
const std::set<std::string>* commandRow(const std::string& cmd) {
    static const std::map<std::string, std::set<std::string>> rows = {
        {"resume", {"db", "effort", "key-file", "kill-ms", "kill-send", "kill-tool", "max-iterations", "max-tokens", "target", "timeout"}},
        {"resolve", {"ack", "actor", "billable", "choice", "db"}},
        // MG-1127: no key-file on fullsong (FR-002); song-cap-usd (FR-004). MG-1215..1217: the CLI backend options. MG-3518: comparison.
        // MG-1144: check-draft-metric, issue-text-sha256. MG-1342: accept-on-check.
        {"fullsong", {"accept-on-check", "attempt", "brief-file", "brief-id", "brief-sha256", "cell-time-cap", "check-draft", "check-draft-metric", "checkpoint", "comparison", "cli-bridge-args", "cli-bridge-program",
                      "cli-help", "cli-loop-program", "cli-loop-program-args", "cli-program", "cli-program-args", "cli-version", "critique", "effort",
                      "guard-families", "guard-families-sha256", "issue-text-sha256", "kill-ms", "kill-send", "loop-turn-budget", "max-tokens", "mock-fail-window", "mock-script", "no-think",
                      "pause-file", "repairs",
                      "repair-turn-location", "request-bytes", "rich-tools", "seed", "song-cap-usd", "target", "timeout", "tool-result-bytes", "tool-subset", "tool-turns",
                      "usage-file", "usage-start", "windows", "work", "workers"}},
        {"bench", {"a4", "arms", "checkpoint", "critique-budget", "effort", "keep-copy", "key-file", "max-tokens", "prompts", "repairs", "repo", "seeds",
                   "target", "timeout", "tool-iterations"}},
        {"connect", {"claude", "key-file", "local", "local-url", "pin-model"}},
        {"aisong", {"brief", "brief-id", "checkpoint", "cli-bridge-args", "cli-bridge-program", "cli-help", "cli-loop-program", "cli-loop-program-args", "cli-program", "cli-program-args", "cli-version", "cell-time-cap", "usage-file", "usage-start", "loop-turn-budget", "attempt",  "duration", "effort", "hints", "keep-copy", "key-file", "local-url", "max-calls", "max-tokens",
                    "mock-script", "plan-max-tokens", "repo", "seed", "target", "timeout", "unstated-values", "work"}},
        {"production", {"acknowledge-duplicate-charge", "album", "brief", "budget", "choice", "claude-model", "duration", "effort", "finish-offline", "key-file", "label",
                        "local-timeout", "local-url", "mock-claude-limit-usd", "mock-script", "qwen-model", "resolve", "seeds", "stop-at", "target",
                        "timeout", "work"}},
        {"spend-total", {"key-ring-ledger", "mock", "out", "reconcile-spend", "spend-file"}},
        // MG-1145: the census's whole row (it takes none of the common names: no key, share, provider, mock or dry run).
        {"gen-census", {"guard-families", "guard-families-sha256", "model", "out", "request-bytes", "tool-result-bytes", "tool-subset", "tool-turns"}},
        {"gen-replay", {"out", "run"}},  // MG-1147: strict row like gen-census
        {"dry-compare", {"dry", "out", "run"}},  // MG-1378: strict row, no common names (no authorization, share, key, chain or provider)
        {"fullsong-summary", {"cells", "out", "songs-root"}},  // MG-1134: strict row, no common names
    };
    const auto it = rows.find(cmd);
    return it == rows.end() ? nullptr : &it->second;
}
const std::set<std::string>& optionNames() {
    static const std::set<std::string> k = [] {
        std::set<std::string> all;
        for (const char* c : {"resume", "resolve", "fullsong", "bench", "connect", "aisong", "production", "spend-total", "gen-census", "gen-replay", "fullsong-summary",
                              "dry-compare"})
            for (const auto* names : {commandRow(c), &sharedNamesOf(c)}) all.insert(names->begin(), names->end());
        return all;
    }();
    return k;
}
std::set<std::string> optionNamesFor(const std::string& command) {
    const std::set<std::string>* row = commandRow(command);
    if (!row) return {};
    std::set<std::string> k = sharedNamesOf(command);  // none for spend-total, gen-census, gen-replay, fullsong-summary and dry-compare
    k.insert(row->begin(), row->end());
    return k;
}

int runPaidClient(const QStringList& args) {
    g_paidClient = true;
    return run(args);
}

int run(const QStringList& args) {
    if (args.size() < 2) {
        std::fprintf(stderr, "usage: real_validation resume|resolve|fullsong|fullsong-summary|bench|connect|aisong|production|spend-total --key value ...\n");
        return 2;
    }
    // MG-1078: the command's row of the option table (common names + the names that command reads); an unknown name, a
    // name of another command or a repeated name is refused before anything else (exit 2), so a misspelled or misplaced
    // safety flag can never be ignored silently.
    const std::string command = args[1].toStdString();
    // MG-3467: `mg_real_run --help` prints each command's options from the option table above (one line per command),
    // so the CLI backend runbook's check can compare its command lines with it. It reads nothing and sends nothing.
    if (command == "--help" && args.size() == 2) {
        static const char* kCommands[] = {"resume", "resolve", "fullsong", "fullsong-summary", "bench", "connect", "aisong", "production", "spend-total",
                                          "gen-census", "gen-replay", "dry-compare"};
        std::printf("usage: mg_real_run <command> --key value ...\ncommands:");
        for (const char* c : kCommands) std::printf(" %s", c);
        std::printf(" tool-bridge\n");
        for (const char* c : kCommands) {
            std::printf("%s:", c);
            for (const auto& o : optionNamesFor(c)) std::printf(" --%s", o.c_str());
            std::printf("\n");
        }
        std::printf("tool-bridge: --pipe\n");
        std::fflush(stdout);
        return 0;
    }
    // MG-1215: the tool bridge of a CLI tool loop (MG-1210), started by Claude Code from the loop's MCP configuration:
    // `mg_real_run tool-bridge --pipe NAME`. No authorization, share, key or chain; it serves only the named local pipe.
    if (command == "tool-bridge") {
        if (args.size() != 4 || args[2] != "--pipe" || args[3].isEmpty()) {
            std::fprintf(stderr, "usage: real_validation tool-bridge --pipe NAME\n");
            return 2;
        }
        std::vector<std::string> store = {args[0].toStdString(), "--pipe", args[3].toStdString()};
        std::vector<char*> argv;
        for (auto& x : store) argv.push_back(x.data());
        return clibridge::toolBridgeMain(static_cast<int>(argv.size()), argv.data());
    }
    const std::set<std::string> kOptions = optionNamesFor(command);
    Args a;
    if (args.size() % 2 != 0) {
        std::fprintf(stderr, "usage: options come as --name value pairs\n");
        return 2;
    }
    for (int i = 2; i + 1 < args.size(); i += 2) {
        if (!args[i].startsWith("--")) return 2;
        const std::string name = args[i].mid(2).toStdString();
        if (!kOptions.count(name)) {
            std::fprintf(stderr, "real.unknown_option: --%s is not an option of real_validation %s; nothing was done\n", name.c_str(), command.c_str());
            return 2;
        }
        if (a.v.count(name)) {
            std::fprintf(stderr, "real.duplicate_option: --%s is given twice; nothing was done\n", name.c_str());
            return 2;
        }
        // MG-4538: "--target --preflight yes ..." would take the next option as the value of this one and leave it out. An option of
        // another command counts too: "resume --target --dry-run" is no dry run.
        if (args[i + 1].startsWith("--") && optionNames().count(args[i + 1].mid(2).toStdString())) {
            std::fprintf(stderr, "real.missing_value: --%s has no value (the next word is the option %s); nothing was done\n", name.c_str(),
                         args[i + 1].toStdString().c_str());
            return 2;
        }
        a.v[name] = args[i + 1];
    }
    const QString cmd = args[1];
    // MG-4538: a switch that decides whether something is sent takes yes or no only, on every command and before anything reads
    // it: "--preflight Yes" would otherwise count as "no" and start the real run.
    for (const char* k : {"dry-run", "mock", "preflight", "require-authorization", "claude", "local", "ack", "billable", "a4",
                          "acknowledge-duplicate-charge"})
        if (!strictYesNo(a, k, false)) return 2;
    static const std::set<QString> kVariants = {"plan_only", "plan_feedback", "tool_use", "offline"};
    if (a.v.count("variant") && !kVariants.count(a.get("variant"))) {  // "Offline" is not "offline"
        std::fprintf(stderr, "usage: --variant must be one of plan_only, plan_feedback, tool_use, offline; nothing was done\n");
        return 2;
    }
    static const std::vector<std::pair<const char*, QStringList>> kWords = {
        {"consent", {"granted", "denied"}}, {"finish-offline", {"yes"}}, {"album", {"auto", "no"}}};
    for (const auto& [name, words] : kWords)
        if (a.v.count(name) && !words.contains(a.get(name))) {  // also an empty value
            std::fprintf(stderr, "usage: --%s %s; nothing was done\n", name, words.join('|').toStdString().c_str());
            return 2;
        }
    if (!numbersReadable(a, cmd)) return 2;
    resetSpy();
    g_spendLockLost = g_otherModel = g_cheaperModel = false;
    {
        std::lock_guard<std::mutex> rl(g_runSpend.m);
        g_runSpend.reservedMicros = g_runSpend.spentMicros = 0;
    }
    if (cmd == "spend-total") return cmdSpendTotal(a);
    if (cmd == "gen-census") return cmdGenCensus(a);
    if (cmd == "dry-compare") return cmdDryCompare(a);  // MG-1378: reads two run folders, writes only --out; nothing is sent
    if (cmd == "gen-replay") return cmdGenReplay(a);  // MG-1147: no authorization, share, key or chain  // MG-1145: no authorization, share, key or chain; writes one file
    if (cmd == "fullsong-summary") return cmdFullsongSummary(a);  // MG-1134: reads run folders, writes one file
    if (const int code = dryRunFolderGate(a); code != 0) return code;  // MG-5356: first; every later check may write into the folder
    if (const int code = parseBackend(a, command); code != 0) return code;  // MG-1215: --backend and the CLI options
    if (const int code = paidCheckpointGate(a, cmd); code != 0) return code;
    if (cmd == "fullsong")  // MG-1134: a checkpoint of other settings is refused before the authorization and the share
        if (const int code = fullsongCheckpointGate(a); code != 0) return code;
    if (const int code = runFolderGate(a, cmd); code != 0) return code;
    if (const int code = authorizationGate(a, cmd); code != 0) return code;
    if (const int code = spendLockGate(); code != 0) return code;
    // MG-4538: in a test program a run without stand-ins ends here, before the share, the key ring's ledger, a key, a program or a
    // request, whatever a check above let through. Free: what stops by itself (a dry run, fullsong offline, a preflight without a
    // share), giving up a held request, and resolve, which cannot send. MG-5239: a preflight with a share reads the key, whatever
    // stands beside it, so it is never free.
    const bool keyCheck = a.get("preflight") == "yes";
    const bool stopsItself = keyCheck ? a.get("share").isEmpty()
                                      : a.get("dry-run") == "yes" || (cmd == "fullsong" && a.get("variant") == "offline") || cmd == "resolve" ||
                                            (cmd == "production" && givesUpHeldRequest(a));
    if (g_realRunBarrier && a.get("mock") != "yes" && !stopsItself) {
        ++g_realRunsStopped;
        return testing::kStoppedAtBarrier;
    }
    if (const int code = resolveShare(a); code != 0) return code;
    std::optional<RingRunLock> ringLock;  // MG-5229: made only for a run that needs it; a dry run must not stand in the way of a paid one
    if (g_share.ring && !g_share.mock && !g_share.amountsUnread && !ringLock.emplace().acquire()) {
        std::fprintf(stderr, "blocked: %s; nothing was sent\n", ringLock->reason("another key-ring run of real_validation is active (one at a time)"));
        return 3;
    }
    if (a.get("preflight") == "yes") return cmdPreflightProbe(a);  // chore C27: stops before any dispatch
    if (g_mayUseClaude)  // MG-5239 FR-027, FR-028
        if (const int code = sharesGate(); code != 0) return code;
    const bool paidRoute = (a.get("provider") == "claude" || cmd == "production") && !g_cli;
    if (paidRoute && a.get("dry-run") != "yes")  // MG-1134 FR-021
        if (const int code = spendRecordsGate(g_share.spendFile); code != 0) return code;
    if (const int code = openSpendRecords(a, command); code != 0) return code;  // MG-1337: before the first send
    g_songs.begin(a, cmd);
    const QDateTime started = QDateTime::currentDateTimeUtc().addSecs(-1);
    int code = 2;
    if (cmd == "resume") code = cmdResume(a);
    else if (cmd == "resolve") code = cmdResolve(a);
    else if (cmd == "fullsong") code = cmdFullSong(a);
    else if (cmd == "bench") code = cmdBench(a);
    else if (cmd == "connect") code = cmdConnect(a);
    else if (cmd == "aisong") code = cmdAiSong(a);
    else if (cmd == "production") code = cmdProduction(a);
    else return 2;
    closeSpendRecords();  // MG-1337
    if (a.get("dry-run") != "yes") stampRecords(a.get("out"), started);  // MG-5229: a dry run writes no result; one there now is another run's
    if (recordFailed()) {  // MG-1134 FR-020, whatever else the command reports
        std::fprintf(stderr, "real.record_write: not written: %s; no further request was sent after that; %s\n", failedRecordFiles().c_str(),
                     kRecordNextStep);
        return 3;
    }
    return g_spendLockLost || g_otherModel ? 3 : code;  // the reason was shown when the request was refused or the answer booked
}
TransportSpyCounts transportSpy() {
    const Json s = spyJson();
    TransportSpyCounts c;
    c.chainBuilds = s["chain_builds"].asInt();
    c.adapterSends = s["adapter_sends"].asInt();
    c.wireSends = s["wire_sends"].asInt();
    c.transportAttempts = s["transport_attempts"].asInt();
    c.hostLookups = s["host_lookups"].asInt();
    c.networkObjects = s["network_objects"].asInt();
    c.cloudChainBuilds = g_spy.cloudChainBuilds.load();
    c.cloudAdapterSends = g_spy.cloudAdapterSends.load();
    return c;
}
namespace testing {
void plantDryRunSend(bool on) { g_spy.plantDryRunSend = on; }
void setCredentialStore(std::shared_ptr<mg::qt::CredentialStore> store) { g_testCredentialStore = std::move(store); }
int keyFilesOpened() { return g_keyFilesOpened; }
void setRealRunBarrier(bool on) { g_realRunBarrier = on; }
int realRunsStopped() { return g_realRunsStopped; }

std::shared_ptr<qt::CredentialStore> practiceCredentialStore() {
    static const auto store = std::make_shared<qt::WindowsCredentialStore>(std::make_shared<mgtest::CountingWindowsApi>());
    return store;
}
void setCampaignEnd(std::optional<std::int64_t> utcMillis) { g_testCampaignEnd = utcMillis; }
namespace {
// MG-1079 probe adapter: a scripted Claude mock (never a transport) that answers, times out after dispatch, or throws
// as a crash between the durable dispatch line and the result would.
struct ProbeAnswer {
    ai::StructuredResponse answer;
    bool realConnection = false;
} g_probeAnswer;  // testing::setProbeAnswer

class ProbeAdapter : public ai::ModelProvider {
public:
    explicit ProbeAdapter(WireProbeMode m) : mode_(m) {}
    std::string name() const override { return "probe-claude-mock"; }
    bool isMock() const override { return mode_ != WireProbeMode::Given || !g_probeAnswer.realConnection; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    void cancel() override {}
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        ++g_spy.adapterSends;
        recordRequest(req);
        if (g_mockSendHook) g_mockSendHook(static_cast<int>(g_spy.adapterSends.load()));
        if (mode_ == WireProbeMode::CrashAfterDispatch) throw std::runtime_error("probe: process stopped after the dispatch line");
        ai::StructuredResponse r;
        r.providerName = name();
        r.providerKind = ai::ProviderKind::Claude;
        r.isMock = true;
        r.model = req.model;
        if (mode_ == WireProbeMode::Given) {
            r = g_probeAnswer.answer;
            r.providerName = name();
            r.providerKind = ai::ProviderKind::Claude;
            r.isMock = isMock();
            return r;
        }
        if (mode_ == WireProbeMode::TimeoutAfterDispatch) {
            r.ok = false;
            r.failure = ai::makeFailure(ai::FailureKind::Timeout, "transport.timeout", "probe: no answer before the request deadline");
            return r;
        }
        if (mode_ == WireProbeMode::ErrorInsideAnswer) {
            r.failure = ai::makeFailure(ai::FailureKind::InvalidRequest, "claude.invalid_request_error", "probe: an error event after the answer had started", 200);
            return r;
        }
        if (mode_ == WireProbeMode::CutOffWithUsage) {
            r.usage.inputTokens = 100;
            r.usage.outputTokens = req.maxTokens;
            r.usage.reported = true;
            r.failure = ai::makeFailure(ai::FailureKind::LimitExceeded, "response.truncated", "probe: the output limit was reached");
            return r;
        }
        r.ok = true;
        r.text = "fake probe answer";
        r.usage.inputTokens = 100;
        r.usage.outputTokens = req.maxTokens;  // a full-length answer: charged close to the worst case
        r.usage.reported = true;
        r.stopReason = ai::StopReason::EndTurn;
        r.stopReasonRaw = "end_turn";
        return r;
    }

private:
    WireProbeMode mode_;
};
}  // namespace

std::vector<WireProbeResult> wireProbe(const QStringList& options, int sends, WireProbeMode mode, int threads) {
    Args a;
    for (int i = 0; i + 1 < options.size(); i += 2) a.v[options[i].mid(2).toStdString()] = options[i + 1];
    if (a.get("mock") != "yes") return {WireProbeResult{"usage.mock_only", 0, 0}};
    resetSpy();
    g_otherModel = g_cheaperModel = false;
    {
        std::lock_guard<std::mutex> rl(g_runSpend.m);
        g_runSpend.reservedMicros = g_runSpend.spentMicros = 0;
    }
    if (const int code = resolveShare(a); code != 0) return {WireProbeResult{g_shareRefusal.empty() ? "usage.share" : g_shareRefusal, 0, 0}};
    const std::string model = a.get("model", "claude-opus-5-5").toStdString();
    const QString outDir = a.get("out");
    QDir().mkpath(outDir);
    ai::StructuredRequest req;
    req.model = model;
    req.system = "fake probe system text";
    // LongPrompt: 220,000 characters of words (an upper estimate of 110,000 tokens). Words, not one unbroken run: a run longer
    // than secretscan::kMaxRun is replaced by the minimisation before the size is checked (MG-1031).
    std::string longText;
    while (mode == WireProbeMode::LongPrompt && longText.size() < 220000) longText += "probe ";
    req.turns = {{"user", mode == WireProbeMode::LongPrompt ? longText : std::string("fake probe request"), {}, {}}};
    req.maxTokens = a.num("max-tokens", 1024);
    const auto price = claudePrice(model);
    const double worst = price ? wireWorstUsd(*price, req) : 0.0;
    if (std::string why; options.contains("--through-ring") && !ensureRing(why)) return {WireProbeResult{why, 0, 0}};
    std::vector<WireProbeResult> out(static_cast<std::size_t>(std::max(1, threads) * std::max(0, sends)));
    auto lane = [&](int t) {
        auto w = makeWire(a, "claude", model, outDir);
        w->wireLog = QDir(outDir).filePath(QString("wire-probe-%1.jsonl").arg(t));
        w->requestTimeoutMs = static_cast<std::int64_t>(a.num("timeout", 300)) * 1000;
        ProbeAdapter adapter(mode);
        WireGuard guard(adapter, w);
        std::optional<ai::KeyRolloverProvider> ringed;
        if (g_ring) ringed.emplace(guard, *g_ring, driverPrices("claude", model));
        ai::ModelProvider& provider = ringed ? static_cast<ai::ModelProvider&>(*ringed) : guard;
        for (int i = 0; i < sends; ++i) {
            WireProbeResult& r = out[static_cast<std::size_t>(t * sends + i)];
            r.worstUsd = worst;
            try {
                const auto resp = provider.send(req);
                r.code = resp.ok ? "ok" : resp.failure.code;
            } catch (const std::exception&) {
                r.code = "crashed";
            }
        }
    };
    if (threads <= 1) lane(0);
    else {
        std::vector<std::thread> ts;
        for (int t = 0; t < threads; ++t) ts.emplace_back(lane, t);
        for (auto& th : ts) th.join();
    }
    for (auto& r : out) r.adapterSends = g_spy.adapterSends.load();
    return out;
}
void setProbeAnswer(ai::StructuredResponse answer, bool realConnection) { g_probeAnswer = {std::move(answer), realConnection}; }
int spendDifferencesOf(const QString& spendFile) {
    const SpendComparison c = compareSpendRecords(spendFile);
    return c.error.empty() ? static_cast<int>(c.differences.size()) : -1;
}
void setLockThatFails(BrokenLock which) { g_brokenLock = which; }
int locksAskedFor() { return g_locksAskedFor; }
std::int64_t spendTotalMicrosOf(const QString& spendFile) { return spendTotalMicros(spendFile); }
std::string reservationCheckOf(const QString& spendFile, double cap, double worstUsd) {
    const ReservationCheck c = reservationCheck(spendFile, cap, 0, worstMicrosOf(worstUsd));
    return c.code.empty() ? "ok" : c.code;
}
void recordRequests(bool on) {
    std::lock_guard<std::mutex> lk(g_recorder.m);
    g_recorder.on = on;
    if (on) {
        g_recorder.requests.clear();
        g_recorder.toolNames.clear();
    }
}
std::vector<std::string> recordedRequests() {
    std::lock_guard<std::mutex> lk(g_recorder.m);
    return g_recorder.requests;
}
std::vector<std::string> recordedToolNames() {
    std::lock_guard<std::mutex> lk(g_recorder.m);
    return g_recorder.toolNames;
}
CheckDraftProbe windowCheckDraftProbe(const mg::Composition& base, const mg::orch::StudyWindow& w, const mg::orch::IngestScope& scope, bool metric,
                                      const std::string& draft) {
    static const mcp::ToolRegistry registry = mcp::inAppRegistry();
    CheckDraftProbe p;
    for (auto& t : windowTools(registry, std::make_shared<const Composition>(base), w, scope, metric))
        if (t.definition.name == "window_check_draft") {
            p.description = t.definition.description;
            p.schema = t.definition.inputSchema.dump();
            Json in = Json::object();
            in["draft"] = draft;
            if (metric) in["family"] = std::string("pitch");
            p.output = t.handler(in).content;
        }
    return p;
}
std::string wireSendEcho(const QStringList& options, const std::string& system, const std::string& user, const std::string& toolResult,
                         const WireEcho& echo) {
    Args a;
    for (int i = 0; i + 1 < options.size(); i += 2) a.v[options[i].mid(2).toStdString()] = options[i + 1];
    if (a.get("mock") != "yes") return "usage.mock_only";
    resetSpy();
    if (resolveShare(a) != 0) return "usage.share";
    const std::string model = a.get("model", "claude-opus-5-5").toStdString();
    const QString outDir = a.get("out");
    QDir().mkpath(outDir);
    ai::StructuredRequest req;
    req.model = model;
    req.system = system;
    ai::ChatTurn first{"user", user, {}, {}};
    ai::ChatTurn call{"assistant", "", {ai::ToolCall{"call-1", "song_summary", Json::object()}}, {}};
    ai::ChatTurn result{"user", "", {}, {ai::ToolResult{"call-1", toolResult, false}}};
    req.turns = {first, call, result};
    req.maxTokens = 1024;
    class EchoAdapter : public ai::ModelProvider {
    public:
        explicit EchoAdapter(const WireEcho& e) : e_(e) {}
        std::string name() const override { return "echo-claude-mock"; }
        bool isMock() const override { return true; }
        ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
        void cancel() override {}
        ai::StructuredResponse send(const ai::StructuredRequest& r) override {
            ++g_spy.adapterSends;
            recordRequest(r);
            ai::StructuredResponse out;
            out.providerName = name();
            out.providerKind = ai::ProviderKind::Claude;
            out.isMock = true;
            out.model = r.model;
            out.requestId = e_.requestId;
            out.usage.inputTokens = 100;
            out.usage.outputTokens = 20;
            out.usage.reported = true;
            out.stopReasonRaw = e_.stopReasonRaw;
            if (!e_.failureMessage.empty()) {
                out.failure = ai::makeFailure(ai::FailureKind::ServerError, "http.500", e_.failureMessage, 500);
                return out;
            }
            out.ok = true;
            out.stopReason = ai::StopReason::EndTurn;
            out.text = e_.replyText;
            return out;
        }

    private:
        WireEcho e_;
    } adapter(echo);
    auto w = makeWire(a, "claude", model, outDir);
    WireGuard guard(adapter, w);
    const auto resp = guard.send(req);
    return resp.ok ? std::string("ok") : resp.failure.code;
}
void setAuthorizationClock(std::optional<std::optional<std::int64_t>> utcMillis) { g_testClock = utcMillis; }
void plantGenTools(std::function<std::vector<mg::ai::ClientTool>(const std::string& role)> tools) { g_genHooks.tools = std::move(tools); }
void setCensusBinaryPath(const QString& path) { g_genHooks.binaryPath = path; }
void setMockSendHook(std::function<void(int)> hook) { g_mockSendHook = std::move(hook); }
void setMockAnswerModel(const std::string& model) { g_mockAnswerModel = model; }
std::int64_t runSpentMicrosOf() {
    std::lock_guard<std::mutex> rl(g_runSpend.m);
    return g_runSpend.spentMicros;
}
QString songsRunFolder(const QString& root, const QString& experiment, const QString& runUtc) { return SongKeeper::runFolder(root, experiment, runUtc); }
void plantRecordFault(const QString& file, const std::string& event, mg::platform::AppendFault fault) {
    std::lock_guard<std::mutex> lk(g_plantedRecordFault.m);
    g_plantedRecordFault.file = file;
    g_plantedRecordFault.event = event;
    g_plantedRecordFault.fault = fault;
}
void setBuildTokenDir(std::optional<QString> dir) { g_genHooks.tokenDir = std::move(dir); }
void setGenSharedFacts(std::optional<std::string> facts) { g_genSharedFactsOverride = std::move(facts); }
GenGateProbe genGateProbe(const mg::ai::GenCaps& caps, int loopIterations, std::size_t resultBoundBytes, std::size_t resultBytes, std::size_t systemBytes) {
    // A scripted tool-capable mock (never a transport) that always asks for probe_tool; the gate sits in front of it as on
    // the GEN route, and the loop runs with the GEN result bound.
    class AlwaysToolUse : public ai::ModelProvider {
    public:
        explicit AlwaysToolUse(GenGateProbe& p) : p_(p) {}
        std::string name() const override { return "gen-probe-mock"; }
        bool isMock() const override { return true; }
        ai::ProviderCapabilities capabilities() const override {
            auto c = ai::claudeCapabilities();
            c.toolUse = true;
            return c;
        }
        void cancel() override {}
        ai::StructuredResponse send(const ai::StructuredRequest& r) override {
            ++p_.innerSends;
            if (!r.turns.empty())
                for (const auto& tr : r.turns.back().toolResults) p_.toolResults.push_back((tr.isError ? "error: " : "ok: ") + tr.content.substr(0, 200));
            ai::StructuredResponse out;
            out.providerName = name();
            out.providerKind = ai::ProviderKind::Claude;
            out.isMock = true;
            out.model = r.model;
            out.ok = true;
            out.usage.reported = true;
            out.toolCalls = {ai::ToolCall{"probe-" + std::to_string(p_.innerSends), "probe_tool", Json::object()}};
            out.stopReason = ai::StopReason::ToolUse;
            out.stopReasonRaw = "tool_use";
            return out;
        }

    private:
        GenGateProbe& p_;
    };
    GenGateProbe probe;
    {
        std::lock_guard<std::mutex> lk(g_genRun.m);
        g_genRun.refusals.clear();
        g_genRun.adapterSendsAtFirstRefusal = -1;
    }
    AlwaysToolUse inner(probe);
    GenRequestGate gate(nullptr, &inner, caps, "low");
    ai::StructuredRequest req;
    req.model = "claude-opus-5-5";
    req.system = std::string(systemBytes, 's');
    req.turns = {{"user", R"({"role":"probe_role","task":"probe@1-8"})", {}, {}}};
    req.maxTokens = 1024;
    Json schema = Json::object();
    schema["type"] = "object";
    schema["properties"] = Json::object();
    schema["required"] = Json::array();
    schema["additionalProperties"] = false;
    const std::string big(resultBytes, 'r');
    std::vector<ai::ClientTool> tools{{{"probe_tool", "Returns a planted result (probe).", schema, true}, [big](const Json&) { return ai::ToolOutcome{true, big}; }}};
    ai::ToolLoopOptions opts;
    opts.maxIterations = loopIterations;
    opts.resultBoundBytes = resultBoundBytes;
    const auto res = ai::runToolLoop(gate, req, tools, opts);
    probe.code = res.ok ? "ok" : res.failure.code;
    probe.requests = res.iterations;
    return probe;
}
bool providerPinRefuses(const std::string& runProvider, const std::string& runModel, bool requestReachesClaude, const std::string& requestModel) {
    return pinRefuses(runProvider, runModel, requestReachesClaude ? ai::ProviderKind::Claude : ai::ProviderKind::LocalCompatible, requestModel);
}
}  // namespace testing
}  // namespace mgrv
