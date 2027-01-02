#pragma once
// Selective merge (MG-384). Contract: specs/384-mg-384-selective-merge/contracts/selective-merge.md.
// Stages a region and/or track merge from an alternative (incoming) into a target branch (current) using their common
// ancestor (MG-377 nearest common ancestor) as the base of a three-way comparison by stable identity (notes and tracks by
// ID, chords by start tick, sections by start bar, constraints by ID; the same identities as MG-383). Per item:
// unchanged on both sides -> kept; changed only on the incoming side -> taken; changed only on the current side -> kept;
// changed identically on both -> kept; changed differently -> a conflict (never merged automatically). An incoming change
// to material that is locked in the current version (note, its track, chord, section) is always a conflict ("locked").
// MG-655 (R6-029): a note sounding inside a locked section of the current version is locked material too (the commit
// path's grain); such incoming note changes are dropped and listed in droppedNotes. The staged result is checked with the
// shared scope check against the merge scope (ws.merge.out_of_scope).
// The plan is never merged: an incoming plan change is reported as a plan conflict. Incoming notes whose ID was taken on
// the current branch after the fork get fresh IDs (reported). Staging writes nothing; committing is the person's
// compare-and-commit of exactly the staged envelope with kind merge and the incoming version as second parent, refused
// while conflicts remain (MG-385 resolves them) and refused by the service when it would change locked material or the
// target moved. No history is rewritten. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/workspace/merge_numbers.h"
#include "midigenesis/workspace/merge_record.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

class RevisionGraph;

struct MergeScope {
    std::vector<StableId> tracks;   // incoming-side track ids to merge; empty = every track
    std::optional<Tick> begin, end; // region [begin, end); none = whole song. A note is in scope when its start on any side is inside.
    bool chords = false;            // also chords starting in the region (MG-4159: always, when the whole song is merged)
    bool sections = false;          // also sections starting in the region (bars) (MG-4159: always, for the whole song)
    bool constraints = false;       // also intent constraints
};
inline constexpr std::size_t kMaxMergeScopeTracks = 256;
Status validateMergeScope(const MergeScope& s);  // ws.merge.scope

enum class MergeItemKind { Track, Note, Chord, Section, Constraint, Plan };
std::string_view mergeItemKindName(MergeItemKind k);  // track | note | chord | section | constraint | plan

// One side of an item; every optional empty = the item does not exist on that side.
struct MergeValue {
    std::optional<Note> note;
    StableId noteTrack = 0;              // track of `note`
    std::optional<Track> track;          // header only (notes cleared)
    std::optional<ChordEvent> chord;
    std::optional<Section> section;
    std::optional<orch::IntentConstraint> constraint;
    std::optional<std::string> planHash; // plan items only ("" = no plan)
    bool present() const;
    bool operator==(const MergeValue&) const = default;
};

struct MergeConflict {
    MergeItemKind kind = MergeItemKind::Note;
    std::string identity;  // note/track id, chord start tick, section start bar, constraint id, "plan"
    std::string reason;    // both_changed | delete_modify | add_add | locked | plan_not_merged | missing_track
    MergeValue base, current, incoming;
    // MG-3557 amendment 001: whether this answer leaves the locked music of the current version as it is.
    bool incomingFits = true, baseFits = true;
    bool operator==(const MergeConflict&) const = default;
};

// MG-3563: a song-wide part of the other version that the merge does not bring: `part` is tempo, metre, key, motif:<name>,
// region_lock:<id> or engine_record:<track>; `reason` is both_changed, outside_scope, locked, metre_not_merged, lock_not_merged or
// engine_record_lost. Contract: specs/3563-mg-3563-merge-brings-other-version-parts/contracts/merge-song-parts.md.
// MG-1626: also note:<id>, chord:<start tick> and section:<start bar> with partial_overlap: a changed item in scope that starts
// before the region and sounds or lasts into it is named and not taken; an item starting inside is taken whole, never cut.
// MG-4155: also lock:<kind>:<identity> (kind track, note, chord or section; identity its number, start tick or start bar) with
// lock_not_merged: a merge never sets or clears a lock. Contract: specs/4155-mg-4155-draft-lock-can-be-merged/contracts/lock-left-out.md.
// MG-4120: also title (both_changed, outside_scope); the metre is taken ("metre" in `applied`) by a whole-song merge into a song
// without notes. Contract: specs/4120-mg-4120-accepted-version-keeps-title/contracts/title-and-metre.md.
struct MergeLeftOut {
    std::string part, reason;
    bool operator==(const MergeLeftOut&) const = default;
};

struct StagedMerge {
    BranchRecord target;
    RevisionId baseRevision, currentRevision, incomingRevision;
    std::string currentToken;                      // the commit is prepared against this version of the target
    MergeScope scope;
    RevisionEnvelope current;                      // the target version the merge was prepared on
    RevisionEnvelope base, incoming;               // the common version and the other one, with the numbers of the merged song
    ItemNumbers numbers;                           // MG-3559: number in the other version -> in the merged song, where they differ
    std::string numbersOf;                         // MG-3559: the version that these numbers belong to; empty: not remembered
    RevisionEnvelope proposed;                     // current + every non-conflicting incoming change in scope
    std::vector<MergeConflict> conflicts;          // sorted by kind, then identity
    std::vector<std::string> applied;              // "<kind>:<identity>" taken from incoming, sorted
    std::vector<std::pair<StableId, StableId>> renumbered;  // new incoming tracks and notes in `proposed`: old number -> new number
    std::vector<std::string> resolved;             // MG-385: "<key>=<choice>" after resolveConflicts
    std::vector<StableId> droppedNotes;            // MG-655: incoming note changes not taken because locked (sorted, unique)
    // MG-3563: tempo and key (whole-song merges) and motifs that only the other version changed are taken ("tempo", "key",
    // "motif:<name>" in `applied`); metre and region locks never. Every part of the other version not taken is named here, sorted.
    // MG-4120: "title" as tempo and key; "metre" when the current song has no notes.
    std::vector<MergeLeftOut> leftOut;
    // MG-4263: for a merge limited to tracks or bars, every "<kind>:<identity>" that a whole-song merge of the same versions
    // takes or asks and this one does not (sorted). Not empty: the merge is recorded with one parent, so the rest of the
    // other version stays mergeable; each of these is also named in leftOut (outside_scope). Also, for every merge, what only a
    // lock of the current version kept out (locked): it can be merged after unlocking.
    std::vector<std::string> rest;
    bool partial() const { return !rest.empty(); }
    // MG-4263 (D4): an earlier merge limited to tracks or bars that an older program recorded as complete. `earlierPartial`:
    // items that merge left behind, taken now ("<kind>:<identity>" and the version of that merge, sorted); `unclear`: items
    // whose merged value is neither side's, or whose versions cannot be read; each is also a conflict (asked, never guessed).
    struct EarlierItem {
        std::string item, reason, merge;
        bool operator==(const EarlierItem&) const = default;
    };
    std::vector<EarlierItem> earlierPartial, unclear;
    // MG-4263 (FR-006): what this merge settles beside `applied` ("<kind>:<identity>"): what is the same on both sides already, and the
    // questions the person answered, whatever the answer (filled by resolveConflicts; not a lock and not the plan). `answered`: those
    // answered with something else than the other version's value.
    std::vector<std::string> settled, answered;
    std::vector<EarlierItem> decidedEarlier;        // FR-006: {item, "decided_earlier", the version}: answered earlier, not asked again
    ItemNumbers numbersThere;                       // the reverse of `numbers` as they were when the versions were compared
    // The records of limited merges that the two songs hold, and whether the version they name is part of the history of either.
    struct HeldRecord {
        KnownRecord known;
        bool fromOther = false, inCurrentHistory = false, inOtherHistory = false;
    };
    std::vector<HeldRecord> records;
    // A complete merge needs a record of its own: read from its notes alone, it could look like an older program's limited merge.
    bool ownRecord = false;
    bool clean() const { return conflicts.empty(); }
};

// MG-4263: the scope of a limited merge as written in its revision scope ("tracks 3 4; ticks 0-960; chords; sections"), the tracks with
// their numbers in the song that took them, and the version and scope read back from a revision scope "partial-merge <version> <scope>"
// (nullopt: not one, or unreadable). Whoever compares these tracks with the other version uses the remembered numbers (MG-3559).
std::string partialScopeText(const MergeScope& scope);
// MG-4112: a version's plan as merges compare it: "none", its content hash, or "unread-..."; attached or detached does not count.
std::string mergePlanKey(const RevisionEnvelope& e);
// MG-4263: writes into the song what this merge settled and which earlier limited merges it knows of; used by merges and promotions.
void rememberMerge(Composition& song, const StagedMerge& staged);
// MG-4263 (FR-008): makes each item of `earlierPartial` a question of its own (reason "left_behind_earlier"), so the person can
// leave it out again: "take incoming" takes it as before, "keep current" counts as decided. Whole tracks stay taken. The
// conflict keys that were added.
std::vector<std::string> askLeftBehind(StagedMerge& staged);
std::optional<std::pair<std::string, MergeScope>> parsePartialRecord(std::string_view recordScope);

// MG-4263 (FR-004, FR-013): changes of the other version by track and bars (1-based, from its own notes, or the current
// song's for a note it removed). `track` 0 without bars: changes that are no notes (chords, sections, settings, tracks).
struct RestPart {
    StableId track = 0;
    std::string trackName;
    int fromBar = 0, toBar = 0;
    int changes = 0;
    bool operator==(const RestPart&) const = default;
};
// `items` ("<kind>:<identity>" of `staged`) grouped, by track id; the part without a track is last.
std::vector<RestPart> restParts(const StagedMerge& staged, const std::vector<std::string>& items);
// "track 10 (Lead) bars 3-4, 2 changes"; the part without a track: "tracks, chords, sections or settings, 1 change".
std::string restPartText(const RestPart& part);
// The same changes for a person: notes by track and bars, a track by its name, chords and sections by their bar, a lock by what it
// locks. Any other part keeps its name ("tempo"). Separated by "; ".
std::string changesText(const StagedMerge& staged, const std::vector<std::string>& items);
// MG-5308: what `now` has that `seen` does not, for a person: notes by track and bars, tracks, chords, sections, locks, and the
// song's settings by name. Empty only when the content is the same; "other details of the song" when nothing else can be named.
std::vector<std::string> changedPlaces(const RevisionEnvelope& seen, const RevisionEnvelope& now);
// MG-5351: `renumbered` for a person: each track with name, old and new number, then its notes by bars with the pairs of the first five.
// Empty when nothing got a new number. Contract: specs/5351-mg-5351-merge-window-names-new-numbers/contracts/new-numbers-text.md.
std::string newNumbersText(const StagedMerge& staged);

// MG-4263 (FR-013): what version `version` still holds that version `into` does not have, measured by preparing a merge of
// the whole song: everything that merge would take, ask or leave out, without what the person decided earlier. Nothing left
// over: no items and no `unknown`. `unknown` names why it cannot be told (a version that cannot be read, an older merge
// whose versions are damaged); the caller then keeps the draft. Reads only, on the reader's snapshot.
struct DraftRest {
    std::vector<std::string> items;  // sorted
    std::vector<RestPart> parts;
    std::string unknown;             // an error code, or empty
    bool empty() const { return items.empty() && unknown.empty(); }
    bool operator==(const DraftRest&) const = default;
};
DraftRest draftRest(StoreReader& reader, const RevisionGraph& graph, const RevisionId& into, const RevisionId& version);

// Writes `value` as the item `identity` of `kind` into `e` (absent value = remove the item). Plan items are never
// applied. Shared with MG-385 resolution. Errors: ws.merge.track (a note's track is not in `e`).
Status applyMergeValue(RevisionEnvelope& e, MergeItemKind kind, const std::string& identity, const MergeValue& value);

// MG-3557: a track that was there before the versions split and is missing in exactly one of them now. Its answer covers the track and
// all its notes. Contract: specs/3557-mg-3557-merge-keeps-every-note/contracts/whole-track.md.
bool isWholeTrackConflict(const MergeConflict& conflict);
enum class MergeSide { Current, Incoming, Base };
// The answer to a question about a whole track: the version it follows, and the track with all its notes (empty: no track).
struct WholeTrackAnswer {
    StableId track = 0;
    MergeSide side = MergeSide::Current;
    std::optional<Track> value;
    bool removedByHand = false;  // a typed "no track"
};
WholeTrackAnswer wholeTrackAnswer(const StagedMerge& staged, StableId track, MergeSide side);
// Puts all whole tracks of a merge in their place, or takes them out (amendment 001). `merged` has the answers about single notes
// already. A track that stays keeps its notes and their numbers; a note whose number is in use elsewhere gets a new one (returned: old
// and new number). A note that the chosen version has in another track goes there when its track goes.
std::vector<std::pair<StableId, StableId>> placeWholeTracks(RevisionEnvelope& merged, const StagedMerge& staged,
                                                            const std::vector<WholeTrackAnswer>& answers);

// Sets what stands beside the tracks in the metadata of the song: whether the sound of a track is only for listening (MG-3552), and
// which engine was asked for which bars (MG-2232). Both follow the version that each track or bar of `merged` really came from; a track that is
// gone takes both along, and locked bars keep theirs. `trackAnswers`: the side chosen for each track with a conflict. To be called when
// the notes and tracks of `merged` are complete.
void setTrackFacts(Composition& merged, const StagedMerge& staged, const std::map<StableId, MergeSide>& trackAnswers);

// Pure three-way merge of envelopes (no store). `base` empty -> ws.merge.no_ancestor; a result that would still change
// locked material of `current` -> ws.merge.locked.
// MG-3559: `known` has what earlier merges say about the numbers of the common version.
Result<StagedMerge> mergeEnvelopes(const RevisionEnvelope* base, const RevisionEnvelope& current, const RevisionEnvelope& incoming,
                                   const MergeScope& scope, const KnownNumbers& known = {});
// MG-3559: the new tracks and notes of the other version that are in `song` with a new number, ascending by the old one.
std::vector<std::pair<StableId, StableId>> newNumbersIn(const Composition& song, const StagedMerge& staged);

// Target branch (name or id) <- incoming (branch, revision id or named version). Reads only. Errors: ws.merge.scope,
// ws.merge.unknown, ws.merge.no_ancestor (no common ancestor or its content cannot be read), ws.merge.nothing (incoming
// is already contained in the target), ws.blob.*, ws.envelope.*, ws.store.*.
Result<StagedMerge> stageMerge(WorkspaceService& service, std::string_view target, std::string_view incoming, const MergeScope& scope);

// The person's commit of the staged merge on the bridge's branch (must be the target: ws.bridge.branch). Refused with
// ws.merge.conflicts while conflicts remain; the service refuses stale (ws.service.stale) and locked (ws.service.locked).
// MG-745: a merge with semantic findings (merge_conflicts.h) is refused with ws.merge.semantic unless
// options.acceptSemantic; an accepted one records "merge; accept_semantic=<n>: <keys>" in the revision scope.
// MG-4704: `promoteRationale` set: the person's promotion of a draft (Promote draft). The version records a promote
// decision with this rationale (<= 2000 bytes) instead of a merge decision, and a partial (one-parent) promotion still
// refuses a rejected draft candidate (ws.promote.rejected, MG-2011) in the same save.
struct MergeCommitOptions {
    bool acceptSemantic = false;
    std::optional<std::string> promoteRationale;
    TransactionHook alsoInTransaction;  // research sweep AC-1: stored with the merge's version or not at all
};
Result<CommitResult> commitMerge(DocumentBridge& person, const StagedMerge& staged, std::string label,
                                 const MergeCommitOptions& options = {});

}  // namespace mg::ws
