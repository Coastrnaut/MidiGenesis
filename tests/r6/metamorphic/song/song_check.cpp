// MG-2683 core.r6_mt_song: a whole composed song in two keys (extends MG-715). Arguments: <pairs.json> <verdicts.json>
// [--write]. Contract: specs/2683-mg-2683-extends-mg-715-engine-analyzer-and-export-metamorphic-suite/contracts/song-suite.md.
// For every committed pair (preset, seed, key A, key B = key A moved by `shift`, same scale) both songs are composed with
// the song engine's defaults; tracks are matched by name. Relations per track:
//  song_transpose_equivariant  pitched track: the key B notes are the key A notes with the pitch moved by shift (start,
//                              duration, velocity, order equal); a moved pitch outside 0..127 makes the case inapplicable;
//  drums_fixed_across_keys     drum or percussion track: the notes are identical in both songs;
//  guitar_range_both_keys      Guitar track: every note of both songs lies in the guitar range [40, 76].
// A failing song_transpose_equivariant row passes the audit only with a declared song exemption whose bound holds; the
// row count is checked against the tracks of the pairs, and planted faults are refused. Qt-free, offline.
#include "mg_test_main.h"

#include <cstdlib>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/generators/song.h"
#include "../mt_verdicts.h"

namespace {
using namespace mg;
using namespace mg::gen;

constexpr int kGuitarLow = 40, kGuitarHigh = 76;  // the MG-884 guitar range (standard tuning)

struct Pair {
    std::string id, preset;
    std::uint64_t seed = 0;
    KeySignature a, b;
    int shift = 0;
};

std::string noteText(const Note& n) {
    return "{start " + std::to_string(n.start) + ", dur " + std::to_string(n.duration) + ", pitch " + std::to_string(n.pitch) +
           ", vel " + std::to_string(n.velocity) + "}";
}

bool isDrumTrack(const Track& t) { return t.role == TrackRole::Drums || t.role == TrackRole::Percussion || t.channel == 9; }

// First difference between key A notes moved by k and the key B notes; empty when equivariant.
std::string equivarianceMismatch(const std::vector<Note>& a, const std::vector<Note>& b, int k) {
    for (std::size_t i = 0; i < a.size() && i < b.size(); ++i) {
        Note want = a[i];
        want.pitch += k;
        const Note& got = b[i];
        if (want.start != got.start || want.duration != got.duration || want.velocity != got.velocity || want.pitch != got.pitch)
            return "note " + std::to_string(i) + " expected " + noteText(want) + " got " + noteText(got);
    }
    if (a.size() != b.size()) return "note count expected " + std::to_string(a.size()) + " got " + std::to_string(b.size());
    return {};
}

std::string identityMismatch(const std::vector<Note>& a, const std::vector<Note>& b) { return equivarianceMismatch(a, b, 0); }

std::string rangeMismatch(const std::vector<Note>& notes, const char* which) {
    for (std::size_t i = 0; i < notes.size(); ++i)
        if (notes[i].pitch < kGuitarLow || notes[i].pitch > kGuitarHigh)
            return std::string(which) + " note " + std::to_string(i) + " " + noteText(notes[i]) + " outside [" +
                   std::to_string(kGuitarLow) + ", " + std::to_string(kGuitarHigh) + "]";
    return {};
}

bool movedOutOfMidi(const std::vector<Note>& a, int k) {
    for (const auto& n : a)
        if (n.pitch + k < 0 || n.pitch + k > 127) return true;
    return false;
}

Result<std::vector<Pair>> readPairs(const std::string& path) {
    auto j = Json::parse(mttest::readText(path));
    if (!j.ok()) return Result<std::vector<Pair>>::fail("pairs.bad_json", j.error().message);
    std::vector<Pair> out;
    for (const auto& p : j.value()["pairs"].asArray()) {
        Pair x;
        x.id = p["id"].asString();
        x.preset = p["preset"].asString();
        x.seed = static_cast<std::uint64_t>(p["seed"].asInt());
        x.a = {static_cast<int>(p["key_a"]["tonic"].asInt()), p["key_a"]["scale"].asString()};
        x.b = {static_cast<int>(p["key_b"]["tonic"].asInt()), p["key_b"]["scale"].asString()};
        x.shift = static_cast<int>(p["shift"].asInt());
        if (x.a.scale != x.b.scale || ((x.a.tonic + x.shift) % 12 + 12) % 12 != x.b.tonic)
            return Result<std::vector<Pair>>::fail("pairs.bad_key", x.id + ": key B is not key A moved by shift");
        out.push_back(x);
    }
    return out;
}

Result<Composition> compose(const Pair& p, const KeySignature& key) {
    ComposeRequest r;
    r.title = p.id;
    r.preset = p.preset;
    r.seed = p.seed;
    r.key = key;
    return composeSong(r);
}
}  // namespace

MG_TEST_MAIN_ARGS(r6_mt_song_check, int argc, char** argv) {
    if (argc < 3) {
        std::printf("usage: r6_mt_song_check <pairs.json> <verdicts.json> [--write]\n");
        return 2;
    }
    const bool write = argc >= 4 && std::string(argv[3]) == "--write";
    const auto pairs = readPairs(argv[1]);
    if (!pairs.ok()) {
        std::printf("FAIL %s: %s\n", pairs.error().code.c_str(), pairs.error().message.c_str());
        return 1;
    }
    mttest::Table t;
    t.suite = "song";
    t.inputs["pairs"] = static_cast<int>(pairs.value().size());
    t.inputs["fixture"] = "tests/r6/metamorphic/song/pairs.json";
    for (const Pair& p : pairs.value()) {
        const auto sa = compose(p, p.a), sb = compose(p, p.b);
        if (!sa.ok() || !sb.ok()) {
            mttest::check(false, p.id + ": compose error " + (sa.ok() ? sb.error().code : sa.error().code));
            continue;
        }
        std::map<std::string, const Track*> inB;
        for (const auto& tr : sb.value().tracks) inB[tr.name] = &tr;
        for (const auto& ta : sa.value().tracks) {
            const std::string comp = p.id + " / " + ta.name;
            const auto it = inB.find(ta.name);
            const Track* tb = it == inB.end() ? nullptr : it->second;
            if (isDrumTrack(ta)) {
                auto& v = t.at(comp, "drums_fixed_across_keys");
                v.appliedCase(tb && identityMismatch(ta.notes, tb->notes).empty(),
                              tb ? identityMismatch(ta.notes, tb->notes) : "track missing in key B");
                continue;
            }
            auto& eq = t.at(comp, "song_transpose_equivariant");
            if (!tb) eq.appliedCase(false, "track missing in key B");
            else if (movedOutOfMidi(ta.notes, p.shift)) eq.inapplicableCase("transpose.out_of_range");
            else {
                const std::string mm = equivarianceMismatch(ta.notes, tb->notes, p.shift);
                eq.appliedCase(mm.empty(), mm);
            }
            if (ta.role == TrackRole::Guitar) {
                auto& g = t.at(comp, "guitar_range_both_keys");
                std::string mm = rangeMismatch(ta.notes, "key A");
                if (mm.empty() && tb) mm = rangeMismatch(tb->notes, "key B");
                if (!tb) mm = "track missing in key B";
                g.appliedCase(mm.empty(), mm);
            }
        }
        for (const auto& tb : sb.value().tracks) {
            bool found = false;
            for (const auto& ta : sa.value().tracks) found = found || ta.name == tb.name;
            if (!found) mttest::check(false, p.id + " / " + tb.name + ": track only in key B");
        }
    }
    return mttest::finish("r6_mt_song_check", t, argv[2], write);
}
