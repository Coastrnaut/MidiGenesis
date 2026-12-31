#pragma once
// MG-4737: what a person should know before and after promoting a draft: what changed in the song since the draft started, and which
// newer notes the draft would take out. Advice only: nothing is refused because of it. Every promotion route reports it.
// Contract: specs/4737-mg-4737-promotion-names-changed-song/contracts/promotion-report.md. Qt-free.
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/merge_conflicts.h"
#include "midigenesis/workspace/older_version.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/stale_parts.h"

namespace mg::ws {

inline constexpr int kMaxOlderVersions = 50;  // how far back a draft made from an older score is looked for

struct NewerNotesGone {
    RevisionId sinceRevision;         // the oldest of the versions looked at since which the draft has none of the song's note changes
    std::uint64_t sinceVersion = 0;   // its number
    std::vector<NotesGone> parts;     // never empty
};

struct ChangedSinceDraft {
    std::vector<HarmonicInterference> chords;  // MG-1240: parts written over chords that changed
    std::vector<StalePart> parts;              // MG-3050: the draft's parts over another key or metre, or over chords and not in `chords`
    std::vector<std::string> sections;         // MG-4967: "sections bars 9-12: was C, is B", where the draft writes
    std::string answer;                        // MG-4968: the draft is a motif answer whose source bars changed: the words of answer_source.h
    std::vector<std::string> plan;             // "tempo", "section Chorus", "track Bass (removed)", "plan added"
    std::optional<NewerNotesGone> newer;
    bool incomplete = false;                   // MG-4930: an older version could not be read, so newer notes may not be named
    std::vector<std::uint64_t> unread;         // the numbers of those versions, ascending
    bool unnumbered = false;                   // and one whose number is unknown, because its record is lost too
    bool merge = false;                        // MG-4929: found for a merge; the sentence speaks of what the merge brings, not of a draft
    bool empty() const { return chords.empty() && parts.empty() && sections.empty() && answer.empty() && plan.empty() && !newer && !incomplete; }
};

// What differs between the plans of two versions: "tempo", "section Chorus", "track Bass (removed)", "plan added". Also used by MG-4772.
std::vector<std::string> planChangesBetween(const RevisionEnvelope& older, const RevisionEnvelope& newer);

// Reads only. Looks at all of the last kMaxOlderVersions versions, because an undo can bring an older one back. An older version that cannot be read is skipped and named.
ChangedSinceDraft changedSinceDraft(WorkspaceService& service, const StagedMerge& merge);
// MG-4929: only the newer notes that this merge takes out. A merge names its other findings itself (staleParts, semanticFindings).
ChangedSinceDraft newerNotesOfMerge(WorkspaceService& service, const StagedMerge& merge);
// The contract's sentences, newer notes first; none when nothing was found.
std::vector<std::string> changedSinceDraftSentences(const ChangedSinceDraft& changed);
// Adds interference, stale_parts, moved_sections, plan_changes, newer_notes, unread_versions and changed_since_draft to the report, each only when it has content.
void addChangedSinceDraft(Json& report, const ChangedSinceDraft& changed);

}  // namespace mg::ws
