// MG-5379. See include/midigenesis/workspace/promotion_words.h.
#include "midigenesis/workspace/promotion_words.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

#include "midigenesis/workspace/merge_conflicts.h"

namespace mg::ws {
namespace {

// At most two decimals, without zeros at the end.
std::string decimal(double value) {
    const long long hundredths = std::llround(value * 100.0);
    std::string text = std::to_string(hundredths / 100);
    if (const long long rest = hundredths % 100; rest != 0) {
        text += (rest < 10 ? ".0" : ".") + std::to_string(rest);
        if (text.back() == '0') text.pop_back();
    }
    return text;
}

std::string placeText(const Composition& song, const MusicalPosition& at) {
    const double beat = at.beat + 1 + static_cast<double>(at.tick) / static_cast<double>(song.timeMap.ticksPerBeat(at.bar));
    return "bar " + std::to_string(at.bar + 1) + ", beat " + decimal(beat);
}

std::string spanText(const Composition& song, const NoteSpan& s) {
    const std::string length = decimal(static_cast<double>(s.length) / song.timeMap.ppq());
    return placeText(song, s.position) + ", length " + length + (length == "1" ? " quarter note" : " quarter notes");
}

std::string partName(const Composition& first, const Composition& second, StableId id) {
    for (const Composition* song : {&first, &second})
        for (const Track& t : song->tracks)
            if (t.id == id && !t.name.empty()) return t.name;
    return "track " + std::to_string(id);
}

std::string fieldsText(const std::vector<std::string>& fields) {
    std::string text;
    for (std::string f : fields) {
        std::replace(f.begin(), f.end(), '_', ' ');
        text += (text.empty() ? "" : ", ") + f;
    }
    return text;
}

struct Songs {
    const Composition &base, &candidate, &target;
};

std::string noteLine(const Songs& songs, const NoteChange& n, const NoteTiming& timing) {
    if (!timing.before) return partName(songs.candidate, songs.base, n.toTrack) + ": new note, " + spanText(songs.candidate, *timing.after);
    if (!timing.after) return partName(songs.base, songs.candidate, n.fromTrack) + ": removed note, " + spanText(songs.base, *timing.before);
    std::string part = partName(songs.base, songs.candidate, n.fromTrack);
    if (n.toTrack != n.fromTrack) part += " to " + partName(songs.candidate, songs.base, n.toTrack);
    return part + ": " + spanText(songs.base, *timing.before) + " -> " + spanText(songs.candidate, *timing.after) + " (changed: " +
           fieldsText(n.fields) + ")";
}

// The note as the target has it, or as the candidate has it, or as both had it before.
std::string conflictNote(const Songs& songs, const ConflictingEdit& c) {
    const auto at = [](const Composition& song, const Note& note, const std::string& part) {
        return "Note in " + part + ", " + placeText(song, song.timeMap.positionAt(note.start));
    };
    if (c.target && c.target->after) return at(songs.target, *c.target->after, partName(songs.target, songs.base, c.target->toTrack));
    if (c.candidate && c.candidate->after)
        return at(songs.candidate, *c.candidate->after, partName(songs.candidate, songs.base, c.candidate->toTrack));
    if (c.target && c.target->before) return at(songs.base, *c.target->before, partName(songs.base, songs.target, c.target->fromTrack));
    return "Note " + c.identity;
}

std::string conflictLine(const Songs& songs, const ConflictingEdit& c) {
    std::string item;
    switch (c.kind) {
        case MergeItemKind::Note: item = conflictNote(songs, c); break;
        case MergeItemKind::Track: item = "Part " + partName(songs.target, songs.candidate, std::stoull(c.identity)); break;
        case MergeItemKind::Chord: item = "Chord at " + placeText(songs.target, songs.target.timeMap.positionAt(std::stoll(c.identity))); break;
        case MergeItemKind::Section: item = "Section at bar " + std::to_string(std::stoll(c.identity) + 1); break;
        case MergeItemKind::Constraint: item = "Rule of the song " + c.identity; break;
        case MergeItemKind::Plan: item = "Plan"; break;
    }
    return item + ": " + conflictReasonText(c.reason);
}

}  // namespace

Result<std::string> promotionWords(WorkspaceService& service, const PromotionPreview& preview, std::string_view targetName) {
    auto base = service.snapshotAt(preview.base.str());
    if (!base.ok()) return base.error();
    auto candidate = service.snapshotAt(preview.candidate.str());
    if (!candidate.ok()) return candidate.error();
    auto target = preview.targetHead ? service.snapshotAt(preview.targetHead->str()) : base;
    if (!target.ok()) return target.error();
    const Songs songs{base->envelope.score, candidate->envelope.score, target->envelope.score};

    std::string text = "Notes that the candidate changes: " + std::to_string(preview.notes.size());
    std::vector<std::pair<Tick, std::string>> lines;
    for (std::size_t i = 0; i < preview.notes.size(); ++i) {
        const NoteChange& n = preview.notes[i];
        lines.emplace_back(n.after ? n.after->start : n.before->start, noteLine(songs, n, preview.timing[i]));
    }
    std::stable_sort(lines.begin(), lines.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    for (const auto& [start, line] : lines) text += "\n" + line;
    if (preview.otherChanges) text += "\nOther changes (chords, sections, parts, locks or settings): " + std::to_string(preview.otherChanges);

    if (preview.mayBeIncomplete)
        text += "\n\nThis list may be incomplete: an older program version took only a part of this draft and didn't record what it left out. "
                "The promotion can take that too.";

    const std::string branch(targetName);
    if (!preview.conflictsUnknown.empty())
        return text + "\n\nThe conflicts with branch " + branch + " could not be checked (" + preview.conflictsUnknown + ").";
    if (!preview.targetCompared) return text;
    if (preview.conflicts.empty()) return text + "\n\nNo conflicts with branch " + branch + ".";
    text += "\n\nConflicts with branch " + branch + ": " + std::to_string(preview.conflicts.size());
    for (const ConflictingEdit& c : preview.conflicts) text += "\n" + conflictLine(songs, c);
    return text;
}

}  // namespace mg::ws
