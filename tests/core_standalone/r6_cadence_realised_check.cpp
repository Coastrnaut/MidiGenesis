// MG-673 (R6-013): declared CADENCE targets are met at every declared phrase end and section end, engines receive the
// cadence points in their position-in-form cue, and a cadence point that no pitched ENGINE track realises is flagged
// as declared but not realised. Planted plans: AUTHENTIC, HALF, PLAGAL, DECEPTIVE x keys C_MAJOR, G_MAJOR, F_MAJOR,
// D_MINOR x lead engines contour_arch, phrase_sentence, ne_piecewise_target x seeds 1-5, one 8-bar section over a
// 4-bar harmony (cadence points at the phrase end, bar 4, and the section end, bar 8). Qt-free; every preset.
// Usage: r6_cadence_realised_check [--print-hashes]; prints "r6_cadence_realised_check: OK".
#include "mg_test_main.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/directives.h"
#include "midigenesis/mgl/parser.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::mgl;

namespace {

// sha256 of the seed-1 MIDI of each planted plan WITHOUT its CADENCE goal (and without TENSION), from the pre-feature
// build of main 7ab065e2 (spec US2-3, FR-007). Key: "<key>/<type>/<lead>".
const std::map<std::string, std::string> kPreFeature = {
    {"C_MAJOR/AUTHENTIC/contour_arch", "f2e56cacbb8923261309612848fb0eb8ecfeae770641d4570e82fc9393309696"},
    {"C_MAJOR/AUTHENTIC/phrase_sentence", "f893008158677d93c872bfd2c0f81a755c2c582d7b92a5933d47b7d725968b9e"},
    {"C_MAJOR/AUTHENTIC/ne_piecewise_target", "b53ade5f16ca45ab66da6a98bd060878cd4d65d964a9fd09aae9e61806f7ec40"},
    {"C_MAJOR/HALF/contour_arch", "2ed18a27ee944032194c6689c7a9f0d2c8ecc09f14f14e0a52f69dc7c9c54742"},
    {"C_MAJOR/HALF/phrase_sentence", "bebea86def1aba783306e5aea8ed9986fc6830238c9d0ab3ba458ce79c270355"},
    {"C_MAJOR/HALF/ne_piecewise_target", "3d176f5e2195b45a179c5d314a6ba8c37660714a0184b08c2035a87057976ffd"},
    {"C_MAJOR/PLAGAL/contour_arch", "2e2c068f0cfa5874d461c438a7d8e4df8d670892e1c63e80048e3503725f164a"},
    {"C_MAJOR/PLAGAL/phrase_sentence", "cd6bb36138428c6bac315c4427cf84b14fd1982bbd387766a87ca02f8604a956"},
    {"C_MAJOR/PLAGAL/ne_piecewise_target", "3c73cdfb4b7ca9767f7c7b0cb5e2971df2562a26926f1d6ad8c4b6e582bb5f65"},
    {"C_MAJOR/DECEPTIVE/contour_arch", "ef93ccaf878560dffb7becc5c970b1505158fd04686f5df1af9a28a485376aa6"},
    {"C_MAJOR/DECEPTIVE/phrase_sentence", "ce6620cf5ae5b34ec7090b5a14ee79605d0c3786b12d7b7b1a5ad4b0485612d5"},
    {"C_MAJOR/DECEPTIVE/ne_piecewise_target", "5e96704e44e57818f66e8bd5f2bc78b136b42ebcba450ccfc65aa9c1047e6d06"},
    {"G_MAJOR/AUTHENTIC/contour_arch", "a0e2587016237121672c39114fc8c6f2cdadb446c65a58f80425cd62eb1cc743"},
    {"G_MAJOR/AUTHENTIC/phrase_sentence", "a25621f2efd6df6960db5f725f8da3454925d6b067524f6257c74d04ba86d980"},
    {"G_MAJOR/AUTHENTIC/ne_piecewise_target", "60f40fe5f77dbcb62567147066aa3d875d4546ffcfb207263ff0af18211453ab"},
    {"G_MAJOR/HALF/contour_arch", "6c2fe503ee322363f044dc4f038fe749c765af321b23bf2e46382a417d254435"},
    {"G_MAJOR/HALF/phrase_sentence", "5caed0114afcfe031592a2f74c07e068f695f2ee1f6e954bfcac998dbbf8bba4"},
    {"G_MAJOR/HALF/ne_piecewise_target", "b2ba7b1846a53f98fbe9d4668eb752bebcd3d0615e1a25e632f5a68e4e8599f6"},
    {"G_MAJOR/PLAGAL/contour_arch", "4337ccce2cefad10921d85487e2480848358c1dd58c641fe66f06e33650d481c"},
    {"G_MAJOR/PLAGAL/phrase_sentence", "7357df7cdbdb1a515835d2dcd4b72d6c7060e89d5b346a9d764059e6ba21895c"},
    {"G_MAJOR/PLAGAL/ne_piecewise_target", "584821f35f23611cc3dd64286026323b09f8e49fbeb5ae9e380b3ae9f71ac190"},
    {"G_MAJOR/DECEPTIVE/contour_arch", "5449e6aa850b656ff60a556332a7a18669395ed080d27116b563b09f1a49c11b"},
    {"G_MAJOR/DECEPTIVE/phrase_sentence", "87e3d15fe34c7f4abdc6b4928d4bece3d3e40884bfc2946459c66ec435b0fb60"},
    {"G_MAJOR/DECEPTIVE/ne_piecewise_target", "345dd8933e0874e99cc9b84d192b3a8ae2db4dae11ccc22fd02019af884bd43f"},
    {"F_MAJOR/AUTHENTIC/contour_arch", "0b7fa987d6a1c64ee1e93a68d4ca83afac38deb538c44f23a338ffec8dcbeecc"},
    {"F_MAJOR/AUTHENTIC/phrase_sentence", "9d40e06578031d351bb80f1f3c6028edbcd4a0e71a0e24d2edda781a1beef67c"},
    {"F_MAJOR/AUTHENTIC/ne_piecewise_target", "f3cc9ae2b588fbf127b85791506e67d71667fb1508496fb6ff31ffb257dbbbb8"},
    {"F_MAJOR/HALF/contour_arch", "40a6df7c09bcf88f160a30feb103f31ab16433e9e9fe9cb4be7ff416ffc49457"},
    {"F_MAJOR/HALF/phrase_sentence", "89403462426cc8ebf3e55f0ddd0aa7c0b54ae1314e5fd830b1fd7e9427c9b6a0"},
    {"F_MAJOR/HALF/ne_piecewise_target", "54446a7e42cce3109efcaaacf475d8b49578c71a923dcaa5694a5a751aaa9312"},
    {"F_MAJOR/PLAGAL/contour_arch", "12e502eb0b670fcbae0db6f5cc212a0faedab4a8dd6d8d94dced377d32754a3c"},
    {"F_MAJOR/PLAGAL/phrase_sentence", "10a88d4454620d481c77bee83254861b6fc42b539a32223fcdf8423c9d7ea036"},
    {"F_MAJOR/PLAGAL/ne_piecewise_target", "037b36ad6c774bcffcbcbc1c2f0dd2355d5ba672593cbecac42d25e97548c243"},
    {"F_MAJOR/DECEPTIVE/contour_arch", "616fa754e0f2add5ec655a351ea6079119ccbf8147a6f5b495adf5878a0a34b5"},
    {"F_MAJOR/DECEPTIVE/phrase_sentence", "53d20bab0f7419e297d16aaba9db8eb0a8bf1076377381e226cf5b22619228f4"},
    {"F_MAJOR/DECEPTIVE/ne_piecewise_target", "505c7c34ed418385fb285a94db9d4cf5690b3f5154e8db4047a059db23139178"},
    {"D_MINOR/AUTHENTIC/contour_arch", "5bcee78e58694956d5937888aff95f82dfc75c82adc9cf1917a5f1c40317d2ef"},
    {"D_MINOR/AUTHENTIC/phrase_sentence", "11c98ed52244982c2a6c1ba2c6a61c642b8827623e6716ece67fb5390edfa667"},
    {"D_MINOR/AUTHENTIC/ne_piecewise_target", "3ff47cd1f8f115f1357d1a8af0a0acd4125d712d6e96f9089cf7883616188eee"},
    {"D_MINOR/HALF/contour_arch", "6bfec341c0a1b8f3f5cafe4095a6485b763764a8b763352f8a5e1fe99be127a4"},
    {"D_MINOR/HALF/phrase_sentence", "6a29b11ea0684aacea63172cc89abfba74b55a74975378b070eadf89d23b0d75"},
    {"D_MINOR/HALF/ne_piecewise_target", "ef56785e499c1b4467d25ce4cf08e26a74b5ef64458a9a6a803fab3738cfa54a"},
    {"D_MINOR/PLAGAL/contour_arch", "8e52eff98af9cdb474b056f61dd957667463c10fcb82951c3be17caaaad2cb20"},
    {"D_MINOR/PLAGAL/phrase_sentence", "a2cbcf2304955c1ccd768adced07f4325dc8b3e1c2b9d2443c2729ab4ccafde6"},
    {"D_MINOR/PLAGAL/ne_piecewise_target", "de53b653e45a16ab14c4394d72a00e5370908372e78ec5f3c80202682b10cd83"},
    {"D_MINOR/DECEPTIVE/contour_arch", "8cf6986e11d75dfc5819979ae0926b5f64d49ea069fa3e50c7bf5bd6cb0e9929"},
    {"D_MINOR/DECEPTIVE/phrase_sentence", "37ae17763d849c3a95b6e418beeb02129bac5d1c1e26d346a399c7bf1ccc64d6"},
    {"D_MINOR/DECEPTIVE/ne_piecewise_target", "2121770b0006462029d132644d2f213e7dbbbfc28305e6dfa0374d5e06254c3d"},
};

CompileResult run(const std::string& text, std::uint64_t seed = 1) {
    auto r = parseAny(text);
    if (!r.ok()) {
        for (const auto& d : r.diagnostics) std::fprintf(stderr, "%s\n", formatDiagnostic(d).c_str());
        return {};
    }
    CompileOptions o;
    o.seed = seed;
    auto c = compile(*r.document, o);
    if (!c.ok())
        for (const auto& x : c.diagnostics) std::fprintf(stderr, "%s\n", formatDiagnostic(x).c_str());
    return c;
}

// The kPreFeature pins are SMF export version 2 hashes (taken before chore RP-178 made version 3 the default). This
// check guards the musical output of MG-673, not the export format, so it hashes version 2 bytes explicitly (as
// tests/unit/test_mgl_corpus.cpp does): version 3 changes the key signature of modal songs (main-06 A mixolydian)
// without any change to the composition. Version 3 bytes are covered by core.smf_modal_key_signature and core.smf_declared_meta.
std::string scoreSha(const Composition& c) { return sha256Hex(midi::writeSmf(midi::compositionToSmf(c, midi::SmfExportVersion::V2))); }

int pc(int p) { return ((p % 12) + 12) % 12; }

bool has(const std::vector<int>& v, int x) { return std::find(v.begin(), v.end(), x) != v.end(); }

std::size_t flags(const std::vector<mgl::Diagnostic>& ds, const std::string& path) {
    return static_cast<std::size_t>(std::count_if(ds.begin(), ds.end(), [&](const mgl::Diagnostic& d) {
        return d.code == kNoEffectCode && d.path == path && d.message.find("declared but not realised") != std::string::npos;
    }));
}

const Track* track(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

struct Key { const char* name; int tonic; bool minor; };
struct Goal { const char* type; const char* major; const char* minor; };

const std::vector<Key> kKeys = {{"C_MAJOR", 0, false}, {"G_MAJOR", 7, false}, {"F_MAJOR", 5, false}, {"D_MINOR", 2, true}};
const std::vector<Goal> kGoals = {
    {"AUTHENTIC", "I | IV | V | I", "i | iv | V | i"},
    {"HALF", "I | vi | IV | V", "i | VI | iv | V"},
    {"PLAGAL", "I | V | IV | I", "i | V | iv | i"},
    {"DECEPTIVE", "I | IV | V | vi", "i | iv | V | VI"},
};
const std::vector<const char*> kLeads = {"contour_arch", "phrase_sentence", "ne_piecewise_target"};

std::string plan(const Key& k, const Goal& g, const std::string& lead, bool cadence) {
    return std::string("MGL 1\nKEY ") + k.name + "\nTEMPO 100\nSECTION S 8 BARS\nHARMONY { " + (k.minor ? g.minor : g.major) +
           (cadence ? std::string("; CADENCE ") + g.type : std::string()) + " }\n" +
           "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER G1..G3 }\n"
           "TRACK KEYS { ENGINE comp_broken; ROLE PIANO }\n"
           "TRACK LEAD { ENGINE " + lead + "; ROLE LEAD; REGISTER G3..C6 }\n";
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_cadence_realised_check, int argc, char** argv) {
    const bool print = argc >= 2 && std::string(argv[1]) == "--print-hashes";
    if (print) {
        for (const auto& k : kKeys)
            for (const auto& g : kGoals)
                for (const char* lead : kLeads) {
                    auto r = run(plan(k, g, lead, false), 1);
                    CHECK(r.ok());
                    std::printf("    {\"%s/%s/%s\", \"%s\"},\n", k.name, g.type, lead, scoreSha(*r.composition).c_str());
                }
        return 0;
    }

    // ---- US2-3: plans without CADENCE and TENSION keep their bytes ----
    CHECK(kPreFeature.size() == kKeys.size() * kGoals.size() * kLeads.size());
    for (const auto& k : kKeys)
        for (const auto& g : kGoals)
            for (const char* lead : kLeads) {
                auto r = run(plan(k, g, lead, false), 1);
                const std::string id = std::string(k.name) + "/" + g.type + "/" + lead;
                CHECK_MSG(r.ok(), id);
                CHECK_MSG(scoreSha(*r.composition) == kPreFeature.at(id), id);
            }

    // ---- US2-1, US2-2, US3-4: every cadence point met for every role with a note there; no false flag ----
    int points = 0, leadHits = 0, bassHits = 0, keysHits = 0;
    for (const auto& k : kKeys)
        for (const auto& g : kGoals) {
            const std::string type = g.type;
            const int t = k.tonic;
            std::vector<int> targets = {t};
            int root = t;
            if (type == "HALF") { targets = {pc(t + 7), pc(t + 2)}; root = pc(t + 7); }
            if (type == "DECEPTIVE") root = pc(t + (k.minor ? 8 : 9));
            for (const char* lead : kLeads)
                for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                    const std::string id = std::string(k.name) + "/" + type + "/" + lead + " seed " + std::to_string(seed);
                    auto r = run(plan(k, g, lead, true), seed);
                    CHECK_MSG(r.ok(), id);
                    CHECK_MSG(flags(r.diagnostics, "/harmonies/0/cadences") == 0, id);
                    const Composition& c = *r.composition;
                    for (int bar : {3, 7}) {  // the goal bar (harmony bar 4) at the phrase end and at the section end
                        const Tick s = c.timeMap.barToTick(bar), e = c.timeMap.barToTick(bar + 1);
                        const std::string at = id + " bar " + std::to_string(bar + 1);
                        ++points;
                        if (const Track* l = track(c, "LEAD")) {
                            const Note* last = nullptr;
                            for (const auto& n : l->notes)
                                if (n.start >= s && n.start < e && (!last || n.start > last->start || (n.start == last->start && n.pitch > last->pitch))) last = &n;
                            if (last) {
                                CHECK_MSG(has(targets, pc(last->pitch)), at + " lead pitch " + std::to_string(last->pitch));
                                CHECK_MSG(last->end() >= e, at + " lead hold");
                                ++leadHits;
                            }
                        }
                        if (const Track* b = track(c, "BASS")) {
                            const Note* first = nullptr;
                            for (const auto& n : b->notes)
                                if (n.start >= s && n.start < e && (!first || n.start < first->start || (n.start == first->start && n.pitch < first->pitch))) first = &n;
                            if (first) {
                                CHECK_MSG(pc(first->pitch) == root, at + " bass pitch " + std::to_string(first->pitch));
                                ++bassHits;
                            }
                        }
                        if (const Track* kt = track(c, "KEYS")) {
                            Tick onset = -1;
                            for (const auto& n : kt->notes)
                                if (n.start >= s && n.start < e && (onset < 0 || n.start < onset)) onset = n.start;
                            if (onset >= 0) {
                                int top = -1;
                                for (const auto& n : kt->notes)
                                    if (n.start == onset) top = std::max(top, n.pitch);
                                CHECK_MSG(has(targets, pc(top)), at + " keys top " + std::to_string(top));
                                ++keysHits;
                            }
                        }
                    }
                }
        }
    std::printf("cadence points %d: lead met %d, bass met %d, keys met %d (every role with a note there)\n", points, leadHits, bassHits, keysHits);
    CHECK(points == 4 * 4 * 3 * 5 * 2);
    CHECK(leadHits >= points * 9 / 10 && bassHits == points && keysHits == points);

    // ---- US3-3: a cadence point that no pitched ENGINE track realises is flagged ----
    {
        const std::string head = "MGL 1\nKEY C_MAJOR\nTEMPO 100\nSECTION S 4 BARS\nHARMONY { I | IV | V | I; CADENCE AUTHENTIC }\n";
        auto empty = run(head + "TRACK LEAD { ENGINE contour_arch; ROLE LEAD; IN S { DENSITY 0 } }\nTRACK DR { ENGINE drums_four_on_floor; ROLE DRUMS }\n");
        CHECK(empty.ok());
        CHECK(flags(empty.diagnostics, "/harmonies/0/cadences") == 1);
        for (const auto& d : empty.diagnostics)
            if (d.path == "/harmonies/0/cadences" && d.code == kNoEffectCode)
                CHECK(d.severity == Severity::Warning && d.message.find("CADENCE AUTHENTIC at score bar 4") != std::string::npos);
        // the same plan with a sounding lead: realised, not flagged
        auto sounding = run(head + "TRACK LEAD { ENGINE contour_arch; ROLE LEAD }\nTRACK DR { ENGINE drums_four_on_floor; ROLE DRUMS }\n");
        CHECK(sounding.ok() && flags(sounding.diagnostics, "/harmonies/0/cadences") == 0);
        // a register without the tonic: the lead has a note in the cadence chord but cannot meet the target
        auto narrow = run(head + "TRACK LEAD { ENGINE contour_arch; ROLE LEAD; REGISTER C#4..A#4 }\n");
        CHECK(narrow.ok());
        CHECK(flags(narrow.diagnostics, "/harmonies/0/cadences") == 1);
    }

    std::puts("r6_cadence_realised_check: OK");
    return 0;
}
