// Research mismatch item 10 (C08), Qt-free: MGL MODULATE creates song key changes (Composition::keyChanges, SMF key
// signature meta) where the key in force changes; the notes are those of the build before the fix (the corpus
// exercise with MODULATE minus its new key change is byte-identical to its previous pin) and plans without MODULATE get
// no key changes. Written before the implementation.
// Usage: mgl_modulate_key_check <tests/fixtures> ; prints "mgl_modulate_key_check: OK" on success.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace fs = std::filesystem;
using namespace mg;

namespace {
// tests/fixtures/mgl/corpus/corpus.json pin of exercises/ex04_modulation.mgl (seed 1) before MODULATE wrote key changes.
const char* kEx04PreFixMidiSha = "e8213c0892a45cbc3c6d35af580596643ebfe401e064df1493817e075bebc976";

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    std::string s = ss.str();
    std::erase(s, '\r');
    return s;
}
std::optional<Composition> compileText(const std::string& text, std::uint64_t seed = 1) {
    auto p = mgl::parseAny(text);
    if (!p.ok()) return std::nullopt;
    mgl::CompileOptions o;
    o.seed = seed;
    auto r = mgl::compile(*p.document, o);
    if (!r.ok()) return std::nullopt;
    return *r.composition;
}
}  // namespace

MG_TEST_MAIN_ARGS(mgl_modulate_key_check, int argc, char** argv) {
    if (argc < 2) { std::fprintf(stderr, "usage: mgl_modulate_key_check <tests/fixtures>\n"); return 2; }
    const fs::path root = argv[1];

    auto ex = compileText(readFile(root / "mgl" / "corpus" / "exercises" / "ex04_modulation.mgl"));
    CHECK(ex.has_value());
    CHECK(ex->key == (KeySignature{2, "major"}));
    CHECK(ex->keyChanges.size() == 1);
    CHECK(ex->keyChanges[0] == (KeyChange{4, KeySignature{9, "major"}}));
    {
        int metas = 0;
        auto f = midi::compositionToSmf(*ex);
        for (const auto& e : f.tracks[0].events)
            if (e.isMeta() && e.metaType == 0x59) ++metas;
        CHECK(metas == 2);
    }
    Composition without = *ex;
    without.keyChanges.clear();
    CHECK(sha256Hex(midi::writeSmf(midi::compositionToSmf(without))) == kEx04PreFixMidiSha);  // notes did not move

    const std::string head = "MGL 1\nKEY C_MAJOR\nSECTION A 4 BARS\nSECTION B 4 BARS\nTRACK P { ENGINE pad_voice_led; ROLE PAD }\n";
    auto cyc = compileText(head + "HARMONY { I | IV | V | I; MODULATE G_MAJOR AT BAR 3 }\n");
    CHECK(cyc.has_value());
    CHECK(cyc->keyChanges == (std::vector<KeyChange>{KeyChange{2, {7, "major"}}, KeyChange{4, {0, "major"}}, KeyChange{6, {7, "major"}}}));
    auto plain = compileText(head + "HARMONY { I | IV | V | I }\n");
    CHECK(plain.has_value());
    CHECK(plain->keyChanges.empty());

    std::printf("mgl_modulate_key_check: OK\n");
    return 0;
}
