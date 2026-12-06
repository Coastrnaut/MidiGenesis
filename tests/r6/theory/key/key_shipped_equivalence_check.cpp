// MG-736 (R6-177) core.r6_key_shipped_equivalence: the legacy fields of the key-estimate module equal the estimate
// of the code before MG-736 bit-for-bit (spec FR-011, US1).
//   capture <repo root> <out>  writes the golden record from analysis::estimateKey only (run once, on the unchanged
//                              estimator; committed as tests/r6/theory/key/shipped_golden.txt);
//   <repo root>                (check) for every golden line compares legacyKey/legacyScore of estimateKeyWith (mode
//                              of the evidence variant, default options) and estimateKey (same variant): tonic, mode
//                              and the score's bits; fails on a missing, extra or different line; empty and flat
//                              compositions give legacy C major, 0.
// Qt-free, offline; every preset.
#include "mg_test_main.h"

#include <cinttypes>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <string>
#include <vector>

#include "key_test_inputs.h"
#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/key_estimate.h"

namespace {
using namespace mg;
using namespace mg::analysis;

std::string bits(double d) {
    std::uint64_t u = 0;
    std::memcpy(&u, &d, sizeof u);
    char buf[17];
    std::snprintf(buf, sizeof buf, "%016" PRIx64, u);
    return buf;
}

std::string line(const std::string& id, const char* evidence, const KeySignature& k, double score) {
    return "id=" + id + " evidence=" + evidence + " tonic=" + std::to_string(k.tonic) + " mode=" + k.scale +
           " score_bits=" + bits(score);
}

constexpr const char* kVariants[2] = {"notes_and_final_chord", "notes_only"};

}  // namespace

MG_TEST_MAIN_ARGS(r6_key_shipped_equivalence_check, int argc, char** argv) {
    const bool capture = argc >= 4 && std::string(argv[1]) == "capture";
    if (argc < 2 || (std::string(argv[1]) == "capture" && argc < 4)) {
        std::fprintf(stderr, "usage: r6_key_shipped_equivalence_check [capture] <repo root> [<out>]\n");
        return 2;
    }
    const keytest::fs::path root = capture ? argv[2] : argv[1];
    std::vector<std::string> errors;
    const auto items = keytest::loadEquivalenceSet(root, errors);
    for (const auto& e : errors) std::printf("FAIL load %s\n", e.c_str());
    const std::size_t nSongs = keytest::countSet(items, "songs"), nMid = keytest::countSet(items, "dev-mid"),
                      nMgl = keytest::countSet(items, "dev-mgl"), nBase = keytest::countSet(items, "baseline");
    if (!errors.empty() || nSongs != 24 || nMid != 415 || nMgl != 360 || nBase != 7) {
        std::printf("FAIL equivalence set counts songs=%zu dev-mid=%zu dev-mgl=%zu baseline=%zu (want 24/415/360/7)\n",
                    nSongs, nMid, nMgl, nBase);
        return 1;
    }

    if (capture) {
        std::ofstream out(argv[3], std::ios::binary);
        out << "# MG-736 golden record of analysis::estimateKey before the key-estimate module (spec FR-011)\n";
        out << "# generator: mg_core_tests r6_key_shipped_equivalence_check capture\n";
        out << "# preset: agent-ninja-release (windows-msvc-ninja Release, /fp:precise)\n";
        out << "# line: id=<set>/<name> evidence=<notes_and_final_chord|notes_only> tonic mode score_bits\n";
        for (const auto& it : items) {
            const auto a = estimateKey(it.comp, KeyEvidence::NotesAndFinalChord);
            const auto b = estimateKey(it.comp, KeyEvidence::NotesOnly);
            out << line(it.id(), kVariants[0], a.key, a.correlation) << "\n";
            out << line(it.id(), kVariants[1], b.key, b.correlation) << "\n";
        }
        std::printf("r6_key_shipped_equivalence_check: captured %zu lines\n", items.size() * 2);
        return 0;
    }

    // Golden record.
    std::map<std::string, std::string> golden;  // "<id> <evidence>" -> line
    {
        std::ifstream in(root / "tests/r6/theory/key/shipped_golden.txt", std::ios::binary);
        if (!in) {
            std::printf("FAIL golden record tests/r6/theory/key/shipped_golden.txt missing\n");
            return 1;
        }
        std::string l;
        while (std::getline(in, l)) {
            if (!l.empty() && l.back() == '\r') l.pop_back();
            if (l.empty() || l[0] == '#') continue;
            const auto sp1 = l.find(' '), sp2 = l.find(' ', sp1 + 1);
            golden[l.substr(0, sp2)] = l;
        }
    }
    int failures = 0;
    auto fail = [&](const std::string& what) {
        if (failures < 40) std::printf("FAIL %s\n", what.c_str());
        ++failures;
    };
    std::size_t matched = 0;
    for (const auto& it : items) {
        for (int v = 0; v < 2; ++v) {
            const KeyEvidence ev = v == 0 ? KeyEvidence::NotesAndFinalChord : KeyEvidence::NotesOnly;
            KeyOptions o;
            o.mode = v == 0 ? KeyMode::Shipped : KeyMode::NotesOnly;
            const std::string key = "id=" + it.id() + " evidence=" + kVariants[v];
            auto g = golden.find(key);
            if (g == golden.end()) { fail("no golden line for " + key); continue; }
            const auto wrapped = estimateKey(it.comp, ev);
            const auto r = estimateKeyWith(it.comp, o);
            if (!r.ok()) { fail(key + ": estimateKeyWith refused: " + r.error().code); golden.erase(g); continue; }
            const std::string fromModule = line(it.id(), kVariants[v], r.value().legacyKey, r.value().legacyScore);
            const std::string fromWrapper = line(it.id(), kVariants[v], wrapped.key, wrapped.correlation);
            if (fromModule != g->second) fail("module legacy differs: " + fromModule + " vs golden " + g->second);
            else if (fromWrapper != g->second) fail("estimateKey differs: " + fromWrapper + " vs golden " + g->second);
            else ++matched;
            golden.erase(g);
        }
    }
    for (const auto& [k, l] : golden) fail("golden line without a composition: " + l);

    // US1-5: empty and flat compositions give the legacy C major, 0.
    {
        Composition empty;
        Composition flat;
        Track t;
        t.name = "flat";
        t.role = TrackRole::Lead;
        for (int p = 0; p < 12; ++p) t.notes.push_back(Note{static_cast<StableId>(p + 1), static_cast<Tick>(p * 480), 480, 60 + p, 90});
        flat.tracks.push_back(t);
        for (const Composition* c : {&empty, &flat})
            for (KeyMode m : {KeyMode::Shipped, KeyMode::NotesOnly}) {
                KeyOptions o;
                o.mode = m;
                auto r = estimateKeyWith(*c, o);
                if (!r.ok()) { fail("empty/flat refused"); continue; }
                if (!(r.value().legacyKey == KeySignature{0, "major"}) || r.value().legacyScore != 0.0)
                    fail("empty/flat legacy is not C major, 0");
            }
    }
    if (failures) {
        std::printf("r6_key_shipped_equivalence_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_key_shipped_equivalence_check: OK (%zu compositions x 2 modes bit-identical)\n", matched / 2);
    return 0;
}
