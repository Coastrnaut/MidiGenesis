// MG-3789 (specs/3789-mg-3789-engine-limits-provenance). Case contexts: every engine's limits are measured alone and in a section
// inside a song, each with its provenance. Case filled: a section that is too short, or a register that is too narrow, for an
// engine that research saw fail inside songs still has notes, and one warning names the substitution.
// Usage: engine_limits_contexts_check contexts|filled. Prints "engine_limits_contexts_check <case>: OK".
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/generators/engine_limits.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)
#define CHECK(x) CHECK_MSG(x, "")

using namespace mg;

namespace {

bool contains(const std::string& s, const std::string& x) { return s.find(x) != std::string::npos; }
bool sameLimits(const gen::EngineLimits& a, const gen::EngineLimits& b) { return a.minBars == b.minBars && a.minSpan == b.minSpan; }

bool plays(const std::string& id, gen::StrategyInput in, int bars, int span) {
    const int mid = (in.low + in.high) / 2, full = in.high - in.low;
    in.bars = bars;
    if (span < full) {
        in.low = mid - span / 2;
        in.high = in.low + span;
    }
    return gen::GeneratorRegistry::builtin().run(id, in, RandomStream(gen::kCatalogFixtureSeed)).ok();
}

int contexts() {
    const auto& reg = gen::GeneratorRegistry::builtin();
    using enum gen::LimitSituation;
    int differing = 0, engines = 0;
    for (const gen::StrategyInfo& s : reg.list(true)) {
        ++engines;
        const auto alone = gen::measureEngineLimits(reg, s, Catalogue), song = gen::measureEngineLimits(reg, s, Song);
        CHECK_MSG(sameLimits(alone, gen::measureEngineLimits(reg, s)), s.id);  // the measurement of before
        differing += sameLimits(alone, song) ? 0 : 1;

        const auto in = gen::limitProbeInput(s, Song);
        CHECK_MSG(in.startBar == 8 && in.ctx.key.tonic == 0 && in.ctx.key.scale == "major" && in.ctx.chords.size() == 16, s.id);
        // a limit is tight: the engine plays at it and fails one step below
        if (song.minBars > 0) CHECK_MSG(plays(s.id, in, song.minBars, song.fixtureSpan), s.id);
        if (song.minBars > 1) CHECK_MSG(!plays(s.id, in, song.minBars - 1, song.fixtureSpan) && !song.barsReason.empty(), s.id);
        if (song.minSpan > 1) CHECK_MSG(!plays(s.id, in, gen::kLimitProbeMaxBars, song.minSpan - 1) && !song.spanReason.empty(), s.id);

        const std::string a = gen::limitProvenance(s, Catalogue), b = gen::limitProvenance(s, Song);
        const std::string end = "role " + roleName(in.role) + ", register " + std::to_string(in.low) + ".." + std::to_string(in.high) + ", seed 2026, engine version " +
                                std::to_string(s.version);
        CHECK_MSG(a == "D minor, 128 BPM, 4/4, chords i VI III VII, from bar 1, " + end, a);
        CHECK_MSG(b == "C major, 100 BPM, 4/4, chords I V vi IV, from bar 9, " + end, b);
    }
    // planted: a second situation that only copies the first would leave no engine that differs
    CHECK(differing > 0);
    std::printf("%d engines, %d with other limits inside a song\n", engines, differing);
    return 0;
}

// A pitch as a plan writes it: 60 is C4.
std::string pitchText(int midi) {
    static const char* const names[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    return std::string(names[midi % 12]) + std::to_string(midi / 12 - 1);
}
struct Cell {
    std::string section;
    int fromBar = 0, bars = 0;
};
// Empty when the section `cell` of track PART is filled by the engine that the diagnostics and the source map name.
std::string cellProblem(const mgl::CompileResult& r, const std::string& engine, const Cell& cell, int low, int high, bool mustReplace) {
    const Track& track = r.composition->tracks.at(0);
    const Tick from = r.composition->timeMap.barToTick(cell.fromBar), to = r.composition->timeMap.barToTick(cell.fromBar + cell.bars);
    int notes = 0;
    for (const Note& n : track.notes) {
        if (n.start < from || n.start >= to) continue;
        ++notes;
        if (n.pitch < low || n.pitch > high) return "note outside the register in " + cell.section;
    }
    if (notes == 0) return "no notes in " + cell.section;
    std::vector<std::string> warnings;
    for (const auto& d : r.diagnostics)
        if (d.code == "mgl.compile.engine_fallback" && contains(d.message, "section " + cell.section + " ")) warnings.push_back(d.message);
    std::string played;
    for (const auto& e : r.sourceMap.entries)
        if (e.section == cell.section && e.scorePath == "/tracks/0") played = e.origin;
    if (played == engine) return warnings.empty() && !mustReplace ? "" : cell.section + ": the requested engine played, but it is announced or was expected to fail";
    if (warnings.size() != 1) return cell.section + ": " + std::to_string(warnings.size()) + " warnings";
    const std::string& w = warnings.front();
    const bool named = contains(w, "track PART") && contains(w, "engine " + engine + " failed") && !played.empty() && contains(w, "written by fallback engine " + played);
    return named ? "" : cell.section + " not named: " + w;
}

int filled() {
    const auto& reg = gen::GeneratorRegistry::builtin();
    // Finding 3 of docs/lab/engine-cookbook.md: the form engines and five search or voicing engines.
    std::vector<std::string> engines = {"cpx_contrary_motion", "vl_register_aware", "vl_contrary_outer", "cnf_fugal_exposition", "expect_phrase_arch"};
    for (const gen::StrategyInfo& s : reg.list())
        if (s.id.rfind("af_", 0) == 0) engines.push_back(s.id);
    CHECK(engines.size() >= 10);

    int shortSections = 0, narrowRegisters = 0;
    std::optional<mgl::CompileResult> sample;
    std::string sampleEngine;
    for (const std::string& id : engines) {
        const auto info = reg.info(id);
        CHECK_MSG(info.ok(), id);
        const auto in = gen::limitProbeInput(info.value(), gen::LimitSituation::Song);
        const auto alone = gen::measureEngineLimits(reg, info.value()), song = gen::measureEngineLimits(reg, info.value(), gen::LimitSituation::Song);
        const auto compile = [&](int introBars, int low, int high) {
            const std::string text = "MGL 1\nKEY C_MAJOR\nTEMPO 100\nSECTION INTRO " + std::to_string(introBars) + " BARS\nSECTION VERSE 8 BARS\nHARMONY { I | V | vi | IV }\nTRACK PART { ENGINE " +
                                     id + "; ROLE " + roleName(in.role) + "; REGISTER " + pitchText(low) + ".." + pitchText(high) + " }\n";
            const auto parsed = mgl::parseText(text);
            return parsed.ok() ? mgl::compile(*parsed.document) : mgl::CompileResult{};
        };
        const int bars = std::min(alone.minBars, song.minBars) - 1;
        if (bars >= 1) {
            ++shortSections;
            const auto r = compile(bars, in.low, in.high);
            CHECK_MSG(r.ok(), id);
            const std::string intro = cellProblem(r, id, {"INTRO", 0, bars}, in.low, in.high, true), verse = cellProblem(r, id, {"VERSE", bars, 8}, in.low, in.high, false);
            CHECK_MSG(intro.empty() && verse.empty(), id + ": " + intro + verse);
            sample = r;
            sampleEngine = id;
        }
        const int span = std::min(alone.minSpan, song.minSpan) - 1;
        if (span >= 12) {
            ++narrowRegisters;
            const int low = (in.low + in.high) / 2 - span / 2;
            const auto r = compile(8, low, low + span);
            CHECK_MSG(r.ok(), id);
            const std::string intro = cellProblem(r, id, {"INTRO", 0, 8}, low, low + span, false), verse = cellProblem(r, id, {"VERSE", 8, 8}, low, low + span, false);
            CHECK_MSG(intro.empty() && verse.empty(), id + ": " + intro + verse);
        }
    }
    CHECK(shortSections >= 5 && narrowRegisters >= 1 && sample);

    // planted: announced, but the section is empty
    mgl::CompileResult hollow = *sample;
    const Tick introEnd = [&] {
        for (const auto& s : hollow.composition->sections)
            if (s.startBar > 0) return hollow.composition->timeMap.barToTick(s.startBar);
        return Tick{0};
    }();
    CHECK(introEnd > 0);
    std::erase_if(hollow.composition->tracks[0].notes, [&](const Note& n) { return n.start < introEnd; });
    CHECK(contains(cellProblem(hollow, sampleEngine, {"INTRO", 0, 1}, 0, 127, true), "no notes in INTRO"));
    std::printf("%d short sections and %d narrow registers filled\n", shortSections, narrowRegisters);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(engine_limits_contexts_check, int argc, char** argv) {
    const std::string name = argc > 1 ? argv[1] : "";
    CHECK_MSG(name == "contexts" || name == "filled", "unknown case " + name);
    if ((name == "contexts" ? contexts() : filled()) != 0) return 1;
    std::printf("engine_limits_contexts_check %s: OK\n", name.c_str());
    return 0;
}
