#pragma once
// Selective acceptance (MG-508). Contract: specs/508-mg-508-selective-acceptance/contracts/selective-acceptance.md.
// The person takes PART of a compared candidate into a branch: the changes of chosen tracks within a bar range. The
// preview is the MG-384 three-way merge of the candidate into the target (common ancestor as base) restricted to the
// selection, plus MG-508 dependency checks that refuse unsafe partial patches: merge conflicts (both changed, locked
// material, a note whose new track is not selected, plan changes), a taken note that the candidate moved outside the
// selection (other bars or an unselected track), and notes taken without a chord the candidate changed in the same bars
// (when chords are not selected). The preview carries the exact resulting version (content hash) and its difference
// from the target; nothing is written. Acceptance is the person's compare-and-commit of exactly the previewed version
// (the confirmed preview hash must match): one new version with an approve decision whose rationale names the
// candidate version, its content hash, the selection and the preview hash. The candidate is NOT recorded as a merge
// parent (only part of it was taken, so the rest stays mergeable later) and is never changed. Stale targets and locked
// material are refused by the service. Part of mg_core: no Qt, no network.
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/version_diff.h"
#include "midigenesis/workspace/workbench_bridge.h"

namespace mg::orch {

inline constexpr const char* kPartialAcceptanceSchema = "mg.partial/1";

struct AcceptanceSelection {
    std::vector<StableId> tracks;  // candidate-side track ids; empty = every track
    int fromBar = 0, toBar = 0;    // 1-based inclusive bars; 0/0 = whole song
    bool chords = false;           // also take chord changes starting in the bars
    bool sections = false;         // also take section changes starting in the bars
};

// MG-3359: Overlap (two parts of a combined acceptance take the same bars of the same track, or both take chords or both
// sections in a shared bar), appended last.
enum class DependencyKind { Conflict, MovedOutside, ChordDependency, Nothing, HeldNote, Overlap };
std::string_view dependencyKindName(DependencyKind k);  // conflict | moved_outside | chord_dependency | nothing | held_note | overlap

struct DependencyProblem {
    DependencyKind kind = DependencyKind::Conflict;
    std::string identity;  // note id, chord start tick, "plan", ...
    std::string reason;    // plain sentence
};

// MG-2802: a note that the candidate changed and that sounds across the first or last bar line of the selection. A note belongs to the
// bar in which it starts, so it is taken whole or not at all.
struct HeldNote {
    StableId note = 0, track = 0;
    int fromBar = 1, toBar = 1;  // 1-based, the first and last bar in which it sounds
    bool taken = false;
    bool operator==(const HeldNote&) const = default;
};

struct SelectivePreview {
    std::string target;           // branch name
    ws::StagedPromotion staged;   // merge restricted to the selection (proposed = exact result)
    AcceptanceSelection selection;
    std::vector<DependencyProblem> problems;  // empty = safe
    std::vector<HeldNote> held;   // MG-2802: by note number
    std::string previewHash;      // envelope content hash of staged.merge.proposed
    ws::VersionDiff diff;         // target head -> proposed
    bool safe() const { return problems.empty(); }
    std::string summary() const;  // plain text for the person (counts, bars, tracks, problems)
};

// Reads only. Errors: cand.partial.selection (bars out of order or below 1, unknown track), verifyCandidate errors,
// ws.merge.* except nothing (reported as a problem), ws.service.branch, ws.store.*.
Result<SelectivePreview> previewSelection(ws::WorkspaceService& service, std::string_view target, std::string_view candidate,
                                          std::string_view candidateHash, const AcceptanceSelection& selection);

// The person's acceptance on the bridge's branch (must be the preview's target). Refused: cand.partial.unsafe (problems
// remain), cand.partial.preview (confirmedHash differs from the preview), ws.bridge.branch, ws.service.{stale,locked,
// read_only}. Writes one version and one decision in one transaction.
Result<ws::CommitResult> acceptSelection(ws::DocumentBridge& person, const SelectivePreview& preview, std::string_view confirmedHash,
                                         std::string label);

// MG-2882: an assistant PROPOSES the previewed part instead of accepting it. The exact previewed result is stored as one
// candidate version by agent:<agentRole> on a new draft branch "partial-<target head sequence>" forked at the target head
// (ws::saveCandidate; never the target or main); its content hash equals previewHash and its reason names the candidate,
// its content hash, the selection and the preview hash. The target and the candidate are unchanged. Only the person
// approves it, with ws::acceptStoredCandidate on the target (MG-382 origin), which writes exactly one version equal to the
// preview. Refused with nothing written: cand.partial.unsafe (problems remain), cand.partial.preview (the result no longer
// has the preview hash), ws.service.stale (the target head moved since the preview), and the save's ws.service.* /
// ws.store.* errors (read-only, locks). Contract: specs/2882-mg-2882-additions-mg-508-pcps/contracts/propose-selection.md.
Result<ws::SavedCandidate> proposeSelection(ws::WorkspaceService& service, const SelectivePreview& preview, std::string agentRole,
                                            std::string reason, std::optional<ws::ProviderRef> provider = std::nullopt);

// MG-3359: parts of several candidates accepted together (for example the verse of one and the chorus of another).
// Contract: specs/3359-mg-3359-full-review-capability-mg-1060/contracts/combined-acceptance.md.
struct AcceptancePart {
    std::string candidate, candidateHash;  // candidate version id and the content hash the person saw
    AcceptanceSelection selection;
};
inline constexpr std::size_t kMaxCombinedParts = 8;

struct CombinedPreview {
    std::string target;                       // branch name
    std::vector<SelectivePreview> parts;      // each part previewed alone against the same target head (MG-508)
    std::vector<DependencyProblem> problems;  // overlaps between parts and conflicts of the fold, each naming its parts
    ws::RevisionEnvelope proposed;            // the parts applied to the target head in the given order
    std::string currentToken;                 // the target head every part was previewed against
    ws::BranchId targetId;
    std::string previewHash;                  // envelope content hash of `proposed`
    ws::VersionDiff diff;                     // target head -> proposed
    bool safe() const;                        // no problem here and every part safe
    std::string summary() const;
};

// Reads only. One part gives exactly that part's preview result and hash. Errors: cand.combined.parts (0 or more than
// kMaxCombinedParts parts), previewSelection errors of any part, ws.service.stale (the head moved between parts), ws.merge.*
// of the fold except conflicts (reported as problems).
Result<CombinedPreview> previewCombined(ws::WorkspaceService& service, std::string_view target, const std::vector<AcceptancePart>& parts);
// The person's acceptance of exactly the previewed result: one version (kind approval, one parent; no candidate is a merge
// parent or changed) and one approve decision naming every candidate, its content hash, its part and the preview hash, in
// one transaction. Refused: cand.partial.unsafe, cand.partial.preview (confirmedHash or the result differs from the preview),
// cand.combined.too_long, ws.bridge.branch, ws.service.{stale,locked,read_only}.
Result<ws::CommitResult> acceptCombined(ws::DocumentBridge& person, const CombinedPreview& preview, std::string_view confirmedHash,
                                        std::string label);

}  // namespace mg::orch
