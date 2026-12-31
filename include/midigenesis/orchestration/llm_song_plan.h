#pragma once
// LLM planning in song sessions (MG-593, Round 4). Contract: specs/593-mg-593-llm-planning-in-song-sessions/contracts/llm-song-plan.md.
// The song-session planner asks the connected model for the MGL plan of a song session and starts tasks only from the
// plan the person approved:
// - begin() records a write-ahead `plan.llm.request` event (attempt, turn, SHA-256 of the exact request, brief hash,
//   provider label) in one store transaction and only then returns the request; the caller sends it through the
//   provider it was given (the studio's MG-482 chain: validation, audit, privacy, budget, consent). The planner never
//   constructs a provider and never sends anything itself except in run(), which calls the provider it is handed.
// - receive() checks the reply: the MGL text (first fenced block or from the `MGL` header line, at most 64 KiB) must
//   load and validate (mgl::checkPlan) and the derived MG-452 PlanDraft must pass validatePlanDraft. The model supplies
//   the title, sections and (when the person left it empty) the key; the person's prompt, genre, mood, target duration,
//   instruments, constraints, enabled task kinds, tempo and metre are kept. Research mismatch item 11b (2026-12-03): a
//   plan TEMPO or METER different from the brief's never replaces it; each difference is a PlanDivergence (brief value
//   and plan value) stored with the result and shown with the proposal, and the plan's value is adopted only when the
//   person chooses it (adoptPlanValue on the reviewed draft); the adoption record says which divergences were adopted. An invalid first reply gets exactly one
//   repair turn (a second recorded request naming the reason codes); provider failures, refusals and truncation are
//   never repaired or resent. The outcome is stored as one `plan.llm.result` event (proposed with the MGL and draft as
//   blobs and the provenance, refused with bounded reasons, or provider_failed) before it is returned for display.
// - planOffline() is the only offline path: the built-in MG-203 lead composer plan, accepted only with a fallback
//   announcement that was shown to the person (the MG-590 notice or the MG-592 flow), recorded as offline_fallback.
// - adoptAndStart() is the person's approval: the reviewed draft is saved through PlanEditor (person), the MG-359
//   session is started from it, a `plan.llm.adopted` event links proposal, plan, revision and session (edited flag),
//   guided sessions get the person's MG-367 plan approval and their tasks without prerequisites move queued -> ready
//   (system, "prerequisites met"). Nothing is dispatched.
// - history() folds the events: a request without a result is uncertain and is never resent automatically.
// Raw replies are never stored (only hashes, the validated MGL and checker reasons). Part of mg_core: no Qt, no network.
// MG-5293: with setKeepUnusedText the words of a cut-off, failed or unreadable reply are kept like the text of a refused plan.
// MG-624 (refused plan retention, contract specs/624-mg-624-refused-plan-retention/contracts/refused-plan.md): a refused
// attempt keeps the extracted MGL text of its last reply (never the raw reply) as a `draft` blob written in the same
// transaction as its result event, which names it in `localOnlyDraft` (portable archives leave such drafts out by
// default, ws::kLocalOnlyDraftsExclusion). repairRefused() is the person's local repair: the edited text is checked with
// checkLlmPlanReply, stored the same way in a `plan.llm.repair` event and, when valid, becomes the attempt's proposal
// (provenance personRepaired). Nothing here contacts a provider.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/mgl/song_flags.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/orchestration/plan_editing.h"
#include "midigenesis/orchestration/plan_report.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kLlmPlanEventSchema = "mg.plan.llm/1";
inline constexpr const char* kLlmPlanRequestEvent = "plan.llm.request";
inline constexpr const char* kLlmPlanResultEvent = "plan.llm.result";
inline constexpr const char* kLlmPlanAdoptedEvent = "plan.llm.adopted";
inline constexpr const char* kLlmPlanRepairEvent = "plan.llm.repair";  // MG-624
inline constexpr const char* kLlmPlanRunEvent = "plan.llm.run";        // MG-4871: a generation of the approved plan has started
// MG-1961: the announced fix of a refused attempt, staged for the person's review (the attempt stays refused).
inline constexpr const char* kLlmPlanFixStagedEvent = "plan.llm.fix_staged";
// MG-624: event payload field naming a `draft` blob that stays local (left out of portable archives by default).
inline constexpr const char* kLocalOnlyDraftField = "localOnlyDraft";
// MG-5293: beside it, when the kept text isn't the whole last answer: the first 64 KiB, or the plan that came before a repair.
inline constexpr const char* kKeptPartField = "keptPart";
inline constexpr const char* kKeptBeginning = "beginning";
inline constexpr const char* kKeptEarlierPlan = "earlier_plan";
inline constexpr std::size_t kMaxLlmPlanReplyBytes = 65536;
inline constexpr std::size_t kMaxLlmPlanReasons = 20;
inline constexpr std::size_t kMaxLlmPlanReasonBytes = 300;
inline constexpr int kMaxLlmPlanRepairTurns = 1;
inline constexpr int kDefaultLlmPlanMaxTokens = 4096;
// MG-1128: one bounded continuation turn when a first plan reply stops at the output limit with text (opt-in per
// planner, PlanContinuationOptions); a repair request never gets one. The continuation sends the conversation so far
// (the cut-off reply as the model's turn) plus this one user turn, nothing else.
inline constexpr int kMaxLlmPlanContinuationTurns = 1;
inline constexpr const char* kPlanContinueText = "Continue the plan exactly where it stopped; do not repeat any text.";
// MG-1128: the single failure code of each plan stop (plan calls only; role calls keep their codes, MG-1141).
inline constexpr const char* kPlanStopMaxTokens = "provider.max_tokens";
inline constexpr const char* kPlanStopRefusal = "provider.refusal";
inline constexpr const char* kPlanStopPauseTurn = "provider.pause_turn";
inline constexpr const char* kPlanStopContextWindow = "provider.context_window_exceeded";
// MG-4740: a plan request that was recorded and then not sent, because a lock is in the way. As the answer to a repair request it
// leaves the first answer refused with its reasons and its text.
inline constexpr const char* kPlanLocked = "plan.locked";
inline constexpr const char* kPlanStopReserve = "budget.tokens";
inline constexpr const char* kPlanSourceModel = "model";
inline constexpr const char* kPlanSourceOffline = "offline_fallback";

// Who answers: labels only (no URL, credential or key).
struct PlanProviderLabel {
    std::string provider;      // e.g. the chain name
    std::string providerKind;  // ai::providerKindName
    std::string model;         // "" = provider default
    bool mock = false;
};
PlanProviderLabel labelOf(const ai::ModelProvider& p, std::string model = {});

struct PlanReason {
    std::string code;     // plan.llm.* | mgl.* | plan.*
    std::string where;    // "line:col", plan field, or ""
    std::string message;  // checker text, sanitized, <= 300 bytes
    std::string hint;     // MG-625: concrete fix (lint hint or kit rule), <= 300 bytes; stored only when non-empty
    bool operator==(const PlanReason&) const = default;
};

// MG-625 prompt options of the planner (contract specs/625-mg-625-prompt-kit-in-the-product/contracts/prompt-kit.md).
inline constexpr int kPlanPromptVersionMg593 = 1;  // the MG-593 plan prompt and repair wording (historical)
inline constexpr int kPlanPromptVersionKit = 2;    // the lab prompt kit K4 rules and repair wording
inline constexpr int kPlanPromptVersionGuide = 3;  // MG-628: kit rules + songwriter guide (A/B arm B, opt-in; default stays 2)
// MG-3793: the kit rules (version 2) with the lint-clean model reference (MG-3792) and the plan.ranges v1 block (role ranges, engine
// minimums). Chosen with setPromptOptions or `studio song create --plan-prompt 4`; the default stays 2 until it is measured.
inline constexpr int kPlanPromptVersionRanges = 4;
// MG-3829: versions 2, 3 and 4 with the texts that no longer call VOICING without effect. Opt-in; the default stays 2.
inline constexpr int kPlanPromptVersionKitVoicing = 5;
inline constexpr int kPlanPromptVersionGuideVoicing = 6;
inline constexpr int kPlanPromptVersionRangesVoicing = 7;
// MG-3950: versions 5, 6 and 7 with the directions that change the notes (FOLLOW HARMONY on a THEME track, VARIATION, DEVELOPMENT,
// ENERGY a TO b). Opt-in; the default stays 2.
inline constexpr int kPlanPromptVersionKitDirections = 8;
inline constexpr int kPlanPromptVersionGuideDirections = 9;
inline constexpr int kPlanPromptVersionRangesDirections = 10;
inline constexpr int kPlanPromptVersionLast = kPlanPromptVersionRangesDirections;
// The version's texts say that these directions act, so the kit rules do not call them without effect.
inline constexpr bool planPromptAllowsDirections(int v) { return v >= kPlanPromptVersionKitDirections && v <= kPlanPromptVersionLast; }
inline constexpr bool isPlanPromptVersion(std::int64_t v) { return v >= kPlanPromptVersionMg593 && v <= kPlanPromptVersionLast; }
inline constexpr std::size_t kMaxPlanLintFindingsInRepair = 20;
inline constexpr std::size_t kMaxPlanLintTextBytes = 12288;
// Local reasoning default of the plan stage: low effort (research R4: pilot P1a F-P1-3 measured 94% of local output as
// reasoning; register S1126 documents low as a supported level and `reasoning_effort` is the OpenAI-compatible field).
inline constexpr const char* kDefaultPlanReasoning = "low";
// MG-3836: the version of options that name none (kPlanPromptVersionKit). Requests of an experiment arm or a record name
// their version and never read this. The switch is for tests only: it replaces the default while it lives.
int defaultPlanPromptVersion();
class ScopedPlanPromptDefaultForTests {
public:
    explicit ScopedPlanPromptDefaultForTests(int version);
    ~ScopedPlanPromptDefaultForTests();
    ScopedPlanPromptDefaultForTests(const ScopedPlanPromptDefaultForTests&) = delete;
    ScopedPlanPromptDefaultForTests& operator=(const ScopedPlanPromptDefaultForTests&) = delete;

private:
    int before_;
};
struct PlanPromptOptions {
    int version = defaultPlanPromptVersion();   // 1 = MG-593, 2 = kit, 3 = kit + songwriter guide (MG-628), 4 = kit + ranges (MG-3793), 5 to 7 = 2 to 4 with VOICING right (MG-3829), 8 to 10 = 5 to 7 with the directions right (MG-3950)
    bool enforceKit = false;               // plan.kit.* findings send the reply back (default: advisories only)
    std::string reasoning = kDefaultPlanReasoning;  // ai::StructuredRequest::reasoning ("" = model default)
    bool lessons = false;  // MG-1975: add the advisory plan.lessons v1 block to the system text (not v1)
    bool counterexamples = false;  // MG-2708: end a repair turn with the typed counterexamples and the statements to keep (not v1)
    bool grammar = false;  // MG-2709: end the system text with plan.grammar v1 and the MGL grammar (EBNF), as `mgl grammar` prints it (not v1)
    // MG-1965: send a tempo or metre nobody chose as a marked default line (planRequestBriefText) and record
    // `defaultsMarked: true` on the request event (not v1). Off: every request is byte-identical to before.
    bool markDefaults = false;
    // MG-1254: attach the MGL grammar in this format to the plan and the repair request ("" = none, the default).
    std::string grammarFormat = {};
};
struct PlanCheckOptions {
    bool lintErrorsRefuse = false;  // MG-619 lint errors become refusal reasons (the planner sets this for model replies)
    bool enforceKit = false;        // plan.kit.* findings become refusal reasons
    // MG-1977: the owner's private deny list of artist, band and song names (never stored). Imitation phrases are
    // always scanned; every hit is a refusal reason plan.artist_reference (see plan_artist_scan.h).
    std::vector<std::string> artistDenyList;
    // MG-3950: the prompt version the reply answers. From version 8 on plan.kit.unrealised is not reported.
    int promptVersion = kPlanPromptVersionKit;
};
// Kit rule codes (advisories unless enforced): plan.kit.no_harmony, plan.kit.no_bass, plan.kit.no_lead,
// plan.kit.no_harmony_part, plan.kit.no_register, plan.kit.section_length, plan.kit.loop_length, plan.kit.avoid_engine,
// plan.kit.unrealised.
const std::vector<std::string>& planKitRules();

// The MG-590 seam: the presentation sets `shown` only after the person saw the notice naming `reason`.
struct FallbackAnnouncement {
    std::string reason;
    bool shown = false;
};

// Research mismatch item 11b: a plan value that differs from the person's brief. The brief's value stays in the draft.
inline constexpr const char* kDivergenceTempo = "tempo";
inline constexpr const char* kDivergenceMeter = "meter";
// MG-1966: the plan's KEY differs from a key the brief states (tonic pitch class and mode family, mgl::sameKey).
inline constexpr const char* kDivergenceKey = "key";
struct PlanDivergence {
    std::string field;  // tempo | meter | key
    std::string brief;  // the brief's value as text ("120", "4/4"), kept in the draft
    std::string plan;   // the plan's value as text, adopted only by the person's choice
    bool operator==(const PlanDivergence&) const = default;
};
// "The plan proposes tempo 140 BPM; your brief's 120 BPM is kept (choose the plan's value to use it)."
// With the translation of the same plan, a value that nobody chose is not called the brief's (MG-1982):
// "The plan proposes tempo 140 BPM; you chose none, so 120 BPM is kept (choose the plan's value to use it)."
std::string divergenceText(const PlanDivergence& d, const std::vector<PlanPart>& translation = {});
// The person's explicit choice of the plan's value: the draft with that field set to `d.plan`. A malformed value or an
// unknown field leaves the draft unchanged.
PlanDraft adoptPlanValue(const PlanDraft& draft, const PlanDivergence& d);
// Whether `draft` carries the plan's value of `d` (used for the adoption record). Keys are compared as keys: "Gm" is "G minor".
bool usesPlanValue(const PlanDraft& draft, const PlanDivergence& d);

// MG-674 (R6-017): the explicit, scriptable approval of plan values. `acceptPlanValue` lists the conflict fields whose
// plan value is taken (API field `acceptPlanValue`; CLI `--accept-plan-value <field>` on the studio song commands,
// MG-696); every other conflict keeps the brief's value. Each conflict gives one decision, recorded in the adoption
// event (`decisions`) and rendered for run manifests by planValueDecisionsJson. Contract:
// specs/674-mg-674-brief-constraint-re-check-gate/contracts/recheck-and-decisions.md.
inline constexpr const char* kAcceptPlanValueFieldCode = "orch.llmplan.accept_field";
inline constexpr const char* kDecisionBriefKept = "brief_kept";
inline constexpr const char* kDecisionPlanAccepted = "plan_accepted";
inline constexpr const char* kDecisionEditorValue = "editor_value";  // MG-3988: a value of the person's own, neither the brief's nor the plan's
inline constexpr const char* kDecisionSourceDefault = "default";
inline constexpr const char* kDecisionSourceAccept = "accept_plan_value";
inline constexpr const char* kDecisionSourceInvalid = "invalid_plan_value";
inline constexpr const char* kDecisionSourceEditor = "plan_editor";
const std::vector<std::string>& acceptPlanValueFields();  // tempo, meter, key (MG-1966)
struct PlanValueDecision {
    std::string field, brief, plan;
    std::string decision;  // brief_kept | plan_accepted | editor_value
    std::string source;    // default | accept_plan_value | invalid_plan_value | plan_editor
    std::string value{};   // the used value of editor_value; empty (and not written) otherwise
    bool operator==(const PlanValueDecision&) const = default;
};
// One decision per divergence (in order). Errors: orch.llmplan.accept_field (a name that is not a conflict field).
// Duplicate names count once.
Result<std::vector<PlanValueDecision>> planValueDecisions(const std::vector<PlanDivergence>& divergences, const std::vector<std::string>& acceptPlanValue);
// The draft with the value that each field gets. MG-3988: a value in `draft` that is neither the brief's nor the plan's stays, whatever
// was accepted, and its decision becomes editor_value. Otherwise the decision gives the plan's or the brief's value; a plan value
// that cannot be adopted (malformed) turns its decision into brief_kept / invalid_plan_value. An empty key is no value.
PlanDraft applyPlanValueDecisions(const PlanDraft& draft, const std::vector<PlanDivergence>& divergences, std::vector<PlanValueDecision>& decisions);
Json planValueDecisionsJson(const std::vector<PlanValueDecision>& decisions);  // [{field, brief, plan, decision, source}], and value for editor_value
std::vector<PlanValueDecision> planValueDecisionsFromJson(const Json& a);

enum class LlmPlanStatus { Proposed, NeedsRepair, Refused, ProviderFailed, OfflineFallback, Uncertain };
std::string_view llmPlanStatusName(LlmPlanStatus s);  // proposed | needs_repair | refused | provider_failed | offline_fallback | uncertain

// ---------------- pure helpers ----------------
// The request: system = planner role + the MG-163 MGL model reference; one user turn = planBriefText(base) plus the
// structural rules and, for a repair, the reason codes of the rejected reply.
// This signature builds the MG-593 (v1) request byte for byte; the planner uses the options overload below.
ai::StructuredRequest llmPlanRequest(const PlanDraft& base, const std::string& model = {}, int maxTokens = kDefaultLlmPlanMaxTokens,
                                     const std::vector<PlanReason>& repairReasons = {});
// MG-625: the request for a prompt version (catalogue plan.system / plan.repair). `lintText` (planLintText) is added to
// a v2 repair turn; "" = no lint report (the reply did not load).
ai::StructuredRequest llmPlanRequest(const PlanDraft& base, const std::string& model, int maxTokens, const std::vector<PlanReason>& repairReasons,
                                     const PlanPromptOptions& options, const std::string& lintText = {});
// MG-1964 (contract specs/1964-mg-1964-mgl-plan-and-diagnostics-system-create-part-2-of-part-3/contracts/repair-turn.md):
// the full payload of a repair turn. For prompt versions 2 to 4 the turn renders `plan.repair` v3: the failed checks
// (code | where | message | required), the minimal conflict set (distinct code and location pairs: the reasons
// labelled hard, then the advisories not already listed labelled soft, at most kMaxPlanConflictLines per label), the
// rejected plan as the model wrote it (at most kMaxPlanRejectedQuoteBytes, cut at a UTF-8 boundary) and the lint
// report. Version 1 (MG-593) ignores everything but the reasons' codes and locations, as before.
inline constexpr std::size_t kMaxPlanConflictLines = 20;
inline constexpr std::size_t kMaxPlanRejectedQuoteBytes = 16384;
struct PlanRepairPayload {
    std::vector<PlanReason> reasons;     // refusal reasons: hard
    std::vector<PlanReason> advisories;  // advisories not enforced: soft
    std::string rejectedMgl;             // the rejected plan text ("" = the reply held none)
    std::string lintText;                // planLintText ("" = no lint report)
};
// The conflict-set lines ("- hard: CODE at WHERE", "- soft: ..."; "- soft: none" when there is no soft line).
std::string planConflictSetText(const std::vector<PlanReason>& hard, const std::vector<PlanReason>& soft);
ai::StructuredRequest llmPlanRepairRequest(const PlanDraft& base, const std::string& model, int maxTokens, const PlanRepairPayload& repair,
                                     const PlanPromptOptions& options);
// MG-1965: the brief lines of a plan request. planBriefText(base) unless options.markDefaults is set (version 2 and
// later); then a tempo or metre nobody chose is sent as "Tempo: 120 BPM (a default: the person did not choose it, so the
// plan may set another)" (the same for Metre), in planBriefText's order. The stored session brief never carries the mark.
inline constexpr const char* kPlanDefaultMark = " (a default: the person did not choose it, so the plan may set another)";
std::string planRequestBriefText(const PlanDraft& base, const PlanPromptOptions& options);
bool planRequestMarksDefaults(const PlanPromptOptions& options);  // markDefaults and not version 1
std::string llmPlanRequestDigest(const ai::StructuredRequest& req);  // SHA-256 hex of the canonical request JSON
std::optional<std::string> extractMgl(std::string_view reply);

struct LlmPlanCheck {
    bool ok = false;
    PlanDraft draft;  // valid when ok
    std::string mgl;  // extracted MGL text, with the lines that the program added (MG-3546)
    std::string sentMgl;  // the text as the AI or the person wrote it; a repair is compared with this one (MG-1982)
    std::vector<PlanReason> reasons;  // empty when ok; bounded
    int droppedReasons = 0;           // MG-1980: reasons beyond kMaxLlmPlanReasons that were left out
    // MG-625: the MG-619 lint report of the loaded plan (absent when it did not load) and the kit rule findings.
    bool linted = false;
    std::string lintText;                 // planLintText of the report ("" when not linted)
    std::size_t lintErrors = 0, lintWarnings = 0;
    std::vector<PlanReason> advisories;   // plan.kit.* and lint warnings, not refusal reasons unless enforced
    std::vector<PlanDivergence> divergences;  // item 11b: plan tempo / metre that differ from the brief (brief kept)
    // MG-1978: set only when the brief states a length and the plan does not fit
    std::optional<mgl::PlanLengthFit> lengthFit;
    // MG-1982: the plan is accepted, and the song it gives is flagged (no notes, silent section, ...); one row per brief part.
    std::vector<mgl::SongFlag> flags;
    std::vector<PlanPart> translation;
};
LlmPlanCheck checkLlmPlanReply(std::string_view reply, const PlanDraft& base);
LlmPlanCheck checkLlmPlanReply(std::string_view reply, const PlanDraft& base, const PlanCheckOptions& options);
// The checked plan that the built-in planner makes from the brief. Stores nothing and contacts nobody; planOffline() stores it.
// Error: orch.llmplan.offline (it cannot plan this brief).
Result<LlmPlanCheck> builtInPlan(const PlanDraft& base);
// MG-4149: the options of every local check of a repaired plan (the repair field, repairRefused, stageRefusedFix).
PlanCheckOptions repairCheckOptions(std::vector<std::string> artistDenyList);
// The lint report as repair-turn text: "Lint report (MG-619): N errors, M warnings", then up to `maxFindings`
// formatLintFinding lines, the count left out and the skipped rules; at most kMaxPlanLintTextBytes.
std::string planLintText(const mgl::LintReport& report, std::size_t maxFindings = kMaxPlanLintFindingsInRepair);

// ---------------- durable planner ----------------
struct PlanProvenance {
    std::string source = kPlanSourceModel;  // model | offline_fallback
    std::string provider, providerKind, model;
    bool mock = false;
    int attempts = 0;     // sends (0 for offline)
    int repairTurns = 0;  // 0 or 1
    std::int64_t inputTokens = 0, outputTokens = 0;
    bool usageReported = false;  // false: unknown, never read as zero
    std::vector<std::string> requestDigests;
    std::string replyHash, mglHash, draftHash, briefHash;
    std::string fallbackReason;
    int continuationTurns = 0;  // MG-1128: 0 or 1 (serialized only when 1, so earlier records hash the same)
    bool personRepaired = false;  // MG-624: the person repaired a refused plan locally (serialized only when true)
    // Set by provenanceOf for an adopted plan.
    std::string attempt, plan, revisionHash;
    bool edited = false;
    std::optional<ws::SessionId> session;
    Json toJson() const;
};

struct PlanAsk {
    std::string attempt;  // id of the first request event
    int turn = 1;         // request number in the attempt (2 = repair, or the continuation when one was sent)
    int repairTurns = 0;        // MG-1128: repairs sent (0..kMaxLlmPlanRepairTurns)
    int continuationTurns = 0;  // MG-1128: continuations sent (0..kMaxLlmPlanContinuationTurns)
    bool continuation = false;  // MG-1128: the next request is a continuation; joined text below
    std::string cutText;        // MG-1128: the cut-off reply text the continuation completes
    ai::StructuredRequest request;
    std::string digest;
    PlanDraft base;
    std::string briefHash;
    PlanProviderLabel who;
    PlanPromptOptions options;  // MG-625: the planner's prompt options when the attempt began
    std::vector<std::string> digests;
    std::int64_t inputTokens = 0, outputTokens = 0;
    bool usageReported = true;
    bool finished = false;
    // MG-1982: the refused first answer and why, for the repair report.
    std::string rejectedMgl;
    std::string rejectedText;  // MG-4740: the text that the reasons point into
    std::vector<PlanReason> rejectedReasons;
    int rejectedDropped = 0;  // MG-4740: reasons beyond kMaxLlmPlanReasons
    // MG-4363: the last reply given to receive() did not pass the plan checks. Set before anything is stored, so it also
    // holds when receive() fails or throws because the song cannot be written.
    bool replyRefused = false;
    // MG-5292: the words of the answers (ai::answerForThePerson) that the song doesn't hold, in their order. Also right when receive()
    // fails or throws. After a stored result: empty; with setKeepUnusedText (MG-5293) what the kept text doesn't cover.
    std::string unstoredText;
};

struct LlmPlanOutcome {
    LlmPlanStatus status = LlmPlanStatus::Refused;
    std::string attempt;
    PlanDraft draft;  // proposed / offline_fallback
    std::string mgl;
    std::vector<PlanReason> reasons;
    int droppedReasons = 0;  // MG-1980, refused: reason codes beyond kMaxLlmPlanReasons that were left out
    PlanProvenance provenance;
    std::string failureKind, failureCode;  // provider_failed
    std::string refusedMgl;  // MG-624, refused: the kept MGL text the reasons point into ("" when the reply had none); MG-5293: failed too
    std::string keptPart;    // MG-5293: kKeptBeginning, kKeptEarlierPlan or ""
    bool partRefused = false;  // MG-5293: the checks of partMayBeKept refused the words, so they aren't kept; not stored
    std::vector<PlanDivergence> divergences;  // item 11b, proposed: stored with the result before it is shown
    // MG-1978: set only when the brief states a length and the plan does not fit
    std::optional<mgl::PlanLengthFit> lengthFit;
    // MG-1982, plans only: stored with the result. A flagged plan stays proposed; mgl::countsApart tells whether it
    // counts with the successes.
    std::vector<mgl::SongFlag> flags;
    std::vector<PlanPart> translation;
    PlanRepairReport repair;
};

struct PlanStep {
    LlmPlanStatus status = LlmPlanStatus::Refused;  // NeedsRepair: send ask.request again
    std::optional<LlmPlanOutcome> outcome;           // set when the attempt finished
};

// MG-1961 (contract specs/1961-mg-1961-mgl-plan-and-diagnostics-system-create-part-1-of-part-4/contracts/stage-fix.md):
// a staged fix of a refused plan. The song and the attempt are unchanged; the person adopts `text` with repairRefused.
struct StagedPlanFix {
    std::string attempt;
    std::string code;       // the diagnostic the fix answers
    std::string rationale;  // the fix's one-line rationale, <= 300 bytes
    std::string text;       // the staged plan (the refused text with the fix applied), <= kMaxLlmPlanReplyBytes
    std::string refusedHash, stagedHash;  // Draft content hashes
    bool passes = false;    // the staged text passes the checks repairRefused applies
};

// MG-1980: one model reply of an attempt that the check rejected (a repaired turn, or the final turn of a refused attempt).
// The text stays local (a Draft blob named by localOnlyDraft); a portable copy without it reads as not_in_copy.
struct PlanRejectedTurn {
    int turn = 0;
    std::vector<std::string> codes;  // refusal reason codes in report order, at most kMaxLlmPlanReasons
    int droppedCodes = 0;
    std::string text, textHash;
    std::string availability;  // present | not_in_copy | no_plan
};

// MG-3985: what the person chose for the generation when approving, so that Start generation uses it later, also after a restart.
struct ApprovedRun {
    // MG-4844: the AI that the page named beside the approval. An empty key: none could be used.
    struct NamedAi {
        std::string key, name;
        std::string account;  // MG-5429: ai::accountMark of the Claude account, neither its name nor its key; empty: not known, or none
        bool operator==(const NamedAi&) const = default;
    };
    std::vector<std::string> roles;         // the chosen roles as the page showed them (role profile ids)
    std::optional<std::string> leadGenre;   // what the lead composer is told, when it was chosen
    std::optional<double> leadSeconds;
    std::optional<NamedAi> asks;            // absent in approvals of earlier versions and of offline plans
    bool operator==(const ApprovedRun&) const = default;
};

struct PlanAttemptView {
    std::string attempt;
    LlmPlanStatus status = LlmPlanStatus::Uncertain;
    int requests = 0;
    std::vector<PlanReason> reasons;
    std::optional<PlanDraft> draft;
    std::string mgl;
    PlanProvenance provenance;
    std::string failureKind, failureCode;
    std::optional<std::string> adoptedPlan;
    std::optional<ws::SessionId> session;
    bool runsNoted = false;   // MG-4871 (ruling 502): approved by a version that notes every run; without it nobody can tell from a missing note
    bool runStarted = false;  // MG-4871: a generation of the approved plan has started (offline ones leave no other record)
    std::optional<ApprovedRun> approvedRun;  // MG-3985: absent in approvals of earlier versions and of the command line: the person is asked
    ws::UtcTime at;  // newest event of the attempt
    // MG-624: the newest kept text of a refused attempt (the refused reply's MGL or the person's latest edit).
    std::string refusedMgl;
    std::string refusedMglHash;
    bool refusedMglMissing = false;  // recorded but not in this copy (e.g. a portable archive left it out)
    std::string keptPart;            // MG-5293: kKeptBeginning, kKeptEarlierPlan or "" (also after the person's repair)
    int repairs = 0;                 // person repairs stored for this attempt
    std::vector<PlanDivergence> divergences;  // item 11b: of the stored proposal
    // MG-1978: set only when the brief states a length and the plan does not fit
    std::optional<mgl::PlanLengthFit> lengthFit;
    std::vector<mgl::SongFlag> flags;      // MG-1982: of the stored proposal, like the two below
    std::vector<PlanPart> translation;
    PlanRepairReport repair;
    std::vector<std::string> adoptedDivergences;  // item 11b: fields whose plan value the person adopted
    std::vector<PlanValueDecision> planValueDecisions;  // MG-674: decisions recorded at adoption (empty when none)
    std::vector<PlanRejectedTurn> rejectedTurns;  // MG-1980: in turn order
    std::string retryOf;  // MG-1316: the rate-limited attempt this attempt retries (the person's retry); empty otherwise
};

struct PlanAdoption {
    PlanStart start;
    PlanProvenance provenance;
    std::vector<ws::TaskId> readied;  // tasks moved queued -> ready
};

// MG-1128: the continuation setting of a planner. `reserve` is asked before a continuation is recorded and handed out:
// it reserves (or checks) the continuation's worst-case cost and returns a refusal text when it cannot; the attempt
// then ends as provider_failed with budget.tokens and nothing is sent.
struct PlanContinuationOptions {
    bool enabled = false;
    std::function<std::optional<std::string>(const ai::StructuredRequest&)> reserve;
};

// MG-1128: the single plan failure code of a reply (empty when the reply is not a stop: an accepted end_turn reply
// or a provider failure without a stop reason, which keeps its own code).
std::string planStopCode(const ai::StructuredResponse& reply);

// MG-4822: the attempt ended rate limited, or was held back because the provider's wait was still running (nothing sent). The
// person may retry either.
bool planAttemptRateLimited(const PlanAttemptView& attempt);

// MG-5293: the person can read and repair its text: a refused plan, or a failed attempt whose text the song keeps (also when this copy
// lacks it).
bool planTextCanBeRepaired(const PlanAttemptView& attempt);

class SongSessionPlanner {
public:
    using Clock = std::function<ws::UtcTime()>;
    // The service (and its store) must outlive the planner.
    explicit SongSessionPlanner(ws::WorkspaceService& song, ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});

    // Errors: ws.service.read_only, ws.store.*. Nothing is sent here.
    Result<PlanAsk> begin(const PlanDraft& base, std::string briefHash, const PlanProviderLabel& who, int maxTokens = kDefaultLlmPlanMaxTokens);
    // MG-1316 (contract specs/1316-mg-1316-privacy-provider-studio-window-musician-persist/contracts/plan-retry.md): the
    // person's retry of the newest plan attempt when it ended rate limited. Records one new attempt (turn 1, retryOf, kind
    // "retry") with the failed attempt's brief hash before returning its request; the caller sends it once. Nothing is sent
    // here, and the failed attempt's stored result is not changed. Errors: orch.llmplan.not_rate_limited (not the newest
    // attempt, or not provider_failed/rate_limited), orch.llmplan.retry_provider (another provider label or model; the
    // message names both), orch.llmplan.retry_changed (the rebuilt request's digest differs from the failed attempt's first
    // request), ws.service.read_only, ws.store.*.
    Result<PlanAsk> retryRateLimited(std::string_view failedAttempt, const PlanDraft& base, const PlanProviderLabel& who,
                                     int maxTokens = kDefaultLlmPlanMaxTokens);
    // Errors: orch.llmplan.state (finished ask), ws.store.*. NeedsRepair updates `ask` (turn 2, new request recorded).
    Result<PlanStep> receive(PlanAsk& ask, const ai::StructuredResponse& reply);
    // begin, send, receive (at most two sends). Errors as begin/receive.
    Result<LlmPlanOutcome> run(ai::ModelProvider& provider, const PlanDraft& base, std::string briefHash, std::string model = {},
                               int maxTokens = kDefaultLlmPlanMaxTokens);
    // Errors: orch.llmplan.fallback_not_shown, orch.llmplan.offline (the built-in planner failed), ws.service.read_only,
    // ws.store.*. Never contacts a provider.
    Result<LlmPlanOutcome> planOffline(const PlanDraft& base, std::string briefHash, const FallbackAnnouncement& announcement);
    // MG-4871: one store transaction: the plan, its session, the start decision, the link to the proposal, the plan
    // approval (guided) and the first ready tasks are stored together or not at all; nothing is sent.
    // Errors: orch.llmplan.not_permitted, orch.llmplan.unknown, orch.llmplan.not_proposed, orch.llmplan.adopted,
    // MG-452 / MG-359 / MG-367 errors, ws.service.read_only, ws.store.* (after any of them nothing is stored).
    // MG-5313: `asksModel`: will the generation ask a model? Then ws.store.part_read when the song's entries can be read only in part, because
    // an earlier approval may stand in the rest.
    // MG-3985: `run` is stored with the approval; without it the studio asks which roles work on the song before it starts them.
    Result<PlanAdoption> adoptAndStart(std::string_view attempt, const PlanDraft& reviewed, DurableSessionConfig config, SessionService& sessions,
                                       const TaskActor& actor, bool asksModel, const std::optional<ApprovedRun>& run = std::nullopt);
    // MG-674: adoption with the scriptable approval: the stored proposal's divergences are resolved against
    // `acceptPlanValue` (planValueDecisions), the resolved draft is adopted as above and the decisions are recorded in the
    // adoption event. Errors: orch.llmplan.accept_field, then as adoptAndStart. Nothing waits for a person.
    Result<PlanAdoption> adoptAndStart(std::string_view attempt, const PlanDraft& reviewed, const std::vector<std::string>& acceptPlanValue,
                                       DurableSessionConfig config, SessionService& sessions, const TaskActor& actor, bool asksModel,
                                       const std::optional<ApprovedRun>& run = std::nullopt);
    // MG-4871 FR-009: records that a generation of the approved plan has started, with a model or offline. A second call writes
    // nothing. Errors: orch.llmplan.unknown, orch.llmplan.not_adopted, ws.service.read_only, ws.store.*.
    Status noteRunStarted(std::string_view attempt);
    // MG-4871: the stored adoption of an approved plan whose session has no run yet (no recorded start of a generation, no
    // task past ready, no stored request attempt and no recorded tool turn), for "Start generation" and a repeated
    // approval on the command line. Writes nothing, sends nothing. Errors: orch.llmplan.unknown, orch.llmplan.not_adopted, orch.llmplan.has_run, orch.session.*, ws.store.*.
    // MG-5313: `asksModel` as in adoptAndStart; a generation that did begin is found first.
    Result<PlanAdoption> resumeApproved(std::string_view attempt, SessionService& sessions, bool asksModel);
    // MG-624: the person's local repair of a refused attempt, or of a failed one with a kept text (MG-5293). `base` carries the person's brief fields (as for a model
    // reply). Errors: orch.llmplan.not_permitted, orch.llmplan.unknown, orch.llmplan.not_refused,
    // orch.llmplan.repair_text (empty or over kMaxLlmPlanReplyBytes), ws.service.read_only, ws.store.*. Returns status
    // refused or, for a failed attempt, provider_failed (new reasons, refusedMgl = the edit) or proposed (draft, mgl, provenance.personRepaired), stored before
    // it is returned. Never contacts a provider.
    Result<LlmPlanOutcome> repairRefused(std::string_view attempt, std::string_view text, const PlanDraft& base, const TaskActor& actor);
    // MG-1961: stages the announced fix of a refused attempt: the first offered MGL fix (MG-750) of the first error
    // diagnostic, in the checker's order, that carries one, applied to a copy of the kept text. Stores the staged text
    // as a local-only draft and one plan.llm.fix_staged event before returning; changes no revision, branch or attempt
    // status and never contacts a provider. Any actor may stage; only the person adopts (repairRefused). Errors:
    // ws.service.read_only, orch.llmplan.unknown, orch.llmplan.not_refused, orch.llmplan.no_fix (no kept text, no
    // offered fix, or the fix does not apply), orch.llmplan.repair_text (staged text over kMaxLlmPlanReplyBytes), ws.store.*.
    Result<StagedPlanFix> stageRefusedFix(std::string_view attempt, const PlanDraft& base);
    Result<std::vector<PlanAttemptView>> history();  // oldest first; read-only
    Result<std::optional<PlanAttemptView>> attempt(std::string_view id);
    static Result<std::vector<PlanAttemptView>> historyFrom(ws::StoreReader& reader);  // MG-5313: the same through a reader of the caller
    Result<std::optional<PlanProvenance>> provenanceOf(std::string_view plan);
    // MG-625: prompt version, kit enforcement and local reasoning of the requests this planner builds.
    void setPromptOptions(PlanPromptOptions options) { options_ = std::move(options); }
    const PlanPromptOptions& promptOptions() const { return options_; }
    // MG-1128: the bounded continuation (default off: the studio and the GUI flow keep their behaviour).
    void setContinuation(PlanContinuationOptions options) { continuation_ = std::move(options); }
    // MG-4740: asked by receive() before a further request of an attempt (repair or continuation) is recorded. False: no further request;
    // the attempt ends with the answer it has: refused with its reasons and its kept text, or as a reply that was cut off.
    void setNextRequestCheck(std::function<bool()> mayAskAgain) { mayAskAgain_ = std::move(mayAskAgain); }
    // MG-1977: the deny list every plan check of this planner uses (first replies and repair replies).
    void setArtistDenyList(std::vector<std::string> list) { artistDenyList_ = std::move(list); }
    // MG-5293: the words of a reply that ends the attempt without a usable plan are kept in the song (default off: the command line).
    void setKeepUnusedText(bool on) { keepUnusedText_ = on; }

private:
    ws::UtcTime now() const;
    Result<LlmPlanOutcome> storeResult(const std::string& attempt, LlmPlanOutcome out);
    ws::WorkspaceService* song_;
    ws::IdGenerator* ids_;
    Clock clock_;
    PlanPromptOptions options_;
    PlanContinuationOptions continuation_;
    std::function<bool()> mayAskAgain_;
    bool keepUnusedText_ = false;  // MG-5293
    std::vector<std::string> artistDenyList_;  // MG-1977
    std::optional<std::vector<PlanValueDecision>> pendingDecisions_;  // MG-674: recorded by the next adoption
};

// The code of the fault that an orch.llmplan.stored_unread refusal names in its brackets: the plan is stored, only the reading back failed.
std::string storedUnreadCode(const Error& e);

}  // namespace mg::orch
