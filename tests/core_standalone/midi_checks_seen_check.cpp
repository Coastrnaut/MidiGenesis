// MG-4163 core.midi_checks_seen: four MIDI checks that passed planted files without a word.
//   overlap  the same key held in two tracks on one channel: score.overlap_across_tracks names both tracks (PF-1: the
//            per-track memory of today finds nothing);
//   ring     a note that rings more than one bar past the requested end: form.extra_bars at that note (PF-2: the
//            start-only rule of today finds nothing);
//   split    one file track of a format 1 file on two channels: one import.track_split_by_channel note;
//   tempo    a tempo change inside a bar: one import.tempo_inside_bar note, never a warning;
//   write D  the planted files for tests/cli/midi_checks_seen.cmake: overlap.mid, split.mid, tempo.mid, ring.mgproj,
//            brief.json (and their clean twins overlap_clean.mid, split_format0.mid, tempo_bar.mid, ring_out.mgproj).
// Qt-free (mg_core only), offline, synthetic songs. specs/4163-mg-4163-midi-checks-across-tracks-and-end.
#include "mg_test_main.h"

#include <cstdio>
#include <deque>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/analysis/findings.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/validate.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/song_open.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
namespace fs = std::filesystem;
constexpr Tick kBar = 1920;  // 480 ppq, 4/4

// ---------- songs in memory ----------
std::size_t addTrack(Composition& c, const std::string& name, int channel, TrackRole role = TrackRole::Lead) {
    Track t;
    t.id = c.allocateId();
    t.name = name;
    t.channel = channel;
    t.role = role;
    c.tracks.push_back(t);
    return c.tracks.size() - 1;
}
StableId addNote(Composition& c, std::size_t track, int pitch, Tick start, Tick duration) {
    Note n;
    n.id = c.allocateId();
    n.pitch = pitch;
    n.start = start;
    n.duration = duration;
    n.velocity = 90;
    c.tracks[track].notes.push_back(n);
    return n.id;
}
Composition overlapSong(int channelB) {
    Composition c;
    const auto a = addTrack(c, "A", 0), b = addTrack(c, "B", channelB);
    addNote(c, a, 60, 0, 1440);
    addNote(c, b, 60, 480, 480);
    return c;
}
std::vector<const Diagnostic*> withCode(const std::vector<Diagnostic>& d, const std::string& code) {
    std::vector<const Diagnostic*> out;
    for (const auto& x : d)
        if (x.code == code) out.push_back(&x);
    return out;
}
// PF-1: the rule before MG-4163, a same-key memory that starts anew for every track.
int perTrackOverlaps(const Composition& c) {
    int n = 0;
    for (const auto& t : c.tracks) {
        std::map<int, Tick> last;
        for (const auto& x : t.notes) {
            if (last.count(x.pitch) && x.start < last[x.pitch]) ++n;
            last[x.pitch] = std::max(last[x.pitch], x.end());
        }
    }
    return n;
}

int caseOverlap() {
    const Composition c = overlapSong(0);
    const auto w = withCode(validateComposition(c), "score.overlap_across_tracks");
    CHECK(w.size() == 1 && w[0]->severity == Severity::Warning && w[0]->trackId == c.tracks[1].id && w[0]->tick == 480);
    CHECK(w[0]->message.find("'A' and 'B'") != std::string::npos && w[0]->message.find("C4") != std::string::npos &&
          w[0]->message.find("channel 1") != std::string::npos);
    CHECK(perTrackOverlaps(c) == 0 && static_cast<int>(w.size()) != perTrackOverlaps(c));  // PF-1 rejected
    // Always a warning: with the overlap policy Reject the song still has no error.
    ValidationOptions reject;
    reject.overlap = OverlapPolicy::Reject;
    CHECK(!hasErrors(validateComposition(c, reject)));
    // errorsOnly builds no warning.
    ValidationOptions eo;
    eo.errorsOnly = true;
    CHECK(withCode(validateComposition(c, eo), "score.overlap_across_tracks").empty());
    // Clean twins: two channels; channel 10; B muted.
    CHECK(withCode(validateComposition(overlapSong(1)), "score.overlap_across_tracks").empty());
    Composition drums = overlapSong(0);
    for (auto& t : drums.tracks) { t.channel = kPercussionChannel; t.role = TrackRole::Drums; }
    CHECK(withCode(validateComposition(drums), "score.overlap_across_tracks").empty());
    Composition muted = overlapSong(0);
    muted.tracks[1].muted = true;
    CHECK(withCode(validateComposition(muted), "score.overlap_across_tracks").empty());
    // Inside one track: score.overlap as before, no cross-track line.
    Composition one;
    const auto t = addTrack(one, "A", 0);
    addNote(one, t, 60, 0, 1440);
    addNote(one, t, 60, 480, 480);
    const auto d = validateComposition(one);
    CHECK(withCode(d, "score.overlap").size() == 1 && withCode(d, "score.overlap_across_tracks").empty());
    std::printf("midi_checks_seen_check overlap: OK\n");
    return 0;
}

const std::vector<analysis::Finding>& findings(const Composition& c) {
    static std::deque<std::vector<analysis::Finding>> keep;
    auto b = analysis::adherenceBriefFromText(R"({"sections":[{"label":"a","bars":4}]})");
    keep.push_back(analysis::actualEventFindings(analysis::findingRequestFromBrief(b.value()), c));
    return keep.back();
}
std::vector<const analysis::Finding*> withCode(const std::vector<analysis::Finding>& fs, const std::string& code) {
    std::vector<const analysis::Finding*> out;
    for (const auto& f : fs)
        if (f.code == code) out.push_back(&f);
    return out;
}
// PF-2: the rule before MG-4163, a note that starts at or after the requested end.
int startsAfter(const Composition& c, int bars) {
    int n = 0;
    for (const auto& t : c.tracks)
        for (const auto& x : t.notes) n += x.start >= c.timeMap.barToTick(bars) ? 1 : 0;
    return n;
}
Composition ringSong(Tick lastEnd) {
    Composition c;
    const auto k = addTrack(c, "Keys", 0, TrackRole::Piano);
    addNote(c, k, 60, 0, 3 * kBar);
    addNote(c, k, 64, 3 * kBar, lastEnd - 3 * kBar);
    return c;
}

int caseRing() {
    const Composition c = ringSong(7 * kBar);  // from bar 4 to the end of bar 7
    const auto ex = withCode(findings(c), "form.extra_bars");
    CHECK(ex.size() == 1 && ex[0]->severity == analysis::FindingSeverity::Hard && ex[0]->requested == "4 bars" && ex[0]->actual == "7 bars");
    CHECK(ex[0]->location.noteIds.size() == 1 && ex[0]->location.noteIds[0] == c.tracks[0].notes[1].id);
    CHECK(ex[0]->message.find("rings to bar 7") != std::string::npos && ex[0]->message.find("one-bar ring-out") != std::string::npos);
    CHECK(startsAfter(c, 4) == 0 && static_cast<int>(ex.size()) != startsAfter(c, 4));  // PF-2 rejected
    // Ring-out inside bar 5 and up to its bar line: no finding.
    CHECK(withCode(findings(ringSong(4 * kBar + 960)), "form.extra_bars").empty());
    CHECK(withCode(findings(ringSong(5 * kBar)), "form.extra_bars").empty());
    // One tick past the ring-out: named.
    CHECK(withCode(findings(ringSong(5 * kBar + 1)), "form.extra_bars").size() == 1);
    // A note that starts after the end keeps today's finding and text.
    Composition late = ringSong(4 * kBar);
    const StableId after = addNote(late, 0, 67, 5 * kBar, 480);
    const auto lt = withCode(findings(late), "form.extra_bars");
    CHECK(lt.size() == 1 && lt[0]->location.noteIds[0] == after && lt[0]->message.find("a note starts in bar 6") != std::string::npos);
    std::printf("midi_checks_seen_check ring: OK\n");
    return 0;
}

// ---------- files ----------
midi::RawEvent channelEvent(Tick tick, std::uint8_t status, std::uint8_t a, std::uint8_t b) {
    midi::RawEvent e;
    e.tick = tick;
    e.status = status;
    e.data = {a, b};
    return e;
}
midi::RawEvent meta(Tick tick, std::uint8_t type, std::vector<std::uint8_t> data) {
    midi::RawEvent e;
    e.tick = tick;
    e.status = 0xFF;
    e.metaType = type;
    e.data = std::move(data);
    return e;
}
midi::RawEvent tempo(Tick t, std::uint32_t us) {
    return meta(t, 0x51, {static_cast<std::uint8_t>(us >> 16), static_cast<std::uint8_t>(us >> 8), static_cast<std::uint8_t>(us)});
}
midi::RawEvent name(const std::string& s) { return meta(0, 0x03, std::vector<std::uint8_t>(s.begin(), s.end())); }
void note(midi::RawTrack& t, int ch, int key, Tick on, Tick off) {
    t.events.push_back(channelEvent(on, static_cast<std::uint8_t>(0x90 | ch), static_cast<std::uint8_t>(key), 90));
    t.events.push_back(channelEvent(off, static_cast<std::uint8_t>(0x80 | ch), static_cast<std::uint8_t>(key), 0));
}
midi::RawTrack conductor(std::vector<midi::RawEvent> more = {}) {
    midi::RawTrack c;
    c.events = {tempo(0, 500000), meta(0, 0x58, {4, 2, 24, 8}), meta(0, 0x59, {0, 0})};
    for (auto& e : more) c.events.push_back(std::move(e));
    return c;
}
midi::SmfFile file(int format, std::vector<midi::RawTrack> tracks) {
    midi::SmfFile f;
    f.format = format;
    f.division = 480;
    f.tracks = std::move(tracks);
    return f;
}
// Two tracks on channel 1: A holds C4 for three beats, B strikes C4 on beat 2 (channelB = 1: B on channel 2).
std::vector<std::uint8_t> overlapFile(int channelB) {
    midi::RawTrack a, b;
    a.events.push_back(name("A"));
    note(a, 0, 60, 0, 1440);
    b.events.push_back(name("B"));
    note(b, channelB, 60, 480, 960);
    return midi::writeSmf(file(1, {conductor(), a, b}));
}
// Track 2 "Keys" plays on channels 1 and 2 (format 1), or the same events as one format 0 track.
std::vector<std::uint8_t> splitFile(int format) {
    midi::RawTrack k;
    k.events.push_back(name("Keys"));
    k.events.push_back(channelEvent(0, 0x90, 60, 90));
    k.events.push_back(channelEvent(0, 0x91, 64, 90));
    k.events.push_back(channelEvent(480, 0x80, 60, 0));
    k.events.push_back(channelEvent(480, 0x81, 64, 0));
    if (format == 0) {
        midi::RawTrack one = conductor();
        for (const auto& e : k.events)
            if (!e.isMeta()) one.events.push_back(e);
        return midi::writeSmf(file(0, {one}));
    }
    return midi::writeSmf(file(1, {conductor(), k}));
}
// A tempo change at bar 2 beat 3 (tick 2880), or on the bar line of bar 2 (tick 1920).
std::vector<std::uint8_t> tempoFile(Tick at) {
    midi::RawTrack n;
    n.events.push_back(name("Lead"));
    note(n, 0, 60, 0, 4 * 480);
    note(n, 0, 62, 4 * 480, 8 * 480);
    return midi::writeSmf(file(1, {conductor({tempo(at, 400000)}), n}));
}
Result<midi::OpenedSong> openBytes(const std::vector<std::uint8_t>& bytes) { return midi::openSong(bytes, "planted.mid", {}); }
int count(const midi::ImportReport& r, const std::string& code) {
    int n = 0;
    for (const auto& w : r.warnings) n += w.code == code ? 1 : 0;
    return n;
}

int caseSplit() {
    const auto o = openBytes(splitFile(1));
    CHECK(o.ok());
    CHECK(count(o->report, midi::kTrackSplitByChannel) == 1);
    for (const auto& w : o->report.warnings)
        if (w.code == midi::kTrackSplitByChannel)
            CHECK(w.track == 1 && w.message.find("file track 2 'Keys' plays on channels 1, 2") != std::string::npos &&
                  w.message.find("'Keys ch1', 'Keys ch2'") != std::string::npos);
    CHECK(midi::isOpenNote(midi::kTrackSplitByChannel));
    // FR-006: the parts are those of today.
    CHECK(o->song.tracks.size() == 2 && o->song.tracks[0].name == "Keys ch1" && o->song.tracks[1].name == "Keys ch2");
    // Edge case: notes on channel 1 and only a controller on channel 2 make two parts today; the line names both.
    {
        midi::RawTrack k;
        k.events.push_back(name("Pad"));
        note(k, 0, 60, 0, 480);
        k.events.push_back(channelEvent(0, 0xB1, 7, 100));
        const auto cc = openBytes(midi::writeSmf(file(1, {conductor(), k})));
        CHECK(cc.ok() && count(cc->report, midi::kTrackSplitByChannel) == (cc->song.tracks.size() > 1 ? 1 : 0));
        for (const auto& w : cc->report.warnings)
            if (w.code == midi::kTrackSplitByChannel) CHECK(w.message.find("channels 1, 2") != std::string::npos);
    }
    // Format 0: read per channel by definition, no line.
    const auto zero = openBytes(splitFile(0));
    CHECK(zero.ok() && count(zero->report, midi::kTrackSplitByChannel) == 0 && zero->song.tracks.size() == 2);
    std::printf("midi_checks_seen_check split: OK\n");
    return 0;
}

int caseTempo() {
    const auto o = openBytes(tempoFile(2880));
    CHECK(o.ok() && count(o->report, midi::kTempoInsideBar) == 1);
    for (const auto& w : o->report.warnings)
        if (w.code == midi::kTempoInsideBar)
            CHECK(w.tick == 2880 && w.message.find("tempo change to 150 BPM at bar 2 beat 3 (tick 2880)") != std::string::npos);
    CHECK(midi::isOpenNote(midi::kTempoInsideBar));
    // FR-006: the tempo stays at its tick.
    CHECK(o->song.timeMap.microsAt(2879) == 500000u && o->song.timeMap.microsAt(2880) == 400000u);
    // On a bar line, and at tick 0: no line.
    const auto bar = openBytes(tempoFile(1920));
    CHECK(bar.ok() && count(bar->report, midi::kTempoInsideBar) == 0);
    const auto zero = openBytes(tempoFile(0));
    CHECK(zero.ok() && count(zero->report, midi::kTempoInsideBar) == 0);
    std::printf("midi_checks_seen_check tempo: OK\n");
    return 0;
}

bool save(const fs::path& p, const std::vector<std::uint8_t>& b) {
    std::ofstream out(p, std::ios::binary);
    out.write(reinterpret_cast<const char*>(b.data()), static_cast<std::streamsize>(b.size()));
    return static_cast<bool>(out) && !b.empty();
}
int write(const fs::path& dir) {
    std::error_code ec;
    fs::create_directories(dir, ec);
    CHECK(save(dir / "overlap.mid", overlapFile(0)));
    CHECK(save(dir / "overlap_clean.mid", overlapFile(1)));
    CHECK(save(dir / "split.mid", splitFile(1)));
    CHECK(save(dir / "split_format0.mid", splitFile(0)));
    CHECK(save(dir / "tempo.mid", tempoFile(2880)));
    CHECK(save(dir / "tempo_bar.mid", tempoFile(1920)));
    CHECK(saveProject((dir / "ring.mgproj").string(), ringSong(7 * kBar)).ok());
    CHECK(saveProject((dir / "ring_out.mgproj").string(), ringSong(4 * kBar + 960)).ok());
    std::ofstream(dir / "brief.json", std::ios::binary) << R"({"sections":[{"label":"a","bars":4}]})";
    std::printf("midi_checks_seen_check write: OK\n");
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(midi_checks_seen_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "all";
    if (which == "write") return argc == 3 ? write(argv[2]) : 2;
    int rc = 0;
    if (which == "all" || which == "overlap") rc |= caseOverlap();
    if (which == "all" || which == "ring") rc |= caseRing();
    if (which == "all" || which == "split") rc |= caseSplit();
    if (which == "all" || which == "tempo") rc |= caseTempo();
    if (rc == 0 && which == "all") std::printf("midi_checks_seen_check: OK\n");
    return rc;
}
