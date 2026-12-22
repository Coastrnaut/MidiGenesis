// MG-2719 (extends MG-766): a regenerated span knows its place in the form.
//   ac01  backlog.r8_446.ac01: with formAware the engine gets the cue of the section holding the span start (index,
//         count, declared tension); off, it gets none and nothing else changes; a built-in tension-reading engine
//         differs with the flag and repeats per seed.
//   ac02  backlog.r8_446.ac02: a span ending on a named section boundary is shaped by the MG-766 step (drum fill ramp,
//         pitched pickup to the arrival), the body before the last bar equals the unshaped run, a locked note is kept;
//         spans inside a section, at the last section's end and in a song without sections are not shaped.
// Toy engines are test fixtures (no copied patterns). Qt-free; no files, no network.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/generators/edit.h"
#include "midigenesis/generators/math.h"

using namespace mg;
using namespace mg::edit;
using gen::GeneratorRegistry;
using gen::StrategyInfo;
using gen::StrategyInput;

namespace {

int g_failures = 0;
#define EXPECT(cond, what) do { if (!(cond)) { std::fprintf(stderr, "FAIL %s (%s:%d)\n", what, __FILE__, __LINE__); ++g_failures; } } while (0)

// Velocity encodes the cue: 50 + 10 * (sectionIndex + 1) + round(10 * tension) (no tension: + 0).
int cueVelocity(const gen::FormCue& f) { return 50 + 10 * (f.sectionIndex + 1) + (f.tension ? static_cast<int>(std::lround(*f.tension * 10)) : 0); }

GeneratorRegistry toys() {
    GeneratorRegistry r;
    StrategyInfo s;
    s.category = "melody";
    s.provenance = "test fixture";
    s.id = s.name = "toy_cue";
    s.roles = {TrackRole::Lead};
    s.description = "Test engine: one note a beat, its velocity encodes the form cue.";
    r.add(s, [](const StrategyInput& in, RandomStream&) -> Result<std::vector<Note>> {
        std::vector<Note> v;
        for (int bar = in.startBar; bar < in.startBar + in.bars; ++bar)
            for (int q = 0; q < 4; ++q) v.push_back({0, in.ctx.timeMap.barToTick(bar) + q * 480, 480, 64, cueVelocity(in.form)});
        return v;
    });
    s.id = s.name = "toy_drum";
    s.roles = {TrackRole::Drums};
    s.description = "Test engine: snare a beat, falling velocities in the last bar.";
    r.add(s, [](const StrategyInput& in, RandomStream&) -> Result<std::vector<Note>> {
        std::vector<Note> v;
        const int last = in.startBar + in.bars - 1;
        for (int bar = in.startBar; bar <= last; ++bar)
            for (int q = 0; q < 4; ++q) v.push_back({0, in.ctx.timeMap.barToTick(bar) + q * 480, 120, 38, bar == last ? 100 - 10 * q : 80});
        return v;
    });
    return r;
}

Composition song(bool withSections) {
    Composition c;
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    lead.channel = 0;
    Track drums;
    drums.id = c.allocateId();
    drums.name = "Drums";
    drums.role = TrackRole::Drums;
    drums.channel = 9;
    for (int bar = 0; bar < 12; ++bar)
        for (int q = 0; q < 4; ++q) {
            const Tick t = c.timeMap.barToTick(bar) + q * 480;
            lead.notes.push_back({c.allocateId(), t, 480, (q % 2) ? 60 : 72, 90});
            Note d{c.allocateId(), t, 120, 36, 100};
            if (bar == 7 && q == 0) d.locked = true;  // a locked kick in the bar before the chorus
            drums.notes.push_back(d);
        }
    c.tracks = {lead, drums};
    if (withSections) {
        Section intro{"intro", "intro", 0, 4, 0.5, 0.5, false};
        Section verse{"verse", "verse", 4, 4, 0.5, 0.9, false};
        Section chorus{"", "chorus", 8, 4, 0.5, 0.5, false};  // no label: the type names it
        c.sections = {intro, verse, chorus};
    }
    ChordEvent g;
    g.start = c.timeMap.barToTick(8);
    g.duration = c.timeMap.barToTick(1);
    g.symbol = "G";
    g.root = 7;
    g.pitchClasses = {7, 11, 2};
    c.chords = {g};
    return c;
}

struct Run {
    RegenReport rep;
    Composition song;
};

Run regen(Composition c, std::size_t track, int from, int to, const std::string& engine, bool form, const GeneratorRegistry* reg, std::uint64_t seed = 7) {
    RegenSpec s;
    s.tracks = {c.tracks[track].id};
    s.startBar = from;
    s.endBar = to;
    s.seed = seed;
    s.strategy = engine;
    s.formAware = form;
    auto r = reg ? regenerateRegion(c, s, *reg) : regenerateRegion(c, s);
    if (!r) {
        std::fprintf(stderr, "regeneration failed: %s\n", r.error().message.c_str());
        ++g_failures;
        return {};
    }
    return {r.value(), c};
}

std::vector<Note> notesIn(const Composition& c, std::size_t track, Tick a, Tick b) {
    std::vector<Note> v;
    for (const auto& n : c.tracks[track].notes)
        if (n.start >= a && n.start < b) v.push_back(n);
    std::sort(v.begin(), v.end(), [](const Note& x, const Note& y) { return std::tie(x.start, x.pitch) < std::tie(y.start, y.pitch); });
    return v;
}

bool sameMusic(const std::vector<Note>& x, const std::vector<Note>& y) {
    if (x.size() != y.size()) return false;
    for (std::size_t i = 0; i < x.size(); ++i)
        if (std::tie(x[i].start, x[i].duration, x[i].pitch, x[i].velocity) != std::tie(y[i].start, y[i].duration, y[i].pitch, y[i].velocity)) return false;
    return true;
}

bool endsWith(const std::string& s, const std::string& tail) { return s.size() >= tail.size() && s.compare(s.size() - tail.size(), tail.size(), tail) == 0; }

int ac01() {
    const GeneratorRegistry reg = toys();
    const Composition base = song(true);
    const Tick a = base.timeMap.barToTick(4), b = base.timeMap.barToTick(6);
    // With the flag: the verse cue (index 1 of 3, tension 0.9) reaches the engine.
    const Run on = regen(base, 0, 4, 6, "toy_cue", true, &reg);
    EXPECT(on.rep.formSection == "verse" && on.rep.formNext.empty() && on.rep.formBoundary == "not on a section boundary", "report names the verse");
    const auto fresh = notesIn(on.song, 0, a, b);
    gen::FormCue verse;
    verse.sectionIndex = 1;
    verse.sectionCount = 3;
    verse.tension = 0.9;
    EXPECT(!fresh.empty(), "notes were written");
    for (const auto& n : fresh) EXPECT(n.velocity == cueVelocity(verse), "the engine received the verse cue");
    EXPECT(!on.rep.log.empty() && endsWith(on.rep.log[0], "; form: verse -> none (not on a section boundary)"), "the track's log line names the form");
    std::printf("CUE on: velocity %d (verse 1 of 3, tension 0.9); log \"%s\"\n", fresh.empty() ? -1 : fresh[0].velocity, on.rep.log.empty() ? "" : on.rep.log[0].c_str());
    // Without the flag: no cue (index -1), no report fields, the log line as before.
    const Run off = regen(base, 0, 4, 6, "toy_cue", false, &reg);
    for (const auto& n : notesIn(off.song, 0, a, b)) EXPECT(n.velocity == cueVelocity(gen::FormCue{}), "off: the engine got no cue");
    EXPECT(off.rep.formSection.empty() && off.rep.formNext.empty() && off.rep.formBoundary.empty(), "off: no form fields");
    EXPECT(!off.rep.log.empty() && off.rep.log[0].find("form:") == std::string::npos, "off: the log line is unchanged");
    // A built-in engine that reads the tension cue: the flag changes its output; same seed, same output.
    const Run ne1 = regen(base, 0, 4, 8, "ne_density_staging", true, nullptr);
    const Run ne2 = regen(base, 0, 4, 8, "ne_density_staging", true, nullptr);
    const Run ne0 = regen(base, 0, 4, 8, "ne_density_staging", false, nullptr);
    EXPECT(ne1.rep.eventHash == ne2.rep.eventHash, "same seed and flag, same notes");
    EXPECT(ne1.rep.eventHash != ne0.rep.eventHash, "the tension cue changes the built-in engine's notes");
    std::printf("CUE built-in ne_density_staging: on %s, off %s\n", ne1.rep.eventHash.c_str(), ne0.rep.eventHash.c_str());
    if (g_failures) return 1;
    std::printf("mg2719_regen_form_check ac01: OK\n");
    return 0;
}

int ac02() {
    const GeneratorRegistry reg = toys();
    const Composition base = song(true);
    const Tick a = base.timeMap.barToTick(6), w = base.timeMap.barToTick(7), b = base.timeMap.barToTick(8);
    // Drums, bars 7-8 (0-based 6..7) end where the chorus starts.
    const Run shaped = regen(base, 1, 6, 8, "toy_drum", true, &reg);
    const Run plain = regen(base, 1, 6, 8, "toy_drum", false, &reg);
    EXPECT(shaped.rep.formSection == "verse" && shaped.rep.formNext == "chorus" && shaped.rep.formBoundary == "shaped", "verse -> chorus, shaped");
    const auto fill = notesIn(shaped.song, 1, w, b), plainFill = notesIn(plain.song, 1, w, b);
    EXPECT(fill.size() == plainFill.size(), "the step adds or removes no note");
    bool ramp = true, raisedOnly = true;
    for (std::size_t i = 1; i < fill.size(); ++i) ramp = ramp && fill[i].velocity >= fill[i - 1].velocity;
    for (std::size_t i = 0; i < fill.size() && i < plainFill.size(); ++i) raisedOnly = raisedOnly && fill[i].velocity >= plainFill[i].velocity;
    EXPECT(ramp, "fill bar velocities never fall");
    EXPECT(raisedOnly, "no velocity is lowered");
    EXPECT(sameMusic(notesIn(shaped.song, 1, a, w), notesIn(plain.song, 1, a, w)), "the body before the fill bar equals the unshaped run");
    const Note* locked = nullptr;
    for (const auto& n : shaped.song.tracks[1].notes)
        if (n.locked) locked = &n;
    const Note& lockedBefore = *std::find_if(base.tracks[1].notes.begin(), base.tracks[1].notes.end(), [](const Note& n) { return n.locked; });
    EXPECT(locked && locked->id == lockedBefore.id && locked->velocity == lockedBefore.velocity && locked->start == lockedBefore.start, "the locked note is kept");
    std::printf("BOUNDARY drums: %s; fill velocities", shaped.rep.formBoundary.c_str());
    for (const auto& n : fill) std::printf(" %d", n.velocity);
    std::printf("\n");
    // Lead: the last note moves next to the arrival root (G at the chorus: F or A) and is held to the boundary.
    const Run lead = regen(base, 0, 6, 8, "toy_cue", true, &reg);
    const auto leadNotes = notesIn(lead.song, 0, a, b);
    EXPECT(!leadNotes.empty(), "lead notes were written");
    if (!leadNotes.empty()) {
        const Note& last = leadNotes.back();
        const int pc = last.pitch % 12;
        EXPECT(pc == 5 || pc == 9, "the pickup sits a scale step from the arrival root");
        EXPECT(last.start + last.duration == b, "the pickup is held to the boundary");
        std::printf("BOUNDARY lead: last note pitch %d ends at %lld (boundary %lld)\n", last.pitch, static_cast<long long>(last.start + last.duration), static_cast<long long>(b));
    }
    // Not shaped: inside the verse, at the song's last section end, and in a song without sections.
    struct Case { const char* what; Composition c; int from, to; const char* reason; };
    for (const Case& k : {Case{"inside", base, 5, 7, "not on a section boundary"}, Case{"last", base, 10, 12, "no following section"},
                          Case{"none", song(false), 6, 8, "no sections"}}) {
        const Run with = regen(k.c, 1, k.from, k.to, "toy_drum", true, &reg);
        const Run without = regen(k.c, 1, k.from, k.to, "toy_drum", false, &reg);
        EXPECT(with.rep.formBoundary == k.reason, "reason names why nothing was shaped");
        EXPECT(with.rep.eventHash == without.rep.eventHash, "an unshaped span equals the run without the flag");
        std::printf("UNSHAPED %s: %s\n", k.what, with.rep.formBoundary.c_str());
    }
    if (g_failures) return 1;
    std::printf("mg2719_regen_form_check ac02: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2719_regen_form_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "ac01") return ac01();
    if (mode == "ac02") return ac02();
    std::fprintf(stderr, "usage: mg2719_regen_form_check ac01|ac02\n");
    return 2;
}
