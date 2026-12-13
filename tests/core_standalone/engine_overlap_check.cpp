// MG-2161 (CAP-0529 AC-2) ctest backlog.cap_0529.ac02_no_same_pitch_overlaps_from_engines. Qt-free: links mg_core only.
// Every enabled built-in engine plays eight bars (C major, 4/4, I vi IV V) with its default settings and seeds 1 to 3.
//  1. An engine that starts a pitch again while it still sounds on the same track must be in the engine list
//     (tests/fixtures/pianoroll/engine_same_pitch_overlaps.txt), and every engine in the list must still do so.
//  2. Export and import keep every note; a changed start or length is exactly one the export report names.
//  3. The exported file as a plan, built again, has every note of the file.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/generators/strategy_browser.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/decompiler.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/theory/theory.h"

using namespace mg;

namespace {
int g_failures = 0;
void fail(const std::string& what) {
    ++g_failures;
    std::fprintf(stderr, "FAIL %s\n", what.c_str());
}

Composition testSong() {
    Composition c;
    c.title = "engine overlap check";
    c.timeMap.setTempo(0, 120);
    c.timeMap.setMeter(0, 4, 4);
    c.key = {0, "major"};
    const char* const romans[] = {"I", "vi", "IV", "V"};
    for (int bar = 0; bar < 8; ++bar) {
        const char* roman = romans[bar % 4];
        const auto chord = theory::romanToChord(roman, c.key).value();
        ChordEvent e;
        e.start = c.timeMap.barToTick(bar);
        e.duration = c.timeMap.ticksPerBar(bar);
        e.roman = roman;
        e.symbol = chord.symbol(true);
        e.root = chord.root;
        e.pitchClasses = chord.pitchClasses();
        c.chords.push_back(e);
    }
    Section s;
    s.label = "A";
    s.type = "verse";
    s.startBar = 0;
    s.bars = 8;
    c.sections.push_back(s);
    return c;
}

using NoteRow = std::tuple<int, Tick, Tick, int>;  // pitch, start, end, velocity

std::vector<NoteRow> rows(const Composition& c) {
    std::vector<NoteRow> v;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) v.emplace_back(n.pitch, n.start, n.end(), n.velocity);
    std::sort(v.begin(), v.end());
    return v;
}

// Notes that start while an earlier note of the same pitch still sounds (rows are sorted by pitch, then start).
int samePitchOverlaps(const std::vector<NoteRow>& notes) {
    int count = 0, pitch = -1;
    Tick busyUntil = 0;
    for (const auto& [p, start, end, velocity] : notes) {
        if (p != pitch) busyUntil = 0;
        pitch = p;
        if (start < busyUntil) ++count;
        busyUntil = std::max(busyUntil, end);
    }
    return count;
}

// The notes the file must hold: the engine's notes with exactly the changes the export reported.
std::vector<NoteRow> reportedRows(Composition c, const midi::SmfExportReport& report) {
    for (const auto& r : report.rewrites)
        for (auto& t : c.tracks)
            for (auto& n : t.notes) {
                if (n.id == r.earlierId) n.duration = r.earlierNewEnd - n.start;
                if (n.id == r.laterId) {
                    const Tick end = n.end();
                    n.start = r.laterNewStart;
                    n.duration = end - n.start;
                }
            }
    return rows(c);
}

void checkNotesKept(const Composition& part, const std::string& what) {
    midi::SmfExportReport report;
    const std::vector<std::uint8_t> bytes = midi::writeSmf(midi::compositionToSmf(part, midi::SmfExportVersion::V3, &report));
    const auto file = midi::readSmf(bytes);
    if (!file.ok()) return fail(what + ": the exported file cannot be read: " + file.error().message);
    midi::ImportReport importReport;
    const auto imported = midi::smfToComposition(file.value(), importReport);
    if (!imported.ok()) return fail(what + ": the exported file cannot be imported: " + imported.error().message);
    const std::vector<NoteRow> inFile = rows(imported.value());
    if (inFile.size() != rows(part).size())
        fail(what + ": " + std::to_string(rows(part).size()) + " notes before the export, " + std::to_string(inFile.size()) + " after");
    if (inFile != reportedRows(part, report)) fail(what + ": the file differs from the part in a way the export did not report");

    const mgl::DecompileResult plan = mgl::decompileMidi(bytes);
    if (!plan.ok()) return fail(what + ": the exported file gives no plan");
    mgl::CompileOptions options;
    options.seed = 1;
    const auto built = mgl::compile(*plan.document, options);
    if (!built.ok()) return fail(what + ": the plan of the exported file cannot be built");
    if (rows(mgl::foldOverflowLanes(*built.composition, plan)) != inFile) fail(what + ": the built plan does not have the notes of the file");
}

std::set<std::string> readList(const char* path) {
    std::set<std::string> ids;
    std::ifstream f(path);
    if (!f) fail(std::string("cannot read the engine list ") + path);
    for (std::string line; std::getline(f, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line.front() == '#') continue;
        const auto tab = line.find('\t');
        if (tab == std::string::npos || tab + 1 == line.size()) fail("engine list line without a reason: " + line);
        if (!ids.insert(line.substr(0, tab)).second) fail("engine listed twice: " + line.substr(0, tab));
    }
    return ids;
}
}  // namespace

MG_TEST_MAIN_ARGS(engine_overlap_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: engine_overlap_check <engine list>\n");
        return 2;
    }
    const std::set<std::string> listed = readList(argv[1]);
    const Composition song = testSong();
    const gen::Context context = gen::contextFromComposition(song);
    std::set<std::string> overlapping;
    const auto engines = gen::findStrategies(gen::GeneratorRegistry::builtin(), {});
    for (const auto& engine : engines) {
        int played = 0, overlaps = 0;
        std::size_t notes = 0;
        std::string refusal;
        for (std::uint64_t seed = 1; seed <= 3; ++seed) {
            gen::PreviewRequest request;
            request.strategy = engine.id;
            request.seed = seed;
            const auto preview = gen::previewStrategy(request, context);
            if (!preview.ok()) {
                refusal = preview.error().code + ": " + preview.error().message;
                continue;
            }
            ++played;
            const Composition part = gen::previewComposition(preview.value(), song);
            notes += preview.value().notes.size();
            overlaps += samePitchOverlaps(rows(part));
            checkNotesKept(part, engine.id + " seed " + std::to_string(seed));
        }
        if (played == 0) fail(engine.id + " refused all seeds, so nothing was checked (" + refusal + ")");
        else if (notes == 0) std::printf("%s made no notes\n", engine.id.c_str());
        if (overlaps > 0) {
            overlapping.insert(engine.id);
            if (!listed.count(engine.id))
                fail(engine.id + " starts a sounding pitch again (" + std::to_string(overlaps) + " notes with seeds 1 to 3); add the line \"" +
                     engine.id + "<tab><reason>\" to the engine list or correct the engine");
        }
    }
    for (const auto& id : listed)
        if (!overlapping.count(id)) fail("remove " + id + " from the engine list: it starts no sounding pitch again");
    std::printf("%zu engines checked, %zu start a sounding pitch again\n", engines.size(), overlapping.size());
    if (engines.empty()) fail("no engine found");
    if (g_failures > 0) {
        std::printf("engine_overlap_check: %d failures\n", g_failures);
        return 1;
    }
    std::printf("engine_overlap_check: OK\n");
    return 0;
}
