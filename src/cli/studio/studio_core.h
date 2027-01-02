#pragma once
// Studio command family `mg.studio.cli/1` (MG-662, R6-061). Contract: docs/cli/README.md (with its studio command line reference part) and
// specs/662-mg-662-studio-cli-core-command-family-json-envelope-exi/contracts/studio-cli.md.
//
// One Qt-free command core shared by two hosts: midigenesis_ws (persistent SQLite store, injected by
// src/cli_ws/studio_host.cpp) and midigenesis_studio_core (in-memory store only). A request envelope
// {command, params, base_revision?} is answered by one response envelope {schema, command, ok, result|error, revision,
// content_hash, warnings, dry_run}. Exit codes come from ONE table (exitTable()); verdicts of checks that ran are
// reported in result.outcome with exit 0. Offline: no provider, no network, no process launches.
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <iosfwd>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/analysis/originality_screen.h"
#include "midigenesis/core/exit_codes.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/result.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/service.h"

namespace mg::ai {
class KeyVault;
}
namespace mg::exporter {
class SynthBackend;
}

namespace mg::studio {

inline constexpr const char* kEnvelopeSchema = "mg.studio.cli/1";
inline constexpr std::size_t kMaxRequestBytes = 1024u * 1024u;

// The one exit-code table of Round 6 (0 and 2-7 keep their midigenesis_ws meaning); values from the canonical table
// in midigenesis/core/exit_codes.h (MG-1023).
enum ExitCode : int {
    kExitOk = mg::exitcode::kOk,
    kExitInternal = mg::exitcode::kInternal,
    kExitUsage = mg::exitcode::kUsage,
    kExitIo = mg::exitcode::kIo,
    kExitParse = mg::exitcode::kParse,
    kExitValidation = mg::exitcode::kValidation,
    kExitExport = mg::exitcode::kExport,
    kExitRefused = mg::exitcode::kRefused,
    kExitConsent = mg::exitcode::kConsentRequired,
    kExitBudget = mg::exitcode::kBudget,
    kExitProvider = mg::exitcode::kProviderFailure,
};

struct ExitRow {
    int code;
    std::string_view key;      // meaning key; the same number must carry the same key in every binary
    std::string_view meaning;  // one-line description
};

const std::vector<ExitRow>& exitTable();           // studio family: 0-10
const std::vector<ExitRow>& legacyExitTable();     // midigenesis: 0, 2-6
const std::vector<ExitRow>& workspaceExitTable();  // midigenesis_ws: 0, 2-7
bool inExitTable(int code);

// Exit code for an error code (total: every string maps to exactly one code of exitTable()). The workspace codes keep
// the numbers midigenesis_ws always gave them, except ws.schema.newer: 7 since MG-4909 (mg::wscli::exitCodeFor delegates here).
int exitCodeFor(std::string_view errorCode);

// Studio error codes (exact codes and `prefix.*` families) with their documented exit code.
struct ErrorCodeRow {
    std::string_view code;
    int exit;
};
const std::vector<ErrorCodeRow>& studioErrorCodes();

// ---------------- hosts ----------------
struct ProjectAccess {
    std::shared_ptr<void> hold;  // lock, guard, scratch folder: declared first, so it is released after the store
    std::shared_ptr<ws::WorkspaceStore> store;
    std::string note;  // MG-5235: what the open did (an upgrade and its safety copy); printed on the error stream
};

// MG-872: the Claude key ring of a host (`studio keys ...`). The vault stores keys by label in secure storage; the
// default ledger is the studio's machine-wide key-ring ledger; readClipboard returns the clipboard text (empty: not
// supported). Key text never leaves these ports except into the vault.
struct KeyRingAccess {
    std::shared_ptr<ai::KeyVault> vault;
    std::string defaultLedger;
    platform::SaveStep failRemovalSave = platform::SaveStep::None;  // test switch of `keys remove`; no product caller sets it
    std::function<Result<std::string>()> readClipboard;
    std::string testNotice;  // MG-4831: set only for a test's store; every key command shows it as a warning
    std::string testFolder;    // MG-4831: with a test's store, the only folder whose records are opened (`testNotice` is set)
    std::string personRecord;  // MG-4831: where the person's own record is; never opened with a test's store
};

// MG-1140: the render path of `studio listen packet`. The midigenesis_ws host loads the user's FluidSynth library from
// its absolute path (the library's sha256 must equal librarySha256) and the SoundFont approved by sha256 in the given
// approval manifest (MG-294); the core host has none (listen.renderer_unavailable unless --renderer osc).
struct ListenRendererRequest {
    std::string library, librarySha256, soundFont, approvalManifest;
};
struct ListenRenderer {
    std::shared_ptr<const exporter::SynthBackend> backend;
    std::string name, version, librarySha256, soundFontSha256;
};

// MG-1196: the call `studio critique s5a` hands to the host (Host::localModel) and its reply.
struct LocalModelCall {
    std::string endpoint;            // base URL, e.g. http://127.0.0.1:1234 (loopback host already checked)
    ai::StructuredRequest request;   // system text, one user turn, model, max output tokens, reasoning
    int timeoutSeconds = 300;
};
struct LocalModelReply {
    std::string text;        // the reply exactly as received
    bool truncated = false;  // the reply stopped at the output limit
};
struct LocalModelOutcome {
    Result<LocalModelReply> reply;
    bool requestSent = false;   // any part of the request left this program, also when `reply` is an error (a redirect)
    bool textRedacted = false;  // the privacy filter changed the system or user text before it was sent
    std::string requestSha256;  // sha256 of the exact request body sent ("" when nothing was sent)
};

struct Host {
    std::string program;  // shown in usage text
    // Opens a persistent project directory. Empty: this host has no persistent store (studio.host.no_persistent_store).
    // `write`: the command may write; `dryRun`: return a scratch copy, never the project itself.
    std::function<Result<ProjectAccess>(const std::string& dir, bool write, bool dryRun)> openProject;
    // MG-691: opens a database file as a store (the portable archive snapshots the project through it). Empty: this host
    // cannot write archives (studio.host.no_persistent_store). Trailing, so existing initialisers stay valid.
    ws::StoreOpener storeOpener;
    // MG-872: the key ring. Empty: this host has no secure key store (studio.host.no_key_store).
    std::function<Result<KeyRingAccess>()> keyRing;
    // MG-1140: FluidSynth for `studio listen packet` (empty: this host has none). Trailing, so initialisers stay valid.
    std::function<Result<ListenRenderer>(const ListenRendererRequest&)> fluidSynth;
    // MG-1196: one request to a local OpenAI-compatible server for `studio critique s5a` (empty: this host has no network
    // code, studio.host.no_local_model). The command has already checked consent and that the endpoint names a loopback
    // host; the host must still refuse, before connecting, a name that resolves to any non-loopback address and any
    // redirect (studio.provider.not_loopback), send at most once and never retry or switch provider. Trailing.
    std::function<LocalModelOutcome(const LocalModelCall&)> localModel;
    // MG-4303 FR-003: asks the person a question and gives the typed line; nullopt: no person at a terminal. Empty: this
    // process's own terminal. Only tests set it. Trailing, so initialisers stay valid.
    std::function<std::optional<std::string>(const std::string& question)> askPerson;
    // MG-1282: test switches of `studio export` (no product host sets them). Trailing.
    struct ExportFaults {
        platform::SaveStep archiveReplace = platform::SaveStep::None;  // fail the archive's replace step here
        platform::SaveStep outputSave = platform::SaveStep::None;      // fail the save of an exported file
        platform::SaveStep manifestSave = platform::SaveStep::None;    // fail the save of the export manifest
        platform::SaveStep reportSave = platform::SaveStep::None;      // MG-3524: fail the save of song.mid.export_report.json
    };
    ExportFaults exportFaults;
};

// MG-1140: sha256 of the running executable's own bytes ("" when unreadable; src/cli/studio_script.cpp).
std::string executableSha256();

// ---------------- commands ----------------
// MG-1282: for the export commands, which report a failed save in their own words.
struct OutputSave {
    platform::SaveStep failAt = platform::SaveStep::None;  // test switch: FolderFlush after the write, else instead of it
    std::optional<Error> cause;                            // out: the save's own error, when the save itself failed
};
// MG-4834: one of several files that a command writes in order (Invocation::writeOutputs).
struct OutputItem {
    std::string path, bytes, format;
    OutputSave* save = nullptr;  // test switch
};
class Invocation;
using Handler = std::function<Result<Json>(Invocation&)>;

// Catalog record of a command (MG-684, R6-062): what `studio --help --json` prints for it. Contract:
// tests/resources/generated/reference/cli/command-catalog.md and specs/684-mg-684-machine-readable-command-catalog-from-the-regist/contracts/.
// Every command fills it in its own registration row; a row without it is listed as incomplete and fails
// core.r6_studio_catalog_schema. Schemas use the draft 2020-12 subset of mg::mcp::checkSchema.
struct CatalogExample {
    std::vector<std::string> args;  // "studio", the command words, options; placeholders {song}, {outdir}, {project}
    int exit = 0;                   // documented exit code
    std::string description;        // one line
};

struct CatalogInfo {
    Json params;                        // parameter schema (closed object with bounds); null = missing
    Json output;                        // schema of the envelope `result`; null = missing
    std::vector<std::string> outcomes;  // result.outcome values (empty: the command reports no verdict)
    std::string sideEffect;             // read | propose | write | provider; empty = missing
    bool needsConsent = false;
    bool needsBudget = false;
    std::string baseRevision = "optional";  // none | optional | required
    std::vector<CatalogExample> examples;   // at least one
    std::string deprecated;                 // non-empty: deprecation entry (kept listed, never removed)
};

struct CommandRow {
    std::string name;     // command words joined by one space: "info", "snapshot", "do", later "group verb"
    std::string summary;  // one line
    std::function<bool(const Json& params)> writes;  // may write the workspace (null: never)
    bool needsPersistentStore = false;
    std::vector<int> exitCodes;  // declared exit codes; every one must be in exitTable() and 0, 1, 2 are required
    Handler handler;
    CatalogInfo catalog;  // MG-684: trailing, so positional rows without it still compile (then listed incomplete)
    // MG-677: the command needs no song; without --project/--input it runs on an empty in-memory workspace and the
    // envelope's revision and content_hash are null. Trailing member, so existing row initialisers stay valid.
    bool songOptional = false;
    // MG-917 (Round 7 G3): options that take no value for this command only (smf dump --notes --maps, plan set --probe);
    // each given one is passed as params.<name> = true. Trailing, so existing row initialisers stay valid.
    std::vector<std::string> flags;
    // MG-917: --input FILE is the command's own file (params.input), not a song to open; the command runs songless.
    bool inputIsFile = false;
    // MG-1196: without --json a successful run prints only result.text (critique facts prints its fact lines). Trailing.
    bool printsText = false;
    // MG-3703: options that take a value for this command only although they are value-less flags elsewhere (metrics batch
    // --list LIST); the command maps them itself. Trailing.
    std::vector<std::string> valueOptions;
    // MG-3823: more text for `studio <command> --help` of this one command, after its summary (empty: the general help).
    std::string details;
    // MG-3823: --project, --input, --score and --out inside the sealed holdout are refused before anything is opened.
    bool refusesHoldout = false;
};

class Registry {
public:
    void add(CommandRow row);
    const std::vector<CommandRow>& rows() const { return rows_; }
    // Longest registered name that is a prefix of `words` (word-wise); nullptr when none.
    const CommandRow* match(const std::vector<std::string>& words, std::size_t* consumed = nullptr) const;
    const CommandRow* find(std::string_view name) const;
    // Errors: studio.registry.name (empty or duplicate), studio.registry.exit_code (code outside the table or 0/1/2
    // missing), studio.registry.handler (no handler).
    Status validate() const;

private:
    std::vector<CommandRow> rows_;
};

// info, snapshot, do (src/cli/studio/studio_commands.cpp).
void addBuiltinCommands(Registry& r);
// MG-667 (R6-005): analyze seeds (src/cli/studio/studio_analyze_seeds.cpp).
void addAnalyzeSeedsCommand(Registry& r);
// MG-2630: analyze seeds-compare (studio_analyze_seeds.cpp) and analyze leaps (studio_analyze_leaps.cpp).
void addAnalyzeSeedsCompareCommand(Registry& r);
void addAnalyzeLeapsCommand(Registry& r);
void addAuditCommands(Registry& r);  // MG-677 (R6-043): audit export (src/cli/studio/studio_audit.cpp)
void addProviderCommands(Registry& r);  // MG-685 (R6-063): provider, consent, budget (src/cli/studio/studio_provider.cpp)
void addAdherenceCommand(Registry& r);  // MG-668 (R6-007): adherence (src/cli/studio/studio_adherence.cpp)
void addHarmonyCommand(Registry& r);  // MG-2303: harmony (src/cli/studio/studio_harmony.cpp)
void addToolSafetyCommands(Registry& r);  // MG-692 (R6-113): toolsafety group (src/mcp/studio/studio_toolsafety*.cpp)
void addToolSafetyLimitsCommand(Registry& r);  // MG-704 (R6-117): toolsafety limits (src/mcp/studio/studio_toolsafety_limits.cpp)
void addToolSafetyProposeOnlyCommand(Registry& r);  // MG-699 (R6-115): toolsafety propose-only (src/mcp/studio/studio_toolsafety_propose.cpp)
void addToolSafetyFuzzCommand(Registry& r);  // MG-698 (R6-114): toolsafety fuzz (src/mcp/studio/studio_toolsafety_fuzz.cpp)
void addToolSafetyInjectCommand(Registry& r);  // MG-700 (R6-116): toolsafety inject (src/cli/studio/studio_toolsafety_inject.cpp)
// MG-691 (R6-069): export, analyze, metrics, album create|add-track|order|check|export (src/cli/studio/studio_album_export.cpp).
void addAlbumExportCommands(Registry& r);
void addAlbumRelationsCommand(Registry& r);  // MG-759 (R6-100): album relations (src/cli/studio/studio_album_relations.cpp)
void addBenchCommand(Registry& r);  // MG-719 (R6-151): bench run (src/cli/studio/studio_bench.cpp)
void addMetricCardCommand(Registry& r);  // MG-730 (R6-199): metrics card (src/cli/studio/studio_metric_cards.cpp)
void addMetricDetailsCommand(Registry& r);  // MG-2997: metrics details (src/cli/studio/studio_metric_details.cpp)
void addMetricsBatchCommand(Registry& r);
void addRangeCommands(Registry& r);  // MG-3706: range variants|screen|build (src/cli/studio/studio_range.cpp)  // MG-3703: metrics batch (src/cli/studio/studio_metrics_batch.cpp)
void addScreenCommand(Registry& r);
// MG-1245: the approved reference sources of an MG-669 references manifest (`sources` only), with the same checks and
// error codes as `studio screen` (studio.parse/usage/io.reference(s), studio.usage.input_format).
// MG-2304, MG-2417: --tracks, --features and --record-reference-set, read alike by screen and by export --originality-screen.
Status readScreenChoice(const Json& params, analysis::ScreenOptions& options);
Result<std::vector<analysis::ScreenSource>> loadScreenReferences(const std::string& path);  // MG-669 (R6-008): screen (src/cli/studio/studio_screen.cpp)
// MG-690 (R6-068): branch list|create|switch|promote|merge|diff, revision restore|show, history list|search
// (src/cli/studio/studio_branch.cpp).
void addBranchCommands(Registry& r);
void addStorageCommands(Registry& r);  // MG-4263: storage cleanup (src/cli/studio/studio_storage.cpp)
// MG-686 (R6-066): plan show|lint|diff|apply (src/cli/studio/studio_plan.cpp).
void addPlanCommands(Registry& r);
void addPartCommands(Registry& r);  // MG-3521, MG-1663: part add, part alternatives (studio_part.cpp)
void addPrivateCommands(Registry& r);  // MG-4341: private list/add/remove/settle (studio_private.cpp)
void addMotifCommands(Registry& r);  // MG-4151: motif answer (studio_motif.cpp)
void addEditCommands(Registry& r);  // MG-689: edit apply, lock add/remove/list (studio_edit.cpp)
void addLyricCommands(Registry& r);  // MG-4123: lyric fit (studio_lyric.cpp)
void addReproduceCommand(Registry& r);  // MG-670: reproduce (studio_reproduce.cpp)
// MG-720 (R6-011): lab arm|plant|detect|rank|critic-ablation|critique-loop|qd|retry (src/cli/studio/studio_lab.cpp).
void addLabCommand(Registry& r);
void addLabSweepCommand(Registry& r);  // MG-3362
void addTheoryCommands(Registry& r);  // MG-757: theory check|key|export-notes (studio_theory.cpp)
void addHarmonyNotesCommand(Registry& r);  // MG-3320: theory harmony-notes (studio_harmony_notes.cpp)
void addSmfRisksCommand(Registry& r);  // MG-3334: smf risks (studio_smf_risks.cpp)
void addPreviewOutcomesCommand(Registry& r);  // MG-3327: preview outcomes (studio_preview_outcomes.cpp)
void addSongMeasureCommands(Registry& r);  // MG-1647..1649: melody expectancy, melody motifs, song dead-sections (studio_song_measure.cpp)
void addSongReplayCommand(Registry& r);   // MG-2609: song replay (studio_song_replay.cpp)
void addSongReportCommands(Registry& r);  // MG-3039, MG-2992, MG-3048: song completeness|sections|lineage (studio_song_reports.cpp)
void addAlbumRecordCommand(Registry& r);  // MG-3038: album record (studio_album_record.cpp)
void addAlbumStageCommand(Registry& r);   // MG-3823: album stage (studio_album_stage.cpp)
void addAlbumBibleCommands(Registry& r);  // MG-3825: album bible, album opinion (studio_album_bible.cpp)
void addTheoryFixturesCommands(Registry& r);  // MG-924..926: theory fixtures ... (studio_theory_fixtures.cpp)
void addScriptCommands(Registry& r);    // MG-697: run, replay (studio_script.cpp)
void addSongCommands(Registry& r);      // MG-696: song create, song status (studio_song.cpp)
void addValidityCommands(Registry& r);  // MG-722: validity metamorphic|levels|matrix (studio_validity.cpp)
void addAlbumArcCommand(Registry& r);   // MG-702: album arc (studio_album_arc.cpp)
void addAlbumTimbreCommand(Registry& r);  // MG-2667: album timbre (studio_album_timbre.cpp)
void addAlbumMotifMapCommand(Registry& r);  // MG-703: album motif-map (studio_album_motifs.cpp)
void addAlbumLinksCommand(Registry& r);  // MG-1234: album links (studio_album_links.cpp)
void addAlbumDuplicatesCommand(Registry& r);  // MG-746: album duplicates (studio_album_duplicates.cpp)
void addAlbumRepriseCommand(Registry& r);     // MG-3338: album reprise (studio_album_reprise.cpp)
void addAlbumSequenceCommand(Registry& r);  // MG-765: album sequence (studio_album_sequence.cpp)
void addAlbumBoundariesCommand(Registry& r);  // MG-1422: album boundaries (studio_album_boundaries.cpp)
void addAlbumSeamWindowCommand(Registry& r);  // MG-1983: album seam-window (studio_album_seam_window.cpp)
void addAlbumBibleCheckCommand(Registry& r);  // MG-1984: album bible-check (studio_album_bible_check.cpp)
void addAlbumCueCommands(Registry& r);  // MG-2204: album cue-sheet, album transition (studio_album_cues.cpp)
void addAlbumFindingsCommand(Registry& r);  // MG-1419: album findings (studio_album_findings.cpp)
const char* exportManifestSchema();  // MG-2204: the album export manifest schema id (studio_album_export.cpp)
void addKeysCommands(Registry& r);  // MG-872: keys list|add|remove|caps (studio_keys.cpp)
void addRoleCommands(Registry& r);  // MG-688: role list|show|run (src/mcp/studio/studio_roles.cpp)
void addProposalCommands(Registry& r);  // MG-688: proposals list|show|accept|reject (studio_proposals.cpp)
void addCritiqueCommands(Registry& r);  // MG-731: critique run|list|show (studio_critique.cpp)
void addCritiqueCheckCommand(Registry& r);  // MG-747: critique check (studio_critique_check.cpp)
void addCritiqueCounterfactualCommand(Registry& r);  // MG-748: critique counterfactual (studio_critique_counterfactual.cpp)
void addCritiqueConsistencyCommand(Registry& r);  // MG-749: critique consistency (studio_critique_consistency.cpp)
void addCritiqueS5aCommands(Registry& r);  // MG-1196: critique facts, critique s5a (studio_critique_s5a.cpp)
void addMglCommands(Registry& r);       // MG-751: mgl grammar|diagnostics|fuzz|roundtrip|validate|repair (studio_mgl.cpp)
void addAutoCommands(Registry& r);      // MG-767: auto run|status|log|curve|faults|stop (studio_auto.cpp)
void addAnalyzeFormScoreCommand(Registry& r);  // MG-920: analyze form-score (studio_analyze_form_score.cpp)
void addAnalyzeFormReviewCommand(Registry& r);  // MG-4172: analyze form-review (studio_analyze_form_review.cpp)
void addLabAttributesCommand(Registry& r);  // MG-923: lab attributes (studio_lab_attributes.cpp)
void addLabSeamTableCommand(Registry& r);  // MG-921: lab seam-table (studio_lab_seam_table.cpp)
void addLabLockCasesCommand(Registry& r);  // MG-922: lab lock-cases (studio_lab_lock_cases.cpp)
void addValiditySetCommands(Registry& r);  // MG-927..929: validity critique-set|paraphrase-audit|plan-fields, lab check-set (studio_validity_sets.cpp)
// MG-929: `validity levels --summary rho --recorded LIST` (studio_validity_sets.cpp); cmdLevels dispatches to it.
Result<Json> cmdLevelsSummary(Invocation& inv);
// MG-917..919 (Round 7 G3): smf dump|diff|write, mgl ablate, plan set, lab control|perturb (studio_music_inputs.cpp).
void addMusicInputCommands(Registry& r);
void addCorpusCommands(Registry& r);    // MG-913: corpus census|read|attributes|taxonomy|holdout-verify (studio_corpus.cpp)
void addChartCommands(Registry& r);     // MG-3572..3574: chart parity|manifest|corpus (studio_chart.cpp)
void addStatsCommands(Registry& r);     // MG-898..MG-902: stats describe|paired|proportion|association|adjust|bootstrap (studio_stats.cpp)
void addStatsPowerCommand(Registry& r);      // MG-903: stats power (studio_stats_power.cpp), called by addStatsCommands
void addStatsMultiverseCommand(Registry& r); // MG-904: stats multiverse (studio_stats_multiverse.cpp)
void addListenCommands(Registry& r);         // MG-1140: listen packet|unblind (studio_listen.cpp)
void addStatsValidateCommand(Registry& r);   // MG-905: stats validate (studio_stats_validate.cpp)
void addProofDCommands(Registry& r);         // MG-3592: proof-d record (studio_proof_d.cpp)
void addAudibilityCommands(Registry& r);     // MG-3608: audibility plan|receipt|check (studio_audibility.cpp)
void addSoundCommands(Registry& r);          // MG-3678: sound check (studio_sound.cpp)
const char* editOpsSchemaText();     // MG-689: the op-file schema (docs/cli/schema/edit-ops.schema.json)
const Registry& builtinRegistry();

// MG-4363: the provider replies a command received, held by run() and executeRequest() outside their try, so that no way
// the command ends loses one. The text lives only here, in memory: shown, never stored (MG-4131 FR-014).
struct ArrivedReply {
    std::string text;
    std::string sha256;
    std::string stopReason;  // the named stop reason
    int turn = 0;            // 0 the first reply, 1 the repair reply (song create)
    std::string kind;        // "cut", "prose" (not a JSON object), "refused" (a plan the planner refused) or "whole"
    bool inResult = false;   // the command's own result holds it (provider send's reply, song create's received)
    int line = 0;            // studio run and studio replay: the script line whose command received it (0: not a script)
    bool usable() const { return kind == "whole"; }
    // MG-4205's received object plus `usable`: {text, bytes, sha256, stop_reason, turn, usable}, and `line` in a script.
    Json toJson() const;
};
struct ArrivedReplies {
    bool on = false;  // switched on by song create and provider send; other commands are not changed
    std::vector<ArrivedReply> replies;
    std::string keptDraft;  // song create: the flow reached the plan step with a model plan made from these replies
    std::string storedPlan;  // MG-4416, song create: the draft whose song holds the plan made from them; the flow may not have taken it up yet
    void add(const std::string& text, const std::string& stopReason, const std::string& kind);
    void refuseLast();    // song create: the planner refused the plan of the last reply, so it is not usable
    void markInResult();  // every reply so far
    void resultLost();    // the result that held them is gone (an exception): none counts as in the result any more
    void keep(const std::string& draft) { keptDraft = draft; }
    // The replies the person has not seen and the song does not keep, in turn order.
    std::vector<const ArrivedReply*> unaccounted() const;
    // Sets result.received (the last unaccounted reply) and result.received_earlier (the ones before it, only when there
    // are several), and result.draft when kept. A result that is not an object is left as it is.
    void fill(Json& result) const;
    // The marker lines of every unaccounted reply, in turn order (contracts/studio-output.md of MG-4363).
    std::string blocks() const;
    // The end of an error message whose result returns the replies; a plan that is stored is named (MG-4416).
    std::string returnedNote() const;
    std::string storedNote() const;
    // What a message says about the replies ("" when none arrived): for the catch blocks.
    std::string arrivedNote() const;
    // The part of the failed-output sentence about replies that are neither kept nor seen ("" when none).
    std::string lostNote() const;
};

// What a handler sees: the opened song, its params and the run options.
class Invocation {
public:
    ws::WorkspaceService& service;
    const Json& params;
    bool dryRun = false;
    bool allowLockOverride = false;  // RP-179 C07-R3: --allow-lock-override (a workspace command may clear a lock)
    std::string projectDir;  // empty in --input mode
    std::vector<std::string> warnings;
    // MG-685: the run's id generator and clock (--seed, --clock), for records a command writes outside a commit.
    ws::IdGenerator* ids = nullptr;
    std::function<ws::UtcTime()> now;
    // MG-690: the --base-revision (request base_revision) that run() already checked against the head of branch(); a
    // command that needs the reviewed base (merge, promote) reads it here.
    std::optional<std::string> baseRevision;
    // MG-690: a result object printed beside the error when the handler fails (the merge conflict report).
    std::optional<Json> errorResult;
    // MG-4363 (replaces MG-4205's cutReply): the replies received so far, owned by run() or executeRequest(); null when
    // a handler is called by anything else. dispatchProvider records into it when `on`.
    ArrivedReplies* arrived = nullptr;
    // MG-686: the --seed that run() parsed (null when not given); plan commands compile with it (default 1).
    std::optional<std::uint64_t> seed;
    // MG-697: what the script commands record and need: the command table run() used, the --clock text as given, and
    // the --input/--score/--spec file the song was read from (empty with --project or without a song).
    const Registry* registry = nullptr;
    std::optional<std::string> clock;
    std::string inputPath;
    // MG-891: analyze and snapshot of an MGL plan: the realisation mode (--engine-mode) and whether the song is the
    // realisation of an MGL plan (so the output reports `realisation`).
    gen::EngineMode engineMode = gen::EngineMode::Default;
    bool mglRealisation = false;
    // MG-691: the opened store (persistent project or in-memory song) and the host; trailing, set by run().
    ws::WorkspaceStore* store = nullptr;
    const Host* host = nullptr;
    // MG-872: the standard input (keys add --key-from stdin).
    std::istream* in = nullptr;
    // MG-688: the diagnostics stream (role run --events writes one JSON line per tool-loop event here).
    std::ostream* err = nullptr;
    // MG-4917: files this command reads that no option names, such as the songs of a list. Added before the first write.
    std::vector<std::string> alsoReads;
    // MG-4917: options that name an output, so that `--out FILE` is not taken for a file the command reads. A command whose
    // own option names an output adds it, because another command can read a file under the same option name.
    std::set<std::string> outputOptions = {"out", "plan_out", "labels_out", "json_out", "md", "cells", "transcript"};
    bool privateStateSaid = false;  // MG-4303: sayPrivateState (studio_provider.h) prints its line once for each command
    // MG-897: the --engine-family the --input MGL plan was realised with (unset without the option) and its cell counts.
    std::optional<std::string> inputEngineFamily;
    mgl::FamilyCounts inputFamilyCounts;

    Invocation(ws::WorkspaceService& s, const Json& p) : service(s), params(p) {}
    // Branch the command addresses: params.branch, else "main".
    std::string branch() const;
    // MG-4917: refuses (studio.usage.output_is_input, exit 2) when one of `outputs` is a file that this command reads: the
    // song, a file that an option or a word names, or one of alsoReads, under any spelling or link. --overwrite does
    // not change that. writeOutput asks it for its own path; a command with several outputs asks for all before the first.
    Status keepInputs(const std::vector<std::string>& outputs) const;
    // Writes an output file: refused when it is an input (keepInputs), inside the project directory (studio.output.inside_project, 7), when it exists
    // without params.overwrite (studio.output.exists, 7) or the parent folder is missing (studio.io.output, 3). In a
    // dry run every check runs and nothing is written. Returns {format, bytes, sha256, written} (never the path).
    // When the file is in place but its folder was not flushed (Linux and macOS): success with a warning (MG-1282).
    Result<Json> writeOutput(const std::string& path, const std::string& bytes, const std::string& format, OutputSave* save = nullptr);
    // MG-4363: writeOutput's checks before anything is sent (inside the project, existing file, missing folder), plus,
    // with `probe`, that a file can be made there: a probe file next to the target, removed at once (save->failAt ==
    // Create makes it fail, for tests). The same codes as writeOutput.
    Status checkOutputPlace(const std::string& path, bool probe = false, const OutputSave* save = nullptr) const;
    // MG-4834: writes the files in order and stops at the first that fails. Its error keeps that file's code and names the files
    // already written, those that replaced an older file, and the ones not written. Files already written stay.
    Result<std::vector<Json>> writeOutputs(const std::vector<OutputItem>& items);
    // MG-1282: one warning per run that files are in place but their folder was not flushed.
    void warnFolderNotFlushed(const std::string& reason);
};

// MG-3048: the checked lineage record of a phrase, as `studio song lineage` prints it and `studio export --phrase` writes it.
// Errors: studio.usage.track, studio.usage.bars, studio.report.false and the reads' own codes (studio_song_reports.cpp).
Result<Json> phraseRecord(Invocation& inv, const ws::Snapshot& shown, StableId track, int firstBar, int lastBar);

// MG-1022 (Round 8 F07-4): a research input the caller must name (no docs default). `key` is the params key
// (`tuning_prompts` for --tuning-prompts), `what` its description in the refusal.
struct RequiredInput {
    const char* key;
    const char* what;
};
// The refusal for every required input that is absent or empty in `params`, in the given order: code
// studio.usage.input_missing (exit 2), one line `missing input --<option> (<what>)` per missing input. nullopt when all
// are given. Callers check it before opening any file.
std::optional<Error> missingInputs(const Json& params, std::initializer_list<RequiredInput> inputs);

// MG-891: how analyze --all and snapshot realised an MGL plan: source mgl_plan, the seed (1 when --seed is absent),
// the engine mode, humanize off and groove 0 (the MGL compiler never humanises and applies no groove), and the
// notes_sha256 of the realised score by the scored-notes rule (per track, notes in onset order (stable); sha256 of
// "start:duration:pitch:velocity" lines; then sha256 of the per-track hashes, one per line), so a runner can check
// that analyze measured the notes snapshot wrote.
Json realisationJson(const Invocation& inv, const Composition& score);

// MG-697 (R6-070): executes ONE request envelope {command, params?, base_revision?} against an already opened song,
// exactly as run() does after opening it: catalog parameter check, base-revision check against the head of the
// addressed branch, handler, head. No song is opened and nothing is printed. Returns the response envelope (the keys
// run() prints with --json) and its exit code.
struct RequestOptions {
    bool dryRun = false;
    bool allowLockOverride = false;
    std::string projectDir;
    std::optional<std::uint64_t> seed;
    std::optional<std::string> clock;
    std::string inputPath;
    const Registry* registry = nullptr;
    std::vector<std::string> alsoReads;  // MG-4917: what the caller itself reads (the script of studio run)
    // MG-767: the running host's store, ids and clock, so script lines of store-backed commands (studio auto) see the
    // same project as `studio <command>`; trailing, so existing initialisers stay valid.
    ws::WorkspaceStore* store = nullptr;
    ws::IdGenerator* ids = nullptr;
    std::function<ws::UtcTime()> now;
};
struct Executed {
    Json envelope;
    int exit = 0;
    // MG-4363: the replies the line received and neither showed nor kept (also in envelope.result.received), so that
    // studio run and studio replay hand them on in their own result.
    std::vector<ArrivedReply> received;
};
Executed executeRequest(const Registry& registry, ws::WorkspaceService& service, const Json& request, const RequestOptions& options);

// MG-697 test only (cli.r6_studio_script_kill_census): called by `studio run` after each executed line ("line", its
// number) and right before the atomic commit ("commit", 0). Pass an empty function to remove.
void setScriptProbeForTest(std::function<void(std::string_view point, int line)> probe);

// MG-4834 test only: called right before a command writes its output files, with their places. Pass an empty function to remove.
void setOutputProbeForTest(std::function<void(const std::vector<OutputItem>& items)> probe);

// MG-3066 test only (backlog.mg3066.ac01_max_seconds_incomplete): replaces the elapsed seconds that `studio validity
// metamorphic --max-seconds` compares with its budget before each pair. Pass an empty function to remove.
void setValidityElapsedForTest(std::function<double()> elapsedSeconds);

// MG-5012 test only (listen.unblind_write_together): `studio listen unblind` puts its result files in place as one set; a
// file whose name makes `failsAt` true fails there as if the system call had failed. Pass an empty function to remove.
void setUnblindWriteFaultForTest(std::function<bool(const std::string& fileName)> failsAt);

// Runs `studio <command words> [options]` (args[0] must be "studio"). One envelope on `out` with --json; diagnostics
// on `err`; `in` is read only by `--request -`. Returns the exit code.
int run(const std::vector<std::string>& args, const Host& host, std::ostream& out, std::ostream& err, std::istream& in,
        const Registry& registry = builtinRegistry());

}  // namespace mg::studio
