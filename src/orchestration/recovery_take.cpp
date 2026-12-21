#include "midigenesis/orchestration/recovery_take.h"

#include <algorithm>
#include <limits>
#include <set>

#include "midigenesis/workspace/version_diff.h"

// Recovery take (MG-3816). Contract: specs/3816-mg-3816-recovery-last-approved-take/contracts/recovery-take.md.
namespace mg::orch {

namespace {
// Versions a promotion produced: they are stored as merges, so only the decision tells them apart.
Result<std::set<ws::RevisionId>> promotedVersions(ws::WorkspaceService& service) {
    auto rd = service.store().read();
    if (!rd.ok()) return rd.error();
    auto decisions = rd.value()->decisions(static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max()));
    if (!decisions.ok()) return decisions.error();
    std::set<ws::RevisionId> out;
    for (const auto& d : decisions.value())
        if (d.kind == ws::DecisionKind::Promote && d.resultRevision) out.insert(*d.resultRevision);
    return out;
}

std::vector<std::string> otherChanges(const ws::VersionDiff& d, const NoteDiff& notes) {
    std::vector<std::string> out;
    if (!d.tracks.empty()) out.push_back("tracks");
    if (!d.chords.empty()) out.push_back("chords");
    if (!d.sections.empty()) out.push_back("sections");
    if (!d.constraints.empty()) out.push_back("constraints");
    if (!d.locks.empty()) out.push_back("locks");
    if (d.plan) out.push_back("plan");
    if (!d.song.empty()) out.push_back("song settings");
    if (d.notes.size() > notes.changes.size()) out.push_back("note details");
    return out;
}

// At most 80 bytes, never cut inside a UTF-8 character.
std::string shortLabel(const std::string& s) {
    if (s.size() <= 80) return s;
    std::size_t n = 77;
    while (n > 0 && (static_cast<unsigned char>(s[n]) & 0xC0) == 0x80) --n;
    return s.substr(0, n) + "...";
}
}  // namespace

Result<RecoveryTake> lastApprovedTake(ws::WorkspaceService& service, const ws::Snapshot& head) {
    auto promoted = promotedVersions(service);
    if (!promoted.ok()) return promoted.error();
    auto versions = service.history(head.branch.id.str(), kRecoveryTakeSearch + 1);
    if (!versions.ok()) return versions.error();
    RecoveryTake out;
    out.searchedAll = versions->size() <= kRecoveryTakeSearch;
    if (!out.searchedAll) versions->resize(kRecoveryTakeSearch);
    for (const auto& v : versions.value()) {
        if (!promoted->contains(v.record.id)) {
            auto meta = service.revisionMetadata(v.record.id.str());
            if (!meta.ok()) return meta.error();
            if (meta->operation != ws::changeKindName(ws::ChangeKind::Approval)) continue;
        }
        auto take = service.snapshotAt(v.record.id.str());
        if (!take.ok()) return take.error();
        auto notes = diffNotes(take->envelope.score, head.envelope.score, "last approved take", "stored version");
        if (!notes.ok()) return notes.error();
        out.found = true;
        out.revision = v.record.id;
        out.number = v.record.sequence;
        out.label = shortLabel(v.record.reason);
        out.approvedAt = v.record.createdAt;
        out.notes = std::move(notes).take();
        out.others = otherChanges(ws::diffEnvelopes(take->envelope, head.envelope), out.notes);
        break;
    }
    return out;
}

std::string recoveryTakeText(const RecoveryTake& t, std::string_view when) {
    if (!t.found)
        return t.searchedAll ? "No approved take is stored in this song."
                             : "No approved take is among the latest " + std::to_string(kRecoveryTakeSearch) + " versions.";
    std::string s = "Last approved take: version " + std::to_string(t.number) + ", \"" + t.label + "\", " + std::string(when) + ". ";
    if (t.notes.changes.empty() && t.others.empty()) return s + "Nothing has changed since then.";
    if (t.notes.changes.empty()) s += "Since then no note changed.";
    else
        s += "Since then: " + std::to_string(t.notes.added) + " note(s) added, " + std::to_string(t.notes.removed) + " removed, " +
             std::to_string(t.notes.changed) + " changed.";
    for (std::size_t i = 0; i < t.others.size(); ++i) s += (i ? ", " : " Also changed: ") + t.others[i];
    if (!t.others.empty()) s += ".";
    return s;
}

std::string recoveryTakeFailure(std::string_view code) {
    return "The last approved take could not be compared (" + std::string(code) + ").";
}

std::string recoveryTakeDetails(const RecoveryTake& t) {
    std::string s;
    const std::size_t shown = std::min(t.notes.changes.size(), kRecoveryTakeLines);
    for (std::size_t i = 0; i < shown; ++i) {
        const LabelledNoteChange& c = t.notes.changes[i];
        s += c.cue + " " + c.text;
        if (c.kind == roll::ChangeKind::Changed) s += " (bar " + std::to_string(c.bar) + ", beat " + std::to_string(c.beat) + ")";
        s += "\n";
    }
    if (t.notes.changes.size() > shown) s += "... and " + std::to_string(t.notes.changes.size() - shown) + " more changed note(s).\n";
    return s;
}

}  // namespace mg::orch
