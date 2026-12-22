// MG-665 lossless decompile of same-pitch overlapping notes. Qt-free: links mg_core only (every preset).
// ctest mgl.r6_decompile_overlap_lossless. For each overlap fixture (planted composition, the two X8 plans compiled with
// their recorded seeds): decompile, format, parse back, compile, fold the overflow lanes onto their tracks and require
// the lossless note-event projection to equal the original (0 lost, 0 added). Also checks the lane tracks (after all
// original tracks, same role/channel/program, notes only, no same-pitch overlap in any track), the single
// mgl.decompile.overlap note naming every lane, unchanged output for inputs without overlaps (golden plan texts written
// on the pre-change build with --write-golden) and that the lossless comparison is not vacuous. MG-3764: with
// DecompileOptions::overlapLanes = false each track stays whole (planted two-note track, trimmed and left-out counts).
// MG-2628: the lane plan survives the MIDI route (compile, SMF write, SMF read: names, order and folded note multisets,
// with a planted lost and added note), and a plan compiled with a PICKUP decompiles back to PICKUP (readPickup off, the
// planted fault, gives the MG-665 GAP shape; a short first bar inside a section keeps the old shape).
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/decompiler.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/semantic.h"

namespace fs = std::filesystem;
namespace mgl = mg::mgl;
using mg::Composition;

namespace {
int g_failures = 0;
#define EXPECT(cond, what)                                                                                            \
    do {                                                                                                              \
        if (!(cond)) {                                                                                                \
            ++g_failures;                                                                                             \
            std::fprintf(stderr, "FAIL %s: %s (%s:%d)\n", std::string(what).c_str(), #cond, __FILE__, __LINE__);     \
        }                                                                                                             \
    } while (0)

std::string readFile(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    std::string s = ss.str();
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());
    return s;
}

std::string describe(const std::vector<mgl::Diagnostic>& ds) {
    std::string s;
    for (const auto& d : ds) s += mgl::formatDiagnostic(d) + " [" + d.path + "]\n";
    return s;
}

std::optional<Composition> loadComposition(const fs::path& p) {
    auto j = mg::Json::parse(readFile(p));
    if (!j.ok()) return std::nullopt;
    auto c = mg::compositionFromJson(j.value());
    if (!c.ok()) return std::nullopt;
    return c.value();
}

std::optional<Composition> compilePlan(const fs::path& p, std::uint64_t seed) {
    auto parsed = mgl::parseAny(readFile(p));
    if (!parsed.ok()) {
        std::fprintf(stderr, "parse %s failed:\n%s", p.string().c_str(), describe(parsed.diagnostics).c_str());
        return std::nullopt;
    }
    mgl::CompileOptions o;
    o.seed = seed;
    auto c = mgl::compile(*parsed.document, o);
    if (!c.ok()) {
        std::fprintf(stderr, "compile %s failed:\n%s", p.string().c_str(), describe(c.diagnostics).c_str());
        return std::nullopt;
    }
    return *c.composition;
}

const mgl::Diagnostic* findCode(const std::vector<mgl::Diagnostic>& ds, const std::string& code) {
    for (const auto& d : ds)
        if (d.code == code) return &d;
    return nullptr;
}

std::size_t noteCount(const Composition& c) {
    std::size_t n = 0;
    for (const auto& t : c.tracks) n += t.notes.size();
    return n;
}

// Same-pitch overlaps inside one track (pairs of notes of one pitch whose spans intersect).
std::size_t sameTrackOverlaps(const mg::Track& t) {
    std::map<int, std::vector<const mg::Note*>> byPitch;
    for (const auto& n : t.notes) byPitch[n.pitch].push_back(&n);
    std::size_t k = 0;
    for (auto& [p, v] : byPitch) {
        std::sort(v.begin(), v.end(), [](const mg::Note* a, const mg::Note* b) { return a->start < b->start; });
        mg::Tick busy = -1;
        for (const auto* n : v) {
            if (n->start < busy) ++k;
            busy = std::max(busy, n->end());
        }
    }
    return k;
}

struct Outcome {
    mgl::DecompileResult result;
    Composition compiled;  // compile of the decompiled plan, filler sections removed
    Composition folded;    // compiled with overflow lanes folded onto their tracks
    std::string planText;
    std::size_t moved = 0;  // notes in overflow lanes
};

// Decompile -> canonical text -> parse back -> compile -> fold; checks every MG-665 invariant on the way.
std::optional<Outcome> roundtrip(const Composition& c, const std::string& what, std::uint64_t seed) {
    Outcome o;
    o.result = mgl::decompile(c);
    const auto& r = o.result;
    if (!r.ok()) { EXPECT(false, what + ": decompile failed\n" + describe(r.diagnostics)); return std::nullopt; }
    const auto sem = mgl::validateSemantics(*r.document);
    EXPECT(sem.ok(), what + ": decompiled plan invalid\n" + describe(sem.diagnostics));
    auto text = mgl::formatText(*r.document);
    if (!text.ok()) { EXPECT(false, what + ": format failed"); return std::nullopt; }
    o.planText = *text.text;
    auto back = mgl::parseText(o.planText);
    EXPECT(back.ok() && mgl::sameAst(*back.document, *r.document), what + ": canonical text does not parse back");
    if (!back.ok()) return std::nullopt;
    mgl::CompileOptions opts;
    opts.seed = seed;
    auto compiled = mgl::compile(*back.document, opts);
    if (!compiled.ok()) { EXPECT(false, what + ": compile of decompiled plan failed\n" + describe(compiled.diagnostics)); return std::nullopt; }
    o.compiled = *compiled.composition;
    std::erase_if(o.compiled.sections, [&](const mg::Section& s) {
        return std::find(r.fillerSections.begin(), r.fillerSections.end(), s.label) != r.fillerSections.end();
    });

    // AS7: original tracks first, at their positions and names; lanes after them, by original track.
    EXPECT(o.compiled.tracks.size() == c.tracks.size() + r.overflowLanes.size(), what + ": track count = originals + lanes");
    for (std::size_t i = 0; i < c.tracks.size() && i < o.compiled.tracks.size() && i < r.trackNames.size(); ++i)
        EXPECT(o.compiled.tracks[i].name == r.trackNames[i], what + ": original track " + std::to_string(i) + " keeps its position and name");
    for (std::size_t k = 0; k < r.overflowLanes.size(); ++k) {
        const auto& lane = r.overflowLanes[k];
        if (k > 0) EXPECT(r.overflowLanes[k - 1].track <= lane.track, what + ": lanes ordered by original track");
        EXPECT(lane.track < c.tracks.size(), what + ": lane maps to an original track");
        const std::size_t at = c.tracks.size() + k;
        if (at >= o.compiled.tracks.size() || lane.track >= c.tracks.size()) continue;
        const auto& lt = o.compiled.tracks[at];
        const auto& src = c.tracks[lane.track];
        EXPECT(lt.name == lane.name, what + ": lane " + lane.name + " at position " + std::to_string(at));
        // AS4: same instrument and role, notes only.
        EXPECT(lt.role == src.role && lt.channel == src.channel && lt.program == src.program, what + ": lane " + lane.name + " role/channel/program");
        EXPECT(lt.controls.empty(), what + ": lane " + lane.name + " holds notes only");
        EXPECT(!lt.notes.empty(), what + ": lane " + lane.name + " is not empty");
        EXPECT(lane.name.find("_overlap") != std::string::npos, what + ": lane name " + lane.name);
        o.moved += lt.notes.size();
    }
    for (const auto& t : o.compiled.tracks) EXPECT(sameTrackOverlaps(t) == 0, what + ": no same-pitch overlap inside track " + t.name);

    // AS3: one overlap note naming every lane; never "dropped".
    std::size_t overlapDiags = 0;
    for (const auto& d : r.diagnostics) overlapDiags += d.code == "mgl.decompile.overlap";
    EXPECT(overlapDiags == (o.moved > 0 ? 1u : 0u), what + ": one mgl.decompile.overlap iff notes moved\n" + describe(r.diagnostics));
    if (const auto* d = findCode(r.diagnostics, "mgl.decompile.overlap")) {
        EXPECT(d->severity == mgl::Severity::Note, what + ": overlap is a note");
        EXPECT(d->message.rfind(std::to_string(o.moved) + " ", 0) == 0, what + ": overlap count " + d->message);
        EXPECT(d->message.find("dropped") == std::string::npos, what + ": overlap message does not say dropped: " + d->message);
        for (const auto& lane : r.overflowLanes) EXPECT(d->message.find(lane.name) != std::string::npos, what + ": message names " + lane.name);
    }

    // AS1/AS2: lossless note events after folding.
    o.folded = mgl::foldOverflowLanes(o.compiled, r);
    EXPECT(o.folded.tracks.size() == c.tracks.size(), what + ": folding gives one track per original track");
    const mgl::RoundtripOptions lossless{true};
    const auto want = mgl::roundtripProjection(c, lossless), got = mgl::roundtripProjection(o.folded, lossless);
    EXPECT(want == got, what + ": lossless roundtrip differs\nwant:\n" + want.describe() + "\ngot:\n" + got.describe());
    EXPECT(noteCount(o.folded) == noteCount(c), what + ": note count " + std::to_string(noteCount(o.folded)) + " vs " + std::to_string(noteCount(c)));
    return o;
}

// MG-2628: per-track sorted (start, duration, pitch, velocity) of the notes.
using NoteKey = std::tuple<mg::Tick, mg::Tick, int, int>;
std::vector<std::vector<NoteKey>> noteKeys(const Composition& c) {
    std::vector<std::vector<NoteKey>> v;
    for (const auto& t : c.tracks) {
        std::vector<NoteKey> k;
        for (const auto& n : t.notes) k.emplace_back(n.start, n.duration, n.pitch, n.velocity);
        std::sort(k.begin(), k.end());
        v.push_back(std::move(k));
    }
    return v;
}

std::optional<Composition> throughMidi(const Composition& c) {
    const auto bytes = mg::midi::writeSmf(mg::midi::compositionToSmf(c));
    auto smf = mg::midi::readSmf(bytes);
    if (!smf.ok()) return std::nullopt;
    mg::midi::ImportReport rep;
    auto back = mg::midi::smfToComposition(smf.value(), rep);
    if (!back.ok()) return std::nullopt;
    return back.value();
}

const std::vector<std::pair<std::string, std::uint64_t>> kX8 = {{"local-llm-tools_P012_2026.mgl", 2026}, {"local-llm-tools_P025_7.mgl", 7}};

// Inputs without same-pitch overlaps (AS5): name -> composition.
std::vector<std::pair<std::string, Composition>> noOverlapInputs(const fs::path& mglRoot, const Composition& planted) {
    std::vector<std::pair<std::string, Composition>> v;
    Composition pad = planted;
    std::erase_if(pad.tracks, [](const mg::Track& t) { return t.name != "PAD"; });
    v.emplace_back("no_overlap_pad", pad);
    if (auto ref = compilePlan(mglRoot / "compile" / "reference.mgl", 4)) v.emplace_back("no_overlap_reference", *ref);
    return v;
}
}  // namespace

MG_TEST_MAIN_ARGS(mgl_r6_decompile_overlap_check, int argc, char** argv) {
    if (argc < 2) { std::fprintf(stderr, "usage: mgl_r6_decompile_overlap_check <tests/fixtures> [--write-golden]\n"); return 2; }
    const fs::path mglRoot = fs::path(argv[1]) / "mgl";
    // Outside tests/fixtures/mgl on purpose: that tree seeds the MG-166 fuzz campaign (test_mgl_robustness), whose
    // reproducible seed set must not change with this feature.
    const fs::path dir = fs::path(argv[1]) / "r6_decompile_overlap";
    const bool writeGolden = argc > 2 && std::string(argv[2]) == "--write-golden";

    auto planted = loadComposition(dir / "planted.json");
    if (!planted) { std::fprintf(stderr, "cannot load planted.json\n"); return 1; }

    if (writeGolden) {  // run once on the pre-change build: plan texts of inputs without overlaps
        for (auto& [name, c] : noOverlapInputs(mglRoot, *planted)) {
            auto r = mgl::decompile(c);
            if (!r.ok() || findCode(r.diagnostics, "mgl.decompile.overlap")) { std::fprintf(stderr, "%s: not a no-overlap input\n", name.c_str()); return 1; }
            auto text = mgl::formatText(*r.document);
            std::ofstream(dir / (name + ".expected.mgl"), std::ios::binary) << *text.text;
            std::printf("wrote %s.expected.mgl\n", name.c_str());
        }
        return 0;
    }

    // AS1 + AS3/AS4/AS7: planted fixture (partial, equal start, contained, triple, duplicate; existing LEAD_overlap name).
    if (auto o = roundtrip(*planted, "planted", 1)) {
        const std::vector<mgl::OverflowLane> lanes = {{"LEAD_overlap_2", 0}, {"LEAD_overlap_3", 0}, {"BASS_overlap", 2}};
        EXPECT(o->result.overflowLanes == lanes, "planted: lane names and owners");
        EXPECT(o->result.trackNames == (std::vector<std::string>{"LEAD", "LEAD_overlap", "BASS", "PAD"}), "planted: original names kept");
        EXPECT(o->moved == 7, "planted: 7 notes moved, got " + std::to_string(o->moved));
        if (const auto* d = findCode(o->result.diagnostics, "mgl.decompile.overlap")) EXPECT(d->path == "/tracks/0/notes/1", "planted: first moved note path " + d->path);
        if (o->compiled.tracks.size() == 7) {
            EXPECT(o->compiled.tracks[4].notes.size() == 5, "planted: first LEAD lane holds 5 notes");
            EXPECT(o->compiled.tracks[5].notes.size() == 1 && o->compiled.tracks[5].notes[0].pitch == 67 && o->compiled.tracks[5].notes[0].start == 6000,
                   "planted: second LEAD lane holds the third G4 of the triple overlap");
            EXPECT(o->compiled.tracks[6].notes.size() == 1, "planted: BASS lane holds 1 note");
            EXPECT(o->compiled.tracks[0].controls.size() == 2, "planted: CC and bend stay on LEAD");
        }
        // AS8: the lossless comparison is not vacuous; the default projection still drops overlaps.
        const mgl::RoundtripOptions lossless{true};
        const auto want = mgl::roundtripProjection(*planted, lossless);
        Composition lost = o->folded;
        lost.tracks[0].notes.pop_back();
        EXPECT(!(mgl::roundtripProjection(lost, lossless) == want), "planted: a lost note is detected");
        Composition added = o->folded;
        added.tracks[2].notes.push_back(added.tracks[2].notes.front());
        EXPECT(!(mgl::roundtripProjection(added, lossless) == want), "planted: an added note is detected");
        EXPECT(mgl::roundtripProjection(*planted).tracks[0].notes.size() == 6, "planted: default projection keeps the earlier of overlapping notes");
        EXPECT(want.tracks[0].notes.size() == 12, "planted: lossless projection keeps all 12 LEAD notes");
        std::printf("planted: moved %zu notes to %zu lanes, 0 lost, 0 added\n", o->moved, o->result.overflowLanes.size());
    }

    // AS2: the two X8 plans with overlaps, compiled with their recorded seeds.
    std::size_t x8Moved = 0;
    for (const auto& [file, seed] : kX8) {
        auto c = compilePlan(dir / "x8" / file, seed);
        if (!c) { EXPECT(false, file + ": compiles"); continue; }
        std::size_t before = 0;
        for (const auto& t : c->tracks) before += sameTrackOverlaps(t);
        EXPECT(before > 0, file + ": the compiled plan has same-pitch overlaps");
        if (auto o = roundtrip(*c, file, seed)) {
            EXPECT(o->moved > 0, file + ": notes moved to lanes");
            x8Moved += o->moved;
            std::printf("%s seed %llu: %zu notes, moved %zu notes to %zu lanes, 0 lost, 0 added\n", file.c_str(),
                        static_cast<unsigned long long>(seed), noteCount(*c), o->moved, o->result.overflowLanes.size());
        }
    }
    // The pre-change build lost exactly these 8 notes (X8; red-phase log of MG-665: 3 in P012, 5 in P025).
    EXPECT(x8Moved == 8, "x8: 8 notes moved in total, got " + std::to_string(x8Moved));
    std::printf("x8: %zu notes moved in total\n", x8Moved);

    // AS5: inputs without overlaps are unchanged (golden texts from the pre-change build).
    for (auto& [name, c] : noOverlapInputs(mglRoot, *planted)) {
        if (auto o = roundtrip(c, name, 4)) {
            EXPECT(o->result.overflowLanes.empty(), name + ": no lane");
            EXPECT(!findCode(o->result.diagnostics, "mgl.decompile.overlap"), name + ": no overlap diagnostic");
            const std::string golden = readFile(dir / (name + ".expected.mgl"));
            EXPECT(!golden.empty() && o->planText == golden, name + ": plan text equals the pre-change golden");
        }
    }

    // MG-3764: without overflow lanes each track stays whole. Planted AC-1 track: C4 0..960 and C4 480..1440 (the
    // earlier is shortened to 480 ticks), plus two E4 starting together at 1920 (the earlier by id is left out).
    {
        Composition two = *planted;
        std::erase_if(two.tracks, [](const mg::Track& t) { return t.name != "LEAD"; });
        two.tracks[0].controls.clear();
        two.tracks[0].notes = {mg::Note{1, 0, 960, 60, 90}, mg::Note{2, 480, 960, 60, 80}, mg::Note{3, 1920, 480, 64, 70},
                               mg::Note{4, 1920, 240, 64, 60}};
        mgl::DecompileOptions keepWhole;
        keepWhole.overlapLanes = false;
        const auto r = mgl::decompile(two, keepWhole);
        EXPECT(r.ok() && r.overflowLanes.empty(), "mg3764: no overflow lane\n" + describe(r.diagnostics));
        EXPECT(!findCode(r.diagnostics, "mgl.decompile.overlap"), "mg3764: no lane note");
        const auto* trimmed = findCode(r.diagnostics, "mgl.decompile.overlap_trimmed");
        const auto* merged = findCode(r.diagnostics, "mgl.decompile.overlap_merged");
        EXPECT(trimmed && trimmed->severity == mgl::Severity::Warning && trimmed->message.rfind("1 ", 0) == 0 &&
                   trimmed->path == "/tracks/0/notes/0" && trimmed->hint.find("--overlap-lanes") != std::string::npos,
               "mg3764: one trimmed note reported\n" + describe(r.diagnostics));
        EXPECT(merged && merged->message.rfind("1 ", 0) == 0 && merged->path == "/tracks/0/notes/2",
               "mg3764: one left-out note reported\n" + describe(r.diagnostics));
        if (r.ok()) {
            auto compiled = mgl::compile(*r.document, mgl::CompileOptions{});
            EXPECT(compiled.ok() && compiled.composition->tracks.size() == 1, "mg3764: the plan compiles to one track");
            if (compiled.ok() && compiled.composition->tracks.size() == 1) {
                auto notes = compiled.composition->tracks[0].notes;
                std::sort(notes.begin(), notes.end(), [](const mg::Note& x, const mg::Note& y) { return x.start < y.start; });
                EXPECT(notes.size() == 3, "mg3764: three notes kept, got " + std::to_string(notes.size()));
                if (notes.size() == 3) {
                    EXPECT(notes[0].start == 0 && notes[0].duration == 480 && notes[0].velocity == 90, "mg3764: first C4 ends at 480");
                    EXPECT(notes[1].start == 480 && notes[1].duration == 960 && notes[1].velocity == 80, "mg3764: second C4 keeps its length");
                    EXPECT(notes[2].start == 1920 && notes[2].duration == 240 && notes[2].velocity == 60, "mg3764: the later E4 is kept");
                }
                EXPECT(sameTrackOverlaps(compiled.composition->tracks[0]) == 0, "mg3764: no overlap left");
            }
        }
        // The default (every internal caller) still splits the same song into an overflow lane.
        const auto split = mgl::decompile(two);
        EXPECT(split.ok() && split.overflowLanes.size() == 1 && !findCode(split.diagnostics, "mgl.decompile.overlap_trimmed"),
               "mg3764: the library default keeps the MG-665 lane\n" + describe(split.diagnostics));
        // The planted MG-665 fixture keeps its four tracks and no overlap inside any of them.
        const auto whole = mgl::decompile(*planted, keepWhole);
        EXPECT(whole.ok() && whole.overflowLanes.empty(), "mg3764: planted fixture without lanes");
        if (whole.ok()) {
            auto compiled = mgl::compile(*whole.document, mgl::CompileOptions{});
            EXPECT(compiled.ok() && compiled.composition->tracks.size() == planted->tracks.size(), "mg3764: planted keeps its track count");
            if (compiled.ok())
                for (const auto& t : compiled.composition->tracks) EXPECT(sameTrackOverlaps(t) == 0, "mg3764: no overlap in " + t.name);
        }
        // Inputs without overlaps give the same plan either way.
        for (auto& [name, c] : noOverlapInputs(mglRoot, *planted)) {
            const auto x = mgl::decompile(c), y = mgl::decompile(c, keepWhole);
            EXPECT(x.ok() && y.ok() && mgl::formatText(*x.document).text == mgl::formatText(*y.document).text, "mg3764: " + name + " unchanged");
        }
        std::printf("mg3764: one track per lane, 1 shortened, 1 left out\n");
    }

    // MG-2628 AC-1: the lane plan of the planted fixture through a MIDI file keeps every original track (name, position)
    // and, with its lanes folded on, exactly the original notes.
    if (auto o = roundtrip(*planted, "midi-route", 1)) {
        auto imported = throughMidi(o->compiled);
        EXPECT(imported.has_value(), "midi-route: SMF write and read");
        if (imported) {
            EXPECT(imported->tracks.size() == o->compiled.tracks.size(), "midi-route: track count " + std::to_string(imported->tracks.size()));
            for (std::size_t i = 0; i < imported->tracks.size() && i < o->compiled.tracks.size(); ++i)
                EXPECT(imported->tracks[i].name == o->compiled.tracks[i].name, "midi-route: track " + std::to_string(i) + " is " + imported->tracks[i].name);
            for (std::size_t i = 0; i < planted->tracks.size() && i < imported->tracks.size(); ++i)
                EXPECT(imported->tracks[i].name == planted->tracks[i].name, "midi-route: original track " + planted->tracks[i].name + " keeps its position");
            const Composition folded = mgl::foldOverflowLanes(*imported, o->result);
            const auto want = noteKeys(*planted);
            EXPECT(noteKeys(folded) == want, "midi-route: folded note multisets equal the original");
            Composition lost = folded;
            if (!lost.tracks.empty() && !lost.tracks[0].notes.empty()) lost.tracks[0].notes.pop_back();
            EXPECT(!(noteKeys(lost) == want), "midi-route: a lost note is detected");
            Composition added = folded;
            if (added.tracks.size() > 2 && !added.tracks[2].notes.empty()) added.tracks[2].notes.push_back(added.tracks[2].notes.front());
            EXPECT(!(noteKeys(added) == want), "midi-route: an added note is detected");
            std::printf("midi-route: %zu tracks through MIDI, folded notes equal, lost and added note detected\n", imported->tracks.size());
        }
    }

    // MG-2628 AC-2: a plan compiled with PICKUP 1/4 decompiles back to PICKUP; readPickup off is the planted fault.
    if (auto c = compilePlan(dir / "pickup.mgl", 5)) {
        const auto r = mgl::decompile(*c, mgl::DecompileOptions{false, true});
        EXPECT(r.ok() && r.document->pickup.has_value(), "pickup: PICKUP read\n" + describe(r.diagnostics));
        if (r.ok()) {
            const std::string text = *mgl::formatText(*r.document).text;
            EXPECT(text.find("\nPICKUP 1/4\n") != std::string::npos && text.find("GAP_") == std::string::npos &&
                       text.find("\nMETER 1/4") == std::string::npos && r.fillerSections.empty(),
                   "pickup: PICKUP shape\n" + text);
            EXPECT(!findCode(r.diagnostics, "mgl.decompile.section_fill"), "pickup: no filler note");
            mgl::CompileOptions opts;
            opts.seed = 5;
            auto back = mgl::compile(*r.document, opts);
            EXPECT(back.ok(), "pickup: the decompiled plan compiles\n" + describe(back.diagnostics));
            if (back.ok()) {
                const auto want = mgl::roundtripProjection(*c, mgl::RoundtripOptions{true});
                const auto got = mgl::roundtripProjection(*back.composition, mgl::RoundtripOptions{true});
                EXPECT(want.tempos == got.tempos && want.meters == got.meters, "pickup: tempos and meters equal");
                EXPECT(noteKeys(*c) == noteKeys(*back.composition), "pickup: note events equal");
                EXPECT(back.composition->sections.size() == 2 && back.composition->sections[0].startBar == 1, "pickup: sections from bar 1");
            }
        }
        // The planted fault: the MG-665 reading (a short METER bar and a GAP filler) is what backlog.r8_355.ac02 rejects.
        mgl::DecompileOptions old{false, false};
        const auto o = mgl::decompile(*c, old);
        EXPECT(o.ok() && !o.document->pickup && o.fillerSections == std::vector<std::string>{"GAP_1"},
               "pickup: readPickup off gives the MG-665 shape\n" + describe(o.diagnostics));
        if (o.ok()) {
            const std::string text = *mgl::formatText(*o.document).text;
            EXPECT(text.find("\nMETER 1/4\n") != std::string::npos && text.find("PICKUP") == std::string::npos, "pickup: fault shape\n" + text);
        }
        // A short first bar inside a section is a real bar: same output with and without the pickup reading.
        Composition real = *c;
        real.sections.front().startBar = 0;
        real.sections.front().bars = 3;
        const auto x = mgl::decompile(real, mgl::DecompileOptions{false, true}), y = mgl::decompile(real, old);
        EXPECT(x.ok() && y.ok() && !x.document->pickup && mgl::formatText(*x.document).text == mgl::formatText(*y.document).text,
               "pickup: a section in bar 0 keeps the METER bar");
        // A chord in bar 0 keeps the METER bar too.
        Composition chord = *c;
        mg::ChordEvent ch;
        ch.start = 0;
        ch.duration = 480;
        ch.symbol = "C";
        ch.root = 0;
        ch.pitchClasses = {0, 4, 7};
        chord.chords.insert(chord.chords.begin(), ch);
        const auto z = mgl::decompile(chord, mgl::DecompileOptions{false, true});
        EXPECT(z.ok() && !z.document->pickup, "pickup: a chord in bar 0 keeps the METER bar\n" + describe(z.diagnostics));
        std::printf("pickup: PICKUP 1/4 read back, notes, meters and tempos equal; fault, bar-0 section and bar-0 chord keep the METER bar\n");
    } else {
        EXPECT(false, "pickup: pickup.mgl compiles");
    }

    if (g_failures) { std::fprintf(stderr, "mgl_r6_decompile_overlap_check: %d failure(s)\n", g_failures); return 1; }
    std::printf("mgl_r6_decompile_overlap_check: OK\n");
    return 0;
}
