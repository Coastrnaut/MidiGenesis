// MG-288 musical regression library tool (links mg_core only; Qt-free, network-free).
//   regression_tool check <repo>                      recompute; compare with the highest tests/fixtures/regression/library_vN.txt;
//                                                     library_v6.txt is checked too, by the rule before MG-3844;
//                                                     evaluate contrasts, intentional exceptions and by-reference pins
//   regression_tool check-file <repo> <pins>          same against an explicit pin file
//   regression_tool report <repo>                     print computed pins, contrasts and exception outcomes
//   regression_tool repin <repo> --reason <text> [--out-dir <dir>]
//                                                     write library_v(N+1).txt (never overwrites; reason mandatory)
//   regression_tool selftest <repo> <scratch dir>     every deliberate perturbation must be detected
// Exit codes: 0 ok, 1 mismatch / failed check, 2 usage (including a missing or empty --reason), 3 re-pin target exists.
// Tolerance: metric values are printed with 9 decimals and compared with absolute tolerance 1e-9; hashes, counts and
// flags compare exactly. Existing pins elsewhere (round-1 benchmark songs, catalog fingerprints) are read, never copied.
#include "mg_test_main.h"
#include "midigenesis/core/platform.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <set>
#include <tuple>
#include <algorithm>
#include <sstream>
#include <string>
#include <vector>

#include "../support/regression_library.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/evolution/evolution.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/midi/smf.h"

namespace fs = std::filesystem;
using namespace mg;

namespace {

constexpr double kTolerance = 1e-9;
const char* kPinDir = "tests/fixtures/regression";

struct Line {
    std::string kase, field, value;
};
struct PinFile {
    int version = 0;
    std::string reason, date;
    std::vector<Line> lines;
};

bool readText(const fs::path& p, std::string& out) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return false;
    std::stringstream ss;
    ss << in.rdbuf();
    out = ss.str();
    return true;
}

std::string fx9(double v) {
    char b[64];
    std::snprintf(b, sizeof b, "%.9f", v);
    std::string s = b;
    return s == "-0.000000000" ? "0.000000000" : s;
}

// Historical fingerprint: the regression library (library_v1) pins SMF export version 1 bytes.
std::string midiHash(const Composition& c) { return sha256Hex(midi::writeSmf(midi::compositionToSmf(c, midi::SmfExportVersion::V1))); }

// ------------------------------------------------------------------ pin files
std::optional<PinFile> parsePins(const std::string& text, std::string& err) {
    PinFile pf;
    std::istringstream in(text);
    std::string line;
    int no = 0;
    bool header = false;
    while (std::getline(in, line)) {
        ++no;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        if (line[0] == '#') {
            const std::string hv = "# mg.regression pins version=";
            if (line.rfind(hv, 0) == 0) {
                header = true;
                try {
                    pf.version = std::stoi(line.substr(hv.size()));
                } catch (...) {
                    err = "line " + std::to_string(no) + ": bad version";
                    return std::nullopt;
                }
            } else if (line.rfind("# reason: ", 0) == 0) {
                pf.reason = line.substr(10);
            } else if (line.rfind("# date: ", 0) == 0) {
                pf.date = line.substr(8);
            }
            continue;
        }
        if (line.rfind("case=", 0) != 0) { err = "line " + std::to_string(no) + ": expected case=<name> field=<field> value=<value>"; return std::nullopt; }
        const auto f = line.find(" field=");
        const auto v = line.find(" value=");
        if (f == std::string::npos || v == std::string::npos || v < f) {
            err = "line " + std::to_string(no) + ": malformed pin line";
            return std::nullopt;
        }
        Line l{line.substr(5, f - 5), line.substr(f + 7, v - f - 7), line.substr(v + 7)};
        if (l.kase.empty() || l.field.empty()) { err = "line " + std::to_string(no) + ": empty case or field"; return std::nullopt; }
        pf.lines.push_back(std::move(l));
    }
    if (!header || pf.version < 1) { err = "missing header '# mg.regression pins version=N'"; return std::nullopt; }
    if (pf.reason.empty()) { err = "missing '# reason: ' header"; return std::nullopt; }
    return pf;
}

int latestVersion(const fs::path& dir) {
    int best = 0;
    std::error_code ec;
    if (!fs::is_directory(dir, ec)) return 0;
    for (const auto& e : fs::directory_iterator(dir, ec)) {
        const std::string n = e.path().filename().string();
        if (n.rfind("library_v", 0) == 0 && n.size() > 13 && n.substr(n.size() - 4) == ".txt") {
            try {
                best = std::max(best, std::stoi(n.substr(9, n.size() - 13)));
            } catch (...) {
            }
        }
    }
    return best;
}

std::string renderPins(const std::vector<Line>& lines, int version, const std::string& reason, const std::string& date) {
    std::string s = "# mg.regression pins version=" + std::to_string(version) + "\n# reason: " + reason + "\n# date: " + date +
                    "\n# tolerance: metric values absolute 1e-9; hashes, counts and flags exact\n";
    for (const auto& l : lines) s += "case=" + l.kase + " field=" + l.field + " value=" + l.value + "\n";
    return s;
}

// ------------------------------------------------------------------ computation
struct Computed {
    std::vector<Line> lines;  // pinned values, library order
    std::map<std::string, std::map<std::string, analysis::MetricValue>> metrics;  // hand cases: id -> value
};

std::string metricField(const analysis::MetricValue& v) { return fx9(v.unknown ? 0.0 : v.value) + " u=" + (v.unknown ? "1" : "0"); }

void handLines(const std::string& name, const Composition& c, Computed& out) {
    std::size_t notes = 0, empty = 0;
    for (const auto& t : c.tracks) {
        notes += t.notes.size();
        if (t.notes.empty()) ++empty;
    }
    const auto bytes = midi::writeSmf(midi::compositionToSmf(c, midi::SmfExportVersion::V1));
    // Export round trip: (a) every sounding track's notes (start, duration, pitch, velocity) and channel survive
    // export + import, in track order; (b) a second export/import cycle reproduces the first re-export byte for byte.
    std::string rtNotes = "0", rtStable = "0";
    auto import = [](const std::vector<std::uint8_t>& b) -> std::optional<Composition> {
        auto smf = midi::readSmf(b);
        if (!smf) return std::nullopt;
        midi::ImportReport rep;
        auto back = midi::smfToComposition(smf.value(), rep);
        if (!back) return std::nullopt;
        return back.value();
    };
    auto sounding = [](const Composition& x) {
        std::vector<std::pair<int, std::vector<std::tuple<long long, long long, int, int>>>> v;
        for (const auto& t : x.tracks) {
            if (t.notes.empty()) continue;
            std::vector<std::tuple<long long, long long, int, int>> n;
            for (const auto& e : t.notes) n.emplace_back(static_cast<long long>(e.start), static_cast<long long>(e.duration), e.pitch, e.velocity);
            std::sort(n.begin(), n.end());
            v.emplace_back(t.channel, std::move(n));
        }
        return v;
    };
    if (auto back = import(bytes)) {
        rtNotes = sounding(*back) == sounding(c) ? "1" : "0";
        const auto again = midi::writeSmf(midi::compositionToSmf(*back, midi::SmfExportVersion::V1));
        if (auto back2 = import(again)) rtStable = midi::writeSmf(midi::compositionToSmf(*back2, midi::SmfExportVersion::V1)) == again ? "1" : "0";
    }
    auto add = [&](const std::string& f, const std::string& v) { out.lines.push_back({name, f, v}); };
    add("midi_sha256", sha256Hex(bytes));
    add("tracks", std::to_string(c.tracks.size()));
    add("notes", std::to_string(notes));
    add("empty_tracks", std::to_string(empty));
    add("end_tick", std::to_string(static_cast<long long>(c.endTick())));
    add("roundtrip_notes", rtNotes);
    add("reexport_stable", rtStable);
    std::map<std::string, analysis::MetricValue> by;
    for (auto& m : analysis::computeAllMetrics(c)) by[m.id] = m;
    for (const auto& id : regression::pinnedMetricIds()) {
        auto it = by.find(id);
        add("metric:" + id, it == by.end() ? std::string("missing") : metricField(it->second));
    }
    out.metrics[name] = std::move(by);
}

double landscape(const Composition& c) {  // deterministic score: lead notes near pitch 72 (as in test_evolution)
    double s = 0;
    int n = 0;
    for (const auto& t : c.tracks)
        if (t.role == TrackRole::Lead)
            for (const auto& x : t.notes) {
                s += 1.0 - std::min(1.0, std::abs(x.pitch - 72) / 24.0);
                ++n;
            }
    return n ? s / n : 0.0;
}

// MG-3844: pins up to version 6 were made by the rule of their time, in which a theme may sound below its track's entry energy.
constexpr int kLastPinsBeforeThemeEntry = 6;
bool g_themeBelowEntryEnergy = false;

gen::ComposeRequest shortRequest(std::uint64_t seed) {
    gen::ComposeRequest r;
    r.themeBelowEntryEnergy = g_themeBelowEntryEnergy;
    r.preset = "synthwave";
    r.form = "intro:4,verse:8,chorus:8,outro:4";
    r.seed = seed;
    return r;
}

struct Perturb {
    std::string movedNoteCase;      // move the first note of the first non-empty track one tick later
    std::uint64_t mutationSeed = 288;
    std::string dropCase;
};

bool engineLines(const fs::path& repo, Computed& out, const Perturb& p, std::string& err) {
    auto add = [&](const std::string& k, const std::string& f, const std::string& v) {
        if (k != p.dropCase) out.lines.push_back({k, f, v});
    };
    // MGL compile of the MG-157 reference plan (original material), fixed seed.
    std::string src;
    if (!readText(repo / "tests/fixtures/mgl/compile/reference.mgl", src)) { err = "cannot read tests/fixtures/mgl/compile/reference.mgl"; return false; }
    auto parsed = mgl::parseText(src);
    if (!parsed.ok()) { err = "reference.mgl does not parse"; return false; }
    mgl::CompileOptions co;
    co.seed = 7;
    auto cr = mgl::compile(*parsed.document, co);
    if (!cr.ok()) { err = "reference.mgl does not compile"; return false; }
    std::size_t notes = 0;
    for (const auto& t : cr.composition->tracks) notes += t.notes.size();
    add("mgl.reference_compile", "midi_sha256", midiHash(*cr.composition));
    add("mgl.reference_compile", "tracks", std::to_string(cr.composition->tracks.size()));
    add("mgl.reference_compile", "notes", std::to_string(notes));
    add("mgl.reference_compile", "source_map_entries", std::to_string(cr.sourceMap.entries.size()));

    // Short song generation (round-2 era request with an explicit form).
    auto song = gen::composeSong(shortRequest(288));
    if (!song) { err = "compose synthwave short failed"; return false; }
    notes = 0;
    for (const auto& t : song.value().tracks) notes += t.notes.size();
    add("gen.synthwave_short", "midi_sha256", midiHash(song.value()));
    add("gen.synthwave_short", "notes", std::to_string(notes));

    // Evolution operators on library cases.
    const auto cases = regression::handCases();
    auto build = [&](const std::string& n) {
        for (const auto& c : cases)
            if (c.name == n) return c.build();
        return Composition{};
    };
    const evo::Mutation muts[] = {evo::Mutation::Phrase, evo::Mutation::Rhythm, evo::Mutation::Chord,
                                  evo::Mutation::Octave, evo::Mutation::Arrangement, evo::Mutation::Instrumentation};
    for (auto m : muts) {
        auto c = build("good.reference");
        RandomStream rng = RandomStream(p.mutationSeed).substream(evo::mutationName(m));
        auto r = evo::mutate(c, m, rng);
        const std::string k = "evo.mutate_" + evo::mutationName(m);
        add(k, "applied", r.applied ? "1" : "0");
        add(k, "midi_sha256", midiHash(c));
    }
    {
        RandomStream rng(288);
        auto x = evo::crossover(build("repetition.one_bar_loop"), build("repetition.varied_line"), rng);
        add("evo.crossover_loop_varied", "ok", x ? "1" : "0");
        add("evo.crossover_loop_varied", "midi_sha256", x ? midiHash(x.value().child) : std::string("none"));
    }
    {
        evo::EvolutionConfig cfg;
        cfg.population = 4;
        cfg.generations = 2;
        cfg.seed = 288;
        auto rep = evo::evolve(shortRequest(1), cfg, landscape);
        add("evo.evolve_small", "generations_run", std::to_string(rep.generationsRun));
        add("evo.evolve_small", "stop_reason", rep.stopReason);
        add("evo.evolve_small", "best_score", fx9(rep.best.score));
        add("evo.evolve_small", "best_midi_sha256", midiHash(rep.best.comp));
    }
    return true;
}

bool computeAll(const fs::path& repo, Computed& out, const Perturb& p, std::string& err) {
    for (const auto& c : regression::handCases()) {
        if (c.name == p.dropCase) continue;
        Composition comp = c.build();
        if (c.name == p.movedNoteCase)
            for (auto& t : comp.tracks)
                if (!t.notes.empty()) {
                    t.notes.front().start += 1;
                    break;
                }
        handLines(c.name, comp, out);
    }
    return engineLines(repo, out, p, err);
}

// ------------------------------------------------------------------ comparison
std::vector<std::string> compare(const std::vector<Line>& pinned, const std::vector<Line>& got) {
    std::vector<std::string> mm;
    std::map<std::pair<std::string, std::string>, std::string> g, pn;
    for (const auto& l : got) g[{l.kase, l.field}] = l.value;
    for (const auto& l : pinned) {
        if (!pn.emplace(std::make_pair(l.kase, l.field), l.value).second) mm.push_back("DUPLICATE case=" + l.kase + " field=" + l.field);
        auto it = g.find({l.kase, l.field});
        if (it == g.end()) { mm.push_back("MISMATCH case=" + l.kase + " field=" + l.field + " pinned=" + l.value + " got=<case or field no longer computed>"); continue; }
        bool same = it->second == l.value;
        if (!same && l.field.rfind("metric:", 0) == 0) {
            double a = 0, b = 0;
            char ua[8] = {0}, ub[8] = {0};
            if (std::sscanf(l.value.c_str(), "%lf u=%7s", &a, ua) == 2 && std::sscanf(it->second.c_str(), "%lf u=%7s", &b, ub) == 2)
                same = std::string(ua) == std::string(ub) && std::fabs(a - b) <= kTolerance;
        }
        if (!same) mm.push_back("MISMATCH case=" + l.kase + " field=" + l.field + " pinned=" + l.value + " got=" + it->second);
    }
    for (const auto& l : got)
        if (!pn.count({l.kase, l.field})) mm.push_back("MISMATCH case=" + l.kase + " field=" + l.field + " pinned=<not pinned> got=" + l.value);
    return mm;
}

const analysis::MetricValue* mv(const Computed& c, const std::string& kase, const std::string& id) {
    auto it = c.metrics.find(kase);
    if (it == c.metrics.end()) return nullptr;
    auto jt = it->second.find(id);
    return jt == it->second.end() ? nullptr : &jt->second;
}

// Contrasts: value(high) - value(low) >= minMargin, both known.
int evalContrasts(const Computed& c, const std::vector<regression::Contrast>& list, bool print, std::set<std::string>& categories) {
    int failed = 0;
    for (const auto& k : list) {
        const auto* lo = mv(c, k.low, k.metricId);
        const auto* hi = mv(c, k.high, k.metricId);
        bool ok = lo && hi && !lo->unknown && !hi->unknown && hi->value - lo->value >= k.minMargin;
        if (ok) categories.insert(k.category);
        else ++failed;
        if (print)
            std::printf("CONTRAST %s %s metric=%s low=%s:%s high=%s:%s margin=%s min=%s\n", k.name.c_str(), ok ? "PASS" : "FAIL", k.metricId.c_str(),
                        k.low.c_str(), lo ? (lo->unknown ? "unknown" : fx9(lo->value).c_str()) : "missing", k.high.c_str(),
                        hi ? (hi->unknown ? "unknown" : fx9(hi->value).c_str()) : "missing",
                        lo && hi ? fx9(hi->value - lo->value).c_str() : "n/a", fx9(k.minMargin).c_str());
    }
    return failed;
}

const std::vector<std::string>& swingAwareIds() {
    static const std::vector<std::string> ids = {"rhythm.onset_entropy", "rhythm.ioi_median", "rhythm.lhl_syncopation",
                                                 "rhythm.pattern_similarity", "rhythm.metric_accent_alignment"};
    return ids;
}

// Intentional exceptions (declared tensions, declared style, declared swing).
int evalExceptions(const Computed& c, bool print, int& total) {
    int failed = 0;
    total = 0;
    auto report = [&](const std::string& name, bool ok, const std::string& detail) {
        ++total;
        if (!ok) ++failed;
        if (print) std::printf("EXCEPTION %s %s %s\n", name.c_str(), ok ? "PASS" : "FAIL", detail.c_str());
    };
    {  // planned ninths: every note is a chord tone or the declared ninth -> duration share exactly 1
        const auto* d = mv(c, "exception.ninths_declared", "harmony.chord_tone_duration");
        const auto* u = mv(c, "exception.ninths_undeclared", "harmony.chord_tone_duration");
        bool ok = d && u && !d->unknown && !u->unknown && std::fabs(d->value - 1.0) <= kTolerance && d->value - u->value >= 0.05;
        report("tensions.planned_ninths", ok,
               "declared=" + (d ? fx9(d->value) : std::string("missing")) + " (expected 1) undeclared=" + (u ? fx9(u->value) : std::string("missing")));
    }
    {  // power riff: parallel fifths flagged under common practice, accepted under electronic
        const auto* v = mv(c, "exception.power_riff", "voice.parallel_perfect_rate");
        const auto cp = v ? analysis::interpretMetric(*v, "common_practice") : analysis::TargetFit::Unknown;
        const auto el = v ? analysis::interpretMetric(*v, "electronic") : analysis::TargetFit::Unknown;
        bool ok = cp == analysis::TargetFit::Above && el == analysis::TargetFit::Within;
        report("style.power_riff_parallels", ok,
               "value=" + (v ? fx9(v->value) : std::string("missing")) + " common_practice=" + analysis::targetFitName(cp) + " (expected above) electronic=" +
                   analysis::targetFitName(el) + " (expected within)");
    }
    {  // swing: declared swing reads as straight; undeclared does not
        bool eq = true, differs = false;
        std::string detail;
        for (const auto& id : swingAwareIds()) {
            const auto* s = mv(c, "exception.straight_eighths", id);
            const auto* d = mv(c, "exception.swung_declared", id);
            const auto* u = mv(c, "exception.swung_undeclared", id);
            if (!s || !d || !u || s->unknown || d->unknown || u->unknown) { eq = false; continue; }
            if (std::fabs(s->value - d->value) > kTolerance) eq = false;
            if (std::fabs(s->value - u->value) > 1e-6) differs = true;
            detail += " " + id + "=" + fx9(s->value) + "/" + fx9(d->value) + "/" + fx9(u->value);
        }
        report("swing.declared_reads_straight", eq && differs, "straight/declared/undeclared:" + detail);
    }
    return failed;
}

// By-reference pins: round-1 benchmark songs and catalog fingerprints (never copied into the library pins).
int evalReferences(const fs::path& repo, bool print, int& total) {
    int failed = 0;
    total = 0;
    auto fail = [&](const std::string& m) {
        ++failed;
        std::printf("REFERENCE FAIL %s\n", m.c_str());
    };
    std::string text;
    if (!readText(repo / "tests/regression/benchmarks/round1-baseline.json", text)) { fail("tests/regression/benchmarks/round1-baseline.json unreadable"); return failed; }
    auto j = Json::parse(text);
    if (!j) { fail("round1-baseline.json does not parse"); return failed; }
    const std::pair<const char*, std::uint64_t> songs[] = {{"progressive_trance", 2026}, {"ambient", 7}, {"jazz", 99}};
    for (const auto& [preset, seed] : songs) {
        ++total;
        const Json* rec = nullptr;
        for (const auto& s : j.value()["songs"].asArray())
            if (s["preset"].asString() == preset && static_cast<std::uint64_t>(s["seed"].asInt()) == seed) rec = &s;
        const std::string name = std::string("round1.") + preset + "_" + std::to_string(seed);
        if (!rec) { fail(name + ": entry missing in round1-baseline.json"); continue; }
        gen::ComposeRequest r;
        r.preset = preset;
        r.seed = seed;
        r.themeBelowEntryEnergy = true;  // the frozen songs were made before MG-3844
        auto c = gen::composeSong(r);
        if (!c) { fail(name + ": compose failed"); continue; }
        bool ok = midiHash(c.value()) == (*rec)["midi_sha256"].asString();
        for (const auto& t : c.value().tracks)
            if ((*rec)["notes_by_role"][roleName(t.role)].asInt(-1) != static_cast<std::int64_t>(t.notes.size())) ok = false;
        if (!ok) fail(name + ": differs from the pinned round-1 hash or notes_by_role");
        else if (print) std::printf("REFERENCE PASS %s midi_sha256=%s\n", name.c_str(), (*rec)["midi_sha256"].asString().c_str());
    }
    if (!readText(repo / "tests/catalog/fixtures.json", text)) { fail("tests/catalog/fixtures.json unreadable"); return failed; }
    auto cj = Json::parse(text);
    if (!cj) { fail("tests/catalog/fixtures.json does not parse"); return failed; }
    const auto& reg = gen::GeneratorRegistry::builtin();
    for (const char* id : {"bi_contrary_to_lead", "at_waltz", "ax_phase_shift", "pc_ostinato_development", "is_golomb_staircase"}) {
        ++total;
        const Json& rec = cj.value()["fixtures"][id];
        auto info = reg.info(id);
        if (rec.isNull() || !info) { fail(std::string("catalog.") + id + ": missing"); continue; }
        auto notes = reg.run(id, gen::catalogFixtureInput(info.value()), RandomStream(gen::kCatalogFixtureSeed));
        if (!notes || gen::catalogFingerprint(notes.value()) != rec["sha256"].asString() ||
            static_cast<std::int64_t>(notes.value().size()) != rec["notes"].asInt(-1))
            fail(std::string("catalog.") + id + ": differs from tests/catalog/fixtures.json");
        else if (print) std::printf("REFERENCE PASS catalog.%s sha256=%s\n", id, rec["sha256"].asString().c_str());
    }
    return failed;
}

// Structural export property, independent of pins: every hand-built case must survive export/import with its notes
// intact and must re-export stably.
int evalExportProperty(const Computed& c, bool print) {
    int failed = 0;
    for (const auto& l : c.lines)
        if ((l.field == "roundtrip_notes" || l.field == "reexport_stable") && l.value != "1") {
            ++failed;
            std::printf("PROPERTY FAIL case=%s field=%s value=%s\n", l.kase.c_str(), l.field.c_str(), l.value.c_str());
        }
    if (print && !failed) std::printf("PROPERTY PASS export round trip (notes preserved, re-export stable) for every hand-built case\n");
    return failed;
}

std::optional<PinFile> loadPins(const fs::path& path) {
    std::string text, err;
    if (!readText(path, text)) { std::printf("ERROR pin file unreadable: %s\n", path.string().c_str()); return std::nullopt; }
    auto pf = parsePins(text, err);
    if (!pf) std::printf("ERROR %s: %s\n", path.string().c_str(), err.c_str());
    return pf;
}

int runCheck(const fs::path& repo, const fs::path& pinPath) {
    auto pins = loadPins(pinPath);
    if (!pins) return 1;
    std::printf("checking against %s (version %d, %s, reason: %s)\n", pinPath.filename().string().c_str(), pins->version, pins->date.c_str(), pins->reason.c_str());
    Computed c;
    std::string err;
    g_themeBelowEntryEnergy = pins->version <= kLastPinsBeforeThemeEntry;
    const bool computed = computeAll(repo, c, {}, err);
    g_themeBelowEntryEnergy = false;
    if (!computed) { std::printf("ERROR %s\n", err.c_str()); return 1; }
    auto mm = compare(pins->lines, c.lines);
    for (const auto& m : mm) std::printf("%s\n", m.c_str());
    std::set<std::string> cats;
    const auto list = regression::contrasts();
    int cf = evalContrasts(c, list, true, cats);
    int et = 0, rt = 0;
    int ef = evalExceptions(c, true, et);
    int rf = evalReferences(repo, true, rt);
    int pf = evalExportProperty(c, true);
    if (!mm.empty() || cf || ef || rf || pf) {
        std::printf("regression: FAILED mismatches=%zu contrasts_failed=%d exceptions_failed=%d references_failed=%d property_failed=%d\n", mm.size(), cf, ef, rf, pf);
        return 1;
    }
    std::set<std::string> caseCats;
    for (const auto& k : regression::handCases()) caseCats.insert(k.category);
    std::printf("regression: OK cases=%zu case_categories=%zu pins=%zu contrasts=%zu contrast_categories=%zu exceptions=%d references=%d version=%d\n",
                c.metrics.size(), caseCats.size(), c.lines.size(), list.size(), cats.size(), et, rt, pins->version);
    return 0;
}

// The last pins of the old rule still hold when that rule is asked for. Says OK only when they do.
bool oldPinsHold(const fs::path& repo) {
    const fs::path path = repo / kPinDir / ("library_v" + std::to_string(kLastPinsBeforeThemeEntry) + ".txt");
    auto pins = loadPins(path);
    if (!pins) return false;
    Computed c;
    std::string err;
    g_themeBelowEntryEnergy = true;
    const bool computed = computeAll(repo, c, {}, err);
    g_themeBelowEntryEnergy = false;
    if (!computed) { std::printf("ERROR %s\n", err.c_str()); return false; }
    const auto mm = compare(pins->lines, c.lines);
    for (const auto& m : mm) std::printf("%s (%s)\n", m.c_str(), path.filename().string().c_str());
    if (mm.empty()) std::printf("%s holds by the rule of its time (%zu pins)\n", path.filename().string().c_str(), c.lines.size());
    return mm.empty();
}

std::string today() {
    const std::time_t t = std::time(nullptr);
    const std::tm tm = mg::platform::utcCalendar(t);
    char b[16];
    std::strftime(b, sizeof b, "%Y-%m-%d", &tm);
    return b;
}

int runRepin(const fs::path& repo, const std::vector<std::string>& args) {
    std::string reason;
    bool haveReason = false;
    fs::path outDir = repo / kPinDir;
    for (std::size_t i = 0; i < args.size(); ++i) {
        if (args[i] == "--reason" && i + 1 < args.size()) { reason = args[++i]; haveReason = true; }
        else if (args[i] == "--out-dir" && i + 1 < args.size()) outDir = args[++i];
        else if (args[i] == "--reason") { haveReason = true; }
        else { std::fprintf(stderr, "repin: unknown argument '%s'\n", args[i].c_str()); return 2; }
    }
    while (!reason.empty() && (reason.back() == ' ' || reason.back() == '\t')) reason.pop_back();
    if (!haveReason || reason.empty()) {
        std::fprintf(stderr, "repin refused: a non-empty --reason \"<why behaviour changed>\" is required; nothing written\n");
        return 2;
    }
    if (reason.find('\n') != std::string::npos || reason.find('\r') != std::string::npos) {
        std::fprintf(stderr, "repin refused: the reason must be a single line; nothing written\n");
        return 2;
    }
    const int next = latestVersion(repo / kPinDir) + 1;
    const fs::path target = outDir / ("library_v" + std::to_string(next) + ".txt");
    std::error_code ec;
    if (fs::exists(target, ec)) {
        std::fprintf(stderr, "repin refused: %s already exists (pin versions are never overwritten)\n", target.string().c_str());
        return 3;
    }
    Computed c;
    std::string err;
    if (!computeAll(repo, c, {}, err)) { std::fprintf(stderr, "ERROR %s\n", err.c_str()); return 1; }
    std::set<std::string> cats;
    int et = 0, rt = 0;
    if (evalContrasts(c, regression::contrasts(), true, cats) || evalExceptions(c, true, et) || evalReferences(repo, false, rt) ||
        evalExportProperty(c, false)) {
        std::fprintf(stderr, "repin refused: contrasts, intentional exceptions and by-reference pins must pass before re-pinning; nothing written\n");
        return 1;
    }
    fs::create_directories(outDir, ec);
    std::ofstream o(target, std::ios::binary);
    o << renderPins(c.lines, next, reason, today());
    if (!o) { std::fprintf(stderr, "cannot write %s\n", target.string().c_str()); return 1; }
    std::printf("wrote %s (%zu pins, version %d)\n", target.string().c_str(), c.lines.size(), next);
    return 0;
}

int runReport(const fs::path& repo) {
    Computed c;
    std::string err;
    if (!computeAll(repo, c, {}, err)) { std::printf("ERROR %s\n", err.c_str()); return 1; }
    for (const auto& l : c.lines) std::printf("case=%s field=%s value=%s\n", l.kase.c_str(), l.field.c_str(), l.value.c_str());
    std::set<std::string> cats;
    int et = 0, rt = 0;
    evalContrasts(c, regression::contrasts(), true, cats);
    evalExceptions(c, true, et);
    evalReferences(repo, true, rt);
    evalExportProperty(c, true);
    return 0;
}

// Every perturbation must be detected; nothing in the repository is modified.
int runSelftest(const fs::path& repo, const fs::path& scratch) {
    const fs::path pinPath = repo / kPinDir / ("library_v" + std::to_string(latestVersion(repo / kPinDir)) + ".txt");
    auto pins = loadPins(pinPath);
    if (!pins) return 1;
    Computed base;
    std::string err;
    if (!computeAll(repo, base, {}, err)) { std::printf("ERROR %s\n", err.c_str()); return 1; }
    int missed = 0;
    auto expectDetected = [&](const std::string& what, bool detected) {
        std::printf("SELFTEST %s %s\n", what.c_str(), detected ? "detected" : "NOT DETECTED");
        if (!detected) ++missed;
    };
    expectDetected("baseline matches pins (control)", compare(pins->lines, base.lines).empty());
    {  // 1. one note moved by one tick in a hand-built case
        Computed c;
        Perturb p;
        p.movedNoteCase = "voice.smooth_chorale";
        computeAll(repo, c, p, err);
        auto mm = compare(pins->lines, c.lines);
        bool hit = false;
        for (const auto& m : mm) hit = hit || m.find("case=voice.smooth_chorale field=midi_sha256") != std::string::npos;
        expectDetected("note moved one tick (voice.smooth_chorale)", hit);
    }
    {  // 2. a metric pin off by 1e-6 (beyond the 1e-9 tolerance)
        auto tampered = pins->lines;
        for (auto& l : tampered)
            if (l.field.rfind("metric:", 0) == 0 && l.value.find("u=0") != std::string::npos) {
                double v = 0;
                std::sscanf(l.value.c_str(), "%lf", &v);
                l.value = fx9(v + 1e-6) + " u=0";
                break;
            }
        expectDetected("metric pin off by 1e-6", !compare(tampered, base.lines).empty());
    }
    {  // 3. engine seed changed (mutation substream seed 289 instead of 288)
        Perturb p;
        p.mutationSeed = 289;
        Computed engines;
        engineLines(repo, engines, p, err);
        std::vector<Line> lines;
        for (const auto& l : base.lines)
            if (l.kase.rfind("evo.mutate_", 0) != 0) lines.push_back(l);
        for (const auto& l : engines.lines)
            if (l.kase.rfind("evo.mutate_", 0) == 0) lines.push_back(l);
        expectDetected("mutation seed changed", !compare(pins->lines, lines).empty());
    }
    {  // 4. a case dropped from the library
        std::vector<Line> lines;
        for (const auto& l : base.lines)
            if (l.kase != "timing.ragged") lines.push_back(l);
        expectDetected("case dropped (timing.ragged)", !compare(pins->lines, lines).empty());
    }
    {  // 5. an extra, unpinned case
        auto lines = base.lines;
        lines.push_back({"extra.unpinned", "midi_sha256", "0"});
        expectDetected("extra unpinned case", !compare(pins->lines, lines).empty());
    }
    {  // 6. tampered copy of the pin file written to the scratch directory and read back
        std::error_code ec;
        fs::create_directories(scratch, ec);
        auto t = pins->lines;
        for (auto& l : t)
            if (l.field == "midi_sha256") {
                l.value[0] = l.value[0] == '0' ? '1' : '0';
                break;
            }
        const fs::path copy = scratch / "tampered_pins.txt";
        std::ofstream(copy, std::ios::binary) << renderPins(t, pins->version, pins->reason, pins->date);
        auto reread = loadPins(copy);
        expectDetected("tampered pin file copy", reread && !compare(reread->lines, base.lines).empty());
        std::ofstream(scratch / "malformed_pins.txt", std::ios::binary) << "# mg.regression pins version=1\n# reason: x\ncase=a value=1\n";
        expectDetected("malformed pin line refused", !loadPins(scratch / "malformed_pins.txt"));
    }
    {  // 7. a contrast with its cases swapped must fail (contrast checks can fail)
        auto list = regression::contrasts();
        for (auto& k : list) std::swap(k.low, k.high);
        std::set<std::string> cats;
        expectDetected("all contrasts fail when low/high are swapped", evalContrasts(base, list, false, cats) == static_cast<int>(list.size()));
    }
    {  // 8. exceptions fail when the declaration is ignored (declared cases replaced by undeclared ones)
        Computed c = base;
        c.metrics["exception.ninths_declared"] = c.metrics["exception.ninths_undeclared"];
        c.metrics["exception.swung_declared"] = c.metrics["exception.swung_undeclared"];
        int total = 0;
        expectDetected("exceptions fail without their declarations", evalExceptions(c, false, total) == 2);
    }
    if (missed) {
        std::printf("selftest: FAILED %d perturbation(s) not detected\n", missed);
        return 1;
    }
    std::printf("selftest: OK all perturbations detected (version %d)\n", pins->version);
    return 0;
}

int usage() {
    std::fprintf(stderr, "usage: regression_tool check <repo> | check-file <repo> <pins> | report <repo> | repin <repo> --reason <text> [--out-dir <dir>] | selftest <repo> <scratch>\n");
    return 2;
}

}  // namespace

MG_TEST_MAIN_ARGS(regression_tool, int argc, char** argv) {
    std::vector<std::string> a(argv + 1, argv + argc);
    if (a.size() < 2) return usage();
    const fs::path repo = a[1];
    if (a[0] == "check" && a.size() == 2) {
        const int v = latestVersion(repo / kPinDir);
        if (v == 0) { std::printf("ERROR no pin file in %s\n", (repo / kPinDir).string().c_str()); return 1; }
        if (v > kLastPinsBeforeThemeEntry && !oldPinsHold(repo)) { std::printf("regression: FAILED the older pins\n"); return 1; }
        return runCheck(repo, repo / kPinDir / ("library_v" + std::to_string(v) + ".txt"));
    }
    if (a[0] == "check-file" && a.size() == 3) return runCheck(repo, a[2]);
    if (a[0] == "report" && a.size() == 2) return runReport(repo);
    if (a[0] == "repin") return runRepin(repo, std::vector<std::string>(a.begin() + 2, a.end()));
    if (a[0] == "selftest" && a.size() == 3) return runSelftest(repo, a[2]);
    return usage();
}
