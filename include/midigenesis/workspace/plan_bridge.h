#pragma once
// MGL bridge (MG-328). Contract: specs/328-mg-328-mgl-bridge/contracts/plan-bridge.md; decision:
// docs/lab/engineering/rounds/round3/adr/0001-workspace.md ("Commit path": manual edits not representable by the plan mark it detached; the
// unsaved source draft is separate from the accepted plan; no new compiler).
// One plan authority in a workspace: the revision envelope (plan state none | attached | detached, plus the plan AST).
// The score metadata key "mgl.plan" (MG-293 workbench) is a derived mirror that exists only while the plan is attached
// and then equals the canonical plan text; a manual edit that changes music detaches the plan and removes the mirror in
// the same version (DocumentBridge::edit), so no plan-driven path can recompile over hand edits. A lock-only change
// keeps the plan attached. Compilation happens only through compilePlan (explicit, previewed, prepared against a base
// token, kind mgl_compile) and reuses the MG-159/MG-162 compiler. Unsaved editor text lives only in the checkpoint draft
// bundle (mg.studio.drafts/1), never in a revision. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/generators/engine_swap.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/workspace/document_bridge.h"

namespace mg::ws {

inline constexpr const char* kPlanMirrorKey = "mgl.plan";  // == orch::wb::kPlanMetadataKey
inline constexpr const char* kDraftBundleSchema = "mg.studio.drafts/1";
inline constexpr std::size_t kMaxDraftKeyBytes = 64;
inline constexpr std::size_t kMaxDraftTextBytes = 1024u * 1024u;   // per draft
// MG-5018: all drafts of a branch as they are stored (DraftBundle::storedBytes), where a quote or a line break takes two bytes.
inline constexpr std::size_t kMaxDraftBundleBytes = 4u * 1024u * 1024u;
// Earlier versions added up the texts instead, so they could store up to six bytes for each of 4 MiB, and the names.
inline constexpr std::size_t kMaxReadableDraftBundleBytes = 6u * kMaxDraftBundleBytes + 1024u * 1024u;

// MG-2441: a plan section whose song section (same name) has another length, after a detach.
struct SectionLength {
    std::string name;
    int planBars = 0;
    int songBars = 0;
};

// What the studio shows about the plan of a version.
struct PlanView {
    PlanState state = PlanState::None;
    std::string planText;      // canonical MGL text of the accepted (attached) or reference (detached) plan; "" for none
    std::string detachReason;  // detached only
    // MG-2441, detached only: plan sections (plan order) whose first song section of the same label has another bar
    // count, and the reference plan with those lengths set to the song's ("" when none differ or that plan would not
    // validate). Shown only; never stored, never compiled (the explicit previewed compile stays the way back).
    std::vector<SectionLength> sectionLengths;
    std::string updatedPlanText;
};
PlanView planViewOf(const RevisionEnvelope& e);

// True when two scores differ only in locks (notes, tracks, chords, sections, bars; MG-3933), the plan mirror metadata, the
// fitted words of parts (metadata lyric.track.*, MG-4123; they change no note) and what the song remembers about earlier
// merges (merge.numbers, merge.decided; MG-4263).
bool sameMusic(const Composition& a, const Composition& b);

// The envelope of an explicit compile: `compiled` (the compiler's score over `base`) with the plan attached and the
// mirror set to the canonical plan text. Errors: ws.envelope.*, ws.plan.print.
Result<RevisionEnvelope> compiledEnvelope(const RevisionEnvelope& base, const mgl::Document& plan, Composition compiled);

struct CompileRequest {
    std::string source;      // MGL text or JSON (<= kMaxDraftTextBytes)
    std::uint64_t seed = 1;
    std::string baseToken;   // token observed when the preview was made
    std::string label = "compile MGL plan";
    // MG-1236: the provider audit row (MG-490 seq) of the exchange that wrote this plan; absent for a plan the person
    // typed. Must exist, be completed and name a model (ws.plan.audit); its model label and id are recorded with the
    // mgl_compile version. Never inferred from earlier exchanges.
    std::optional<std::int64_t> planAuditId;
    // MG-3053: the portable source identity of `source` (a file name or label, 1..128 bytes). Set: the compiled version
    // records the exact source text, this identity and the played-event digest. Unset: stored as before.
    std::optional<std::string> sourceId;
    std::optional<bool> guardPadBass;  // MG-1544: orch::wb::loadPlan (unset = the setting stored with the song)
    std::vector<gen::PadBassRepair>* padBassRepairs = nullptr;  // MG-1544: receives what the guard repaired
    std::vector<gen::EngineSwap>* engineSwaps = nullptr;  // MG-4278: receives where another engine played; empty after any refusal
    // MG-4256: store the compiled plan on this new draft, which starts at the bridge's version, instead of on the bridge's own
    // branch. The draft and every version of the compile are stored in one transaction, or nothing is.
    struct NewDraft {
        std::string name;
        Actor creator = Actor::user();
    };
    std::optional<NewDraft> newDraft;
    std::string* tuningKept = nullptr;  // MG-4818: receives mgl::tuningKeptText of the compile
    // MG-4378: the person pressed Apply MGL plan in the studio. In a song whose notes an AI wrote this is their acceptance of
    // the change, and the song keeps the name of the AI writer. False for a command: the song then refuses.
    bool personAccepts = false;
};
// Parses, checks and compiles `source` with the existing compiler over the bridge head (locks kept or refused by the
// compiler), then commits kind mgl_compile prepared against `baseToken`. Errors: ws.plan.too_large, ws.plan.invalid
// (diagnostics in the message), ws.plan.compile, ws.plan.audit (MG-1236), ws.bridge.*, ws.service.{stale,locked,read_only}, ws.store.*.
Result<CommitResult> compilePlan(DocumentBridge& bridge, const CompileRequest& request);

// ---------------- drafts ----------------
// {"schema":"mg.studio.drafts/1","drafts":{"<key>":"<text>",...}}; keys [a-z0-9._-]{1,64}; bounded sizes.
class DraftBundle {
public:
    static Result<DraftBundle> parse(std::string_view json);  // ws.draft.schema, ws.draft.limit
    std::string dump() const;                                  // canonical (sorted keys)
    // ws.draft.key, ws.draft.limit: nothing changed. A bundle above the limit (from an earlier version) takes what doesn't make it longer.
    Status set(std::string key, std::string text);
    void erase(std::string_view key);
    std::optional<std::string> get(std::string_view key) const;
    const std::map<std::string, std::string, std::less<>>& all() const { return drafts_; }
    std::size_t storedBytes() const;  // == dump().size()

private:
    std::map<std::string, std::string, std::less<>> drafts_;
    std::size_t entryBytes_ = 0;  // of the entries as stored, without the commas
};

// MG-4387 (contract specs/4387-mg-4387-drafts-survive-a-stop-after-pause/contracts/record-of-the-run.md): the drafts of the newest
// checkpoint of `branch` whose drafts can be read. A checkpoint without drafts hides nothing, nor does a bundle without typed text
// (MG-5220): the window never takes a key away, so an emptied text keeps its key, and a bundle without one is the start mark of a
// window that found no text.
bool typedText(const DraftBundle& bundle);  // any key but "session.view", which the window writes by itself
struct UnreadableDraft {
    CheckpointRecord record;
    Error why;  // ws.blob.* damaged, ws.draft.* not a draft bundle
};
struct StoredDrafts {
    DraftBundle bundle;
    std::optional<CheckpointRecord> record;    // where `bundle` stands; empty when the branch has none
    std::optional<CheckpointRecord> first;     // the first of the unbroken row of checkpoints with the same drafts up to `record`
    // Newest first: those newer than `record`, and those under it when `bundle` has no typed text (MG-4743).
    std::vector<UnreadableDraft> unreadable;
    bool underStartMark = false;               // MG-5220: a newer record has a bundle without typed text
    bool keysRemoved = false;                  // MG-5023: a text of the stored bundle held an access key
};
// MG-5023: in a draft that an earlier version stored with a key, kKeyMark (core/key_text.h) stands in the key's place in every reading
// of this file; the rest stays.
// Errors: service/store errors, except those about the content of one checkpoint.
Result<StoredDrafts> storedDrafts(WorkspaceService& service, std::string_view branch);
// MG-2454: for each key of `stored.bundle` the record that stored that text first: the oldest of the unbroken row of records
// that hold the same text under the key. Storing it again (Resume, a stage, a close, another key's change) doesn't change it.
// Records without drafts or typed text, or with drafts that can't be read, don't break a row. At most kTextRowLimit different drafts are read.
inline constexpr std::size_t kTextRowLimit = 512;
Result<std::map<std::string, CheckpointRecord>> firstRecords(WorkspaceService& service, std::string_view branch, const StoredDrafts& stored);
// MG-5220 (contract specs/5220-mg-5220-stage-save-points-keep-drafts/contracts/restored-texts.md): what the window has to say about
// the texts it restores. Ask before the start mark of this opening is written.
inline constexpr std::size_t kVersionRowLimit = 4096;
struct RestoredTexts {
    bool planApplied = false;              // a version of the branch was made from the song text ("mgl.source") since it was first stored
    std::vector<std::string> broughtBack;  // keys of texts found under a start mark; not the empty ones, nor an applied song text
    UtcTime savedAt{};                     // of `broughtBack`: when the last of them was first stored
    std::vector<UnreadableDraft> unreadable;  // MG-4743: as in StoredDrafts
    std::optional<CheckpointRecord> older;    // MG-4743: the first record of the draft that is offered, when it has typed text
};
Result<RestoredTexts> restoredTexts(WorkspaceService& service, std::string_view branch, std::size_t maxVersions = kVersionRowLimit);
// The bundle of storedDrafts (empty when there is none).
Result<DraftBundle> latestDrafts(WorkspaceService& service, std::string_view branch);
// For whoever writes a new text from the one it reads: the same bundle, but an error (ws.blob.*) while a newer draft is damaged,
// so that nobody takes the new text for the whole of what was there. `keysRemoved`, when given, is that of StoredDrafts.
Result<DraftBundle> draftsToExtend(WorkspaceService& service, std::string_view branch, bool* keysRemoved = nullptr);
// MG-5023: the drafts with a text of the person: the plan text, the song brief and the plan of an interrupted run.
// Refused with ws.draft.key_text when such a text looks like it holds an access key; it is stored nowhere.
Status draftHoldsNoKey(std::string_view key, std::string_view text);
// A checkpoint's draft bytes with kKeyMark in place of each key: in those three texts of a draft bundle, or in the whole text when
// it isn't a bundle. WorkspaceService::checkpoint stores only this, so no writer can carry an old key on.
std::string checkpointDraftWithoutKeys(std::string draft);
// Sets one draft key in the latest bundle and records a checkpoint (reason manual or close) by the person.
Result<CheckpointRecord> saveDraft(WorkspaceService& service, std::string_view branch, std::string key, std::string text,
                                   CheckpointReason reason = CheckpointReason::Manual);

}  // namespace mg::ws
