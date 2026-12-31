// MG-3918 (part c of MG-2118, CAP-0501 AC-3 and AC-4): controller curves survive the MIDI file. Qt-free; links only mg_core.
// Case `swell`: a song with a controller 11 swell, sustain presses (a release and a press at one tick), a pitch bend and a
// chord at a controller's tick is written as a V3 file and read back; every control (tick, type, number, value, in stored
// order) and every note (start, pitch, length, velocity, in stored order, unsorted) is equal; a V1 and a V2 file keep them too. Planted fault `order-swapped`: the same read-back with the
// same-tick release and press swapped must be refused.
// Case `curve`: a MIDI file with a dense controller 1 curve (one point every 10 ticks over four bars, two at one tick) is
// imported, exported and read back: the curve is equal. After the piano roll redraws bars 2-3, every point outside the span
// is equal and the span holds the redrawn points. Planted fault `resampled-curve`: every other point dropped must be refused.
// Prints "controller_roundtrip_check <case>: OK".
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/pianoroll/edit.h"
#include "midigenesis/pianoroll/expression.h"

namespace {
using namespace mg;

ControlEvent cc(Tick tick, int number, int value) { return {tick, ControlType::ControlChange, number, value}; }

// Written (as V3 unless another version is named) and read back.
Composition roundTrip(const Composition& song, midi::SmfExportVersion version = midi::SmfExportVersion::V3) {
    const auto bytes = midi::writeSmf(midi::compositionToSmf(song, version));
    const auto file = midi::readSmf(bytes);
    if (!file.ok()) return {};
    midi::ImportReport report;
    auto back = midi::smfToComposition(file.value(), report);
    return back.ok() ? back.value() : Composition{};
}

const Track* named(const Composition& song, const std::string& name) {
    for (const auto& t : song.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

std::string text(const ControlEvent& e) {
    return "tick " + std::to_string(e.tick) + " type " + std::to_string(static_cast<int>(e.type)) + " number " + std::to_string(e.a) + " value " + std::to_string(e.b);
}

// Empty when equal; otherwise the first difference.
std::string sameControls(const std::vector<ControlEvent>& want, const std::vector<ControlEvent>& got) {
    for (std::size_t i = 0; i < std::max(want.size(), got.size()); ++i) {
        if (i >= want.size()) return "extra event " + std::to_string(i) + ": " + text(got[i]);
        if (i >= got.size()) return "missing event " + std::to_string(i) + ": " + text(want[i]);
        if (!(want[i] == got[i])) return "event " + std::to_string(i) + ": expected " + text(want[i]) + ", got " + text(got[i]);
    }
    return {};
}

// Notes compared in their stored order, unsorted (MG-3918 FR-002: the read-back keeps the note order of the track, by
// start, then pitch); empty when equal, otherwise the first difference.
std::string sameNotes(const std::vector<Note>& want, const std::vector<Note>& got) {
    const auto key = [](const Note& n) { return std::make_tuple(n.start, n.pitch, n.duration, static_cast<int>(n.velocity)); };
    if (want.size() != got.size()) return std::to_string(got.size()) + " notes, not " + std::to_string(want.size());
    for (std::size_t i = 0; i < want.size(); ++i)
        if (key(want[i]) != key(got[i]))
            return "note " + std::to_string(i) + " in stored order: expected start " + std::to_string(want[i].start) + " pitch " + std::to_string(want[i].pitch) +
                   ", got start " + std::to_string(got[i].start) + " pitch " + std::to_string(got[i].pitch);
    return {};
}

// The written bytes, not what is read back: the channel events of channel 2 in file order.
struct Written { Tick tick = 0; int kind = 0; };
std::vector<Written> written(const std::vector<std::uint8_t>& file) {
    std::vector<Written> events;
    std::size_t at = 14;
    while (at + 8 <= file.size()) {
        const std::size_t length = (std::size_t(file[at + 4]) << 24) | (std::size_t(file[at + 5]) << 16) | (std::size_t(file[at + 6]) << 8) | file[at + 7];
        std::size_t p = at + 8;
        const std::size_t end = p + length;
        const auto number = [&] {
            std::uint32_t v = 0;
            while (file[p] & 0x80) v = (v << 7) | (file[p++] & 0x7Fu);
            return (v << 7) | file[p++];
        };
        Tick tick = 0;
        int status = 0;
        while (p < end) {
            tick += number();
            if (file[p] & 0x80) status = file[p++];
            if (status >= 0xF0) {
                if (status == 0xFF) ++p;
                p += number();
                status = 0;
                continue;
            }
            const int kind = status & 0xF0;
            ++p;
            const int value = kind == 0xC0 || kind == 0xD0 ? 0 : file[p++];
            if ((status & 0x0F) == 2) events.push_back({tick, kind == 0x90 && value == 0 ? 0x80 : kind});
        }
        at = end;
    }
    return events;
}

// How many controllers stand after a note-on of their own tick; -1 when no controller shares its tick with one.
int lateControllers(const std::vector<Written>& events) {
    int late = 0, shared = 0;
    for (std::size_t i = 0; i < events.size(); ++i) {
        if (events[i].kind != 0xB0) continue;
        for (std::size_t j = 0; j < events.size(); ++j) {
            if (events[j].kind != 0x90 || events[j].tick != events[i].tick) continue;
            ++shared;
            if (j < i) { ++late; break; }
        }
    }
    return shared ? late : -1;
}

int fail(const std::string& what) {
    std::fprintf(stderr, "controller_roundtrip_check: %s\n", what.c_str());
    return 1;
}

int swell() {
    Composition c;
    c.title = "Swell";
    c.timeMap.setTempo(0, 100);
    c.timeMap.setMeter(0, 4, 4);
    Track t;
    t.id = c.allocateId();
    t.role = TrackRole::Pad;
    t.name = "Pad";
    t.channel = 2;
    t.program = 89;
    for (int bar = 0; bar < 4; ++bar)
        for (const int p : {60, 64, 67}) t.notes.push_back({c.allocateId(), bar * 1920, 1920, p, 80});  // a chord on each bar
    // MG-2171 shape: a rise and a fall on controller 11, as drawn points.
    const int swellValues[] = {30, 45, 60, 80, 100, 110, 95, 70, 50, 35};
    for (int i = 0; i < 10; ++i) t.controls.push_back(cc(i * 480, 11, swellValues[i]));
    t.controls.push_back(cc(0, 64, 127));
    t.controls.push_back(cc(1920, 64, 0));
    t.controls.push_back(cc(1920, 64, 127));  // a release and a press at one tick, on a chord's start
    t.controls.push_back(cc(5760, 64, 0));
    t.controls.push_back({2400, ControlType::PitchBend, 0, -1200});
    t.controls.push_back({2880, ControlType::PitchBend, 0, 0});
    t.sortEvents();
    if (!roll::controlsCanonical(t)) return fail("the test song's controls are not canonical");
    c.tracks.push_back(t);

    const Composition back = roundTrip(c);
    const Track* got = named(back, "Pad");
    if (!got) return fail("the track did not come back");
    if (got->program != t.program) return fail("the track program came back as " + std::to_string(got->program));
    if (const auto d = sameControls(t.controls, got->controls); !d.empty()) return fail("swell controls: " + d);
    if (const auto d = sameNotes(t.notes, got->notes); !d.empty()) return fail("swell notes: " + d);

    // The version of the file changes nothing here. Each version is judged and named for itself.
    const auto fault = [&](midi::SmfExportVersion version) -> std::string {
        const Composition other = roundTrip(c, version);
        const Track* same = named(other, "Pad");
        if (!same) return "the track did not come back";
        if (const auto d = sameControls(t.controls, same->controls); !d.empty()) return "controls: " + d;
        if (const auto d = sameNotes(t.notes, same->notes); !d.empty()) return "notes: " + d;
        return {};
    };
    const std::string v1 = fault(midi::SmfExportVersion::V1);
    const std::string v2 = fault(midi::SmfExportVersion::V2);
    std::printf("V1 file: %s\nV2 file: %s\n", v1.empty() ? "equal" : v1.c_str(), v2.empty() ? "equal" : v2.c_str());
    if (!v1.empty()) return fail("V1 file: " + v1);
    if (!v2.empty()) return fail("V2 file: " + v2);

    // In the file a controller stands before the notes of its tick, so it counts for them (the chords at 0, 1920, 3840 and 5760).
    for (const auto version : {midi::SmfExportVersion::V1, midi::SmfExportVersion::V2, midi::SmfExportVersion::V3}) {
        auto events = written(midi::writeSmf(midi::compositionToSmf(c, version)));
        const std::string name = "V" + std::to_string(static_cast<int>(version)) + " bytes: ";
        if (std::count_if(events.begin(), events.end(), [](const Written& e) { return e.kind == 0x90; }) != 12) return fail(name + "not twelve notes");
        if (const int late = lateControllers(events); late != 0) return fail(name + std::to_string(late) + " controllers after a note of their tick (-1: none shares one)");
        // Planted: the last chord written before its controllers.
        std::stable_partition(events.begin(), events.end(), [](const Written& e) { return e.tick < 5760 || (e.tick == 5760 && e.kind == 0x90); });
        if (lateControllers(events) <= 0) return fail(name + "a controller after its note is not noticed");
    }

    // Planted fault order-swapped.
    std::vector<ControlEvent> swapped = got->controls;
    const auto release = std::find(swapped.begin(), swapped.end(), cc(1920, 64, 0));
    if (release == swapped.end() || release + 1 == swapped.end()) return fail("the same-tick release is missing");
    std::iter_swap(release, release + 1);
    if (sameControls(t.controls, swapped).empty()) return fail("planted fault order-swapped not caught");
    std::printf("controller_roundtrip_check swell: OK\n");
    return 0;
}

int curve() {
    // The "imported file": a song written to a MIDI file by the test, then imported.
    Composition source;
    source.title = "Curve";
    source.timeMap.setTempo(0, 120);
    source.timeMap.setMeter(0, 4, 4);
    Track t;
    t.id = source.allocateId();
    t.role = TrackRole::Lead;
    t.name = "Lead";
    t.channel = 0;
    for (int q = 0; q < 16; ++q) t.notes.push_back({source.allocateId(), q * 480, 480, 62 + q % 7, 90});
    for (Tick tick = 0; tick < 7680; tick += 10) t.controls.push_back(cc(tick, 1, static_cast<int>((tick / 10) % 128)));
    t.controls.push_back(cc(3000, 1, 5));  // a second point at tick 3000
    t.sortEvents();
    source.tracks.push_back(t);
    const Composition imported = roundTrip(source);
    const Track* in = named(imported, "Lead");
    if (!in) return fail("the imported track is missing");
    if (in->controls.size() < 100) return fail("the imported curve has only " + std::to_string(in->controls.size()) + " points");
    if (const auto d = sameControls(t.controls, in->controls); !d.empty()) return fail("import: " + d);

    // Exported without edits: every point unchanged.
    const Composition again = roundTrip(imported);
    const Track* out = named(again, "Lead");
    if (!out) return fail("the exported track is missing");
    if (const auto d = sameControls(in->controls, out->controls); !d.empty()) return fail("export without edits: " + d);
    if (const auto d = sameNotes(in->notes, out->notes); !d.empty()) return fail("export notes: " + d);

    // Planted fault resampled-curve.
    std::vector<ControlEvent> thinned;
    for (std::size_t i = 0; i < out->controls.size(); i += 2) thinned.push_back(out->controls[i]);
    if (sameControls(in->controls, thinned).empty()) return fail("planted fault resampled-curve not caught");

    // One span redrawn by the piano roll: bars 2 and 3.
    Composition edited = imported;
    roll::EditScope scope;
    scope.tracks = {in->id};
    std::vector<roll::LaneValue> points;
    for (Tick tick = 1920; tick < 5760; tick += 480) points.push_back({tick, 100});
    const auto edit = roll::drawEdit(in->id, roll::controllerLane(1), points, scope.token());
    if (const auto st = roll::applyExpressionEdit(edited, edit, scope); !st.ok()) return fail("the edit was refused: " + st.error().message);
    const Composition editedBack = roundTrip(edited);
    const Track* e = named(editedBack, "Lead");
    if (!e) return fail("the edited track is missing");
    std::vector<ControlEvent> outside, outsideBack, inside;
    for (const auto& p : in->controls)
        if (p.tick < edit.from || p.tick >= edit.to) outside.push_back(p);
    for (const auto& p : e->controls) (p.tick < edit.from || p.tick >= edit.to ? outsideBack : inside).push_back(p);
    if (const auto d = sameControls(outside, outsideBack); !d.empty()) return fail("outside the span: " + d);
    std::vector<ControlEvent> redrawn;
    for (const auto& p : points) redrawn.push_back(cc(p.tick, 1, p.value));
    if (const auto d = sameControls(redrawn, inside); !d.empty()) return fail("inside the span: " + d);
    std::printf("controller_roundtrip_check curve: OK\n");
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(controller_roundtrip_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if (which == "swell") return swell();
    if (which == "curve") return curve();
    std::fprintf(stderr, "usage: controller_roundtrip_check swell|curve\n");
    return 2;
}
