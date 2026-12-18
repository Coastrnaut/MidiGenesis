// MG-3643 recurrence by transposed sequence (catalogue engine seq_recurrence). Qt-free, offline, synthetic inputs only.
// Usage: seq_recurrence_check in_key | replay | fixtures ROOT
//   in_key    AC-1 on the catalogue fixture input: seeds 1..5, every parameter at min, default and max; every note in
//             the key and register, five-note statements, the cell has no zero interval and exactly `variety` distinct
//             sizes, every statement is the exact or the tonal transposition of the first.
//   replay    AC-3 deterministic replay: seeds 1..3 run twice and equal the pinned fingerprints.
//   fixtures  AC-2 on every *.notes file in tests/catalog/seq_recurrence and its research/ slot: bars 5..8 of the lead
//             are replaced by the engine (default parameters, seeds 1..5); the lane's melody.motif_recurrence rises and
//             melody.interval_entropy falls by at most 0.2, both from the engine's melody metrics on the lane's top line
//             (as CHART computes its lead terms).
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/theory/theory.h"

namespace {
using namespace mg;
using namespace mg::gen;
namespace fs = std::filesystem;

int failures = 0;
void fail(const std::string& what) {
    std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

const char* kId = "seq_recurrence";

const StrategyInfo& info() {
    static const StrategyInfo s = [] {
        for (const auto& x : GeneratorRegistry::builtin().list(true))
            if (x.id == kId) return x;
        return StrategyInfo{};
    }();
    return s;
}

std::vector<int> intervals(const std::vector<int>& p) {
    std::vector<int> v;
    for (std::size_t i = 1; i < p.size(); ++i) v.push_back(p[i] - p[i - 1]);
    return v;
}

int caseInKey() {
    if (info().id != kId) { std::printf("in_key: %s is not registered\n", kId); return 1; }
    int runs = 0, exactStatements = 0, tonalStatements = 0;
    std::vector<std::pair<std::string, double>> settings{{"", 0}};
    for (const auto& ps : info().params)
        for (double v : {ps.min, ps.def, ps.max}) settings.push_back({ps.name, v});
    for (const auto& [name, value] : settings)
        for (std::uint64_t seed = 1; seed <= 5; ++seed) {
            auto in = catalogFixtureInput(info());
            if (!name.empty()) in.params[name] = value;
            const std::string tag = (name.empty() ? std::string("defaults") : name + "=" + std::to_string(value)) + " seed " + std::to_string(seed);
            auto r = GeneratorRegistry::builtin().run(kId, in, RandomStream(seed));
            if (!r) { fail(tag + ": refused " + r.error().code); continue; }
            ++runs;
            auto p = in.params;
            for (const auto& ps : info().params) if (!p.count(ps.name)) p[ps.name] = ps.def;
            const int variety = static_cast<int>(p["variety"]);
            const Tick span = static_cast<Tick>(p["statement_beats"]) * in.ctx.beatTicks(0);
            const Tick t0 = in.ctx.barTick(in.startBar), t1 = in.ctx.barTick(in.startBar + in.bars);
            const auto scale = in.ctx.scale();
            std::map<Tick, std::vector<int>> statements;
            for (const auto& n : r.value()) {
                if (!theory::inScale(n.pitch, in.ctx.key.tonic, scale)) fail(tag + ": pitch " + std::to_string(n.pitch) + " out of key");
                if (n.pitch < in.low || n.pitch > in.high) fail(tag + ": pitch " + std::to_string(n.pitch) + " out of register");
                if (n.start < t0 || n.end() > t1 || n.duration <= 0) fail(tag + ": note outside the span");
                statements[(n.start - t0) / span].push_back(n.pitch);
            }
            if (statements.empty()) { fail(tag + ": no notes"); continue; }
            const auto& first = statements.begin()->second;
            if (first.size() != 5) { fail(tag + ": first statement has " + std::to_string(first.size()) + " notes"); continue; }
            const auto iv0 = intervals(first);
            std::set<int> sizes;
            for (int x : iv0) { sizes.insert(std::abs(x)); if (x == 0) fail(tag + ": zero interval in the cell"); }
            if (static_cast<int>(sizes.size()) != variety) fail(tag + ": cell has " + std::to_string(sizes.size()) + " sizes, want " + std::to_string(variety));
            std::vector<int> deg0;
            for (int x : first) deg0.push_back(theory::degreeOf(x, in.ctx.key.tonic, scale) + static_cast<int>(scale.intervals.size()) * ((x - in.ctx.key.tonic + 120) / 12));
            for (const auto& [idx, pitches] : statements) {
                if (pitches.size() != 5 && (idx + 1) * span <= t1 - t0) fail(tag + ": statement " + std::to_string(idx) + " has " + std::to_string(pitches.size()) + " notes");
                if (pitches.size() != 5) continue;
                if (intervals(pitches) == iv0) { ++exactStatements; continue; }
                std::vector<int> deg;
                for (int x : pitches) deg.push_back(theory::degreeOf(x, in.ctx.key.tonic, scale) + static_cast<int>(scale.intervals.size()) * ((x - in.ctx.key.tonic + 120) / 12));
                bool tonal = true;
                for (std::size_t i = 1; i < deg.size(); ++i) tonal = tonal && deg[i] - deg[0] == deg0[i] - deg0[0];
                if (!tonal) fail(tag + ": statement " + std::to_string(idx) + " is neither exact nor tonal");
                ++tonalStatements;
            }
        }
    std::printf("in_key: %d runs, %d exact and %d tonal statements, %d failures\n", runs, exactStatements, tonalStatements, failures);
    if (failures == 0) std::printf("seq_recurrence_check in_key: OK\n");
    return failures ? 1 : 0;
}

// Pinned fingerprints of the catalogue fixture input with default parameters (seeds 1, 2, 3).
const char* kPinned[] = {"bf883cfd52549273beda03038423b44b672ea5f906cbbf0446089f75502b621f", "e9bec82b73e78be505aba76a0da2abc743cd86d04e29a48dbddeb49a66233444",
                               "49aef6e1c3fcf945a5b826c7f2a66baa1cd94846fb389c698105fc82cfb816b5"};

int caseReplay() {
    if (info().id != kId) { std::printf("replay: %s is not registered\n", kId); return 1; }
    for (std::uint64_t seed = 1; seed <= 3; ++seed) {
        const auto in = catalogFixtureInput(info());
        auto a = GeneratorRegistry::builtin().run(kId, in, RandomStream(seed));
        auto b = GeneratorRegistry::builtin().run(kId, in, RandomStream(seed));
        if (!a || !b) { fail("replay seed " + std::to_string(seed) + ": refused"); continue; }
        const auto fa = catalogFingerprint(a.value()), fb = catalogFingerprint(b.value());
        std::printf("replay seed %llu: %s\n", static_cast<unsigned long long>(seed), fa.c_str());
        if (fa != fb) fail("replay seed " + std::to_string(seed) + ": two runs differ");
        if (fa != kPinned[seed - 1]) fail("replay seed " + std::to_string(seed) + ": differs from the pinned fingerprint");
    }
    if (failures == 0) std::printf("seq_recurrence_check replay: OK\n");
    return failures ? 1 : 0;
}

bool readNotes(const fs::path& p, std::vector<Note>& out) {
    std::ifstream f(p);
    if (!f) return false;
    std::string line;
    while (std::getline(f, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream s(line);
        Note n;
        if (!(s >> n.start >> n.duration >> n.pitch >> n.velocity)) return false;
        out.push_back(n);
    }
    return !out.empty();
}

// CHART's lead line: the highest note at each onset (chart_analysis topLine), then the engine's melody metrics.
std::pair<double, double> leadTerms(const Context& ctx, std::vector<Note> notes) {
    std::map<Tick, Note> top;
    for (const auto& n : notes) {
        auto [it, added] = top.emplace(n.start, n);
        if (!added && it->second.pitch < n.pitch) it->second = n;
    }
    Composition c;
    c.timeMap = ctx.timeMap;
    c.key = ctx.key;
    c.chords = ctx.chords;
    Track t;
    t.name = "LEAD";
    t.role = TrackRole::Lead;
    for (const auto& [_, n] : top) t.notes.push_back(n);
    c.tracks = {t};
    double rec = -1, ent = -1;
    for (const auto& m : analysis::computeMetrics(c)) {
        if (m.id == "melody.motif_recurrence" && !m.unknown) rec = m.value;
        if (m.id == "melody.interval_entropy" && !m.unknown) ent = m.value;
    }
    return {rec, ent};
}

int caseFixtures(const std::string& root) {
    if (info().id != kId) { std::printf("fixtures: %s is not registered\n", kId); return 1; }
    const fs::path dir = fs::path(root) / "tests/catalog/seq_recurrence";
    std::vector<fs::path> files;
    for (const auto& sub : {dir, dir / "research"})
        if (fs::is_directory(sub))
            for (const auto& e : fs::directory_iterator(sub))
                if (e.path().extension() == ".notes") files.push_back(e.path());
    std::stable_sort(files.begin(), files.end());
    if (files.empty()) { std::printf("fixtures: no *.notes under %s\n", dir.string().c_str()); return 1; }
    int cases = 0;
    double minGain = 1e9, maxDrop = -1e9;
    for (const auto& file : files) {
        std::vector<Note> lead;
        if (!readNotes(file, lead)) { fail(file.filename().string() + ": unreadable"); continue; }
        auto in = catalogFixtureInput(info());
        in.startBar = 4;
        in.bars = 4;
        const Tick w0 = in.ctx.barTick(4), w1 = in.ctx.barTick(8);
        const auto before = leadTerms(in.ctx, lead);
        for (std::uint64_t seed = 1; seed <= 5; ++seed) {
            auto r = GeneratorRegistry::builtin().run(kId, in, RandomStream(seed));
            const std::string tag = file.filename().string() + " seed " + std::to_string(seed);
            if (!r) { fail(tag + ": refused " + r.error().code); continue; }
            std::vector<Note> edited;
            for (auto n : lead) {
                if (n.start >= w0) continue;
                n.duration = std::min(n.duration, w0 - n.start);
                edited.push_back(n);
            }
            edited.insert(edited.end(), r.value().begin(), r.value().end());
            (void)w1;
            const auto after = leadTerms(in.ctx, edited);
            const double gain = after.first - before.first, drop = before.second - after.second;
            minGain = std::min(minGain, gain);
            maxDrop = std::max(maxDrop, drop);
            ++cases;
            std::printf("%s: recurrence %.4f -> %.4f (gain %+.4f), entropy %.4f -> %.4f (drop %+.4f)\n", tag.c_str(), before.first, after.first, gain,
                        before.second, after.second, drop);
            if (!(gain > 0)) fail(tag + ": recurrence did not rise");
            if (!(drop <= 0.2)) fail(tag + ": interval entropy fell by more than 0.2");
        }
    }
    std::printf("fixtures: %d cases on %zu files, min recurrence gain %+.4f, max entropy drop %+.4f, %d failures\n", cases, files.size(), minGain, maxDrop,
                failures);
    if (failures == 0) std::printf("seq_recurrence_check fixtures: OK\n");
    return failures ? 1 : 0;
}

int usage() {
    std::fprintf(stderr, "usage: seq_recurrence_check in_key | replay | fixtures ROOT\n");
    return 2;
}
}  // namespace

MG_TEST_MAIN_ARGS(seq_recurrence_check, int argc, char** argv) {
    if (argc < 2) return usage();
    const std::string cmd = argv[1];
    if (cmd == "in_key" && argc == 2) return caseInKey();
    if (cmd == "replay" && argc == 2) return caseReplay();
    if (cmd == "fixtures" && argc == 3) return caseFixtures(argv[2]);
    return usage();
}
