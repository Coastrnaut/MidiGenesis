// MG-687 (R6-019): all-voices fingerprints. Voice split rules (duplicate pitch, zero duration, varying counts, the 8+8
// cap, identical lines once); the default (top) fingerprint equals a frozen copy of the pre-feature skyline rule on the 24
// MG-675 golden input songs (units, occurrence track/start/end/note ids); all mode is a superset of top mode; one note
// per onset gives equal fingerprints in both modes; a shared accompaniment under different top lines is more similar in
// all mode; batch diversity uses exactly the fingerprints of the chosen mode; determinism. Qt-free; every preset.
// Usage: r6_all_voices_fingerprint_check <tests/fixtures> <tests/r6/transforms/labels>; prints "r6_all_voices_fingerprint_check: OK".
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/diversity.h"
#include "midigenesis/analysis/motif_search.h"
#include "midigenesis/analysis/transform_suite.h"
#include "midigenesis/core/json.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;
namespace fs = std::filesystem;

namespace {

constexpr std::uint64_t kCompileSeed = 20261203;

std::string readFile(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

std::optional<Composition> compileSong(const fs::path& p) {
    auto r = mgl::parseAny(readFile(p));
    if (!r.ok()) return std::nullopt;
    mgl::CompileOptions o;
    o.seed = kCompileSeed;
    auto c = mgl::compile(*r.document, o);
    if (!c.ok()) return std::nullopt;
    return *c.composition;
}

// ---- Frozen copy of the pre-feature (MG-270) rule: per pitched track the highest note per onset. ----
struct FrozenOcc {
    int track;
    Tick start, end;
    std::vector<StableId> ids;
    bool operator==(const FrozenOcc&) const = default;
};
std::map<FingerprintUnit, std::vector<FrozenOcc>> frozenFingerprint(const Composition& c, int unitSteps) {
    std::map<FingerprintUnit, std::vector<FrozenOcc>> units;
    const std::size_t k = static_cast<std::size_t>(unitSteps);
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        const Track& t = c.tracks[ti];
        if (t.role == TrackRole::Drums || t.role == TrackRole::Percussion) continue;
        std::map<Tick, Note> top;
        for (const auto& n : t.notes) {
            if (n.duration <= 0) continue;
            auto it = top.find(n.start);
            if (it == top.end() || n.pitch > it->second.pitch) top[n.start] = n;
        }
        std::vector<Note> line;
        for (auto& [tick, n] : top) line.push_back(n);
        if (line.size() < k + 2) continue;
        std::vector<FingerprintStep> steps;
        for (std::size_t i = 2; i < line.size(); ++i) {
            double ratio = double(line[i].start - line[i - 1].start) / double(line[i - 1].start - line[i - 2].start);
            int rhythm = std::clamp(static_cast<int>(std::lround(2.0 * std::log2(ratio))), -6, 6);
            steps.push_back({std::clamp(line[i].pitch - line[i - 1].pitch, -12, 12), rhythm});
        }
        for (std::size_t j = 0; j + k <= steps.size(); ++j) {
            FingerprintUnit u(steps.begin() + static_cast<std::ptrdiff_t>(j), steps.begin() + static_cast<std::ptrdiff_t>(j + k));
            FrozenOcc o{static_cast<int>(ti), line[j].start, 0, {}};
            for (std::size_t n = j; n < j + k + 2; ++n) {
                o.ids.push_back(line[n].id);
                o.end = std::max(o.end, line[n].end());
            }
            units[u].push_back(o);
        }
    }
    return units;
}

bool equalsFrozen(const InvariantFingerprint& f, const std::map<FingerprintUnit, std::vector<FrozenOcc>>& z) {
    if (f.units.size() != z.size()) return false;
    for (const auto& [u, occ] : f.units) {
        auto it = z.find(u);
        if (it == z.end() || it->second.size() != occ.size()) return false;
        for (std::size_t i = 0; i < occ.size(); ++i) {
            const FrozenOcc o{occ[i].track, occ[i].start, occ[i].end, occ[i].noteIds};
            if (!(o == it->second[i]) || occ[i].voice != "top1") return false;
        }
    }
    return true;
}

bool sameFingerprint(const InvariantFingerprint& a, const InvariantFingerprint& b) {
    if (a.units.size() != b.units.size()) return false;
    for (auto ia = a.units.begin(), ib = b.units.begin(); ia != a.units.end(); ++ia, ++ib) {
        if (ia->first != ib->first || ia->second.size() != ib->second.size()) return false;
        for (std::size_t i = 0; i < ia->second.size(); ++i) {
            const auto &x = ia->second[i], &y = ib->second[i];
            if (x.track != y.track || x.start != y.start || x.end != y.end || x.noteIds != y.noteIds || x.voice != y.voice) return false;
        }
    }
    return true;
}

Note mk(Tick s, Tick d, int p, StableId id) {
    Note n;
    n.start = s;
    n.duration = d;
    n.pitch = p;
    n.velocity = 90;
    n.id = id;
    return n;
}

std::vector<std::string> labels(const std::vector<VoiceLine>& v) {
    std::vector<std::string> out;
    for (const auto& l : v) out.push_back(l.label);
    return out;
}

// A song with a LEAD and a three-voice PAD: the PAD's top voice follows `topLine` + 12, its middle voice the shared line,
// its bottom voice holds 36. The LEAD plays `topLine`.
Composition padSong(const std::vector<int>& topLine) {
    const std::vector<int> shared = {60, 62, 64, 59, 57, 60, 65, 64, 62, 60, 59, 57, 55, 57, 59, 60};
    const std::vector<Tick> dur = {480, 240, 240, 960, 480, 480, 240, 240, 480, 480, 960, 240, 240, 480, 480, 960};
    Composition c;
    c.timeMap.setMeter(0, 4, 4);
    c.timeMap.setTempo(0, 120);
    Track lead, pad;
    lead.id = c.allocateId();
    lead.name = "LEAD";
    lead.role = TrackRole::Lead;
    lead.channel = 0;
    pad.id = c.allocateId();
    pad.name = "PAD";
    pad.role = TrackRole::Pad;
    pad.channel = 1;
    Tick t = 0;
    for (std::size_t i = 0; i < shared.size(); ++i) {
        lead.notes.push_back(mk(t, dur[i], topLine[i], c.allocateId()));
        pad.notes.push_back(mk(t, dur[i], topLine[i] + 12, c.allocateId()));
        pad.notes.push_back(mk(t, dur[i], shared[i], c.allocateId()));
        pad.notes.push_back(mk(t, dur[i], 36, c.allocateId()));
        t += dur[i];
    }
    c.tracks = {lead, pad};
    return c;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_all_voices_fingerprint_check, int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: r6_all_voices_fingerprint_check <tests/fixtures> <labels dir>\n");
        return 2;
    }
    const fs::path fixtures = argv[1];
    const fs::path labelsDir = argv[2];

    // ---- voice split rules (FR-001) ----
    {
        Track t;
        t.role = TrackRole::Pad;
        t.notes = {mk(0, 480, 60, 1), mk(0, 480, 64, 2), mk(0, 480, 67, 3), mk(0, 480, 64, 4), mk(480, 480, 62, 5),
                   mk(960, 0, 70, 6), mk(960, 480, 65, 7)};
        const auto v = voiceLines(t);
        CHECK((labels(v) == std::vector<std::string>{"top1", "top2", "top3", "bottom1", "bottom3"}));
        CHECK(v[0].notes.size() == 3 && v[0].notes[0].id == 3 && v[0].notes[1].id == 5 && v[0].notes[2].id == 7);  // skyline; 0-dur ignored
        CHECK(v[1].notes.size() == 1 && v[1].notes[0].id == 2);  // duplicate pitch 64 counted once, first note kept
        CHECK(v[3].notes.size() == 3 && v[3].notes[0].id == 1 && v[3].notes[1].id == 5 && v[3].notes[2].id == 7);
        CHECK(v[4].order == kMaxVoiceRanks + 2);
        Track cluster;
        cluster.role = TrackRole::Pad;
        for (int i = 0; i < 10; ++i) cluster.notes.push_back(mk(0, 480, 60 + i, static_cast<StableId>(i + 1)));
        const auto cv = voiceLines(cluster);
        CHECK(cv.size() == 10);  // top1..top8 plus bottom1, bottom2 (bottom3..bottom8 equal top8..top3)
        CHECK(cv.back().label == "bottom2" && cv.back().notes[0].pitch == 61);
        Track mono;
        mono.role = TrackRole::Lead;
        mono.notes = {mk(0, 240, 60, 1), mk(240, 240, 62, 2)};
        CHECK(labels(voiceLines(mono)) == std::vector<std::string>{"top1"});
        std::printf("voice split rules OK\n");
    }

    // ---- top mode unchanged on the 24 golden input songs; all mode superset (FR-006, FR-007) ----
    std::vector<fs::path> files;
    for (const auto& e : fs::directory_iterator(labelsDir))
        if (e.path().extension() == ".json") files.push_back(e.path());
    std::sort(files.begin(), files.end());
    CHECK(files.size() == 24);
    std::vector<NamedComposition> songs;
    std::size_t topUnits = 0, allUnits = 0;
    for (const auto& f : files) {
        const auto set = Json::parse(readFile(f));
        CHECK_MSG(set.ok(), f.string());
        const std::string songId = set.value()["song"].asString();
        const auto input = compileSong(fixtures.parent_path().parent_path() / set.value()["song_file"].asString());
        CHECK_MSG(input.has_value(), songId);
        CHECK_MSG(compositionSha256(*input) == set.value()["input_sha256"].asString(), songId);
        const auto top = invariantFingerprint(*input);
        CHECK_MSG(equalsFrozen(top, frozenFingerprint(*input, 4)), songId + " default fingerprint differs from the pre-feature rule");
        CHECK_MSG(equalsFrozen(invariantFingerprint(*input, 3, FingerprintVoices::Top), frozenFingerprint(*input, 3)), songId);
        const auto all = invariantFingerprint(*input, 4, FingerprintVoices::All);
        for (const auto& [u, occ] : top.units) {
            auto it = all.units.find(u);
            CHECK_MSG(it != all.units.end(), songId + " all mode lost a top unit");
            for (const auto& o : occ)
                CHECK_MSG(std::any_of(it->second.begin(), it->second.end(), [&](const UnitOccurrence& x) {
                              return x.track == o.track && x.start == o.start && x.noteIds == o.noteIds; }),
                          songId + " all mode lost a top occurrence");
        }
        CHECK(all.units.size() >= top.units.size());
        // Determinism.
        CHECK_MSG(sameFingerprint(invariantFingerprint(*input, 4, FingerprintVoices::All), all), songId + " rerun differs");
        topUnits += top.units.size();
        allUnits += all.units.size();
        songs.push_back({songId, *input});
    }
    std::printf("24 golden songs: top mode equals the pre-feature rule; units top %zu, all %zu\n", topUnits, allUnits);
    CHECK(allUnits > topUnits);

    // ---- monophonic tracks: both modes equal (US3 scenario 3) ----
    {
        Composition c;
        Track lead;
        lead.id = c.allocateId();
        lead.role = TrackRole::Lead;
        const std::vector<int> p = {60, 62, 64, 65, 67, 65, 64, 62, 60, 67, 72};
        for (std::size_t i = 0; i < p.size(); ++i) lead.notes.push_back(mk(static_cast<Tick>(i) * 240 + (i % 3 == 0 ? 0 : 120), 120, p[i], c.allocateId()));
        c.tracks.push_back(lead);
        const auto a = invariantFingerprint(c), b = invariantFingerprint(c, 4, FingerprintVoices::All);
        CHECK(!a.empty());
        CHECK(a.units.size() == b.units.size());
        for (const auto& [u, occ] : a.units) {
            CHECK(b.units.count(u) == 1 && b.units.at(u).size() == occ.size());
            for (std::size_t i = 0; i < occ.size(); ++i) CHECK(b.units.at(u)[i].noteIds == occ[i].noteIds && b.units.at(u)[i].voice == "top1");
        }
    }

    // ---- shared accompaniment: all mode more similar; batch uses the same fingerprints (FR-008) ----
    {
        const Composition a = padSong({72, 74, 76, 77, 79, 77, 76, 74, 72, 71, 72, 74, 76, 74, 72, 71});
        const Composition b = padSong({67, 71, 74, 79, 78, 74, 71, 69, 67, 76, 72, 69, 66, 64, 69, 72});
        const double simTop = compareFingerprints(invariantFingerprint(a), invariantFingerprint(b)).similarity;
        const auto fa = invariantFingerprint(a, 4, FingerprintVoices::All), fb = invariantFingerprint(b, 4, FingerprintVoices::All);
        const double simAll = compareFingerprints(fa, fb).similarity;
        std::printf("shared accompaniment: similarity top %.4f, all %.4f\n", simTop, simAll);
        CHECK(simAll > simTop);
        bool middleNamed = false;
        for (const auto& m : compareFingerprints(fa, fb).matches)
            for (const auto& o : m.inA) middleNamed = middleNamed || o.voice == "top2";
        CHECK(middleNamed);
        std::vector<NamedComposition> batch = {{"a", a}, {"b", b}};
        DiversityOptions all;
        all.voices = FingerprintVoices::All;
        auto ra = analyzeBatchDiversity(batch, {}, all);
        auto rt = analyzeBatchDiversity(batch, {});
        CHECK(ra.ok() && rt.ok());
        CHECK(ra->similarity[0][1] == simAll && rt->similarity[0][1] == simTop);
        CHECK(ra->items[0].units == fa.units.size());
        CHECK(std::string(fingerprintVoicesName(FingerprintVoices::All)) == "all" && std::string(fingerprintVoicesName(FingerprintVoices::Top)) == "top");
        // Golden songs batch: every pairwise similarity is the comparison of the two fingerprints of the mode.
        std::vector<NamedComposition> few(songs.begin(), songs.begin() + 4);
        auto rg = analyzeBatchDiversity(few, {}, all);
        CHECK(rg.ok());
        for (std::size_t i = 0; i < few.size(); ++i)
            for (std::size_t j = 0; j < few.size(); ++j) {
                const auto ci = compareFingerprints(invariantFingerprint(few[i].second, 4, FingerprintVoices::All),
                                                    invariantFingerprint(few[j].second, 4, FingerprintVoices::All));
                CHECK(ci.known && rg->similarity[i][j] == ci.similarity);
            }
    }
    std::printf("r6_all_voices_fingerprint_check: OK\n");
    return 0;
}
