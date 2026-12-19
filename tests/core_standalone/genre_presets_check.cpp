// MG-635 Qt-free check: the pop, rock, lofi_hiphop, rnb and trap genre presets. Each is appended after the 52 earlier
// profiles, cites register sources that exist, carries calibrated metric bands that its own songs fall in, has a weight
// profile, composes gate-passing deterministic songs, and has an original MGL fixture that lints without errors,
// compiles and passes the hard gate. Written before the presets (test-first).
//
//   genre_presets_check            the check
//   genre_presets_check calibrate  prints the metric values per preset and seed (evidence for the bands)
#include "mg_test_main.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "helpers/source_register.h"
#include "midigenesis/analysis/analysis.h"
#include "midigenesis/core/validate.h"
#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/theory/theory.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
using namespace mg;

const std::vector<std::string> kIds = {"pop", "rock", "lofi_hiphop", "rnb", "trap"};
constexpr std::size_t kEarlierProfiles = 52;
constexpr int kCalibrationSeeds = 8;

std::string readText(const std::string& p) {
    std::ifstream in(p, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

// Rights-safe wording: the list used by test_genre_profiles for new profiles, plus a few imitation requests.
const std::vector<std::string> kForbidden = {"in the style of", "sounds like", "authentic", "artist", "cover of",
                                             "inspired by", "a la ", "tribute", "imitat", "type beat"};

std::vector<std::string> sourceIds(const std::string& sources) {
    std::vector<std::string> out;
    for (std::size_t i = 0; i < sources.size(); ++i) {
        if (sources[i] != 'S' || i + 1 >= sources.size() || !std::isdigit(static_cast<unsigned char>(sources[i + 1]))) continue;
        std::size_t j = i + 1;
        while (j < sources.size() && std::isdigit(static_cast<unsigned char>(sources[j]))) ++j;
        out.push_back(sources.substr(i, j - i));
        i = j;
    }
    return out;
}

std::map<std::string, double> metricsOf(const Composition& c) {
    std::map<std::string, double> m;
    for (const auto& r : analysis::computeMetrics(c))
        if (!r.unknown) m[r.id] = r.value;
    return m;
}

analysis::GateConfig gateConfigFor(const mgl::Document& doc) {
    analysis::GateConfig gc;
    for (const auto& ts : doc.tracks)
        if (ts.registerLow && ts.registerHigh) {
            auto lo = mgl::pitchToMidi(*ts.registerLow), hi = mgl::pitchToMidi(*ts.registerHigh);
            if (lo.ok() && hi.ok()) gc.declaredRegisters[ts.name] = {lo.value(), hi.value(), *ts.registerLow + ".." + *ts.registerHigh};
        }
    return gc;
}

std::string gateReasons(const analysis::GateResult& g) {
    std::string s;
    for (const auto& d : g.diagnostics)
        if (d.severity == Severity::Error) s += "\n    [" + d.code + "] " + d.message;
    return s;
}

int calibrate() {
    for (const auto& id : kIds) {
        auto prof = gen::findGenreProfile(id);
        if (!prof) { std::printf("%s: missing\n", id.c_str()); continue; }
        std::map<std::string, std::pair<double, double>> range;
        for (int seed = 1; seed <= kCalibrationSeeds; ++seed) {
            auto c = gen::composeSong(gen::profileRequest(prof.value(), static_cast<std::uint64_t>(seed)));
            if (!c) { std::printf("%s seed %d: %s\n", id.c_str(), seed, c.error().message.c_str()); continue; }
            for (const auto& [k, v] : metricsOf(c.value())) {
                auto it = range.find(k);
                if (it == range.end()) range[k] = {v, v};
                else it->second = {std::min(it->second.first, v), std::max(it->second.second, v)};
            }
        }
        for (const auto& [k, r] : range) std::printf("%s\t%s\t%.4f\t%.4f\n", id.c_str(), k.c_str(), r.first, r.second);
    }
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(genre_presets_check, int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc > 1 && std::string(argv[1]) == "calibrate") return calibrate();

    const auto& all = gen::genreProfiles();
    std::string registerError;
    const auto researchRegister = mg::repo_check::sreg::loadRegister(
        std::filesystem::path(MG_DOCS_DIR) / ".." / "tools" / "repo_check" / "data" / "research", &registerError);
    check(researchRegister.has_value(), "research source register readable: " + registerError);
    std::set<std::string> registerIds;
    if (researchRegister)
        for (const auto& s : researchRegister->find("sources")->items()) registerIds.insert(s.find("id")->str());
    std::set<std::string> catalogue;
    for (const auto& m : analysis::metricCatalog()) catalogue.insert(m.id);
    const auto& registry = gen::GeneratorRegistry::builtin();

    // ---- FR-001: appended in order after the 52 earlier profiles ----
    // MG-3743 appends industrial_metal and metal after these five; the MG-635 block keeps its place.
    check(all.size() == kEarlierProfiles + kIds.size() + 2, "catalogue has 59 profiles (got " + std::to_string(all.size()) + ")");
    for (std::size_t i = 0; i < kIds.size() && kEarlierProfiles + i < all.size(); ++i)
        check(all[kEarlierProfiles + i].preset.id == kIds[i], "profile " + std::to_string(kEarlierProfiles + i) + " is " + kIds[i]);
    for (std::size_t i = 0; i < std::min(all.size(), kEarlierProfiles); ++i)
        check(all[i].bands.empty(), "earlier profile " + all[i].preset.id + " carries no bands");

    for (const auto& id : kIds) {
        auto pr = gen::findGenreProfile(id);
        check(pr.ok(), id + ": profile exists");
        if (!pr) continue;
        const auto& g = pr.value();
        const auto& p = g.preset;

        // ---- FR-002 ----
        check(g.family == "popular", id + ": family popular");
        check(p.tempoMin < p.tempoDefault && p.tempoDefault < p.tempoMax, id + ": tempo band brackets the default");
        check(p.styleTargets.size() >= 3 && !g.rhythmicFeel.empty() && !g.harmonicTendency.empty(), id + ": documented");
        check(gen::findGroove(p.groove).ok(), id + ": groove template exists");
        for (const auto& r : p.roles) {
            check(registry.contains(r.strategy), id + ": engine " + r.strategy + " registered");
            check(r.instrument.empty() || theory::findInstrument(r.instrument).ok(), id + ": instrument " + r.instrument);
        }

        // ---- FR-003: cited register ids exist ----
        auto ids = sourceIds(g.sources);
        check(!ids.empty(), id + ": sources name at least one register id");
        bool round5 = false;
        for (const auto& s : ids) {
            check(registerIds.count(s) > 0, id + ": source " + s + " is in tools/repo_check/data/research/register/sources.jsonl");
            int n = std::stoi(s.substr(1));
            round5 = round5 || (n >= 1250 && n <= 1279) || n == 1120 || n == 1121;
        }
        check(round5, id + ": cites an MG-635 or MG-613 song-craft source");

        // ---- FR-008: rights-safe text ----
        std::string text = lower(p.id + " " + p.name + " " + p.description + " " + g.rhythmicFeel + " " + g.harmonicTendency);
        for (const auto& t : p.styleTargets) text += " " + lower(t);
        for (const auto& b : g.bands) text += " " + lower(b.basis);
        for (const auto& f : kForbidden) check(text.find(f) == std::string::npos, id + ": profile text has no '" + f + "'");

        // ---- FR-004: bands ----
        check(g.bands.size() >= 4, id + ": at least 4 calibrated bands (got " + std::to_string(g.bands.size()) + ")");
        for (const auto& b : g.bands) {
            check(catalogue.count(b.metricId) == 1, id + ": band metric " + b.metricId + " is catalogued");
            check(b.low >= 0.0 && b.low < b.high && b.high <= 1.0, id + ": band " + b.metricId + " has 0 <= low < high <= 1");
            check(b.basis.find("seeds 1..8") != std::string::npos, id + ": band " + b.metricId + " basis names the seeds");
        }

        // ---- FR-005: weight profile ----
        auto w = analysis::weightProfileFor(id);
        check(w.ok(), id + ": weight profile exists");
        if (w) {
            double sum = 0;
            for (const auto& [k, x] : w.value().weights) {
                sum += x;
                check(catalogue.count(k) == 1, id + ": weight metric " + k + " is catalogued");
            }
            check(std::abs(sum - 1.0) < 1e-9, id + ": weights sum to 1");
            for (const auto& b : g.bands) check(w.value().weights.count(b.metricId) == 1, id + ": band metric " + b.metricId + " is weighted");
        }

        // ---- FR-004 / FR-007: calibration seeds inside every band; seeds 1, 2 gate, determinism, seed sensitivity ----
        std::vector<std::uint8_t> first;
        for (int seed = 1; seed <= kCalibrationSeeds; ++seed) {
            auto req = gen::profileRequest(g, static_cast<std::uint64_t>(seed));
            auto c = gen::composeSong(req);
            check(c.ok(), id + " seed " + std::to_string(seed) + ": composes" + (c.ok() ? "" : " (" + c.error().message + ")"));
            if (!c) continue;
            const auto& song = c.value();
            auto m = metricsOf(song);
            for (const auto& b : g.bands) {
                auto it = m.find(b.metricId);
                check(it != m.end(), id + " seed " + std::to_string(seed) + ": " + b.metricId + " is known");
                if (it == m.end()) continue;
                char buf[64];
                std::snprintf(buf, sizeof buf, "%.4f in %.2f..%.2f", it->second, b.low, b.high);
                check(it->second >= b.low && it->second <= b.high, id + " seed " + std::to_string(seed) + ": " + b.metricId + " " + buf);
            }
            if (seed > 2) continue;
            check(!hasErrors(validateComposition(song)), id + " seed " + std::to_string(seed) + ": valid composition");
            auto gate = analysis::hardGate(song, {});
            check(gate.passed, id + " seed " + std::to_string(seed) + ": composed song passes the hard gate" + gateReasons(gate));
            auto bytes = midi::writeSmf(midi::compositionToSmf(song));
            if (seed == 1) {
                auto again = gen::composeSong(req);
                check(again.ok() && midi::writeSmf(midi::compositionToSmf(again.value())) == bytes, id + ": deterministic per seed");
                first = bytes;
            } else {
                check(bytes != first, id + ": seed changes the song");
            }
        }

        // ---- FR-006 / FR-008: the MGL fixture ----
        const std::string path = std::string(MG_FIXTURE_DIR) + "/mgl/genres/" + id + ".mgl";
        const std::string src = readText(path);
        check(!src.empty(), id + ": fixture " + path + " exists");
        if (src.empty()) continue;
        std::string lsrc = lower(src);
        for (const auto& f : kForbidden) check(lsrc.find(f) == std::string::npos, id + ": fixture has no '" + f + "'");
        auto parsed = mgl::parseText(src);
        check(parsed.ok(), id + ": fixture parses");
        if (!parsed.ok()) continue;
        const auto& doc = *parsed.document;
        auto lint = mgl::lintPlan(doc);
        for (const auto& f : lint.findings)
            if (f.severity == mgl::Severity::Error) check(false, id + ": fixture lint error " + mgl::formatLintFinding(f));
        std::set<std::string> engines;
        for (const auto& r : p.roles) engines.insert(r.strategy);
        for (const auto& t : doc.tracks)
            if (t.engine) check(engines.count(*t.engine) == 1, id + ": fixture engine " + *t.engine + " is one of the preset's engines");
        auto compiled = mgl::compile(doc);
        std::string why;
        for (const auto& d : compiled.diagnostics)
            if (d.severity == mgl::Severity::Error) why += " [" + d.code + "] " + d.message;
        check(compiled.ok(), id + ": fixture compiles" + why);
        if (!compiled.ok()) continue;
        const auto& song = *compiled.composition;
        double bpm = song.timeMap.bpmAt(0);
        check(bpm >= p.tempoMin && bpm <= p.tempoMax, id + ": fixture tempo " + std::to_string(bpm) + " inside the preset band");
        auto meter = song.timeMap.meterAtBar(0);
        check(meter.numerator == g.meterNumerator && meter.denominator == g.meterDenominator, id + ": fixture metre equals the preset's");
        check(song.key.tonic == p.defaultKey.tonic && song.key.scale == p.defaultKey.scale, id + ": fixture key equals the preset default");
        std::size_t notes = 0;
        for (const auto& t : song.tracks) notes += t.notes.size();
        check(notes > 0, id + ": fixture has notes");
        auto gate = analysis::hardGate(song, gateConfigFor(doc));
        check(gate.passed, id + ": fixture passes the hard gate" + gateReasons(gate));
        std::printf("%s: fixture %zu tracks, %zu notes, %d bars, %.0f BPM, lint %zu warnings, gate %s\n", id.c_str(), song.tracks.size(), notes,
                    song.totalBars(), bpm, lint.warnings(), gate.passed ? "pass" : "FAIL");
    }

    // ---- negative paths (unchanged) ----
    check(!gen::findGenreProfile("hip_hop_unknown").ok(), "unknown id still fails");
    check(gen::findPreset("hip_hop_unknown").error().code == "song.unknown_preset", "unknown id error code is song.unknown_preset");

    if (failures) {
        std::printf("genre_presets_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("genre_presets_check: OK\n");
    return 0;
}
