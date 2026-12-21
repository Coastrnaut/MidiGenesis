// MG-2683 core.r6_mt_song: a whole composed song in two keys (extends MG-715). Arguments: <pairs.json> <verdicts.json>
// [--write]. Contract: specs/2683-mg-2683-extends-mg-715-engine-analyzer-and-export-metamorphic-suite/contracts/song-suite.md.
// For every committed pair (preset, seed, key A, key B = key A moved by `shift`, same scale) both songs are composed with
// the song engine's defaults; tracks are matched by name. Relations per track:
//  song_transpose_equivariant  pitched track: the key B notes are the key A notes with the pitch moved by shift (start,
//                              duration, velocity, order equal); a moved pitch outside 0..127 makes the case inapplicable;
//  drums_fixed_across_keys     drum or percussion track: the notes are identical in both songs;
//  guitar_range_both_keys      Guitar track: every note of both songs lies in the guitar range [40, 76].
// A failing song_transpose_equivariant row passes the audit only with a declared song exemption whose bound holds
// (octave_fold or in_moved_key); the row count is checked against the tracks of the pairs, and planted faults are refused.
// Qt-free, offline.
#include "mg_test_main.h"

#include <cstdlib>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/generators/song.h"
#include "midigenesis/theory/theory.h"
#include "../mt_verdicts.h"

namespace {
using namespace mg;
using namespace mg::gen;

constexpr int kGuitarLow = 40, kGuitarHigh = 76;  // the MG-884 guitar range (standard tuning)
constexpr const char* kEquivariant = "song_transpose_equivariant";
constexpr const char* kDrums = "drums_fixed_across_keys";
constexpr const char* kGuitar = "guitar_range_both_keys";

struct Pair {
    std::string id, preset;
    std::uint64_t seed = 0;
    KeySignature a, b;
    int shift = 0;
};

// Declared song exemptions: a fixed table reviewed like code. Bounds (tightest first):
//  octave_fold   onsets, durations, velocities and count exact; each pitch is the moved pitch up or down whole octaves;
//  in_moved_key  each key B pitch class is in the key B scale or is the moved pitch class of a key A note of the track
//                (the song stays in the moved key; voicing, register and melodic choices may differ).
enum class Bound { OctaveFold, InMovedKey };
struct Exemption {
    const char* component;
    Bound bound;
    const char* reason;
};
constexpr const char* kLane =
    "the song engine moves notes by octaves into the role's register lane inside the instrument range, so a moved note "
    "can land one octave away";
constexpr const char* kChoice =
    "the engine chooses chord tones, voicings or melodic steps inside a fixed absolute range, so its pitch choices and "
    "the humanized timing of the re-voiced notes change with the key";
constexpr Exemption kExemptions[] = {
    {"bossa_nova_down2 / bass", Bound::OctaveFold, kLane},
    {"bossa_nova_down2 / guitar", Bound::OctaveFold, kLane},
    {"bossa_nova_down2 / lead", Bound::InMovedKey, kChoice},
    {"folk_waltz_up5 / bass", Bound::OctaveFold, kLane},
    {"folk_waltz_up5 / guitar", Bound::InMovedKey, kChoice},
    {"folk_waltz_up5 / lead", Bound::InMovedKey, kChoice},
    {"jazz_up3 / lead", Bound::InMovedKey, kChoice},
    {"jazz_up3 / piano", Bound::InMovedKey, kChoice},
    {"progressive_rock_up3 / bass", Bound::OctaveFold, kLane},
    {"progressive_rock_up3 / chords", Bound::InMovedKey, kChoice},
    {"progressive_rock_up3 / guitar", Bound::OctaveFold, kLane},
    {"progressive_rock_up3 / lead", Bound::OctaveFold, kLane},
    {"rock_down5 / bass", Bound::OctaveFold, kLane},
    {"rock_down5 / guitar", Bound::OctaveFold, kLane},
    {"rock_down5 / lead", Bound::OctaveFold, kLane},
    {"techno_down5 / arpeggio", Bound::OctaveFold, kLane},
    {"techno_down5 / lead", Bound::OctaveFold, kLane},
    {"techno_down5 / pad", Bound::InMovedKey, kChoice},
};
constexpr std::size_t kExemptionCount = 18;

const Exemption* exemptionFor(const std::string& component, const Exemption* table, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i)
        if (component == table[i].component) return &table[i];
    return nullptr;
}

std::string boundText(Bound b) {
    return b == Bound::OctaveFold
               ? "octave_fold: onsets, durations, velocities and count exact; pitch = moved pitch plus whole octaves"
               : "in_moved_key: every key B pitch class in the key B scale or the moved pitch class of a key A note";
}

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

std::string rangeMismatch(const std::vector<Note>& notes, const char* which) {
    for (std::size_t i = 0; i < notes.size(); ++i)
        if (notes[i].pitch < kGuitarLow || notes[i].pitch > kGuitarHigh)
            return std::string(which) + " note " + std::to_string(i) + " " + noteText(notes[i]) + " outside [" +
                   std::to_string(kGuitarLow) + ", " + std::to_string(kGuitarHigh) + "]";
    return {};
}

std::string guitarMismatch(const std::vector<Note>& a, const std::vector<Note>* b) {
    if (!b) return "track missing in key B";
    std::string mm = rangeMismatch(a, "key A");
    return mm.empty() ? rangeMismatch(*b, "key B") : mm;
}

// First note outside the bound; empty when it holds.
std::string boundViolation(Bound bound, const std::vector<Note>& a, const std::vector<Note>& b, int k, const KeySignature& keyB) {
    if (bound == Bound::OctaveFold) {
        if (a.size() != b.size()) return "note count expected " + std::to_string(a.size()) + " got " + std::to_string(b.size());
        for (std::size_t i = 0; i < a.size(); ++i) {
            const Note& x = a[i];
            const Note& y = b[i];
            if (x.start != y.start || x.duration != y.duration || x.velocity != y.velocity)
                return "note " + std::to_string(i) + " " + noteText(y) + " moved in time or velocity";
            if ((y.pitch - x.pitch - k) % 12 != 0) return "note " + std::to_string(i) + " " + noteText(y) + " not the moved pitch class";
        }
        return {};
    }
    std::set<int> allowed;
    if (const auto s = theory::findScale(keyB.scale); s.ok())
        for (int pc : theory::scalePitchClasses(keyB.tonic, s.value())) allowed.insert(pc);
    for (const Note& x : a) allowed.insert(theory::pc(x.pitch + k));
    if (b.empty() && !a.empty()) return "key B track is empty";
    for (std::size_t i = 0; i < b.size(); ++i)
        if (!allowed.count(theory::pc(b[i].pitch))) return "note " + std::to_string(i) + " " + noteText(b[i]) + " outside the moved key";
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
        if (x.a.scale != x.b.scale || x.shift == 0 || x.shift < -6 || x.shift > 6 ||
            ((x.a.tonic + x.shift) % 12 + 12) % 12 != x.b.tonic)
            return Result<std::vector<Pair>>::fail("pairs.bad_key", x.id + ": key B is not key A moved by shift (-6..6, not 0)");
        out.push_back(x);
    }
    if (out.empty()) return Result<std::vector<Pair>>::fail("pairs.empty", "no pair");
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

// The two songs of each pair, kept for the planted self-tests.
struct Composed {
    Pair pair;
    Composition a, b;
};

std::size_t expectedRows(const std::vector<Composed>& songs) {
    std::size_t n = 0;
    for (const auto& s : songs)
        for (const auto& t : s.a.tracks) n += isDrumTrack(t) ? 1 : (t.role == TrackRole::Guitar ? 2 : 1);
    return n;
}

// Records every row of one pair into the table.
void recordPair(mttest::Table& t, const Composed& s) {
    const Pair& p = s.pair;
    std::map<std::string, const Track*> inB;
    for (const auto& tr : s.b.tracks) inB[tr.name] = &tr;
    for (const auto& ta : s.a.tracks) {
        const std::string comp = p.id + " / " + ta.name;
        const auto it = inB.find(ta.name);
        const Track* tb = it == inB.end() ? nullptr : it->second;
        if (isDrumTrack(ta)) {
            const std::string mm = tb ? equivarianceMismatch(ta.notes, tb->notes, 0) : "track missing in key B";
            t.at(comp, kDrums).appliedCase(mm.empty(), mm);
            continue;
        }
        auto& eq = t.at(comp, kEquivariant);
        if (!tb) eq.appliedCase(false, "track missing in key B");
        else if (movedOutOfMidi(ta.notes, p.shift)) eq.inapplicableCase("transpose.out_of_range");
        else {
            const std::string mm = equivarianceMismatch(ta.notes, tb->notes, p.shift);
            eq.appliedCase(mm.empty(), mm);
        }
        if (ta.role == TrackRole::Guitar) {
            const std::string mm = guitarMismatch(ta.notes, tb ? &tb->notes : nullptr);
            t.at(comp, kGuitar).appliedCase(mm.empty(), mm);
        }
    }
    for (const auto& tb : s.b.tracks) {
        bool found = false;
        for (const auto& ta : s.a.tracks) found = found || ta.name == tb.name;
        if (!found) t.at(p.id + " / " + tb.name, kEquivariant).appliedCase(false, "track only in key B");
    }
}

// Exemption JSON with the checked bound, set on the failing rows.
void applyExemptions(mttest::Table& t, const std::vector<Composed>& songs, const Exemption* table, std::size_t n) {
    for (const auto& s : songs)
        for (const auto& ta : s.a.tracks) {
            const std::string comp = s.pair.id + " / " + ta.name;
            const Exemption* ex = exemptionFor(comp, table, n);
            const auto key = std::make_pair(comp, std::string(kEquivariant));
            if (!ex || !t.rows.count(key)) continue;
            const Track* tb = nullptr;
            for (const auto& x : s.b.tracks)
                if (x.name == ta.name) tb = &x;
            const std::string v = tb ? boundViolation(ex->bound, ta.notes, tb->notes, s.pair.shift, s.pair.b) : "track missing in key B";
            mg::Json j = mg::Json::object();
            j["reason"] = std::string(ex->reason);
            j["bound"] = boundText(ex->bound);
            j["bound_verdict"] = v.empty() ? "holds" : "fails";
            if (!v.empty()) j["bound_violation"] = v;
            t.rows[key].exemption = j;
        }
}

// Audit: unexplained failure, stale exemption, bound violation, unknown exemption, failing drum or guitar row, row count.
std::vector<std::string> audit(const mttest::Table& t, std::size_t expected, const Exemption* table, std::size_t n) {
    std::vector<std::string> out;
    if (t.rows.size() != expected)
        out.push_back("verdict matrix has " + std::to_string(t.rows.size()) + " rows, expected " + std::to_string(expected));
    for (std::size_t i = 0; i < n; ++i)
        if (!t.rows.count({table[i].component, kEquivariant}))
            out.push_back(std::string("exemption names no row: ") + table[i].component);
    for (const auto& [key, v] : t.rows) {
        if (v.relation == kDrums || v.relation == kGuitar) {
            if (v.verdict() != "holds") out.push_back(v.component + " " + v.relation + ": " + v.verdict() + " (" + v.counterexample + ")");
            continue;
        }
        const bool exempt = !v.exemption.isNull();
        if (v.verdict() == "fails" && !exempt) out.push_back(v.component + ": unexplained " + kEquivariant + " failure (" + v.counterexample + ")");
        if (exempt && v.verdict() != "fails") out.push_back(v.component + ": stale exemption (exact transposition " + v.verdict() + ")");
        if (exempt && v.exemption["bound_verdict"].asString() != "holds")
            out.push_back(v.component + ": bound violation: " + v.exemption["bound_violation"].asString());
    }
    return out;
}

bool mentions(const std::vector<std::string>& problems, const std::string& what) {
    for (const auto& p : problems)
        if (p.find(what) != std::string::npos) return true;
    return false;
}

// Planted faults (contract items 1-6): each must be refused.
void plantedSelfTests(const std::vector<Composed>& songs) {
    using mttest::check;
    const auto table = [&](const std::vector<Composed>& ss) {
        mttest::Table t;
        for (const auto& s : ss) recordPair(t, s);
        applyExemptions(t, ss, kExemptions, kExemptionCount);
        return t;
    };
    const auto problems = [&](const std::vector<Composed>& ss) {
        return audit(table(ss), expectedRows(ss), kExemptions, kExemptionCount);
    };
    check(problems(songs).empty(), "the real songs pass the audit");
    // A pair whose tracks all hold: the first track with an exact equivariant row (jazz bass, techno bass).
    const auto find = [&](const std::string& comp) -> std::pair<std::size_t, std::size_t> {
        for (std::size_t i = 0; i < songs.size(); ++i)
            for (std::size_t j = 0; j < songs[i].a.tracks.size(); ++j)
                if (songs[i].pair.id + " / " + songs[i].a.tracks[j].name == comp) return {i, j};
        return {songs.size(), 0};
    };
    const auto [pi, ti] = find("jazz_up3 / bass");
    if (pi == songs.size()) {
        check(false, "planted: the holding row jazz_up3 / bass is not in the pairs");
        return;
    }
    {  // 1. a pitch moved by the wrong amount
        auto ss = songs;
        ss[pi].b.tracks[ti].notes.front().pitch += 1;
        check(mentions(problems(ss), "unexplained"), "planted: a pitch moved by the wrong amount is refused");
    }
    {  // 2. a moved onset
        auto ss = songs;
        ss[pi].b.tracks[ti].notes.front().start += 10;
        check(mentions(problems(ss), "unexplained"), "planted: a moved onset is refused");
    }
    {  // 3. a drum note moved with the key
        auto ss = songs;
        bool planted = false;
        for (auto& tr : ss[pi].b.tracks)
            if (isDrumTrack(tr) && !tr.notes.empty() && !planted) {
                tr.notes.front().pitch += ss[pi].pair.shift;
                planted = true;
            }
        check(planted && mentions(problems(ss), kDrums), "planted: a drum note moved with the key is refused");
    }
    {  // 4. a guitar note at 77 in key B
        auto ss = songs;
        const auto [gi, gj] = find("rock_down5 / guitar");
        bool planted = gi < ss.size() && !ss[gi].b.tracks[gj].notes.empty();
        if (planted) ss[gi].b.tracks[gj].notes.front().pitch = 77;
        check(planted && mentions(problems(ss), kGuitar), "planted: a guitar note at 77 in key B is refused");
        mttest::check(!guitarMismatch({}, &ss[gi].b.tracks[gj].notes).empty(), "planted: the guitar range refuses 77");
    }
    {  // 5. a missing track row
        mttest::Table t = table(songs);
        t.rows.erase(t.rows.begin());
        check(mentions(audit(t, expectedRows(songs), kExemptions, kExemptionCount), "rows, expected"),
              "planted: a missing track row is refused");
    }
    {  // 6. an exemption on a holding row
        std::vector<Exemption> more(std::begin(kExemptions), std::end(kExemptions));
        more.push_back({"jazz_up3 / bass", Bound::OctaveFold, kLane});
        mttest::Table t;
        for (const auto& s : songs) recordPair(t, s);
        applyExemptions(t, songs, more.data(), more.size());
        check(mentions(audit(t, expectedRows(songs), more.data(), more.size()), "stale exemption"),
              "planted: an exemption on a holding row is refused");
    }
    {  // bound checks refuse their faults
        const auto& tr = songs[pi].a.tracks[ti].notes;
        std::vector<Note> moved = tr;
        for (auto& n : moved) n.pitch += songs[pi].pair.shift + 12;
        check(boundViolation(Bound::OctaveFold, tr, moved, songs[pi].pair.shift, songs[pi].pair.b).empty(),
              "planted: an octave-folded copy passes octave_fold");
        moved.front().pitch += 1;
        check(!boundViolation(Bound::OctaveFold, tr, moved, songs[pi].pair.shift, songs[pi].pair.b).empty(),
              "planted: a wrong pitch class is refused by octave_fold");
        std::vector<Note> chromatic = {tr.front()};
        chromatic.front().pitch = songs[pi].pair.b.tonic + 61;  // the raised tonic, outside the major key and the moved notes
        bool inMoved = false;
        for (const auto& n : tr) inMoved = inMoved || theory::pc(n.pitch + songs[pi].pair.shift) == theory::pc(chromatic.front().pitch);
        check(inMoved || !boundViolation(Bound::InMovedKey, tr, chromatic, songs[pi].pair.shift, songs[pi].pair.b).empty(),
              "planted: a note outside the moved key is refused by in_moved_key");
    }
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
    std::vector<Composed> songs;
    for (const Pair& p : pairs.value()) {
        auto sa = compose(p, p.a), sb = compose(p, p.b);
        if (!sa.ok() || !sb.ok()) {
            std::printf("FAIL %s: compose error %s\n", p.id.c_str(), (sa.ok() ? sb.error().code : sa.error().code).c_str());
            return 1;
        }
        songs.push_back({p, sa.value(), sb.value()});
    }
    mttest::Table t;
    t.suite = "song";
    t.inputs["pairs"] = static_cast<int>(songs.size());
    t.inputs["fixture"] = "tests/r6/metamorphic/song/pairs.json";
    t.inputs["guitar_range"] = "[40, 76]";
    for (const auto& s : songs) recordPair(t, s);
    applyExemptions(t, songs, kExemptions, std::size(kExemptions));
    for (const auto& e : kExemptions) {
        const auto key = std::make_pair(std::string(e.component), std::string(kEquivariant));
        if (!t.rows.count(key)) continue;
        const auto& ex = t.rows[key].exemption;
        std::printf("exemption %s %s: bound %s - %s\n", e.component, boundText(e.bound).c_str(),
                    ex.isNull() ? "not applied" : ex["bound_verdict"].asString().c_str(), e.reason);
    }
    for (const auto& problem : audit(t, expectedRows(songs), kExemptions, std::size(kExemptions))) mttest::check(false, problem);
    mttest::check(std::size(kExemptions) == kExemptionCount, "exemption table size");
    if (!write) plantedSelfTests(songs);
    return mttest::finish("r6_mt_song_check", t, argv[2], write);
}
