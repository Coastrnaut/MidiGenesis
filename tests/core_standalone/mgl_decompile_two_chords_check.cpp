// MG-1963 (specs/1963-*): decompile keeps a bar whose chords split it unequally. Qt-free: links mg_core only.
// ctest mgl.decompile_two_chords. A planted 4/4 song with C for 3 beats and G for 1 beat in bar 1 decompiles to the
// harmony bar `C C C G`, and the plan compiles back to the same chords (roundtripProjection chord rows equal); a 3/4 bar
// with C for 2 beats and G for 1 gives `C C G`; an equal `F G` bar is written as before; a bar with a gap and a bar that
// needs more than 16 parts still drop the harmony with mgl.decompile.chord.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/decompiler.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/parser.h"

namespace mgl = mg::mgl;
using mg::Composition;
using mg::Tick;

namespace {
int g_failures = 0;
#define EXPECT(cond, what)                                                                                            \
    do {                                                                                                              \
        if (!(cond)) {                                                                                                \
            ++g_failures;                                                                                             \
            std::fprintf(stderr, "FAIL %s: %s (%s:%d)\n", std::string(what).c_str(), #cond, __FILE__, __LINE__);     \
        }                                                                                                             \
    } while (0)

std::string describe(const std::vector<mgl::Diagnostic>& ds) {
    std::string s;
    for (const auto& d : ds) s += mgl::formatDiagnostic(d) + "\n";
    return s;
}

std::optional<Composition> compileText(const std::string& text) {
    auto parsed = mgl::parseText(text);
    if (!parsed.ok()) {
        std::fprintf(stderr, "parse failed:\n%s", describe(parsed.diagnostics).c_str());
        return std::nullopt;
    }
    mgl::CompileOptions o;
    o.seed = 1;
    auto c = mgl::compile(*parsed.document, o);
    if (!c.ok()) {
        std::fprintf(stderr, "compile failed:\n%s", describe(c.diagnostics).c_str());
        return std::nullopt;
    }
    return *c.composition;
}

std::string plan(const std::string& meter, int bars, const std::string& harmony) {
    return "MGL 1\nKEY C_MAJOR\nTEMPO 100\nMETER " + meter + "\nSECTION A " + std::to_string(bars) +
           " BARS { TYPE VERSE }\nHARMONY main { " + harmony +
           " }\nTRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER C3..G4 }\n";
}

// The chord event of the compiled song whose symbol is `symbol` (the first one).
mg::ChordEvent chordOf(const Composition& c, const std::string& symbol) {
    for (const auto& ch : c.chords)
        if (ch.symbol == symbol) return ch;
    EXPECT(false, "planted song has no chord " + symbol);
    return {};
}

mg::ChordEvent piece(mg::ChordEvent ch, Tick start, Tick length) {
    ch.start = start;
    ch.duration = length;
    return ch;
}

std::string barText(const mgl::HarmonyBar& b) {
    std::string s;
    for (const auto& c : b.chords) s += (s.empty() ? "" : " ") + c;
    return s;
}

bool hasCode(const std::vector<mgl::Diagnostic>& ds, const std::string& code) {
    for (const auto& d : ds)
        if (d.code == code) return true;
    return false;
}

// Decompiles c and returns the bars of its one harmony (empty when the harmony was dropped).
std::vector<std::string> decompiledBars(const Composition& c, const std::string& what, mgl::DecompileResult& r) {
    r = mgl::decompile(c);
    std::vector<std::string> bars;
    if (!r.ok()) {
        EXPECT(false, what + ": decompile failed\n" + describe(r.diagnostics));
        return bars;
    }
    if (r.document->harmonies.empty()) return bars;
    for (const auto& b : r.document->harmonies.front().bars) bars.push_back(barText(b));
    return bars;
}

// The decompiled plan, formatted and parsed back, compiles to the same chords as the planted song.
void checkRoundtrip(const Composition& planted, const mgl::DecompileResult& r, const std::string& what) {
    auto text = mgl::formatText(*r.document);
    EXPECT(text.ok(), what + ": format failed");
    if (!text.ok()) return;
    auto back = compileText(*text.text);
    EXPECT(back.has_value(), what + ": the decompiled plan does not compile\n" + *text.text);
    if (!back) return;
    const auto want = mgl::roundtripProjection(planted), got = mgl::roundtripProjection(*back);
    EXPECT(want.chords == got.chords, what + ": chords differ after the round trip\n" + *text.text);
    EXPECT(want.tempos == got.tempos && want.meters == got.meters, what + ": tempo or meter differ after the round trip");
}
}  // namespace

MG_TEST_MAIN(mgl_decompile_two_chords_check) {
    // 4/4: bar 1 C (3 beats) + G (1 beat), bar 2 F + G (2 beats each, the equal split), bar 3 G.
    {
        auto c = compileText(plan("4/4", 3, "C | F | G"));
        EXPECT(c.has_value(), "4/4 plan compiles");
        if (c) {
            const Tick q = c->timeMap.ppq(), bar = 4 * q;
            const auto C = chordOf(*c, "C"), F = chordOf(*c, "F"), G = chordOf(*c, "G");
            c->chords = {piece(C, 0, 3 * q), piece(G, 3 * q, q), piece(F, bar, 2 * q), piece(G, bar + 2 * q, 2 * q), piece(G, 2 * bar, bar)};
            mgl::DecompileResult r;
            const auto bars = decompiledBars(*c, "4/4", r);
            EXPECT(bars == (std::vector<std::string>{"C C C G", "F G", "G"}), "4/4 bars are C C C G | F G | G");
            EXPECT(!hasCode(r.diagnostics, "mgl.decompile.chord"), "4/4: no mgl.decompile.chord");
            if (r.ok()) checkRoundtrip(*c, r, "4/4");
        }
    }
    // 3/4: C (2 beats) + G (1 beat).
    {
        auto c = compileText(plan("3/4", 1, "C"));
        auto g = compileText(plan("3/4", 1, "G"));
        EXPECT(c.has_value() && g.has_value(), "3/4 plans compile");
        if (c && g) {
            const Tick q = c->timeMap.ppq();
            c->chords = {piece(chordOf(*c, "C"), 0, 2 * q), piece(chordOf(*g, "G"), 2 * q, q)};
            mgl::DecompileResult r;
            const auto bars = decompiledBars(*c, "3/4", r);
            EXPECT(bars == (std::vector<std::string>{"C C G"}), "3/4 bar is C C G");
            if (r.ok()) checkRoundtrip(*c, r, "3/4");
        }
    }
    // A gap (C for 3 beats, nothing for the last beat) and a split needing more than 16 parts still drop the harmony.
    {
        auto c = compileText(plan("4/4", 1, "C G"));
        EXPECT(c.has_value(), "gap plan compiles");
        if (c) {
            const Tick q = c->timeMap.ppq();
            const auto C = chordOf(*c, "C"), G = chordOf(*c, "G");
            Composition gap = *c;
            gap.chords = {piece(C, 0, 3 * q)};
            mgl::DecompileResult r;
            EXPECT(decompiledBars(gap, "gap", r).empty(), "gap: the harmony is dropped");
            EXPECT(hasCode(r.diagnostics, "mgl.decompile.chord"), "gap: mgl.decompile.chord");
            Composition fine = *c;
            fine.chords = {piece(C, 0, 4 * q - 1), piece(G, 4 * q - 1, 1)};
            EXPECT(decompiledBars(fine, "fine", r).empty(), "more than 16 parts: the harmony is dropped");
            EXPECT(hasCode(r.diagnostics, "mgl.decompile.chord"), "more than 16 parts: mgl.decompile.chord");
        }
    }
    if (g_failures) return 1;
    std::printf("mgl_decompile_two_chords_check: OK\n");
    return 0;
}
