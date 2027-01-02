#pragma once
// MG-4737: the planted song of every promotion route. 8 bars with a Lead and a Bass; the draft moves the bass of bars 3-4. Changed: the
// song gets other chords in bars 3-4 and another tempo and Chorus in its plan. NewerNotes: the draft was made from the score before the
// newest two lead notes, but is stored with the newest token. ChangedBack and Undone: the same, but the song also changed a bass note and got
// it back, by hand or with an undo, so that only an older version than the last ones fits. Unchanged: nothing else happened. Qt-free.
#include <stdexcept>
#include <string>
#include <vector>

#include "midigenesis/mgl/parser.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"

namespace changed_song {

using namespace mg;

// Moved (MG-4967): bars 3-4 were the Chorus when the draft was written and are the Verse now.
enum class Case { Changed, NewerNotes, ChangedBack, Undone, Moved, Unchanged };
// The draft was made from the score before the newest notes.
inline bool oldScore(Case which) { return which == Case::NewerNotes || which == Case::ChangedBack || which == Case::Undone; }

inline const std::string kChords = "The song's chords have changed since this draft was written; its notes may not fit in: Bass (bars 3-4).";
inline const std::string kPlan = "The song's plan has changed since this draft was written: section Chorus, tempo.";
inline const std::string kMoved = "Other sections stand where this draft writes: sections bars 3-4: was Chorus, is Verse.";
inline std::string newerNotes(std::uint64_t version) {
    return "This draft takes out newer notes of the song: Lead, bars 3-4 (2 notes). It has none of the changes made to the song's notes since version " +
           std::to_string(version) + ".";
}
inline std::string newerNotesOfMerge(std::uint64_t version, const std::string& parts = "Lead, bars 3-4 (2 notes)") {
    return "This merge takes out newer notes of the song: " + parts +
           ". What it brings has none of the changes made to the song's notes since version " + std::to_string(version) + ".";
}
// MG-4930
inline std::string unreadVersion(std::uint64_t version) {
    return "Version " + std::to_string(version) + " of the song cannot be read, so this comparison is incomplete: newer notes that would go may not be named here.";
}
// No sentence of this feature.
inline bool silent(const std::string& text) {
    for (const char* part : {"since this draft was written", "takes out newer notes", "comparison is incomplete", "Other sections stand", "Look at these parts again"})
        if (text.find(part) != std::string::npos) return false;
    return true;
}
inline bool silent(const Json& report) {
    for (const char* field : {"interference", "stale_parts", "moved_sections", "plan_changes", "newer_notes", "unread_versions", "changed_since_draft"})
        if (report.contains(field)) return false;
    return true;
}

inline ChordEvent chord(const Composition& c, int bar0, int root, bool minor) {
    ChordEvent e;
    e.start = c.timeMap.barToTick(bar0);
    e.duration = c.timeMap.barToTick(bar0 + 1) - e.start;
    e.symbol = std::string(root == 9 ? "A" : "C") + (minor ? "m" : "");
    e.root = root;
    e.pitchClasses = {root, (root + (minor ? 3 : 4)) % 12, (root + 7) % 12};
    return e;
}
inline void addNote(Composition& c, std::size_t track, int bar0, int beat, int pitch) {
    Note n;
    n.id = c.allocateId();
    n.start = c.timeMap.barToTick(bar0) + beat * 480;
    n.duration = 480;
    n.pitch = pitch;
    c.tracks[track].notes.push_back(n);
}
inline Composition song() {
    Composition c;
    c.title = "Changed song";
    for (int bar = 0; bar < 8; ++bar) c.chords.push_back(chord(c, bar, 0, false));
    for (const char* name : {"Lead", "Bass"}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        t.role = std::string(name) == "Lead" ? TrackRole::Lead : TrackRole::Bass;
        t.channel = static_cast<int>(c.tracks.size());
        c.tracks.push_back(t);
        for (int bar = 0; bar < 8; ++bar) addNote(c, c.tracks.size() - 1, bar, 0, (c.tracks.size() == 1 ? 72 : 36) + bar % 3);
    }
    return c;
}
inline Composition song(Case which, bool swapped = false) {
    Composition c = song();
    if (which == Case::Moved)
        for (int i = 0; i < 2; ++i) c.sections.push_back(Section{(i == 0) != swapped ? "Verse" : "Chorus", "verse", i * 2, 2, 0.5, 0.5, false});
    return c;
}
inline mgl::Document plan(int tempo, int chorusBars) {
    const auto read = mgl::parseText("MGL 1\nCOMPOSITION \"Changed song\"\nKEY C_MAJOR\nTEMPO " + std::to_string(tempo) +
                                     "\nSECTION Verse 4 BARS\nSECTION Chorus " + std::to_string(chorusBars) + " BARS\n");
    if (!read.document) throw std::runtime_error("the fixture's plan does not load");
    return *read.document;
}
inline ws::RevisionEnvelope envelope(const Composition& score, const std::optional<mgl::Document>& plan) {
    ws::RevisionEnvelope e = ws::envelopeFromScore(score).value();
    if (!plan) return e;
    e.plan = plan;
    e.planState = ws::PlanState::Detached;
    e.detachReason = "manual edit";
    return e;
}
inline std::uint64_t save(ws::WorkspaceService& s, const std::string& branch, const ws::RevisionEnvelope& e, const char* why) {
    const auto was = s.snapshot(branch).value().envelope.locks;  // MG-3931: a version that changes a lock is a lock_change
    const bool lockChange = was.tracks != e.locks.tracks || was.notes != e.locks.notes || was.chords != e.locks.chords || was.sections != e.locks.sections || was.regions != e.locks.regions;
    const auto done = s.commit({branch, s.snapshot(branch).value().token.str(), e, lockChange ? ws::ChangeKind::LockChange : ws::ChangeKind::ManualEdit, why, "song", {}}, ws::Actor::user());
    if (!done.ok()) throw std::runtime_error(std::string(why) + ": " + done.error().code + " " + done.error().message);
    return s.snapshot(branch).value().revision.sequence;
}
inline ws::RevisionEnvelope head(ws::WorkspaceService& s, const std::string& branch = "main") { return s.snapshot(branch).value().envelope; }

// The song before the draft is stored. Returns the number of the version that the draft was made from.
inline std::uint64_t before(ws::WorkspaceService& s, Case which) {
    const std::uint64_t version = save(s, "main", envelope(song(which), plan(110, 4)), "the song");
    if (!oldScore(which)) return version;
    ws::RevisionEnvelope e = head(s);
    int& bass = e.score.tracks[1].notes[0].pitch;
    addNote(e.score, 0, 2, 2, 79);
    addNote(e.score, 0, 3, 2, 81);
    if (which == Case::ChangedBack) bass += 7;  // in one version with the lead notes
    save(s, "main", e, "two lead notes");
    if (which == Case::NewerNotes) return version;
    const ws::Snapshot leads = s.snapshot("main").value();
    bass += which == Case::ChangedBack ? -7 : 7;
    save(s, "main", e, "the bass");
    if (which == Case::Undone) {
        const auto undone = s.restore("main", s.snapshot("main").value().token.str(), leads.revision.id.str(), ws::ChangeKind::Undo, "undo", ws::Actor::user());
        if (!undone.ok()) throw std::runtime_error("undo: " + undone.error().code + " " + undone.error().message);
    }
    return version;
}
inline ws::RevisionEnvelope draft(Case which = Case::Changed) {
    ws::RevisionEnvelope e = envelope(song(which), plan(110, 4));
    for (Note& n : e.score.tracks[1].notes)
        if (const int bar = e.score.timeMap.tickToBar(n.start).bar; bar == 2 || bar == 3) n.pitch += 5;
    return e;
}
// MG-4929: the song with two newest lead notes and the branch "idea" that moves the bass of bars 3-4. `old`: the idea was made from the score
// before those notes. The bass is on drums, so that the merge has no musical finding to accept. Returns the number of the version before them.
inline std::uint64_t beforeMerge(ws::WorkspaceService& s, bool old) {
    const auto drums = [](ws::RevisionEnvelope e) {
        e.score.tracks[1].role = TrackRole::Drums;
        e.score.tracks[1].channel = kPercussionChannel;
        return e;
    };
    const std::uint64_t version = save(s, "main", drums(envelope(song(), plan(110, 4))), "the song");
    ws::RevisionEnvelope now = head(s);
    addNote(now.score, 0, 2, 2, 79);
    addNote(now.score, 0, 3, 2, 81);
    save(s, "main", now, "two lead notes");
    if (!s.createBranch("idea", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok()) throw std::runtime_error("no branch");
    ws::RevisionEnvelope idea = drums(draft());
    if (!old) {
        idea = now;
        idea.score.tracks[1].notes = draft().score.tracks[1].notes;
    }
    save(s, "idea", idea, "the idea");
    return version;
}
// What happens to the song while the draft waits.
inline void after(ws::WorkspaceService& s, Case which) {
    if (which == Case::Moved) {
        ws::RevisionEnvelope moved = head(s);
        moved.score.sections = song(which, true).sections;
        save(s, "main", moved, "Verse and Chorus change places");
    }
    if (which != Case::Changed) return;
    ws::RevisionEnvelope e = head(s);
    for (const int bar : {2, 3}) e.score.chords[static_cast<std::size_t>(bar)] = chord(e.score, bar, 9, true);
    e.plan = plan(96, 8);
    save(s, "main", e, "other chords and another plan");
}

}  // namespace changed_song
