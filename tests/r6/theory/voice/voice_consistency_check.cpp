// MG-742 (R6-216) core.r6_theory_voice_consistency (spec US2, SC-003, SC-004): the metric reading of the four voice.*
// rate metrics traces each value to located metric findings on the 24 plan item 004 songs.
//   <songs dir> <baseline file>                  check;
//   <songs dir> <baseline file> --write-baseline  writes the six voice.* values of every song (raw and normalized
//                                                with 17 significant digits, known/unknown, reason) from the code as it
//                                                is (run once before any source change; committed).
// Check: per song and rate metric, unknown iff observations 0, else double(findings + counted places, MG-4190) / double(observations) == raw
// exactly (findings marked by_part, MG-5031, are outside the formula and left out of the sum); no metric finding carries a vl.* rule id and every one has scope "metric"; every finding's witness is
// re-derived from the song at its tick (which must be an onset); coverage floor; the six values equal the baseline;
// perturbations (remove a finding, add an observation, relabel a finding, shift a finding by one tick) are detected;
// determinism. Qt-free, offline; every preset.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/json.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/theory/checkers.h"

namespace {
using namespace mg;
namespace fs = std::filesystem;

constexpr std::uint64_t kCompileSeed = 20261203;

const std::vector<std::string> kSix = {"voice.assignment_cost", "voice.outer_contrary_motion", "voice.crossing_rate",
                                       "voice.spacing_wide_rate", "voice.unresolved_tendency", "voice.parallel_perfect_rate"};
const std::map<std::string, std::vector<std::string>> kRateRules = {
    {"voice.parallel_perfect_rate", {"metric.voice.parallel_fifths", "metric.voice.parallel_octaves_unisons"}},
    {"voice.crossing_rate", {"metric.voice.crossing"}},
    {"voice.spacing_wide_rate", {"metric.voice.spacing_wide"}},
    {"voice.unresolved_tendency", {"metric.voice.unresolved_leading_tone", "metric.voice.unresolved_seventh"}}};

std::string readText(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

std::string g17(double v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.17g", v);
    return buf;
}

int failures = 0;
void fail(const std::string& what) {
    if (failures < 60) std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

std::map<std::string, analysis::MetricValue> voiceValues(const Composition& c) {
    std::map<std::string, analysis::MetricValue> out;
    for (auto& v : analysis::computeAllMetrics(c))
        if (v.id.rfind("voice.", 0) == 0) out[v.id] = v;
    return out;
}

// Comparison of one song's metric report with its metric values; returns the number of disagreements.
int compareCounts(const std::string& song, const theory::MetricReport& r,
                  const std::map<std::string, analysis::MetricValue>& vals, bool print) {
    int bad = 0;
    for (const auto& [metric, rules] : kRateRules) {
        std::size_t n = 0;
        for (const auto& f : r.findings)
            if (std::find(rules.begin(), rules.end(), f.ruleId) != rules.end()) {
                if (!f.witness["by_part"].asBool(false)) ++n;  // MG-5031: found by part, not counted by the formula
                if (f.metric != metric) { ++bad; if (print) fail(song + ": finding " + f.ruleId + " names metric " + f.metric); }
            }
        // MG-4190: a counted place (crossed parts, a repeated leading tone) is counted by the version-1 formula but
        // not reported; (findings + counted) / observations == raw.
        for (const auto& cp : r.counted)
            if (std::find(rules.begin(), rules.end(), cp.finding.ruleId) != rules.end()) {
                ++n;
                if (cp.finding.metric != metric) { ++bad; if (print) fail(song + ": counted " + cp.finding.ruleId + " names metric " + cp.finding.metric); }
            }
        auto obsIt = r.observations.find(metric);
        const std::size_t obs = obsIt == r.observations.end() ? 0 : obsIt->second;
        auto vIt = vals.find(metric);
        if (vIt == vals.end()) { ++bad; if (print) fail(song + ": metric " + metric + " missing"); continue; }
        const auto& v = vIt->second;
        if (obs == 0) {
            if (!v.unknown || n != 0) { ++bad; if (print) fail(song + ": " + metric + " observations 0 but metric known or findings present"); }
        } else if (v.unknown || double(n) / double(obs) != v.raw) {
            ++bad;
            if (print) fail(song + ": " + metric + " raw " + g17(v.raw) + " != findings/observations " + std::to_string(n) + "/" + std::to_string(obs));
        }
    }
    return bad;
}

// ---- witness re-derivation (independent of the checker; from the song only) ----

bool pitched(const Track& t) { return t.role != TrackRole::Drums && t.role != TrackRole::Percussion; }

bool isPitchedOnset(const Composition& c, Tick t) {
    for (const auto& tr : c.tracks)
        if (pitched(tr))
            for (const auto& n : tr.notes) if (n.duration > 0 && n.start == t) return true;
    return false;
}

std::vector<int> soundingPitches(const Composition& c, Tick t, int trackIdx = -1) {
    std::set<int> ps;
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        const auto& tr = c.tracks[i];
        if (!pitched(tr) || (trackIdx >= 0 && static_cast<int>(i) != trackIdx)) continue;
        for (const auto& n : tr.notes) if (n.duration > 0 && n.start <= t && t < n.start + n.duration) ps.insert(n.pitch);
    }
    return {ps.begin(), ps.end()};
}

std::vector<int> ints(const Json& a) {
    std::vector<int> v;
    if (a.isArray()) for (const auto& x : a.asArray()) v.push_back(static_cast<int>(x.asInt()));
    return v;
}

int pcOf(int p) { return ((p % 12) + 12) % 12; }

// Top note per onset of a track (every stored note), onset order.
std::vector<Note> skyline(const Track& t) {
    std::map<Tick, Note> top;
    for (const auto& n : t.notes) {
        auto it = top.find(n.start);
        if (it == top.end() || n.pitch > it->second.pitch) top[n.start] = n;
    }
    std::vector<Note> out;
    for (auto& [t2, n] : top) out.push_back(n);
    return out;
}

bool witnessHolds(const Composition& c, const theory::MetricFinding& f) {
    const Json& w = f.witness;
    if (f.ruleId == "metric.voice.parallel_fifths" || f.ruleId == "metric.voice.parallel_octaves_unisons") {
        const Tick t1 = w["from"]["tick"].asInt(), t2 = f.tick;
        if (!isPitchedOnset(c, t2) || !isPitchedOnset(c, t1) || w["to"]["tick"].asInt() != t2) return false;
        const auto x = soundingPitches(c, t1), y = soundingPitches(c, t2);
        if (x != ints(w["from"]["pitches"]) || y != ints(w["to"]["pitches"]) || x.size() != y.size()) return false;
        const auto rk = ints(w["ranks"]);
        if (rk.size() != 2) return false;
        const auto i = static_cast<std::size_t>(rk[1]), j = static_cast<std::size_t>(rk[0]);  // ranks [upper, lower]
        if (i >= j || j >= x.size()) return false;
        if (w["by_part"].asBool(false)) {  // MG-5031: the two named tracks sound one pitch each at both onsets
            if (f.tracks.size() != 2) return false;
            auto a0 = soundingPitches(c, t1, f.tracks[0]), b0 = soundingPitches(c, t1, f.tracks[1]);
            auto a1 = soundingPitches(c, t2, f.tracks[0]), b1 = soundingPitches(c, t2, f.tracks[1]);
            if (a0.size() != 1 || b0.size() != 1 || a1.size() != 1 || b1.size() != 1) return false;
            const auto before = ints(w["ranks_before"]);
            if (before.size() != 2 || before == rk) return false;  // the same ranks: the formula pairs them itself
            if (a0[0] > b0[0]) { std::swap(a0, b0); std::swap(a1, b1); }
            if (x[static_cast<std::size_t>(before[1])] != a0[0] || x[static_cast<std::size_t>(before[0])] != b0[0] || y[i] != a1[0] || y[j] != b1[0]) return false;
            const int wanted = f.ruleId == "metric.voice.parallel_fifths" ? 7 : 0;
            return a0[0] != a1[0] && b0[0] != b1[0] && (a1[0] > a0[0]) == (b1[0] > b0[0]) && a1[0] < b1[0] && pcOf(b0[0] - a0[0]) == wanted &&
                   pcOf(b1[0] - a1[0]) == wanted;
        }
        const int mi = y[i] - x[i], mj = y[j] - x[j];
        const int ia = pcOf(x[j] - x[i]), ib = pcOf(y[j] - y[i]);
        const int want = f.ruleId == "metric.voice.parallel_fifths" ? 7 : 0;
        return mi != 0 && mj != 0 && (mi > 0) == (mj > 0) && ia == ib && ia == want;
    }
    if (f.ruleId == "metric.voice.crossing") {
        if (!isPitchedOnset(c, f.tick) || f.tracks.size() != 2) return false;
        const auto hi = soundingPitches(c, f.tick, f.tracks[0]), lo = soundingPitches(c, f.tick, f.tracks[1]);
        return !hi.empty() && !lo.empty() && hi == ints(w["higher"]) && lo == ints(w["lower"]) && lo.back() > hi.front();
    }
    if (f.ruleId == "metric.voice.spacing_wide") {
        if (!isPitchedOnset(c, f.tick)) return false;
        const auto s = soundingPitches(c, f.tick);
        if (s != ints(w["pitches"]) || s.size() < 3) return false;
        for (std::size_t i = 2; i < s.size(); ++i)
            if (s[i] - s[i - 1] > 12) return static_cast<int>(i) == w["gap_index"].asInt();
        return false;
    }
    if (f.ruleId == "metric.voice.unresolved_leading_tone" || f.ruleId == "metric.voice.unresolved_seventh") {
        if (f.tracks.size() != 1) return false;
        const auto line = skyline(c.tracks[static_cast<std::size_t>(f.tracks[0])]);
        for (std::size_t i = 0; i + 1 < line.size(); ++i) {
            if (line[i].start != f.tick) continue;
            const int p = line[i].pitch, next = line[i + 1].pitch;
            if (p != w["pitch"].asInt() || next != w["next_pitch"].asInt()) return false;
            if (f.ruleId == "metric.voice.unresolved_leading_tone") return pcOf(p) == pcOf(c.key.tonic + 11) && next - p != 1;
            return pcOf(p) != pcOf(c.key.tonic + 11) && next - p != -1 && next - p != -2;
        }
        return false;
    }
    return false;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_theory_voice_consistency_check, int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: r6_theory_voice_consistency_check <songs dir> <baseline file> [--write-baseline]\n");
        return 2;
    }
    const fs::path songsDir = argv[1], baselinePath = argv[2];
    const bool write = argc >= 4 && std::string(argv[3]) == "--write-baseline";
    std::vector<std::pair<std::string, Composition>> songs;
    {
        std::vector<fs::path> files;
        for (const auto& e : fs::directory_iterator(songsDir))
            if (e.path().extension() == ".mgl") files.push_back(e.path());
        std::sort(files.begin(), files.end());
        for (const auto& p : files) {
            auto parsed = mgl::parseAny(readText(p));
            if (!parsed.ok()) { fail("song does not parse: " + p.filename().string()); continue; }
            mgl::CompileOptions o;
            o.seed = kCompileSeed;
            auto compiled = mgl::compile(*parsed.document, o);
            if (!compiled.ok()) { fail("song does not compile: " + p.filename().string()); continue; }
            songs.emplace_back(p.stem().string(), *compiled.composition);
        }
    }
    if (songs.size() != 24) fail("want 24 songs, found " + std::to_string(songs.size()));

    if (write) {
        JsonObject root;
        root["schema"] = "mg.theory.voice_metrics_baseline/1";
        root["compile_seed"] = Json(static_cast<std::uint64_t>(kCompileSeed));
        JsonObject bySong;
        for (const auto& [name, c] : songs) {
            JsonObject m;
            for (const auto& [id, v] : voiceValues(c)) {
                JsonObject e;
                e["raw"] = g17(v.raw);
                e["value"] = g17(v.value);
                e["known"] = !v.unknown;
                e["reason"] = v.unknown ? v.explanation : std::string();
                m[id] = Json(std::move(e));
            }
            bySong[name] = Json(std::move(m));
        }
        root["songs"] = Json(std::move(bySong));
        std::ofstream out(baselinePath, std::ios::binary);
        out << Json(std::move(root)).dump(1) << "\n";
        std::printf("r6_theory_voice_consistency_check: baseline written for %zu songs\n", songs.size());
        return failures ? 1 : 0;
    }

    auto baseline = Json::parse(readText(baselinePath));
    if (!baseline.ok()) { fail("baseline does not parse"); }
    std::size_t comparisons = 0, witnesses = 0;
    std::map<std::string, std::size_t> findingsPerRule, knownPerMetric;
    const theory::MetricReport* firstWithFindings = nullptr;
    const Composition* firstComp = nullptr;
    std::string firstSong;
    std::vector<theory::MetricReport> reports;
    reports.reserve(songs.size());
    for (const auto& [name, c] : songs) {
        const auto vals = voiceValues(c);
        reports.push_back(theory::checkVoiceLeadingMetric(c));
        const auto& r = reports.back();
        if (theory::reportToJson(r).dump() != theory::reportToJson(theory::checkVoiceLeadingMetric(c)).dump())
            fail(name + ": metric reading not deterministic");
        if (compareCounts(name, r, vals, true) == 0) comparisons += kRateRules.size();
        for (const auto& [metric, rules] : kRateRules)
            if (vals.count(metric) && !vals.at(metric).unknown) ++knownPerMetric[metric];
        for (const auto& f : r.findings) {
            ++findingsPerRule[f.ruleId];
            if (f.ruleId.rfind("vl.", 0) == 0) fail(name + ": metric finding uses a vl.* rule id");
            const Json j = theory::metricFindingToJson(f);
            if (j["schema"].asString() != "mg.theory.metric_finding/1" || j["evidence"]["scope"].asString() != "metric" ||
                j["evidence"]["kind"].asString() != "observation" || j["evidence"]["reading"].asString() != "metric.voice/1")
                fail(name + ": metric finding JSON scope/kind/reading");
            if (!witnessHolds(c, f)) fail(name + ": witness does not hold for " + f.ruleId + " at tick " + std::to_string(f.tick));
            else ++witnesses;
        }
        if (!firstWithFindings && !r.findings.empty()) {
            firstWithFindings = &r;
            firstComp = &c;
            firstSong = name;
        }
        // Six values against the baseline.
        if (baseline.ok()) {
            const Json& b = baseline.value()["songs"][name];
            for (const auto& id : kSix) {
                if (!vals.count(id)) { fail(name + ": " + id + " missing"); continue; }
                const auto& v = vals.at(id);
                if (b[id]["raw"].asString() != g17(v.raw) || b[id]["value"].asString() != g17(v.value) ||
                    b[id]["known"].asBool() != !v.unknown)
                    fail(name + ": " + id + " differs from the baseline");
            }
        }
    }
    // MG-5031: main-12 is the reference song where a third part crosses true parallels.
    std::size_t byPart = 0;
    for (std::size_t i = 0; i < reports.size(); ++i)
        for (const auto& f : reports[i].findings) byPart += songs[i].first == "main-12" && f.witness["by_part"].asBool(false) ? 1 : 0;
    std::printf("main-12: %zu parallels found by part\n", byPart);
    if (byPart == 0) fail("coverage: no parallel found by part in main-12");
    // Coverage floor.
    for (const auto& [metric, rules] : kRateRules) {
        std::size_t n = 0;
        for (const auto& r : rules) n += findingsPerRule[r];
        std::printf("metric %s: known on %zu songs, %zu findings\n", metric.c_str(), knownPerMetric[metric], n);
        if (n == 0) fail("coverage: no finding for " + metric);
    }
    if (findingsPerRule["metric.voice.unresolved_seventh"] == 0) fail("coverage: seventh branch never hit");
    std::printf("not derived from findings: voice.assignment_cost, voice.outer_contrary_motion (checked unchanged)\n");

    // Perturbations.
    int detected = 0;
    if (firstWithFindings) {
        const auto vals = voiceValues(*firstComp);
        theory::MetricReport a = *firstWithFindings;
        a.findings.erase(a.findings.begin());
        if (compareCounts(firstSong, a, vals, false) > 0) ++detected;
        theory::MetricReport b = *firstWithFindings;
        b.observations[b.findings.front().metric] += 1;
        if (compareCounts(firstSong, b, vals, false) > 0) ++detected;
        theory::MetricReport d = *firstWithFindings;
        {
            auto& f = d.findings.front();
            for (const auto& [metric, rules] : kRateRules)
                if (metric != f.metric) { f.ruleId = rules.front(); f.metric = metric; break; }
        }
        if (compareCounts(firstSong, d, vals, false) > 0) ++detected;
        theory::MetricFinding shifted = firstWithFindings->findings.front();
        shifted.tick += 1;
        if (!witnessHolds(*firstComp, shifted)) ++detected;
    }
    if (detected != 4) fail("perturbations detected " + std::to_string(detected) + " of 4");

    if (failures) {
        std::printf("r6_theory_voice_consistency_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_theory_voice_consistency_check: OK songs=%zu comparisons=%zu witnesses=%zu perturbations=%d\n",
                songs.size(), comparisons, witnesses, detected);
    return 0;
}
