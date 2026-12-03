// MG-636 Qt-free engine robustness check: measured engine limits, the per-role fallback chain, the per-section
// fallback in the MGL compiler and the song engine (announced, deterministic, strict mode keeps the old error).
// Usage: engine_robustness_check <tests/fixtures/mgl> ; prints "engine_robustness_check: OK" on success.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/generators/engine_limits.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;

namespace {

std::size_t countCode(const std::vector<mgl::Diagnostic>& ds, const std::string& code, mgl::Severity sev) {
    return static_cast<std::size_t>(std::count_if(ds.begin(), ds.end(), [&](const mgl::Diagnostic& d) { return d.code == code && d.severity == sev; }));
}

const mgl::Diagnostic* firstCode(const std::vector<mgl::Diagnostic>& ds, const std::string& code) {
    for (const auto& d : ds)
        if (d.code == code) return &d;
    return nullptr;
}

std::string plan(const std::string& engine, int introBars) {
    return "MGL 1\nKEY D_MINOR\nTEMPO 120\nSECTION INTRO " + std::to_string(introBars) + " BARS\nSECTION VERSE 8 BARS\nHARMONY { i | VI | III | VII }\n"
           "TRACK LEAD { ENGINE " + engine + "; ROLE lead }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";
}

bool sameNotes(const Composition& a, const Composition& b) {
    if (a.tracks.size() != b.tracks.size()) return false;
    for (std::size_t i = 0; i < a.tracks.size(); ++i)
        if (a.tracks[i].notes != b.tracks[i].notes) return false;
    return true;
}

}  // namespace

MG_TEST_MAIN_ARGS(engine_robustness_check, int argc, char** argv) {
    const auto& reg = gen::GeneratorRegistry::builtin();

    // 1. measured limits: af_rondo needs more than one bar; it fails one bar below its limit and works at it (FR-008).
    auto rondo = reg.info("af_rondo");
    CHECK(rondo.ok());
    const gen::EngineLimits lim = gen::measureEngineLimits(reg, rondo.value());
    CHECK(lim.id == "af_rondo");
    CHECK(lim.minBars > 1 && lim.minBars <= gen::kLimitProbeMaxBars);
    CHECK(!lim.barsReason.empty());
    CHECK(lim.minSpan >= 0 && lim.minSpan <= lim.fixtureSpan);
    {
        auto in = gen::catalogFixtureInput(rondo.value());
        in.bars = lim.minBars - 1;
        CHECK(!reg.run("af_rondo", in, RandomStream(gen::kCatalogFixtureSeed)).ok());
        in.bars = lim.minBars;
        CHECK(reg.run("af_rondo", in, RandomStream(gen::kCatalogFixtureSeed)).ok());
    }
    // A register-limited accompaniment engine reports a span limit above zero.
    bool someSpanLimit = false;
    for (const char* id : {"at_ostinato_development", "gv_ghost_variation"})
        if (auto i = reg.info(id); i.ok()) someSpanLimit = someSpanLimit || gen::measureEngineLimits(reg, i.value()).minSpan > 12;
    CHECK(someSpanLimit);

    // 2. every chain engine is registered and works at one bar (FR-011).
    for (TrackRole role : {TrackRole::Drums, TrackRole::Bass, TrackRole::Piano, TrackRole::Lead, TrackRole::Pad, TrackRole::Strings, TrackRole::Arpeggio,
                           TrackRole::Guitar, TrackRole::Winds, TrackRole::Brass, TrackRole::Chords, TrackRole::Percussion, TrackRole::Other}) {
        const auto& chain = gen::fallbackChain(role);
        CHECK(!chain.empty());
        for (const auto& id : chain) {
            auto i = reg.info(id);
            CHECK(i.ok());
            CHECK(gen::measureEngineLimits(reg, i.value()).minBars == 1);
        }
        // the last resort also works in a register of at most 2 semitones
        CHECK(gen::measureEngineLimits(reg, reg.info(chain.back()).value()).minSpan <= 2);
    }

    // 3. runWithFallback equals reg.run when the engine succeeds (FR-005) and falls back deterministically (FR-001, FR-007).
    {
        auto info = reg.info("contour_arch").value();
        auto in = gen::catalogFixtureInput(info);
        RandomStream s(7);
        auto direct = reg.run("contour_arch", in, s);
        auto wrapped = gen::runWithFallback(reg, "contour_arch", in, s);
        CHECK(direct.ok() && !wrapped.fallback && wrapped.notes == direct.value());

        auto short2 = gen::catalogFixtureInput(rondo.value());
        short2.bars = 1;
        auto a = gen::runWithFallback(reg, "af_rondo", short2, s);
        auto b = gen::runWithFallback(reg, "af_rondo", short2, s);
        CHECK(a.fallback && !a.fallback->used.empty() && a.fallback->used != "af_rondo");
        CHECK(a.fallback->requested == "af_rondo" && !a.fallback->code.empty());
        CHECK(!a.notes.empty() && a.notes == b.notes && a.fallback->used == b.fallback->used);
        const std::string text = gen::describeFallback(*a.fallback, "LEAD", "INTRO");
        CHECK(text.find("af_rondo") != std::string::npos && text.find("LEAD") != std::string::npos && text.find("INTRO") != std::string::npos &&
              text.find(a.fallback->used) != std::string::npos && text.find(a.fallback->code) != std::string::npos);
    }

    // 3b. T021: the requested engine is never retried as its own fallback (contour_arch heads the lead chain and needs a
    // register of at least 2 semitones, so at 1 semitone the next chain engine writes the section).
    {
        auto info = reg.info("contour_arch").value();
        auto narrow = gen::catalogFixtureInput(info);
        narrow.low = 70;
        narrow.high = 71;
        CHECK(!reg.run("contour_arch", narrow, RandomStream(5)).ok());
        auto r = gen::runWithFallback(reg, "contour_arch", narrow, RandomStream(5));
        CHECK(gen::fallbackChain(TrackRole::Lead).front() == "contour_arch");
        CHECK(r.fallback && r.fallback->used == "chord_tone_weighted" && r.fallback->attempts.empty());
    }

    // 4. a registry without the chain engines leaves the section silent, announced (FR-003).
    {
        gen::GeneratorRegistry custom;
        gen::StrategyInfo bad{"test_fail", "Test fail", 1, "melody", {TrackRole::Lead}, "fails", "original", {}};
        CHECK(custom.add(bad, [](const gen::StrategyInput&, RandomStream&) -> Result<std::vector<Note>> { return Error{"test.fail", "deliberate"}; }).ok());
        auto r = gen::runWithFallback(custom, "test_fail", gen::catalogFixtureInput(bad), RandomStream(1));
        CHECK(r.fallback && r.fallback->used.empty() && r.notes.empty() && r.fallback->code == "test.fail");
        CHECK(gen::describeFallback(*r.fallback, "A", "S").find("silent") != std::string::npos);
    }

    // 5. MGL: every af_* engine on a 2-bar intro compiles; one announcement per failing cell (SC-001, SC-004, FR-002).
    std::size_t afEngines = 0, afFallbacks = 0;
    for (const auto& s : reg.list()) {
        if (s.id.rfind("af_", 0) != 0) continue;
        ++afEngines;
        auto parsed = mgl::parseText(plan(s.id, 2));
        CHECK(parsed.ok());
        auto r = mgl::compile(*parsed.document);
        if (!r.ok()) std::fprintf(stderr, "%s did not compile\n", s.id.c_str());
        CHECK(r.ok());
        const auto l = gen::measureEngineLimits(reg, s);
        const std::size_t warnings = countCode(r.diagnostics, "mgl.compile.engine_fallback", mgl::Severity::Warning);
        auto in = gen::catalogFixtureInput(s);
        in.bars = 2;
        const bool failsAt2 = !reg.run(s.id, in, RandomStream(gen::kCatalogFixtureSeed)).ok();
        if (l.minBars > 2) CHECK(failsAt2);
        CHECK(warnings <= 2);  // at most the two LEAD cells (INTRO and VERSE)
        // T022 (SC-001): an engine that needs more than 2 bars fails only in the 2-bar INTRO (the 8-bar VERSE is above its
        // limit), so there is exactly one announcement and it names INTRO.
        if (l.minBars > 2) {
            CHECK(warnings == 1);
            CHECK(firstCode(r.diagnostics, "mgl.compile.engine_fallback")->message.find("section INTRO") != std::string::npos);
        }
        if (warnings > 0) {
            ++afFallbacks;
            const auto* d = firstCode(r.diagnostics, "mgl.compile.engine_fallback");
            CHECK(d->path == "/tracks/0");
            CHECK(d->message.find("INTRO") != std::string::npos && d->message.find("LEAD") != std::string::npos && d->message.find(s.id) != std::string::npos);
            // the track keeps the requested engine; the source map names the fallback engine (FR-012)
            CHECK(r.composition->tracks[0].engine == s.id);
            bool mapped = false;
            for (const auto& e : r.sourceMap.entries)
                if (e.section == "INTRO" && e.scorePath == "/tracks/0" && e.origin != s.id && !e.origin.empty() && d->message.find(e.origin) != std::string::npos) mapped = true;
            CHECK(mapped);
            // strict mode keeps the old error (FR-006)
            mgl::CompileOptions strict;
            strict.engineFallback = false;
            auto rs = mgl::compile(*parsed.document, strict);
            CHECK(!rs.ok() && countCode(rs.diagnostics, "mgl.compile.engine_failed", mgl::Severity::Error) == 1);
            // deterministic (FR-007)
            auto again = mgl::compile(*parsed.document);
            CHECK(again.ok() && sameNotes(*again.composition, *r.composition));
        }
    }
    CHECK(afEngines >= 5 && afFallbacks >= 5);

    // 6. a plan that compiles without fallback is unchanged (FR-005): no warning, same notes as the strict compile.
    {
        auto parsed = mgl::parseText(plan("af_rondo", 8));
        CHECK(parsed.ok());
        auto r = mgl::compile(*parsed.document);
        mgl::CompileOptions strict;
        strict.engineFallback = false;
        auto rs = mgl::compile(*parsed.document, strict);
        CHECK(r.ok() && rs.ok() && sameNotes(*r.composition, *rs.composition));
        CHECK(countCode(r.diagnostics, "mgl.compile.engine_fallback", mgl::Severity::Warning) == 0);
    }

    // 7. the committed fixture compiles with exactly one announced fallback (quickstart).
    if (argc > 1) {
        std::ifstream f(std::filesystem::path(argv[1]) / "robustness" / "short_intro.mgl", std::ios::binary);
        CHECK(f.good());
        std::stringstream ss;
        ss << f.rdbuf();
        auto parsed = mgl::parseText(ss.str());
        CHECK(parsed.ok());
        auto r = mgl::compile(*parsed.document);
        CHECK(r.ok());
        CHECK(countCode(r.diagnostics, "mgl.compile.engine_fallback", mgl::Severity::Warning) == 1);
    }

    // 8. song engine: an override that fails in a short section still writes the song and reports it (FR-004).
    {
        gen::ComposeRequest q;
        q.preset = "progressive_trance";
        q.sections = {{"intro", "intro", 2, 0.8}, {"verse", "verse", 8, 0.8}};
        q.strategyOverride[TrackRole::Lead] = "af_rondo";
        q.seed = 3;
        gen::ComposeReport rep;
        auto c = gen::composeSong(q, &rep);
        if (!c) std::fprintf(stderr, "composeSong: %s\n", c.error().message.c_str());
        CHECK(c.ok());
        CHECK(!rep.fallbacks.empty());
        CHECK(rep.fallbacks.front().detail.requested == "af_rondo" && rep.fallbacks.front().section == "intro");
        bool noted = false;
        for (const auto& n : rep.notes)
            if (n.find("af_rondo") != std::string::npos && n.find("intro") != std::string::npos) noted = true;
        CHECK(noted);
        gen::ComposeReport rep2;
        auto c2 = gen::composeSong(q, &rep2);
        CHECK(c2.ok() && sameNotes(c.value(), c2.value()));
    }

    std::printf("engine_robustness_check: OK (%zu af engines, %zu with an announced fallback)\n", afEngines, afFallbacks);
    return 0;
}
