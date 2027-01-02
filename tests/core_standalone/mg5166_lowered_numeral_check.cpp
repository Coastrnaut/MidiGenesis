// MG-5166 (mgl.harm.flat_on_lowered): bIII, bVI and bVII in a minor key lower a degree that the key has already lowered. The
// plan check warns and names the numeral that is probably meant; the chords themselves stay as they were. Qt-free, offline.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/theory/theory.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;

namespace {

int rule() {
    const struct { const char* flat; const char* plain; int steps; } degrees[] = {{"bIII", "III", 3}, {"bVI", "VI", 8}, {"bVII", "VII", 10}};
    for (int tonic = 0; tonic < 12; ++tonic) {
        const KeySignature minor{tonic, "minor"}, major{tonic, "major"};
        for (const auto& d : degrees) {
            const auto found = theory::loweredTwice(d.flat, minor);
            CHECK(found && found->plain == d.plain);
            // The numeral advised is the lowered chord that the flat was meant for; the one written sounds a semitone below it.
            CHECK(theory::romanToChord(found->plain, minor)->root == (tonic + d.steps) % 12);
            CHECK(theory::romanToChord(d.flat, minor)->root == (tonic + d.steps + 11) % 12);
            CHECK(!theory::loweredTwice(d.plain, minor) && !theory::loweredTwice(d.flat, major));
            CHECK(theory::romanToChord(d.flat, major)->root == (tonic + d.steps) % 12);
        }
        for (const char* fine : {"bII", "bV", "V7", "iv", "#vii", "bVI/V", "Bb", ""}) CHECK(!theory::loweredTwice(fine, minor));
    }
    CHECK(theory::loweredTwice("bVII", {7, "mixolydian"}) && !theory::loweredTwice("bVI", {7, "mixolydian"}));
    CHECK(theory::loweredTwice("bIII", {2, "dorian"}) && !theory::loweredTwice("bVI", {2, "dorian"}));
    const auto d = theory::loweredTwice("bVI", {2, "minor"});
    CHECK(d->message == "bVI in D minor is A: the key's own sixth chord VI is already Bb, and the b lowers it once more");
    CHECK(d->hint == "write VI for Bb, or the chord name A if you mean that");
    return 0;
}

mgl::CompileResult compiled(const std::string& key, const std::string& chords) {
    const auto parsed = mgl::parseText("MGL 1\nKEY " + key + "\nTEMPO 100\nSECTION A 4 BARS\nHARMONY main { " + chords +
                                       " }\nTRACK KEYS { ENGINE comp_block; ROLE PIANO }\n");
    return parsed.document ? mgl::compile(*parsed.document, {}) : mgl::CompileResult{};
}

std::vector<mgl::Diagnostic> warned(const mgl::CompileResult& r) {
    std::vector<mgl::Diagnostic> out;
    for (const auto& d : r.diagnostics)
        if (d.code == "mgl.harm.flat_on_lowered") out.push_back(d);
    return out;
}

int plan() {
    const auto r = compiled("D_MINOR", "i | bVI | bIII | bVII");
    CHECK(r.ok());
    const auto found = warned(r);
    CHECK(found.size() == 3);
    for (const auto& d : found) CHECK(d.severity == mgl::Severity::Warning && !d.path.empty() && d.location.line == 5 && !d.hint.empty());
    CHECK(found[0].message == theory::loweredTwice("bVI", {2, "minor"})->message);
    // The plan rewritten as advised plays Dm, Bb, F and C, without a warning.
    const auto fixed = compiled("D_MINOR", "i | VI | III | VII");
    CHECK(fixed.ok() && warned(fixed).empty() && fixed.composition->chords.size() == 4);
    const int roots[] = {2, 10, 5, 0};
    for (std::size_t i = 0; i < 4; ++i) CHECK(fixed.composition->chords[i].root == roots[i]);
    CHECK(warned(compiled("D_MAJOR", "I | bVI | bIII | bVII")).empty());
    CHECK(warned(compiled("D_MINOR", "Dm | Bb | F | C")).empty());
    return 0;
}

}  // namespace

MG_TEST_MAIN(mg5166_lowered_numeral_check) {
    if (rule() || plan()) return 1;
    std::printf("mg5166_lowered_numeral_check: OK\n");
    return 0;
}
