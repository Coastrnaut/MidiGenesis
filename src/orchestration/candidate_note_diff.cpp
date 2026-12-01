// Before/after note diff (MG-498). See include/midigenesis/orchestration/candidate_note_diff.h.
#include "midigenesis/orchestration/candidate_note_diff.h"

#include <utility>

#include "midigenesis/orchestration/candidate_store.h"

namespace mg::orch {

namespace {

const char* kNames[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
std::string pitchName(int p) { return std::string(kNames[((p % 12) + 12) % 12]) + std::to_string(p / 12 - 1); }

std::string trackName(const Composition& a, const Composition& b, StableId id) {
    for (const auto* c : {&a, &b})
        for (const auto& t : c->tracks)
            if (t.id == id) return t.name.empty() ? "track " + std::to_string(id) : t.name;
    return "track " + std::to_string(id);
}

void barBeat(const TimeMap& map, Tick t, int& bar, int& beat) {
    const auto p = map.positionAt(t < 0 ? 0 : t);
    bar = p.bar + 1;
    beat = p.beat + 1;
}

std::string at(const TimeMap& map, Tick t) {
    int bar = 1, beat = 1;
    barBeat(map, t, bar, beat);
    return "bar " + std::to_string(bar) + " beat " + std::to_string(beat) + " (tick " + std::to_string(t) + ")";
}

std::string noteWords(const TimeMap& map, const roll::NoteItem& n) {
    return pitchName(n.pitch) + " at " + at(map, n.start) + ", length " + std::to_string(n.duration) + " ticks, velocity " +
           std::to_string(n.velocity);
}

}  // namespace

std::string_view noteFieldName(NoteField f) {
    switch (f) {
        case NoteField::Track: return "track";
        case NoteField::Start: return "start";
        case NoteField::Pitch: return "pitch";
        case NoteField::Duration: return "duration";
        case NoteField::Velocity: return "velocity";
    }
    return "pitch";
}

std::string NoteDiff::summary() const {
    std::string s = std::to_string(added) + " added, " + std::to_string(removed) + " removed, " + std::to_string(changed) + " changed, " +
                    std::to_string(unchanged) + " unchanged";
    if (locked) s += ", " + std::to_string(locked) + " locked";
    return s;
}

std::string NoteDiff::text() const {
    std::string t = beforeLabel + " -> " + afterLabel + ": " + summary() + "\n";
    t += "Legend: + added (diagonal fill, thick outline), x removed (cross-hatch, dashed outline), ~ changed (old place dashed, "
         "new place dotted), L locked.\n";
    for (const auto& c : changes) t += c.cue + " " + c.text + "\n";
    return t;
}

Result<NoteDiff> diffNotes(const Composition& before, const Composition& after, std::string beforeLabel, std::string afterLabel) {
    auto d = roll::diffProposal(before, after);
    if (!d.ok()) return d.error();
    NoteDiff out;
    out.beforeLabel = std::move(beforeLabel);
    out.afterLabel = std::move(afterLabel);
    out.diff = std::move(d).take();
    out.added = out.diff.added;
    out.removed = out.diff.removed;
    out.changed = out.diff.changed;
    out.locked = out.diff.locked;
    std::size_t notesBefore = 0;
    for (const auto& t : before.tracks) notesBefore += t.notes.size();
    out.unchanged = notesBefore - out.removed - out.changed;
    for (const auto& e : out.diff.entries) {
        LabelledNoteChange c;
        c.kind = e.kind;
        c.note = e.noteId;
        c.locked = e.locked;
        const TimeMap& map = e.kind == roll::ChangeKind::Removed ? before.timeMap : after.timeMap;
        if (e.kind != roll::ChangeKind::Added) c.before = e.before;
        if (e.kind != roll::ChangeKind::Removed) c.after = e.after;
        const roll::NoteItem& shown = e.kind == roll::ChangeKind::Removed ? e.before : e.after;
        c.track = trackName(after, before, shown.trackId);
        barBeat(map, shown.start, c.bar, c.beat);
        switch (e.kind) {
            case roll::ChangeKind::Added:
                c.cue = "+";
                c.label = "Added";
                c.text = "Added: " + c.track + " note " + std::to_string(e.noteId) + ", " + noteWords(map, e.after);
                break;
            case roll::ChangeKind::Removed:
                c.cue = "x";
                c.label = "Removed";
                c.text = "Removed: " + c.track + " note " + std::to_string(e.noteId) + ", " + noteWords(map, e.before);
                break;
            case roll::ChangeKind::Changed: {
                c.cue = "~";
                std::vector<std::string> parts;
                if (e.before.trackId != e.after.trackId) {
                    c.fields.push_back(NoteField::Track);
                    parts.push_back("track " + trackName(before, after, e.before.trackId) + " -> " + trackName(after, before, e.after.trackId));
                }
                if (e.before.start != e.after.start) {
                    c.fields.push_back(NoteField::Start);
                    parts.push_back("start " + at(before.timeMap, e.before.start) + " -> " + at(after.timeMap, e.after.start));
                }
                if (e.before.pitch != e.after.pitch) {
                    c.fields.push_back(NoteField::Pitch);
                    parts.push_back("pitch " + pitchName(e.before.pitch) + " -> " + pitchName(e.after.pitch));
                }
                if (e.before.duration != e.after.duration) {
                    c.fields.push_back(NoteField::Duration);
                    parts.push_back("length " + std::to_string(e.before.duration) + " -> " + std::to_string(e.after.duration) + " ticks");
                }
                if (e.before.velocity != e.after.velocity) {
                    c.fields.push_back(NoteField::Velocity);
                    parts.push_back("velocity " + std::to_string(e.before.velocity) + " -> " + std::to_string(e.after.velocity));
                }
                c.label = "Changed: ";
                for (std::size_t i = 0; i < c.fields.size(); ++i) c.label += (i ? ", " : "") + std::string(noteFieldName(c.fields[i]));
                c.text = "Changed: " + c.track + " note " + std::to_string(e.noteId) + ": ";
                for (std::size_t i = 0; i < parts.size(); ++i) c.text += (i ? "; " : "") + parts[i];
                break;
            }
        }
        if (c.locked) {
            c.cue = "L" + c.cue;
            c.text += " (locked: cannot be applied)";
        }
        out.changes.push_back(std::move(c));
    }
    return out;
}

Result<CandidateNoteDiff> candidateNoteDiff(ws::WorkspaceService& song, std::string_view candidate, std::string_view before) {
    auto after = loadCandidate(song, candidate);
    if (!after.ok()) return after.error();
    CandidateNoteDiff out;
    out.candidate = std::string(candidate);
    out.baseRevision = after.value().record.baseRevision;
    out.after = after.value().envelope.score;
    std::string beforeLabel = "base version";
    if (before.empty()) {
        auto base = song.snapshotAt(out.baseRevision.str());
        if (!base.ok()) return base.error();
        out.before = base.value().envelope.score;
    } else {
        auto b = loadCandidate(song, before);
        if (!b.ok()) return b.error();
        if (b.value().record.baseRevision != out.baseRevision)
            return Error{"orch.diff.base", "the two candidates were prepared against different song versions"};
        out.baseCandidate = std::string(before);
        out.before = b.value().envelope.score;
        beforeLabel = "candidate " + std::string(before.substr(0, 12));
    }
    auto d = diffNotes(out.before, out.after, beforeLabel, "candidate " + std::string(candidate.substr(0, 12)));
    if (!d.ok()) return d.error();
    out.diff = std::move(d).take();
    return out;
}

}  // namespace mg::orch
