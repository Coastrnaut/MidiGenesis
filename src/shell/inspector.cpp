// Studio 2.0 context inspector (MG-398). See include/midigenesis/shell/inspector.h.
#include "midigenesis/shell/inspector.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <set>

#include "midigenesis/analysis/playing_report.h"
#include "midigenesis/arrange/region_locks.h"
#include "midigenesis/arrange/track_ops.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/export/production_midi.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/pianoroll/gesture.h"

namespace mg::shell {

std::string_view inspectKindId(InspectKind k) {
    switch (k) {
        case InspectKind::Nothing: return "nothing";
        case InspectKind::Track: return "track";
        case InspectKind::Notes: return "notes";
        case InspectKind::Range: return "range";
    }
    return "nothing";
}

namespace {

struct Located {
    const Track* track = nullptr;
    const Note* note = nullptr;
};

Located locate(const Composition& c, StableId id) {
    for (const Track& t : c.tracks)
        for (const Note& n : t.notes)
            if (n.id == id) return {&t, &n};
    return {};
}

std::vector<RegionLock> regionLocks(const Composition& c, bool* malformed) {
    auto r = regionLocksOf(c);
    if (!r.ok()) {
        if (malformed) *malformed = true;
        return {};
    }
    return r.value();
}

bool covers(const RegionLock& l, StableId track) { return regionLockCovers(l, track); }

bool regionLockedNote(const std::vector<RegionLock>& locks, StableId track, const Note& n, const RegionLock** which) {
    const Tick end = n.start + std::max<Tick>(n.duration, 1);
    for (const RegionLock& l : locks) {
        if (!(l.kinds & kRegionNotes) || !covers(l, track)) continue;
        if (n.start < l.end && end > l.start) {
            if (which) *which = &l;
            return true;
        }
    }
    return false;
}

std::string plural(std::size_t n, const char* one, const char* many) {
    return std::to_string(n) + " " + (n == 1 ? one : many);
}

std::string span(int lo, int hi, std::string (*name)(int)) {
    return lo == hi ? name(lo) : name(lo) + " - " + name(hi);
}
std::string num(int v) { return std::to_string(v); }

void addUnique(std::vector<std::string>& lines, std::string s) {
    if (std::find(lines.begin(), lines.end(), s) == lines.end()) lines.push_back(std::move(s));
}

void inspectTrack(const Composition& c, const Track& t, const std::vector<RegionLock>& locks, Inspection& in) {
    in.kind = InspectKind::Track;
    in.title = "Track " + t.name;
    in.rows = {
        {"name", "Name", t.name, t.locked},
        {"role", "Role", roleName(t.role), false},
        {"channel", "Channel", std::to_string(t.channel + 1), false},
        {"instrument", "Instrument", std::to_string(t.program) + " " + exporter::gmProgramName(t.program), t.locked},
        {"notes", "Notes", std::to_string(t.notes.size()), false},
        {"mute", "Mute", t.muted ? "On" : "Off", false},
        {"solo", "Solo", t.solo ? "On" : "Off", false},
        {"lock", "Lock", t.locked ? "Locked" : "Unlocked", t.locked},
    };
    if (t.locked) in.lockLines.push_back("Track " + t.name + " is locked");
    for (const RegionLock& l : locks)
        if (covers(l, t.id)) addUnique(in.lockLines, "Region lock " + l.id + ": " + l.reason);
    (void)c;
}

}  // namespace

Inspection inspect(const Composition& c, const InspectorSelection& sel) {
    Inspection in;
    bool malformed = false;
    const std::vector<RegionLock> locks = regionLocks(c, &malformed);

    const Track* active = nullptr;
    if (sel.activeTrack) {
        for (const Track& t : c.tracks)
            if (t.id == sel.activeTrack) active = &t;
    }
    if (active) {
        in.trackId = active->id;
        in.trackLocked = active->locked;
        in.canEditTrack = true;
        if (active->locked) in.trackReason = "Track " + active->name + " is locked: unlock it to rename it or change the instrument";
    } else {
        in.trackReason = "No track is selected";
    }

    // Notes (most specific).
    int lo = 128, hi = -1, vlo = 128, vhi = 0;
    Tick first = -1, last = 0;
    std::set<StableId> tracks;
    std::vector<std::string> trackLines, regionLines;
    const bool barsFirst = sel.barsFirst && sel.range.has_value();  // MG-4079
    for (StableId id : barsFirst ? std::vector<StableId>{} : sel.notes) {
        const Located at = locate(c, id);
        if (!at.note) {
            ++in.missingNotes;
            continue;
        }
        const Note& n = *at.note;
        in.notes.push_back(id);
        tracks.insert(at.track->id);
        const RegionLock* which = nullptr;
        const bool region = regionLockedNote(locks, at.track->id, n, &which);
        if (n.locked || at.track->locked || region || malformed) ++in.lockedNotes;
        if (at.track->locked) addUnique(trackLines, "Track " + at.track->name + " is locked");
        if (region) addUnique(regionLines, "Region lock " + which->id + ": " + which->reason);
        lo = std::min(lo, n.pitch);
        hi = std::max(hi, n.pitch);
        vlo = std::min(vlo, n.velocity);
        vhi = std::max(vhi, n.velocity);
        first = first < 0 ? n.start : std::min(first, n.start);
        last = std::max(last, n.end());
    }
    if (!in.notes.empty()) {
        const std::size_t count = in.notes.size();
        in.kind = InspectKind::Notes;
        in.title = plural(count, "note in", "notes in") + " " + plural(tracks.size(), "track", "tracks");
        in.rows = {
            {"count", "Notes", std::to_string(count), false},
            {"tracks", "Tracks", std::to_string(tracks.size()), false},
            {"pitch", "Pitch", span(lo, hi, &roll::pitchName), false},
            {"velocity", "Velocity", span(vlo, vhi, &num), false},
            {"start", "Start", formatPosition(c.timeMap.positionAt(first)), false},
            {"end", "End", formatPosition(c.timeMap.positionAt(last)), false},
            {"locked", "Locked", std::to_string(in.lockedNotes) + " of " + std::to_string(count), in.lockedNotes > 0},
            {"missing", "No longer in the song", std::to_string(in.missingNotes), false},
        };
        if (in.lockedNotes > 0)
            in.lockLines.push_back(std::to_string(in.lockedNotes) + " of " + std::to_string(count) +
                                   (count == 1 ? " note is locked" : " notes are locked"));
        for (auto& l : trackLines) in.lockLines.push_back(std::move(l));
        for (auto& l : regionLines) in.lockLines.push_back(std::move(l));
        if (malformed) in.lockLines.push_back("Stored region locks cannot be read; editing is refused until repaired");
        in.canEditNotes = in.lockedNotes == 0;
        if (!in.canEditNotes) in.notesReason = in.lockLines.empty() ? "Locked material" : in.lockLines.front();
        if (sel.range)
            in.rangeLine = "Range: bars " + std::to_string(sel.range->firstBar + 1) + "-" + std::to_string(sel.range->endBar);
        return in;
    }
    in.notesReason = "No selected notes";

    if (sel.range) {
        const tl::RangeScope& r = *sel.range;
        in.kind = InspectKind::Range;
        const std::string bars = std::to_string(r.firstBar + 1) + "-" + std::to_string(r.endBar);
        in.title = "Bars " + bars;
        std::size_t lockedInRange = 0, existing = 0;
        for (StableId id : r.notes) {
            const Located at = locate(c, id);
            if (!at.note) continue;
            ++existing;
            if (at.note->locked || at.track->locked || regionLockedNote(locks, at.track->id, *at.note, nullptr) || malformed)
                ++lockedInRange;
        }
        std::string sections;
        for (const auto& s : r.sections) sections += (sections.empty() ? "" : ", ") + s;
        std::size_t regionCount = 0;
        for (const RegionLock& l : locks) {
            if (!(l.start < r.end && l.end > r.begin)) continue;
            bool anyTrack = l.tracks.empty() || r.tracks.empty();
            for (StableId t : r.tracks) anyTrack = anyTrack || covers(l, t);
            if (!anyTrack) continue;
            ++regionCount;
            addUnique(in.lockLines, "Region lock " + l.id + ": " + l.reason);
        }
        // MG-4079: an AI action works on the tracks that play there; they are named when others don't.
        std::string trackText = std::to_string(r.tracks.size());
        const std::vector<StableId> playing = tl::tracksStartingIn(c, r.tracks, r.firstBar, r.endBar);
        if (!playing.empty() && playing.size() < r.tracks.size()) {
            std::string names;
            for (const Track& t : c.tracks)
                if (std::find(playing.begin(), playing.end(), t.id) != playing.end()) names += (names.empty() ? "" : ", ") + t.name;
            trackText += " (notes in " + names + ")";
        }
        in.rows = {
            {"bars", "Bars", bars, false},
            {"tracks", "Tracks", trackText, false},
            {"sections", "Sections", sections.empty() ? std::string("None") : sections, false},
            {"notes", "Notes", std::to_string(existing), false},
            {"locked", "Locked notes", std::to_string(lockedInRange), lockedInRange > 0},
            {"regionLocks", "Region locks", std::to_string(regionCount), regionCount > 0},
        };
        if (lockedInRange > 0)
            in.lockLines.insert(in.lockLines.begin(), std::to_string(lockedInRange) + " of " + std::to_string(existing) +
                                                          (existing == 1 ? " note is locked" : " notes are locked"));
        for (const Section& s : c.sections)
            if (s.locked && s.startBar < r.endBar && s.startBar + s.bars > r.firstBar)
                in.lockLines.push_back("Section " + s.label + " is locked");
        std::size_t chords = 0;
        for (const ChordEvent& ch : c.chords)
            if (ch.locked && ch.start < r.end && ch.start + std::max<Tick>(ch.duration, 1) > r.begin) ++chords;
        if (chords > 0) in.lockLines.push_back(plural(chords, "chord locked", "chords locked"));
        return in;
    }

    if (active) {
        inspectTrack(c, *active, locks, in);
        return in;
    }
    in.kind = InspectKind::Nothing;
    in.title = "Nothing selected";
    return in;
}

namespace {

Status fail(const char* code, std::string message) { return Error{code, std::move(message)}; }

// Note targets: all exist; returns them in song order.
Status collect(Composition& c, const std::vector<StableId>& ids, std::vector<std::pair<Track*, Note*>>& out) {
    if (ids.empty()) return fail("inspector.empty", "no notes are selected");
    std::set<StableId> want(ids.begin(), ids.end());
    for (Track& t : c.tracks)
        for (Note& n : t.notes)
            if (want.erase(n.id)) out.emplace_back(&t, &n);
    if (!want.empty()) return fail("inspector.missing", "note " + std::to_string(*want.begin()) + " is no longer in the song");
    return okStatus();
}

}  // namespace

Status applyInspectorEdit(Composition& song, const InspectorEdit& e) {
    Composition c = song;  // all or nothing: work on a copy
    switch (e.kind) {
        case InspectorEditKind::SetVelocity:
        case InspectorEditKind::Transpose:
        case InspectorEditKind::LockNotes:
        case InspectorEditKind::UnlockNotes: {
            if (e.kind == InspectorEditKind::SetVelocity && (e.value < 1 || e.value > 127))
                return fail("inspector.range", "velocity must be 1..127");
            if (e.kind == InspectorEditKind::Transpose && (e.value == 0 || e.value < -kInspectorMaxTranspose || e.value > kInspectorMaxTranspose))
                return fail("inspector.range", "transpose by -24..+24 semitones (not 0)");
            std::vector<std::pair<Track*, Note*>> targets;
            if (auto s = collect(c, e.notes, targets); !s.ok()) return s;
            const bool lockCmd = e.kind == InspectorEditKind::LockNotes || e.kind == InspectorEditKind::UnlockNotes;
            bool changed = false;
            for (auto& [t, n] : targets) {
                if (t->locked) return fail("inspector.track_locked", "track " + t->name + " is locked");
                if (!lockCmd && n->locked) return fail("inspector.note_locked", "note " + std::to_string(n->id) + " is locked");
                switch (e.kind) {
                    case InspectorEditKind::SetVelocity:
                        changed |= n->velocity != e.value;
                        n->velocity = e.value;
                        break;
                    case InspectorEditKind::Transpose:
                        if (n->pitch + e.value < 0 || n->pitch + e.value > 127)
                            return fail("inspector.range", "a note would leave the MIDI pitch range 0..127");
                        n->pitch += e.value;
                        changed = true;
                        break;
                    case InspectorEditKind::LockNotes:
                        changed |= !n->locked;
                        n->locked = true;
                        break;
                    default:
                        changed |= n->locked;
                        n->locked = false;
                        break;
                }
            }
            if (!changed) return fail("inspector.no_change", "the selected notes already have this value");
            break;
        }
        case InspectorEditKind::RenameTrack:
        case InspectorEditKind::SetInstrument:
        case InspectorEditKind::LockTrack:
        case InspectorEditKind::UnlockTrack: {
            Track* t = c.findTrack(e.track);
            if (!t) return fail("inspector.missing", "track " + std::to_string(e.track) + " is no longer in the song");
            if (e.kind == InspectorEditKind::RenameTrack) {
                if (auto s = arrange::renameTrack(c, e.track, e.text); !s.ok()) return s;
            } else if (e.kind == InspectorEditKind::SetInstrument) {
                if (e.value < 0 || e.value > 127) return fail("inspector.range", "instrument must be a General MIDI program 0..127");
                if (auto s = arrange::setTrackInstrument(c, e.track, e.value); !s.ok()) return s;
            } else {
                const bool on = e.kind == InspectorEditKind::LockTrack;
                if (t->locked == on) return fail("inspector.no_change", on ? "the track is already locked" : "the track is already unlocked");
                t->locked = on;
                song = std::move(c);
                return okStatus();
            }
            break;
        }
    }
    if (auto v = regionLockViolations(song, c); !v.empty())
        return fail("inspector.region_locked", "change alters region-locked material: " + arrange::explainViolations(song, v));
    song = std::move(c);
    return okStatus();
}

std::string inspectorEditLabel(const InspectorEdit& e) {
    const std::string notes = plural(e.notes.size(), "note", "notes");
    switch (e.kind) {
        case InspectorEditKind::SetVelocity: return "Set velocity of " + notes + " to " + std::to_string(e.value);
        case InspectorEditKind::Transpose:
            return "Transpose " + notes + " by " + (e.value > 0 ? "+" : "") + std::to_string(e.value);
        case InspectorEditKind::LockNotes: return "Lock " + notes;
        case InspectorEditKind::UnlockNotes: return "Unlock " + notes;
        case InspectorEditKind::RenameTrack: return "Rename track to '" + e.text + "'";
        case InspectorEditKind::SetInstrument: return "Set instrument to " + std::to_string(e.value);
        case InspectorEditKind::LockTrack: return "Lock track";
        case InspectorEditKind::UnlockTrack: return "Unlock track";
    }
    return "Inspector edit";
}

// ---------------- MG-1055 inspector findings ----------------
namespace {

using analysis::Finding;
using analysis::FindingSeverity;
using analysis::FindingStatus;

Tick lastNoteEnd(const Composition& c) {
    Tick e = 0;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) e = std::max(e, n.end());
    return e;
}

bool clashTrack(const Track& t) { return t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != kPercussionChannel; }

Finding inspectorFinding(std::string code, FindingSeverity sev, FindingStatus st, analysis::FindingLocation loc, std::string actual, std::string message) {
    Finding f;
    f.code = std::move(code);
    f.severity = sev;
    f.status = st;
    f.actual = std::move(actual);
    f.evidence = "notes";
    f.location = std::move(loc);
    f.message = std::move(message);
    return f;
}

void hangingNotes(const Composition& c, const midi::ImportReport* report, std::vector<Finding>& out) {
    if (!report) {
        Finding f = inspectorFinding("note.hanging", FindingSeverity::Hard, FindingStatus::NotEstimable, analysis::locateNotes(c, -1, {}, 0, 0),
                                     "no import report", "hanging notes are not estimable: the song carries no MIDI import report");
        f.requested = "every note-on closed by a note-off";
        f.evidence = "metadata";
        f.extra["reason"] = Json("no_import_report");
        f.extra["durations"] = Json(JsonObject{{"arrangement_beats", Json(analysis::beatsBetween(c, 0, c.endTick()))}});  // MG-3378
        out.push_back(std::move(f));
        return;
    }
    std::vector<Finding> found;
    // MG-2177: with the import's track map, the note is looked for only among the parts of the warning's SMF track, and
    // the finding names that source track (1-based number and its name); without the map, every part as before.
    const bool mapped = std::any_of(c.tracks.begin(), c.tracks.end(), [](const Track& t) { return t.sourceTrack >= 0; });
    for (const auto& w : report->warnings) {
        if (w.code != "import.dangling_note_on" || w.tick < 0) continue;
        std::string sourceName;
        for (const auto& st : report->sourceTracks)
            if (st.smfTrack == w.track && !st.name.empty()) {
                sourceName = st.name;
                break;
            }
        const std::string sourceText = w.track >= 0 ? " (source track " + std::to_string(w.track + 1) +
                                                          (sourceName.empty() ? std::string() : " '" + sourceName + "'") + ")"
                                                    : std::string();
        auto nameSource = [&](Finding& f) {
            if (w.track < 0) return;
            f.extra["source_track"] = Json(w.track);
            if (!sourceName.empty()) f.extra["source_track_name"] = Json(sourceName);
        };
        int ti = -1;
        const Note* hit = nullptr;
        int matches = 0;
        for (std::size_t i = 0; i < c.tracks.size(); ++i) {
            if (mapped && c.tracks[i].sourceTrack != w.track) continue;
            Tick end = 0;
            for (const auto& n : c.tracks[i].notes) end = std::max(end, n.end());
            for (const auto& n : c.tracks[i].notes)
                if (n.start == w.tick && n.end() == end) {
                    ++matches;
                    hit = &n;
                    ti = static_cast<int>(i);
                }
        }
        if (matches != 1) {
            Finding f = inspectorFinding("note.hanging", FindingSeverity::Hard, FindingStatus::Violated,
                                         analysis::locateNotes(c, -1, {}, w.tick, std::max(w.tick, lastNoteEnd(c))), "note-on without note-off",
                                         "a note-on at tick " + std::to_string(w.tick) + " had no note-off; it was closed at the end of its track" +
                                             sourceText);
            f.requested = "every note-on closed by a note-off";
            f.evidence = "metadata";
            f.extra["smf_track"] = Json(w.track);
            nameSource(f);
            f.extra["durations"] = Json(JsonObject{{"arrangement_beats", Json(analysis::beatsBetween(c, 0, c.endTick()))}});  // MG-3378
            found.push_back(std::move(f));
            continue;
        }
        const Track& t = c.tracks[static_cast<std::size_t>(ti)];
        Tick proposed = -1;
        for (const auto& n : t.notes)
            if (n.pitch == hit->pitch && n.start > hit->start && (proposed < 0 || n.start < proposed)) proposed = n.start;
        std::string rule = "next_onset_same_pitch";
        if (proposed < 0) {
            proposed = hit->start + c.timeMap.ticksPerBeat(c.timeMap.tickToBar(hit->start).bar);
            rule = "one_beat";
        }
        Finding f = inspectorFinding("note.hanging", FindingSeverity::Hard, FindingStatus::Violated,
                                     analysis::locateNotes(c, ti, {hit->id}, hit->start, hit->end()), "note-on without note-off",
                                     "note " + std::to_string(hit->id) + " had no note-off; the import closed it at tick " + std::to_string(hit->end()) +
                                         sourceText);
        f.requested = "every note-on closed by a note-off";
        f.extra["smf_track"] = Json(w.track);
        nameSource(f);
        const std::string text = "end note " + std::to_string(hit->id) + " at tick " + std::to_string(proposed) +
                                 (rule == "one_beat" ? " (one beat after its start)" : " (the next onset of the same pitch)");
        f.extra["repair"] = Json(JsonObject{{"kind", Json("set_end")},
                                            {"note_id", Json(static_cast<std::int64_t>(hit->id))},
                                            {"from_end", Json(static_cast<std::int64_t>(hit->end()))},
                                            {"end_tick", Json(static_cast<std::int64_t>(proposed))},
                                            {"rule", Json(rule)},
                                            {"text", Json(text)}});
        // MG-3378: the imported, the repaired, the pedal-sustained (from the proposed end) and the arrangement length apart.
        f.extra["durations"] = Json(JsonObject{{"imported_beats", Json(analysis::beatsBetween(c, hit->start, hit->end()))},
                                               {"repaired_beats", Json(analysis::beatsBetween(c, hit->start, proposed))},
                                               {"pedal_sustained_beats", Json(analysis::pedalSustainedBeatsFrom(c, t, proposed))},
                                               {"arrangement_beats", Json(analysis::beatsBetween(c, 0, c.endTick()))},
                                               {"text", Json("the imported length runs to where the import closed the note; it is not the length of the song")}});
        found.push_back(std::move(f));
    }
    std::stable_sort(found.begin(), found.end(), [](const Finding& a, const Finding& b) {
        if (a.location.track != b.location.track) return a.location.track < b.location.track;
        if (a.location.startTick != b.location.startTick) return a.location.startTick < b.location.startTick;
        const StableId ia = a.location.noteIds.empty() ? 0 : a.location.noteIds.front(), ib = b.location.noteIds.empty() ? 0 : b.location.noteIds.front();
        return ia < ib;
    });
    for (auto& f : found) out.push_back(std::move(f));
}

using Spans = std::vector<std::pair<Tick, Tick>>;

// Union of the sounding intervals of a track clipped to [s, e), merged and sorted.
Spans soundingUnion(const Track& t, Tick s, Tick e) {
    Spans v;
    for (const auto& n : t.notes) {
        const Tick a = std::max(s, n.start), b = std::min(e, n.end());
        if (a < b) v.emplace_back(a, b);
    }
    std::sort(v.begin(), v.end());
    Spans m;
    for (const auto& x : v) {
        if (!m.empty() && x.first <= m.back().second) m.back().second = std::max(m.back().second, x.second);
        else m.push_back(x);
    }
    return m;
}

Spans intersect(const Spans& a, const Spans& b) {
    Spans out;
    std::size_t i = 0, j = 0;
    while (i < a.size() && j < b.size()) {
        const Tick s = std::max(a[i].first, b[j].first), e = std::min(a[i].second, b[j].second);
        if (s < e) out.emplace_back(s, e);
        (a[i].second < b[j].second) ? ++i : ++j;
    }
    return out;
}

bool overlapsAny(const Note& n, const Spans& v) {
    for (const auto& x : v)
        if (n.start < x.second && n.end() > x.first) return true;
    return false;
}

void registerClashes(const Composition& c, std::vector<Finding>& out) {
    struct Span { std::string label; Tick s, e; };
    std::vector<Span> spans;
    for (const auto& sec : c.sections)
        if (sec.bars > 0 && sec.startBar >= 0) spans.push_back({sec.label, c.timeMap.barToTick(sec.startBar), c.timeMap.barToTick(sec.startBar + sec.bars)});
    if (spans.empty() && lastNoteEnd(c) > 0) spans.push_back({"", 0, lastNoteEnd(c)});
    for (const auto& sp : spans) {
        if (sp.e <= sp.s) continue;
        for (std::size_t a = 0; a < c.tracks.size(); ++a) {
            if (!clashTrack(c.tracks[a])) continue;
            const Spans ua = soundingUnion(c.tracks[a], sp.s, sp.e);
            for (std::size_t b = a + 1; b < c.tracks.size(); ++b) {
                if (!clashTrack(c.tracks[b])) continue;
                const Spans both = intersect(ua, soundingUnion(c.tracks[b], sp.s, sp.e));
                Tick shared = 0;
                for (const auto& x : both) shared += x.second - x.first;
                const double share = static_cast<double>(shared) / static_cast<double>(sp.e - sp.s);
                if (both.empty() || share < kClashMinShare) continue;
                int loA = 128, hiA = -1, loB = 128, hiB = -1;
                for (const auto& n : c.tracks[a].notes)
                    if (overlapsAny(n, both)) { loA = std::min(loA, n.pitch); hiA = std::max(hiA, n.pitch); }
                for (const auto& n : c.tracks[b].notes)
                    if (overlapsAny(n, both)) { loB = std::min(loB, n.pitch); hiB = std::max(hiB, n.pitch); }
                const int low = std::max(loA, loB), high = std::min(hiA, hiB), overlap = high - low;
                if (overlap < kClashMinOverlap) continue;
                const double shareR = std::round(share * 1e6) / 1e6;
                analysis::FindingLocation loc = analysis::locateNotes(c, static_cast<int>(a), {}, sp.s, sp.e);
                if (!sp.label.empty()) loc.section = sp.label;
                Finding f = inspectorFinding("register.clash", FindingSeverity::Advisory, FindingStatus::Violated, std::move(loc),
                                             "overlap " + std::to_string(overlap) + " semitones, co-sounding " + std::to_string(static_cast<int>(std::lround(share * 100))) + "%",
                                             "tracks '" + c.tracks[a].name + "' and '" + c.tracks[b].name + "' share " + std::to_string(overlap) +
                                                 " semitones (pitches " + std::to_string(low) + ".." + std::to_string(high) + ") while both sound for " +
                                                 std::to_string(static_cast<int>(std::lround(share * 100))) + "% of " +
                                                 (sp.label.empty() ? std::string("the song") : "section '" + sp.label + "'") + " (measured, advice)");
                f.requested = "overlap below " + std::to_string(kClashMinOverlap) + " semitones or co-sounding below 25%";
                f.extra["tracks"] = Json(JsonArray{Json(static_cast<int>(a)), Json(static_cast<int>(b))});
                f.extra["overlap_semitones"] = Json(overlap);
                f.extra["low"] = Json(low);
                f.extra["high"] = Json(high);
                f.extra["co_sounding_share"] = Json(shareR);
                out.push_back(std::move(f));
            }
        }
    }
}

}  // namespace

std::vector<analysis::Finding> inspectorFindings(const Composition& song, const midi::ImportReport* report) {
    std::vector<Finding> out;
    hangingNotes(song, report, out);
    registerClashes(song, out);
    return out;
}

std::vector<analysis::Finding> findingsForSelection(const Composition& song, const std::vector<analysis::Finding>& findings,
                                                    const InspectorSelection& sel) {
    std::vector<Finding> out;
    std::set<StableId> trackIds(sel.tracks.begin(), sel.tracks.end());
    if (sel.activeTrack != 0) trackIds.insert(sel.activeTrack);
    for (const auto& f : findings) {
        bool keep = true;
        if (!sel.notes.empty() && !(sel.barsFirst && sel.range)) {
            keep = std::any_of(f.location.noteIds.begin(), f.location.noteIds.end(),
                               [&](StableId id) { return std::binary_search(sel.notes.begin(), sel.notes.end(), id); });
        } else if (sel.range) {
            const Tick s = f.location.startTick, e = std::max(f.location.endTick, f.location.startTick + 1);
            keep = s < sel.range->end && e > sel.range->begin;
        } else if (!trackIds.empty()) {
            const int t = f.location.track;
            keep = t < 0 || (static_cast<std::size_t>(t) < song.tracks.size() && trackIds.count(song.tracks[static_cast<std::size_t>(t)].id) > 0);
        }
        if (keep) out.push_back(f);
    }
    std::stable_sort(out.begin(), out.end(), [](const Finding& a, const Finding& b) {
        return a.severity == FindingSeverity::Hard && b.severity != FindingSeverity::Hard;
    });
    return out;
}

}  // namespace mg::shell
