// MG-3556 core.release_velocity_round_trip: a note's release velocity is kept through import, edit, save and export on the
// person's own imports, and nothing changes anywhere else. A song of three notes is written, its note-offs are given
// release velocities 20, 110 and 64, and the bytes are read back: with the keep option the notes hold 20, 110 and none and
// the lost count is 0; without it (every other reader) they hold none and the lost count is 2. A moved and transposed note
// keeps 20; the stored song keeps 20 and 110 through save and open; the export ends the notes with 20, 110 and 64. A song
// without release velocities stores eight-value notes and ends every note with 64. Qt-free, offline.
// MG-5324: a copy ends like its original: duplicate, paste in every mode, cut and paste, paste into another song and section
// duplicate, each also in the exported file, after saving, and undone to the same stored bytes.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/arrange/section_edit.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/score.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/song_open.h"
#include "midigenesis/pianoroll/clipboard.h"
#include "midigenesis/pianoroll/edit.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using mg::Composition;
using mg::Note;

Composition song() {
    Composition c;
    c.title = "Release";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Keys";
    t.channel = 0;
    const int pitches[] = {60, 64, 67};
    for (int i = 0; i < 3; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 240;
        n.pitch = pitches[i];
        n.velocity = 90;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

// The note-off value of each pitch in the file, in file order.
std::vector<std::pair<int, int>> releases(const mg::midi::SmfFile& f) {
    std::vector<std::pair<int, int>> out;
    for (const auto& tr : f.tracks)
        for (const auto& e : tr.events)
            if (!e.isMeta() && !e.isSysEx() && e.kind() == 0x80) out.emplace_back(e.data[0], e.data[1]);
    return out;
}

int releaseOf(const Composition& c, int pitch) {
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.pitch == pitch) return n.releaseVelocity;
    return -1;
}

// MG-5324 ---------------------------------------------------------------------------------------------------------------
namespace roll = mg::roll;
constexpr mg::Tick kBar = 1920;  // the songs here are in 4/4

// The song above in a section of one bar; its notes end with 20, 110 and none.
Composition marked() {
    Composition c = song();
    c.tracks[0].notes[0].releaseVelocity = 20;
    c.tracks[0].notes[1].releaseVelocity = 110;
    c.sections.push_back({"Verse", "verse", 0, 1});
    return c;
}

std::vector<int> inOrder(std::vector<std::pair<mg::Tick, int>> found) {
    std::sort(found.begin(), found.end());
    std::vector<int> values;
    for (const auto& [tick, value] : found) values.push_back(value);
    return values;
}

// The release velocities of the notes that start in a bar (0-based), in order of time.
std::vector<int> valuesInBar(const Composition& c, int bar) {
    std::vector<std::pair<mg::Tick, int>> found;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.start / kBar == bar) found.emplace_back(n.start, n.releaseVelocity);
    return inOrder(std::move(found));
}

// The same from the note-offs of the exported song.
std::vector<int> exportedInBar(const Composition& c, int bar) {
    std::vector<std::pair<mg::Tick, int>> found;
    const mg::midi::SmfFile file = mg::midi::compositionToSmf(c);
    for (const auto& t : file.tracks)
        for (const auto& e : t.events)
            if (!e.isMeta() && !e.isSysEx() && e.kind() == 0x80 && e.tick / kBar == bar) found.emplace_back(e.tick, e.data[1]);
    return inOrder(std::move(found));
}

std::vector<roll::NoteTarget> notesInBar(const Composition& c, int bar) {
    std::vector<roll::NoteTarget> found;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.start / kBar == bar) found.push_back({n.id, t.id});
    return found;
}

roll::EditScope everyTrack(const Composition& c) {
    roll::EditScope s;
    s.mode = roll::EditMode::MultiTrack;
    for (const auto& t : c.tracks) s.tracks.push_back(t.id);
    std::sort(s.tracks.begin(), s.tracks.end());
    return s;
}

mg::Status commitEdit(Composition& c, const mg::Result<roll::NoteEdit>& edit) {
    if (!edit.ok()) return edit.error();
    return roll::applyEdit(c, edit.value(), everyTrack(c));
}

mg::Status duplicateBar(Composition& c, int bar) { return commitEdit(c, roll::duplicateEdit(c, notesInBar(c, bar), everyTrack(c))); }

mg::Status pasteAt(Composition& c, const roll::NoteClipboard& clip, int bar, roll::PasteMode mode, const roll::TrackMapping& into = {}) {
    return commitEdit(c, roll::pasteEdit(c, clip, bar, into, everyTrack(c), mode));
}

using Step = std::function<mg::Status(Composition&)>;

// Runs the steps, each as one undo step. Afterwards the notes of every named bar must have the values `kept`: in the song, after
// saving and opening, and in the exported file (64 for none). Every undo must give the stored bytes back. Returns what is wrong.
std::string problem(Composition c, const std::vector<Step>& steps, const std::vector<int>& bars, const std::vector<int>& kept = {20, 110, 0}) {
    mg::UndoHistory history;
    history.push(c, "start");
    std::vector<std::string> stored{mg::toJson(c).dump()};
    for (const Step& step : steps) {
        if (const mg::Status done = step(c); !done.ok()) return "refused: " + done.error().code;
        history.push(c, "step");
        stored.push_back(mg::toJson(c).dump());
    }
    std::vector<int> ends;
    for (const int value : kept) ends.push_back(value == 0 ? 64 : value);
    const auto opened = mg::compositionFromJson(mg::toJson(c));
    if (!opened.ok()) return "the saved song does not open: " + opened.error().code;
    for (const int bar : bars) {
        const std::string where = " in bar " + std::to_string(bar + 1);
        if (valuesInBar(c, bar) != kept) return "wrong values" + where;
        if (valuesInBar(opened.value(), bar) != kept) return "wrong values after saving" + where;
        if (exportedInBar(c, bar) != ends) return "wrong note-offs in the exported file" + where;
    }
    for (std::size_t i = steps.size(); i-- > 0;) {
        const Composition* before = history.undo();
        if (!before || mg::toJson(*before).dump() != stored[i]) return "undo " + std::to_string(i + 1) + " does not give the stored song back";
    }
    return "";
}

#define CHECK_NO_PROBLEM(call)                                                                                                   \
    do {                                                                                                                         \
        if (const std::string wrong = (call); !wrong.empty()) {                                                                  \
            std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", wrong.c_str(), __FILE__, __LINE__);                               \
            return 1;                                                                                                            \
        }                                                                                                                        \
    } while (0)

int copies() {
    const Composition source = marked();
    const Step duplicate = [](Composition& c) { return duplicateBar(c, 0); };
    CHECK_NO_PROBLEM(problem(source, {duplicate}, {0, 1}));
    const Step duplicateTheCopy = [](Composition& c) { return duplicateBar(c, 1); };
    CHECK_NO_PROBLEM(problem(source, {duplicate, duplicateTheCopy}, {0, 1, 2}));

    // Copy and paste: beside the originals, over them, and before them.
    const auto copied = roll::copyNotes(source, notesInBar(source, 0));
    CHECK(copied.ok());
    const roll::NoteClipboard clip = copied.value();
    const auto paste = [&](int bar, roll::PasteMode mode) { return Step([&clip, bar, mode](Composition& c) { return pasteAt(c, clip, bar, mode); }); };
    CHECK_NO_PROBLEM(problem(source, {paste(3, roll::PasteMode::Merge)}, {0, 3}));
    CHECK_NO_PROBLEM(problem(source, {paste(0, roll::PasteMode::Replace)}, {0}));
    CHECK_NO_PROBLEM(problem(source, {paste(0, roll::PasteMode::Insert)}, {0, 1}));

    // Cut: copy, delete, paste.
    const Step removeNotes = [](Composition& c) {
        roll::NoteEdit e;
        e.kind = roll::EditKind::Delete;
        e.targets = notesInBar(c, 0);
        e.scopeToken = everyTrack(c).token();
        return roll::applyEdit(c, e, everyTrack(c));
    };
    CHECK_NO_PROBLEM(problem(source, {removeNotes, paste(2, roll::PasteMode::Merge)}, {2}));

    // Into an empty track of another song, whose own notes have no value.
    Composition other = song();
    mg::Track strings;
    strings.id = other.allocateId();
    strings.name = "Strings";
    strings.channel = 1;
    other.tracks.push_back(strings);
    roll::TrackMapping into;
    into.mode = roll::MappingMode::ActiveTrack;
    into.activeTrack = strings.id;
    const Step pasteThere = [&](Composition& c) { return pasteAt(c, clip, 1, roll::PasteMode::Merge, into); };
    CHECK_NO_PROBLEM(problem(other, {pasteThere}, {1}));
    CHECK_NO_PROBLEM(problem(other, {pasteThere}, {0}, {0, 0, 0}));

    // A section with its notes.
    const Step duplicateSection = [](Composition& c) -> mg::Status {
        mg::arrange::SectionEditRequest r;
        r.op = mg::arrange::SectionOp::Duplicate;
        const auto shown = mg::arrange::previewSectionEdit(c, r);
        if (!shown.ok()) return shown.error();
        return mg::arrange::commitSectionEdit(c, r, shown->baseFingerprint);
    };
    CHECK_NO_PROBLEM(problem(source, {duplicateSection}, {0, 1}));

    // Notes without a value: their copies have none and are stored with eight values, as before.
    CHECK_NO_PROBLEM(problem(song(), {duplicate}, {0, 1}, {0, 0, 0}));
    Composition plain = song();
    CHECK(duplicateBar(plain, 0).ok());
    const mg::Json plainStored = mg::toJson(plain);
    CHECK(plainStored["tracks"].asArray()[0]["notes"].size() == 6);
    for (const auto& n : plainStored["tracks"].asArray()[0]["notes"].asArray()) CHECK(n.asArray().size() == 8);

    // Copied content from a caller that does not know the value: none.
    roll::NoteClipboard older = clip;
    older.notes.clear();
    for (const roll::ClipNote& n : clip.notes) older.notes.push_back({n.sourceTrack, n.offset, n.duration, n.pitch, n.velocity, n.articulation});
    const Step pasteOlder = [&](Composition& c) { return pasteAt(c, older, 1, roll::PasteMode::Merge); };
    CHECK_NO_PROBLEM(problem(source, {pasteOlder}, {1}, {0, 0, 0}));

    // A value that a stored song may not hold is refused, and the song stays as it is.
    for (const int value : {-1, 128, 1, 127}) {
        roll::NoteClipboard changed = clip;
        changed.notes[0].releaseVelocity = value;
        Composition c = source;
        const mg::Status done = pasteAt(c, changed, 1, roll::PasteMode::Merge);
        if (value == 1 || value == 127) {
            CHECK(done.ok() && valuesInBar(c, 1) == (std::vector<int>{value, 110, 0}));
        } else {
            CHECK(!done.ok() && done.error().code == "pianoroll.create_out_of_range");
            CHECK(mg::toJson(c).dump() == mg::toJson(source).dump());
        }
    }

    // A locked track takes no copy, and the song stays as it is.
    Composition locked = source;
    locked.tracks[0].locked = true;
    const std::string before = mg::toJson(locked).dump();
    const mg::Status duplicated = duplicateBar(locked, 0), pasted = pasteAt(locked, clip, 1, roll::PasteMode::Merge);
    CHECK(!duplicated.ok() && duplicated.error().code == "pianoroll.track_locked");
    CHECK(!pasted.ok() && pasted.error().code == "pianoroll.track_locked");
    CHECK(mg::toJson(locked).dump() == before);
    return 0;
}

}  // namespace

MG_TEST_MAIN(release_velocity_check) {
    using namespace mg::midi;
    // A file whose note-offs carry 20, 110 and 64.
    SmfFile file = compositionToSmf(song());
    for (auto& tr : file.tracks)
        for (auto& e : tr.events)
            if (!e.isMeta() && !e.isSysEx() && e.kind() == 0x80) e.data[1] = e.data[0] == 60 ? 20 : e.data[0] == 64 ? 110 : 64;
    const std::vector<std::uint8_t> bytes = writeSmf(file);

    // Other readers: as before (US2).
    auto plain = openSong(bytes, "release.mid");
    CHECK(plain.ok());
    CHECK(plain->report.releaseVelocities == 2);
    CHECK(releaseOf(plain->song, 60) == 0 && releaseOf(plain->song, 64) == 0 && releaseOf(plain->song, 67) == 0);

    // The person's import keeps them (US1).
    OpenOptions keep;
    keep.keepReleaseVelocity = true;
    auto opened = openSong(bytes, "release.mid", keep);
    CHECK(opened.ok());
    CHECK(opened->report.releaseVelocities == 0);
    Composition c = opened->song;
    CHECK(releaseOf(c, 60) == 20 && releaseOf(c, 64) == 110 && releaseOf(c, 67) == 0);

    // An edit that keeps the note keeps the value: move and transpose 60 -> 62.
    for (auto& t : c.tracks)
        for (auto& n : t.notes)
            if (n.pitch == 60) {
                n.start += 120;
                n.pitch = 62;
            }
    CHECK(releaseOf(c, 62) == 20);

    // So do the edits of the program: longer, softer, moved and transposed.
    {
        Composition edited = c;
        const auto noteAt = [&](int pitch) {
            for (const auto& n : edited.tracks[0].notes)
                if (n.pitch == pitch) return n;
            return Note{};
        };
        const mg::StableId track = edited.tracks[0].id, id = noteAt(64).id;
        CHECK(mg::edit::resizeNote(edited, track, id, 400).ok() && noteAt(64).duration == 400 && releaseOf(edited, 64) == 110);
        CHECK(mg::edit::setVelocity(edited, track, id, 50).ok() && noteAt(64).velocity == 50 && releaseOf(edited, 64) == 110);
        CHECK(mg::edit::moveNote(edited, track, id, 60, 1).ok() && noteAt(65).id == id && releaseOf(edited, 65) == 110);
    }

    // Save and open.
    const mg::Json stored = mg::toJson(c);
    auto back = mg::compositionFromJson(stored);
    CHECK(back.ok());
    CHECK(releaseOf(back.value(), 62) == 20 && releaseOf(back.value(), 64) == 110 && releaseOf(back.value(), 67) == 0);
    CHECK(back.value().tracks == c.tracks);

    // Export: the note-offs carry 20, 110 and 64.
    const auto out = releases(compositionToSmf(back.value()));
    CHECK(out.size() == 3);
    for (const auto& [pitch, value] : out) CHECK(value == (pitch == 62 ? 20 : pitch == 64 ? 110 : 64));
    // And the exported file read again keeps them.
    auto again = openSong(writeSmf(compositionToSmf(back.value())), "again.mid", keep);
    CHECK(again.ok() && releaseOf(again->song, 62) == 20 && releaseOf(again->song, 64) == 110);

    // A song without release velocities: eight values per stored note, 64 on every note-off (US2).
    const Composition none = song();
    const mg::Json j = mg::toJson(none);
    for (const auto& n : j["tracks"].asArray()[0]["notes"].asArray()) CHECK(n.asArray().size() == 8);
    for (const auto& [pitch, value] : releases(compositionToSmf(none))) CHECK(value == 64);

    // A stored value outside 1..127 is refused when the song is opened (0 is never stored; 128 and -1 are out of range).
    for (const int wrong : {0, 128, -1}) {
        mg::Json bad = stored;
        auto& notes = bad["tracks"].mutArray()[0]["notes"].mutArray();
        for (auto& n : notes)
            if (n.asArray().size() == 9) n.mutArray()[8] = mg::Json(wrong);
        auto refused = mg::compositionFromJson(bad);
        CHECK(!refused.ok() && refused.error().code == "schema.note");
    }

    if (copies() != 0) return 1;

    std::printf("release_velocity_check: OK\n");
    return 0;
}
