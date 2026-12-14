// MG-3436 Qt-free check core.mgl_cell_isolation: after an edit of one plan cell (one track in one section) and a new
// compile with the same seed, the MIDI file outside that cell is byte-identical; planted changes outside it are found.
// It also checks the cell coordinates TRACK:BARS that `smf diff --target` (MG-3437) shares. Equal outside bytes say
// nothing about which notes inside the cell changed.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/mgl/arrangement.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/timeline.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/smf_doc.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using Bytes = std::vector<std::uint8_t>;

constexpr std::uint64_t kSeed = 7;

// One edit of one cell: the block added to the track.
struct Edit { std::string track, section, block; };

const char* const kSong =
    "MGL 1\nPPQ 96\nKEY C_MAJOR\nTEMPO 100\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G | C | F | G | C }\n";
// A pickup bar, a metre change, TENSION, ENERGY and CADENCE.
const char* const kPickupSong =
    "MGL 1\nPPQ 96\nPICKUP 1/4\nKEY C_MAJOR\nTEMPO 100\nMETER 4/4\nMETER 3/4 AT BAR 5\n"
    "SECTION A 4 BARS { ENERGY 0.4 TO 0.7; TENSION 0.8 }\nSECTION B 4 BARS { ENERGY 0.8 }\n"
    "HARMONY { C | Am | F | G | C | F | G | C; CADENCE AUTHENTIC AT BAR 8 }\n"
    "PATCH TRACK BASS BAR 0 { NOTE C2 AT BAR 0 BEAT 4 LENGTH 1/4 }\n";  // the pickup is the last beat of bar 0

std::string planText(const std::string& head, const Edit& edit = {}) {
    auto block = [&](const char* track) { return edit.track == track ? "; IN " + edit.section + " { " + edit.block + " }" : std::string(); };
    return head + "THEME HOOK { MOTIF E5 G5 A5; RHYTHM 1/4 1/4 1/4 }\nTHEME REPLY { MOTIF C5 D5; RHYTHM 1/2 1/4 }\n" +
           "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6; VARIATION 0.5" + block("LEAD") + " }\n" +
           "TRACK BASS { ENGINE bass_root_fifth; ROLE bass; VARIATION 0.5" + block("BASS") + " }\n" +
           "TRACK TUNE { ROLE lead; THEME HOOK" + block("TUNE") + " }\n";
}

std::optional<mgl::Document> parsed(const std::string& text) {
    auto r = mgl::parseText(text);
    for (const auto& d : r.diagnostics)
        if (d.severity == mgl::Severity::Error) std::fprintf(stderr, "parse: %s %s\n", d.code.c_str(), d.message.c_str());
    return r.document;
}

std::optional<Bytes> compiled(const std::string& text) {
    const auto doc = parsed(text);
    if (!doc) return std::nullopt;
    mgl::CompileOptions o;
    o.seed = kSeed;
    const auto r = mgl::compile(*doc, o);
    if (!r.ok()) {
        for (const auto& d : r.diagnostics) std::fprintf(stderr, "compile: %s %s\n", d.code.c_str(), d.message.c_str());
        return std::nullopt;
    }
    return midi::writeSmf(midi::compositionToSmf(*r.composition));
}

std::string codeOf(const std::string& text) {
    const auto r = midi::doc::parseBarScope(text);
    return r.ok() ? midi::doc::barScopeText(r.value()) : r.error().code;
}

int checkSyntax() {
    CHECK(codeOf("LEAD:5-8") == "LEAD:5-8" && codeOf("LEAD:5") == "LEAD:5" && codeOf("LEAD:5-5") == "LEAD:5");
    CHECK(midi::doc::parseBarScope("a:b:2-3").value() == (midi::doc::BarScope{"a:b", 2, 3}));
    for (const char* bad : {"", "LEAD", ":1", "LEAD:", "LEAD:0", "LEAD:-1", "LEAD:4-3", "LEAD:1-", "LEAD:1-2-3", "LEAD:x", "LEAD:1.5",
                            "LEAD: 1", "LEAD:+1", "LEAD:1000001", "LEAD:99999999999"})
        CHECK(codeOf(bad) == "smf.scope.syntax");
    return 0;
}

// Every cell of the plan lies in the file where the plan's own timeline puts it.
int checkCoordinates(const std::string& head, int pickupBars) {
    const auto doc = parsed(planText(head));
    const auto smf = compiled(planText(head));
    CHECK(doc && smf);
    const auto file = midi::doc::read(*smf);
    const auto timeline = mgl::buildTimeline(*doc);
    CHECK(file.ok() && timeline.ok());
    const auto form = mgl::compileArrangement(*doc, *timeline.timeline);
    CHECK(form.ok() && form.arrangement->cells.size() == 6);
    for (const auto& cell : form.arrangement->cells) {
        const auto& section = form.arrangement->sections[cell.section];
        const auto scope = mgl::planCellBars(*doc, form.arrangement->tracks[cell.track].name, section.name);
        CHECK(scope.ok() && scope.value().from == section.startBar + pickupBars && scope.value().to == scope.value().from + section.bars - 1);
        const auto at = midi::doc::locateCell(file.value(), scope.value());
        CHECK(at.ok() && at.value().track == cell.track + 1);  // the file's first track is the tempo track
        CHECK(at.value().begin == section.startTick && at.value().end == section.endTick);
    }
    CHECK(mgl::planCellBars(*doc, "NOBODY", "A").error().code == "smf.scope.unknown_cell");
    CHECK(mgl::planCellBars(*doc, "LEAD", "Z").error().code == "smf.scope.unknown_cell");
    CHECK(midi::doc::locateCell(file.value(), {"NOBODY", 1, 1}).error().code == "smf.scope.unknown_track");
    auto doubled = file.value();
    doubled.tracks[2].name = doubled.tracks[1].name;
    CHECK(midi::doc::locateCell(doubled, {doubled.tracks[1].name, 1, 1}).error().code == "smf.scope.ambiguous_track");
    auto oddMetre = file.value();
    oddMetre.tracks[0].events.insert(oddMetre.tracks[0].events.begin(), {0, midi::doc::Kind::Metre, 5, 16, 0, ""});
    CHECK(midi::doc::locateCell(oddMetre, {"LEAD", 1, 1}).error().code == "smf.scope.metre");  // two metres at tick 0
    return 0;
}

int checkEdits(const std::string& head) {
    const auto before = compiled(planText(head));
    CHECK(before);
    for (const char* section : {"A", "B"})
        for (const Edit& edit : {Edit{"LEAD", section, "ENGINE contour_wave"}, Edit{"BASS", section, "ENGINE bass_octave"},
                                 Edit{"TUNE", section, "THEME REPLY"}, Edit{"LEAD", section, "MUTE"}}) {
            const auto doc = parsed(planText(head, edit));
            const auto after = compiled(planText(head, edit));
            CHECK(doc && after);
            const auto scope = mgl::planCellBars(*doc, edit.track, edit.section);
            CHECK(scope.ok());
            CHECK(*after != *before);  // the edit reached the file
            const auto outsideBefore = midi::doc::outsideBytes(*before, scope.value());
            const auto outsideAfter = midi::doc::outsideBytes(*after, scope.value());
            CHECK(outsideBefore.ok() && outsideAfter.ok());
            CHECK(outsideAfter.value() == outsideBefore.value());
            // The same edit looked at through the other section's cell is an outside change.
            const auto other = mgl::planCellBars(*doc, edit.track, edit.section == "A" ? "B" : "A");
            CHECK(other.ok());
            CHECK(midi::doc::outsideBytes(*after, other.value()).value() != midi::doc::outsideBytes(*before, other.value()).value());
        }
    return 0;
}

midi::RawEvent* firstEvent(midi::RawTrack& t, const std::function<bool(const midi::RawEvent&)>& want) {
    const auto it = std::find_if(t.events.begin(), t.events.end(), want);
    return it == t.events.end() ? nullptr : &*it;
}

// Each planted change lies outside the cell BASS in section B and must be found.
int checkPlantedChanges() {
    const auto song = compiled(planText(kSong));
    CHECK(song);
    const midi::doc::BarScope cell{"BASS", 5, 8};
    const auto clean = midi::doc::outsideBytes(*song, cell);
    CHECK(clean.ok());
    auto outsideAfter = [&](const std::function<bool(midi::SmfFile&)>& change) -> std::optional<Bytes> {
        auto file = midi::readSmf(*song);
        if (!file.ok() || !change(file.value())) return std::nullopt;
        file.value().bankSelectFirst = true;  // the export order of the song's own file
        const auto r = midi::doc::outsideBytes(midi::writeSmf(file.value()), cell);
        return r.ok() ? std::optional<Bytes>(r.value()) : std::nullopt;
    };
    const auto rewritten = outsideAfter([](midi::SmfFile&) { return true; });
    CHECK(rewritten && *rewritten == clean.value());  // writing the file again changes nothing

    const std::vector<std::function<bool(midi::SmfFile&)>> planted = {
        [](midi::SmfFile& f) {  // a note of another track inside the same bars
            auto* e = firstEvent(f.tracks[1], [](const midi::RawEvent& x) { return x.kind() == 0x90 && !x.isMeta() && x.tick >= 4 * 384; });
            if (e) e->data[1] = static_cast<std::uint8_t>(e->data[1] == 1 ? 2 : e->data[1] - 1);
            return e != nullptr;
        },
        [](midi::SmfFile& f) {  // a controller in the cell's own track and bars
            f.tracks[2].events.insert(f.tracks[2].events.begin(), midi::RawEvent{5 * 384, 0xB1, 0, {11, 100}});
            return true;
        },
        [](midi::SmfFile& f) {  // the tempo
            auto* e = firstEvent(f.tracks[0], [](const midi::RawEvent& x) { return x.isMeta() && x.metaType == 0x51; });
            if (e) e->data.back() = static_cast<std::uint8_t>(e->data.back() ^ 1);
            return e != nullptr;
        },
        [](midi::SmfFile& f) {  // another track's name
            auto* e = firstEvent(f.tracks[3], [](const midi::RawEvent& x) { return x.isMeta() && x.metaType == 0x03; });
            if (e) e->data.push_back('2');
            return e != nullptr;
        },
        [](midi::SmfFile& f) {  // a note of the cell's track in section A
            auto* e = firstEvent(f.tracks[2], [](const midi::RawEvent& x) { return x.kind() == 0x90 && !x.isMeta() && x.tick < 4 * 384; });
            if (e) e->data[1] = static_cast<std::uint8_t>(e->data[1] == 1 ? 2 : e->data[1] - 1);
            return e != nullptr;
        },
    };
    for (const auto& change : planted) {
        const auto r = outsideAfter(change);
        CHECK(r && *r != clean.value());
    }
    return 0;
}

// A note held into the cell is outside; a note that starts in the cell belongs to it with its end on the next bar line.
int checkCellEdges() {
    auto file = [](Tick heldEnd, std::uint8_t cellKey, std::uint8_t cellVelocity) {
        midi::SmfFile f;
        f.division = 480;
        f.tracks.emplace_back();
        f.tracks[0].events = {{0, 0xFF, 0x03, {'T'}},
                              {1800, 0x90, 0, {60, 80}},
                              {1920, 0x90, 0, {cellKey, cellVelocity}},
                              {heldEnd, 0x80, 0, {60, 64}},
                              {3840, 0x80, 0, {cellKey, 64}},
                              {3840, 0x90, 0, {67, 80}},
                              {4000, 0x80, 0, {67, 64}}};
        return midi::doc::outsideBytes(midi::writeSmf(f), {"T", 2, 2});
    };
    const auto base = file(2000, 64, 80);
    CHECK(base.ok());
    CHECK(file(2100, 64, 80).value() != base.value());  // the held-over note's end moved
    CHECK(file(2000, 65, 81).value() == base.value());  // only the cell's own note changed

    // A cell after the end of the song holds nothing: no refusal, and every change is an outside change.
    midi::SmfFile song;
    song.division = 480;
    song.tracks.emplace_back();
    song.tracks[0].events = {{0, 0xFF, 0x03, {'T'}}, {0, 0x90, 0, {60, 80}}, {480, 0x80, 0, {60, 64}}};
    auto changed = song;
    changed.tracks[0].events[1].data[1] = 81;
    const midi::doc::BarScope late{"T", 500, 600};
    const auto a = midi::doc::outsideBytes(midi::writeSmf(song), late), b = midi::doc::outsideBytes(midi::writeSmf(changed), late);
    CHECK(a.ok() && b.ok() && a.value() != b.value());
    return 0;
}

}  // namespace

MG_TEST_MAIN(mgl_cell_isolation_check) {
    if (checkSyntax() || checkCoordinates(kSong, 0) || checkCoordinates(kPickupSong, 1) || checkEdits(kSong) || checkEdits(kPickupSong) ||
        checkPlantedChanges() || checkCellEdges())
        return 1;
    std::puts("mgl_cell_isolation_check: OK");
    return 0;
}
