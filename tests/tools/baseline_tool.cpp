// MG-141: frozen round-1 musical benchmark baseline (Qt-free; links mg_core only).
//   baseline_tool generate <repo>   write tests/regression/benchmarks/round1-baseline.json (first time, from the baseline build)
//   baseline_tool check <repo>      regenerate restricted to the frozen identifier lists and compare exactly
// Values are formatted as fixed 6-decimal strings so Debug and Release output is byte-identical.
#include "mg_test_main.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/midi/smf.h"

using namespace mg;

namespace {
constexpr std::uint64_t kSeeds[] = {2026, 7, 99};
const char* kRel = "/tests/regression/benchmarks/round1-baseline.json";

std::string fx(double v) {
    char b[64];
    std::snprintf(b, sizeof b, "%.6f", v);
    std::string s = b;
    return s == "-0.000000" ? "0.000000" : s;
}

Json songRecord(const Composition& c, const std::string& preset, std::uint64_t seed, const std::vector<std::string>& metricIds) {
    Json j = Json::object();
    j["preset"] = preset;
    j["seed"] = static_cast<std::int64_t>(seed);
    // Historical fingerprint: the frozen round-1 baseline pins SMF export version 1 bytes.
    auto bytes = midi::writeSmf(midi::compositionToSmf(c, midi::SmfExportVersion::V1));
    j["midi_sha256"] = sha256Hex(bytes);
    const auto endPos = c.timeMap.tickToBar(c.endTick());
    j["bars"] = static_cast<std::int64_t>(endPos.bar + (endPos.tickInBar > 0 ? 1 : 0));
    Json roles = Json::object();
    for (const auto& t : c.tracks) roles[roleName(t.role)] = static_cast<std::int64_t>(t.notes.size());
    j["notes_by_role"] = roles;
    auto ms = analysis::computeMetrics(c);
    std::map<std::string, const analysis::MetricResult*> by;
    for (const auto& m : ms) by[m.id] = &m;
    Json mj = Json::object();
    for (const auto& id : metricIds) {
        auto it = by.find(id);
        mj[id] = it == by.end() ? std::string("missing") : (it->second->unknown ? std::string("unknown") : fx(it->second->value));
    }
    j["metrics"] = mj;
    auto prof = analysis::weightProfileFor(preset);
    auto cs = analysis::compositeScore(ms, prof ? prof.value() : analysis::WeightProfile{});
    j["composite"] = fx(cs.score);
    j["coverage"] = fx(cs.coverage);
    return j;
}

Json strategyRecord(const gen::StrategyInfo& s) {
    const auto& reg = gen::GeneratorRegistry::builtin();
    Json j = Json::object();
    j["id"] = s.id;
    j["role"] = s.roles.empty() ? std::string("any") : roleName(s.roles.front());
    auto out = reg.run(s.id, gen::catalogFixtureInput(s), RandomStream(gen::kCatalogFixtureSeed));
    if (!out) { j["error"] = out.error().code; return j; }
    auto notes = out.value();
    std::sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    j["fingerprint"] = gen::catalogFingerprint(out.value());
    j["notes"] = static_cast<std::int64_t>(notes.size());
    Json pc = Json::array(), ioi = Json::array();
    std::vector<std::int64_t> pch(12, 0), ih(8, 0);
    int lo = 128, hi = -1;
    double intervalSum = 0;
    int intervals = 0;
    const Tick edges[] = {60, 120, 240, 480, 960, 1920, 3840};
    for (std::size_t i = 0; i < notes.size(); ++i) {
        pch[static_cast<std::size_t>(notes[i].pitch % 12)]++;
        lo = std::min(lo, notes[i].pitch);
        hi = std::max(hi, notes[i].pitch);
        if (i > 0 && notes[i].start > notes[i - 1].start) {
            Tick d = notes[i].start - notes[i - 1].start;
            std::size_t b = 7;
            for (std::size_t e = 0; e < 7; ++e) if (d <= edges[e]) { b = e; break; }
            ih[b]++;
            intervalSum += std::abs(notes[i].pitch - notes[i - 1].pitch);
            ++intervals;
        }
    }
    for (auto v : pch) pc.push(v);
    for (auto v : ih) ioi.push(v);
    j["pc_hist"] = pc;
    j["ioi_hist"] = ioi;
    j["pitch_min"] = static_cast<std::int64_t>(notes.empty() ? 0 : lo);
    j["pitch_max"] = static_cast<std::int64_t>(notes.empty() ? 0 : hi);
    j["mean_abs_interval"] = fx(intervals ? intervalSum / intervals : 0.0);
    return j;
}

Json build(const std::vector<std::string>& presets, const std::vector<std::string>& metricIds, const std::vector<std::string>& strategyIds) {
    Json root = Json::object();
    root["schema"] = "midigenesis.benchmark-baseline";
    root["version"] = static_cast<std::int64_t>(1);
    root["snapshot"] = "6de8bf2";
    Json seeds = Json::array();
    for (auto s : kSeeds) seeds.push(static_cast<std::int64_t>(s));
    root["seeds"] = seeds;
    Json pj = Json::array(), mj = Json::array(), sj = Json::array();
    for (auto& p : presets) pj.push(p);
    for (auto& m : metricIds) mj.push(m);
    for (auto& s : strategyIds) sj.push(s);
    root["preset_ids"] = pj;
    root["metric_ids"] = mj;
    root["strategy_ids"] = sj;
    // Metric categories for the audit (taken from a computed song so names come from the engine).
    Json cats = Json::object();
    Json songs = Json::array();
    for (const auto& p : presets) {
        for (auto seed : kSeeds) {
            gen::ComposeRequest r;
            r.preset = p;
            r.seed = seed;
            r.themeBelowEntryEnergy = true;  // the frozen songs were made before MG-3844
            auto c = gen::composeSong(r);
            if (!c) { std::fprintf(stderr, "compose %s/%llu failed: %s\n", p.c_str(), static_cast<unsigned long long>(seed), c.error().message.c_str()); std::exit(2); }
            songs.push(songRecord(c.value(), p, seed, metricIds));
            if (cats.asObject().empty())
                for (const auto& m : analysis::computeMetrics(c.value())) cats[m.id] = analysis::categoryName(m.category);
        }
    }
    Json catsFiltered = Json::object();
    for (auto& m : metricIds) catsFiltered[m] = cats[m].isNull() ? Json(std::string("missing")) : cats[m];
    root["metric_categories"] = catsFiltered;
    root["songs"] = songs;
    gen::ComposeRequest ref;
    ref.preset = "progressive_trance";
    ref.tempo = 128;
    ref.key = KeySignature{2, "minor"};
    ref.seed = 2026;
    ref.themeBelowEntryEnergy = true;
    auto rc = gen::composeSong(ref);
    if (!rc) { std::fprintf(stderr, "reference compose failed\n"); std::exit(2); }
    root["reference"] = songRecord(rc.value(), "progressive_trance", 2026, metricIds);
    Json strats = Json::array();
    const auto& reg = gen::GeneratorRegistry::builtin();
    std::map<std::string, gen::StrategyInfo> infos;
    for (const auto& s : reg.list(true)) infos[s.id] = s;
    for (const auto& id : strategyIds) {
        auto it = infos.find(id);
        if (it == infos.end()) { Json miss = Json::object(); miss["id"] = id; miss["error"] = "missing"; strats.push(miss); continue; }
        strats.push(strategyRecord(it->second));
    }
    root["strategies"] = strats;
    return root;
}

std::vector<std::string> strings(const Json& a) {
    std::vector<std::string> v;
    for (const auto& x : a.asArray()) v.push_back(x.asString());
    return v;
}

// MG-1108: a recorded engine version change (tests/regression/benchmarks/engine-version-changes.json) names each
// baseline value it moves with its committed (old) and regenerated (new) value; such a value is reported as CHANGED
// with its change id, not as a difference. Anything else that moves is still a DIFF. The frozen file is never edited.
struct Recorded { std::string id, oldDump, newDump; };
std::map<std::string, Recorded> recordedChanges(const std::string& repo) {
    std::map<std::string, Recorded> out;
    auto t = readText(repo + "/tests/regression/benchmarks/engine-version-changes.json");
    if (!t) return out;
    auto j = Json::parse(t.value());
    if (!j) return out;
    for (const auto& c : j.value()["changes"].asArray())
        for (const auto& [path, v] : c["round1_baseline"].asObject()) out[path] = {c["id"].asString(), v["old"].dump(), v["new"].dump()};
    return out;
}

void diff(const Json& want, const Json& got, const std::string& path, int& n, int& recorded, const std::map<std::string, Recorded>& rec) {
    if (want.dump() == got.dump()) return;
    if (want.isObject() && got.isObject()) {
        std::set<std::string> keys;
        for (auto& [k, v] : want.asObject()) keys.insert(k);
        for (auto& [k, v] : got.asObject()) keys.insert(k);
        for (auto& k : keys) diff(want[k], got[k], path.empty() ? k : path + "." + k, n, recorded, rec);
        return;
    }
    if (want.isArray() && got.isArray() && want.asArray().size() == got.asArray().size()) {
        for (std::size_t i = 0; i < want.asArray().size(); ++i) diff(want.asArray()[i], got.asArray()[i], path + "[" + std::to_string(i) + "]", n, recorded, rec);
        return;
    }
    if (auto it = rec.find(path); it != rec.end() && it->second.oldDump == want.dump() && it->second.newDump == got.dump()) {
        std::printf("CHANGED %s (%s)\n", path.c_str(), it->second.id.c_str());
        ++recorded;
        return;
    }
    std::printf("DIFF %s: committed %s, now %s\n", path.c_str(), want.dump().c_str(), got.dump().c_str());
    ++n;
}
}  // namespace

MG_TEST_MAIN_ARGS(baseline_tool, int argc, char** argv) {
    if (argc != 3) { std::fprintf(stderr, "usage: baseline_tool generate|check <repo>\n"); return 2; }
    const std::string mode = argv[1], repo = argv[2];
    if (mode == "generate") {
        auto fixtures = readText(repo + "/tests/catalog/fixtures.json");
        if (!fixtures) { std::fprintf(stderr, "cannot read fixtures.json\n"); return 2; }
        auto fj = Json::parse(fixtures.value());
        if (!fj) { std::fprintf(stderr, "bad fixtures.json\n"); return 2; }
        std::vector<std::string> sids;
        for (auto& [k, v] : fj.value()["fixtures"].asObject()) sids.push_back(k);
        std::vector<std::string> presets;
        for (const auto& p : gen::genrePresets()) presets.push_back(p.id);
        gen::ComposeRequest probe;
        auto pc = gen::composeSong(probe);
        std::vector<std::string> mids;
        for (const auto& m : analysis::computeMetrics(pc.value())) mids.push_back(m.id);
        auto out = build(presets, mids, sids).dump(1) + "\n";
        auto st = writeTextAtomic(repo + kRel, out, false);
        if (!st) { std::fprintf(stderr, "write failed: %s\n", st.error().message.c_str()); return 2; }
        std::printf("wrote %s: %zu presets x %zu seeds, %zu metrics, %zu strategies\n", kRel, presets.size(), std::size(kSeeds), mids.size(), sids.size());
        return 0;
    }
    if (mode == "check") {
        auto cur = readText(repo + kRel);
        if (!cur) { std::fprintf(stderr, "cannot read %s\n", kRel); return 2; }
        auto want = Json::parse(cur.value());
        if (!want) { std::fprintf(stderr, "bad baseline json\n"); return 2; }
        auto got = build(strings(want.value()["preset_ids"]), strings(want.value()["metric_ids"]), strings(want.value()["strategy_ids"]));
        int n = 0, recorded = 0;
        diff(want.value(), got, "", n, recorded, recordedChanges(repo));
        if (n) { std::printf("%d baseline value(s) changed\n", n); return 1; }
        if (recorded) std::printf("%d value(s) moved by recorded engine version changes\n", recorded);
        std::printf("round-1 baseline unchanged%s (%zu songs + reference, %zu strategies)\n", recorded ? " apart from the recorded changes" : "",
                    got["songs"].asArray().size(), got["strategies"].asArray().size());
        return 0;
    }
    std::fprintf(stderr, "unknown mode\n");
    return 2;
}
