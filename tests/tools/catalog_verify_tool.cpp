// MG-3613 (F06 profile revalidation), MG-3615 (F08 parameter contracts) and MG-3616 (F09 catalogue verification
// matrix). Qt-free, deterministic, synthetic fixtures only (no chart, private song or MIDI file is read).
//   profiles [OUT.tsv]       every existing-part profile on four synthetic lanes: changed fields per original event,
//                            no-ops, refusals; changed fields must stay inside the declared fields, attacks one-to-one
//   params [OUT.tsv|-] [ROOT [--write]]
//                            strategy parameters agree across registry.run, checkParamValue and editPerformance
//                            (min, max, outside, NaN, fraction, unknown, missing = default); every morph policy key in
//                            the MCP schema agrees with applyPolicy (schema-invalid requests are refused). With ROOT,
//                            the per-parameter contract and effect file tests/catalog/parameter-contracts.tsv
//                            (fingerprints at min, default and max on the catalogue fixture) must be fresh.
//   defects                  regressions for the F05 (MG-3612) defects: each reproducer refuses or runs cleanly
//   matrix ROOT [--write]    per-id matrix: fixture hash, replay, state isolation, serial vs 4 threads, edge sweep;
//                            observed throws equal tests/catalog/verification-exceptions.json (kinds: throws,
//                            output, skipped, source-only); the committed
//                            tests/catalog/verification-matrix.json is fresh
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <limits>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/generators/catalog_metadata.h"
#include "midigenesis/generators/control_response.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/generators/inplace_repitch.h"
#include "midigenesis/generators/performance_edit.h"
#include "midigenesis/theory/theory.h"
#include "../../src/mcp/tools/performance_policy_schema.h"

using namespace mg;
using namespace mg::gen;

namespace {

namespace fs = std::filesystem;

bool readFile(const fs::path& p, std::string& out) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return false;
    std::stringstream ss;
    ss << in.rdbuf();
    out.clear();
    for (char c : ss.str())
        if (c != '\r') out += c;
    return true;
}
bool writeFile(const fs::path& p, const std::string& text) {
    std::ofstream out(p, std::ios::binary);
    out << text;
    return static_cast<bool>(out);
}

struct Outcome {
    enum Kind { Ok, Refused, Threw } kind = Ok;
    std::string code;  // error code or exception text
    std::vector<Note> notes;
    std::string fp;
};

Outcome guarded(const std::function<Result<std::vector<Note>>()>& fn) {
    Outcome o;
    try {
        auto r = fn();
        if (!r) {
            o.kind = Outcome::Refused;
            o.code = r.error().code;
        } else {
            o.notes = r.value();
            o.fp = catalogFingerprint(o.notes);
        }
    } catch (const std::exception& e) {
        o.kind = Outcome::Threw;
        o.code = e.what();
    } catch (...) {
        o.kind = Outcome::Threw;
        o.code = "unknown exception";
    }
    return o;
}

Outcome runOnce(const GeneratorRegistry& reg, const std::string& id, const StrategyInput& in) {
    return guarded([&] { return reg.run(id, in, RandomStream(kCatalogFixtureSeed)); });
}

// ---------------- synthetic contexts ----------------
Context makeContext(int tonic, const std::string& scale, int num, int den, int bars,
                    const std::function<std::vector<int>(const ChordEvent&)>& reshape = nullptr, bool chords = true) {
    Context c;
    c.timeMap.setTempo(0, 120);
    if (num != 4 || den != 4) c.timeMap.setMeter(0, num, den);
    c.key = {tonic, scale};
    if (!chords) return c;
    const bool minor = scale.find("minor") != std::string::npos;
    const char* prog[] = {"i", "VI", "III", "VII"};
    const char* progMajor[] = {"I", "IV", "V", "I"};
    for (int b = 0; b < bars; ++b) {
        auto ch = theory::romanToChord(minor ? prog[b % 4] : progMajor[b % 4], c.key);
        if (!ch) continue;
        ChordEvent e;
        e.start = c.timeMap.barToTick(b);
        e.duration = c.timeMap.ticksPerBar(b);
        e.roman = minor ? prog[b % 4] : progMajor[b % 4];
        e.symbol = ch.value().symbol(true);
        e.root = ch.value().root;
        e.pitchClasses = ch.value().pitchClasses();
        if (reshape) e.pitchClasses = reshape(e);
        c.chords.push_back(e);
    }
    return c;
}

struct EdgeCase {
    std::string name;
    std::function<void(StrategyInput&)> apply;
};

const std::vector<EdgeCase>& edgeCases() {
    static const std::vector<EdgeCase> cases{
        {"c_major", [](StrategyInput& in) { in.ctx = makeContext(0, "major", 4, 4, 8); }},
        {"meter_2_4", [](StrategyInput& in) { in.ctx = makeContext(2, "minor", 2, 4, 8); }},
        {"meter_3_4", [](StrategyInput& in) { in.ctx = makeContext(2, "minor", 3, 4, 8); }},
        {"meter_6_8", [](StrategyInput& in) { in.ctx = makeContext(2, "minor", 6, 8, 8); }},
        {"meter_12_8", [](StrategyInput& in) { in.ctx = makeContext(2, "minor", 12, 8, 8); }},
        {"power_chords", [](StrategyInput& in) {
             in.ctx = makeContext(2, "minor", 4, 4, 8, [](const ChordEvent& e) { return std::vector<int>{e.root, (e.root + 7) % 12}; });
         }},
        {"single_pc_chords", [](StrategyInput& in) {
             in.ctx = makeContext(2, "minor", 4, 4, 8, [](const ChordEvent& e) { return std::vector<int>{e.root}; });
         }},
        {"no_chords", [](StrategyInput& in) { in.ctx = makeContext(2, "minor", 4, 4, 8, nullptr, false); }},
        {"one_bar", [](StrategyInput& in) { in.bars = 1; }},
        {"narrow_register", [](StrategyInput& in) { in.high = in.low + 1; }},
        {"wide_register", [](StrategyInput& in) {
             in.low = std::max(0, in.low - 24);
             in.high = std::min(127, in.high + 24);
         }},
    };
    return cases;
}

std::string outputViolation(const Outcome& o, const StrategyInput& in) {
    const Tick t0 = in.ctx.barTick(in.startBar), t1 = in.ctx.barTick(in.startBar + in.bars);
    for (const auto& n : o.notes) {
        if (n.pitch < 0 || n.pitch > 127) return "pitch outside 0..127";
        if (n.velocity < 1 || n.velocity > 127) return "velocity outside 1..127";
        if (n.duration <= 0) return "non-positive duration";
        if (n.start < t0 || n.start >= t1) return "onset outside the requested bars";
    }
    return {};
}

// ---------------- F06 profiles ----------------
struct Lane {
    std::string name;
    std::string source;  // generator id that wrote the synthetic lane
    bool percussion = false;
    std::vector<Note> notes;
    StrategyInput input;
};

std::vector<Lane> profileLanes(const GeneratorRegistry& reg) {
    std::vector<Lane> lanes;
    const auto first = [](const std::vector<std::string>& v, const char* prefix) { return std::string(prefix) + v.front(); };
    const std::pair<std::string, std::string> specs[] = {
        {"lead", "contour_arch"}, {"bass", first(bassStyles(), "bass_")}, {"chords", first(compStyles(), "comp_")},
        {"drums", first(drumStyles(), "drums_")}};
    for (const auto& [name, id] : specs) {
        Lane l;
        l.name = name;
        l.source = id;
        l.percussion = name == "drums";
        const auto info = reg.info(id).value();
        l.input = catalogFixtureInput(info);
        auto out = reg.run(id, l.input, RandomStream(kCatalogFixtureSeed));
        if (!out) throw std::runtime_error("profile lane " + id + ": " + out.error().message);
        l.notes = out.value();
        for (std::size_t i = 0; i < l.notes.size(); ++i) l.notes[i].id = static_cast<StableId>(i + 1);
        lanes.push_back(std::move(l));
    }
    return lanes;
}

std::set<std::string> declaredFields(const PerformanceEditor& e) {
    std::set<std::string> f;
    std::istringstream ss(e.fields);
    for (std::string w; ss >> w;) f.insert(w);
    return f;
}

int profiles(const std::string& outPath) {
    const auto& reg = GeneratorRegistry::builtin();
    const auto lanes = profileLanes(reg);
    std::string tsv = "id\tadapter\tdeclared_fields\tattack_motion\tlane\toutcome\tchanged_events\tchanged_fields\tevents_changed_by_field\tviolations\toutput_sha256\n";
    int count = 0, motion = 0, runs = 0, changed = 0, noop = 0, refused = 0, gated = 0, violations = 0, nondeterministic = 0;
    std::map<std::string, int> noopReasons;
    for (const auto& s : reg.list(true)) {
        const auto* editor = editorFor(s.id);
        if (!editor) continue;
        ++count;
        const auto fields = declaredFields(*editor);
        motion += fields.contains("start");
        std::string declared;
        for (const auto& f : fields) declared += (declared.empty() ? "" : " ") + f;
        for (const auto& lane : lanes) {
            ++runs;
            std::string outcome, changedFields, byField, problem, outputFp;
            int changedEvents = 0;
            // The chart surface refuses these lane kinds before any editor runs (chart_writer.cpp morphChart).
            if (percussionEditor(s.id) && !lane.percussion) {
                outcome = "no-op: role or instrument mismatch (percussion editor on a pitched lane, refused by the chart surface)";
                ++gated;
            } else if ((s.id.starts_with("arp_") || s.id.starts_with("bass_") || s.id.starts_with("comp_")) && lane.percussion) {
                outcome = "no-op: role or instrument mismatch (pitched articulation on a percussion lane, refused by the chart surface)";
                ++gated;
            } else {
                auto edit = [&] {
                    RandomStream rng(kCatalogFixtureSeed);
                    return guarded([&] { return editPerformance(reg, s.id, lane.notes, lane.input, rng, nullptr); });
                };
                const auto a = edit(), b = edit();
                if (a.kind != b.kind || a.fp != b.fp || a.code != b.code) {
                    problem += "nondeterministic; ";
                    ++nondeterministic;
                }
                outputFp = a.fp;
                if (a.kind == Outcome::Threw) {
                    outcome = "threw: " + a.code;
                    problem += "exception; ";
                } else if (a.kind == Outcome::Refused) {
                    outcome = "refused: " + a.code;
                    ++refused;
                } else {
                    std::map<StableId, const Note*> before;
                    for (const auto& n : lane.notes) before[n.id] = &n;
                    std::set<StableId> seen;
                    std::map<std::string, int> perField;
                    for (const auto& n : a.notes) {
                        const auto it = before.find(n.id);
                        if (it == before.end()) {
                            problem += "attack without a source id; ";
                            continue;
                        }
                        if (!seen.insert(n.id).second) problem += "duplicated attack " + std::to_string(n.id) + "; ";
                        const Note& o = *it->second;
                        bool any = false;
                        const std::pair<const char*, bool> diffs[] = {{"start", n.start != o.start}, {"duration", n.duration != o.duration},
                                                                      {"pitch", n.pitch != o.pitch}, {"velocity", n.velocity != o.velocity}};
                        for (const auto& [f, d] : diffs)
                            if (d) {
                                ++perField[f];
                                any = true;
                                if (!fields.contains(f)) problem += std::string("undeclared field ") + f + " on event " + std::to_string(n.id) + "; ";
                            }
                        changedEvents += any;
                    }
                    if (a.notes.size() != lane.notes.size())
                        problem += "attack count " + std::to_string(lane.notes.size()) + " -> " + std::to_string(a.notes.size()) + "; ";
                    for (const auto& [f, n] : perField) {
                        changedFields += (changedFields.empty() ? "" : " ") + f;
                        byField += (byField.empty() ? "" : " ") + f + "=" + std::to_string(n);
                    }
                    if (changedEvents) {
                        outcome = "changed";
                        ++changed;
                    } else {
                        outcome = "no-op: no matching event or pulse";
                        ++noop;
                    }
                }
            }
            if (outcome.starts_with("no-op")) ++noopReasons[outcome.substr(7)];
            if (!problem.empty()) ++violations;
            tsv += s.id + "\t" + editorSource(s.id) + "\t" + declared + "\t" + (fields.contains("start") ? "true" : "false") + "\t" +
                   lane.name + "\t" + outcome + "\t" + std::to_string(changedEvents) + "\t" + changedFields + "\t" + byField + "\t" +
                   problem + "\t" + outputFp + "\n";
            if (!problem.empty()) std::printf("profile %s on %s: %s\n", s.id.c_str(), lane.name.c_str(), problem.c_str());
        }
    }
    if (!outPath.empty() && !writeFile(outPath, tsv)) return 1;
    std::printf("profiles: %d (attack-motion %d), lanes %zu, runs %d: changed %d, no-op %d, role-gated %d, refused %d\n", count,
                motion, lanes.size(), runs, changed, noop, gated, refused);
    for (const auto& [why, n] : noopReasons) std::printf("  no-op %d: %s\n", n, why.c_str());
    // MG-3613 SC-001, SC-002: every registered profile runs on every lane and each run has one of the four outcomes.
    int registered = 0;
    for (const auto& s : reg.list(true)) registered += catalogClass(s.id) == "profile";
    if (count != registered || lanes.size() != 4 || runs != 4 * registered || changed + noop + gated + refused != runs) {
        std::printf("profiles: %d of %d registered profiles ran, %d runs on %zu lanes with %d outcomes\n", count, registered, runs, lanes.size(),
                    changed + noop + gated + refused);
        return 1;
    }
    std::printf("profiles: %d contract violations, %d nondeterministic\n", violations, nondeterministic);
    return violations ? 1 : 0;
}

// ---------------- F08 parameter contracts ----------------
// MG-3615 (FR-007a): one row per parameter of every registered strategy: audited unit, bounds, default and the effect
// on the catalogue fixture (fingerprint prefixes at min, default and max). Deterministic (FR-011).
std::string effectTable(const GeneratorRegistry& reg) {
    auto list = reg.list(true);
    std::sort(list.begin(), list.end(), [](const auto& a, const auto& b) { return a.id < b.id; });
    auto num = [](double v) {
        std::ostringstream o;
        o << v;
        return o.str();
    };
    auto short_ = [](const Outcome& o) { return o.kind == Outcome::Ok ? o.fp.substr(0, 12) : o.kind == Outcome::Refused ? o.code : std::string("threw"); };
    std::string tsv = "id\tparam\tunit\tmin\tmax\tdefault\tinteger\tenabled\tfp_min\tfp_default\tfp_max\teffect\n";
    for (const auto& s : list) {
        const bool enabled = reg.enabled(s.id);
        const auto base = catalogFixtureInput(s);
        for (const auto& p : s.params) {
            std::string fmin = "-", fdef = "-", fmax = "-", effect = "disabled: not run";
            if (enabled) {
                auto at = [&](double v) {
                    auto in = base;
                    in.params[p.name] = v;
                    return runOnce(reg, s.id, in);
                };
                const auto lo = at(p.min), def = at(p.def), hi = at(p.max);
                fmin = short_(lo);
                fdef = short_(def);
                fmax = short_(hi);
                if (lo.kind != Outcome::Ok || def.kind != Outcome::Ok || hi.kind != Outcome::Ok)
                    effect = "refused";
                else if (lo.fp != def.fp || hi.fp != def.fp)
                    effect = "changes output";
                else if ([&] {
                             // MG-3645 (Music R7 §4): interior values too, not only the bounds (rg_hemiola variant
                             // changes output at 1 only): quarter points, and every whole value of a narrow integer range.
                             std::vector<double> inner;
                             for (int k = 1; k <= 3; ++k) inner.push_back(p.min + (p.max - p.min) * k / 4.0);
                             if (p.integer || p.max - p.min <= 8)
                                 for (double v = std::ceil(p.min); v <= p.max && v - p.min <= 8; v += 1) inner.push_back(v);
                             for (double v : inner) {
                                 if (p.integer) v = std::round(v);
                                 if (v <= p.min || v >= p.max || v == p.def) continue;
                                 const auto o = at(v);
                                 if (o.kind == Outcome::Ok && o.fp != def.fp) return true;
                             }
                             return false;
                         }())
                    effect = "changes output at an interior value";
                else
                    effect = "no observable effect on the fixture";
                // MG-1545 / Music P9: a declared control effect set is checked against the measurement over the whole
                // range (catalog --control's default values); a change outside the declaration is written UNDECLARED.
                if (const auto fx = declaredControlEffects(s.id, p.name); !fx.empty()) {
                    std::vector<double> probe{p.min, p.max};
                    if (p.integer)
                        for (double v = p.min + 1; v < p.max && v - p.min <= 8; v += 1) probe.push_back(v);
                    const auto rep = controlResponse(reg, s.id, base, p.name, probe, fx, kCatalogFixtureSeed);
                    std::string declaredList;
                    for (const auto& f : fx) declaredList += (declaredList.empty() ? "" : ",") + f;
                    effect += "; declares " + declaredList;
                    if (!rep) effect += "; control check refused " + rep.error().code;
                    else if (!rep.value().undeclaredEffects.empty()) {
                        std::string u;
                        for (const auto& f : rep.value().undeclaredEffects) u += (u.empty() ? "" : ",") + f;
                        effect += "; UNDECLARED " + u;
                    }
                }
            }
            tsv += s.id + "\t" + p.name + "\t" + paramUnit(s.id, p.name) + "\t" + num(p.min) + "\t" + num(p.max) + "\t" + num(p.def) +
                   "\t" + (p.integer ? "true" : "false") + "\t" + (enabled ? "true" : "false") + "\t" + fmin + "\t" + fdef + "\t" + fmax +
                   "\t" + effect + "\n";
        }
        // MG-3645: one row for the in-place re-pitch mode: fp_min on a chord lane (two attacks of two voices per bar), fp_default on a single-note
        // line lane (catalogue fixture context, seed kCatalogFixtureSeed, defaults); fp_max unused.
        if (enabled && repitchEditor(s.id)) {
            auto lane = [&](bool chords) {
                std::vector<Note> v;
                StableId nid = 1;
                const int voicings[4][4] = {{50, 57, 62, 65}, {46, 53, 58, 62}, {53, 57, 60, 65}, {48, 55, 60, 64}};
                const int line[] = {62, 65, 69, 67, 65, 64, 62, 60, 58, 60, 62, 64, 65, 67, 69, 70};
                for (int bar = 0; bar < base.bars; ++bar)
                    for (int i = 0; i < 4; ++i)
                        if (chords)
                            v.push_back({nid++, base.ctx.barTick(base.startBar + bar) + (i / 2) * 960, 900, voicings[bar % 4][i], 80});
                        else
                            v.push_back({nid++, base.ctx.barTick(base.startBar + bar) + i * 480, 400, line[(bar * 4 + i) % 16], 80});
                RandomStream rng(kCatalogFixtureSeed);
                auto run = guarded([&] { return editPerformance(reg, s.id, v, base, rng, nullptr); });
                int moved = 0;
                if (run.kind == Outcome::Ok)
                    for (std::size_t i = 0; i < v.size() && i < run.notes.size(); ++i) moved += run.notes[i].pitch != v[i].pitch;
                return std::pair{run, moved};
            };
            const auto [chordRun, chordMoved] = lane(true);
            const auto [lineRun, lineMoved] = lane(false);
            std::string effect;
            if (chordRun.kind != Outcome::Ok || lineRun.kind != Outcome::Ok) effect = "in-place: refused on a fixture lane";
            else if (chordMoved || lineMoved) effect = "in-place: re-pitches existing notes";
            else effect = "in-place: no pitch change on the fixture lanes";
            tsv += s.id + "\tin_place\tmode\t-\t-\t-\t-\ttrue\t" + short_(chordRun) + "\t" + short_(lineRun) + "\t-\t" + effect + "\n";
        }
    }
    return tsv;
}

int params(const std::string& outPath, const std::string& root = {}, bool write = false) {
    const auto& reg = GeneratorRegistry::builtin();
    std::string tsv = "id\tparam\tunit\tcase\tvalue\trun\tcheck\tedit\tagreement\n";
    int cases = 0, disagreements = 0, documented = 0;
    auto codeOf = [](const Outcome& o) { return o.kind == Outcome::Ok ? std::string("ok") : o.code; };
    for (const auto& s : reg.list(true)) {
        if (!reg.enabled(s.id)) continue;
        const bool profile = performanceEditor(s.id);
        const auto base = catalogFixtureInput(s);
        // Missing parameters equal explicit defaults (the registry fills defaults).
        {
            auto explicitDefaults = base;
            for (const auto& p : s.params) explicitDefaults.params[p.name] = p.def;
            const auto a = runOnce(reg, s.id, base), b = runOnce(reg, s.id, explicitDefaults);
            ++cases;
            const bool agree = a.kind == b.kind && a.fp == b.fp;
            disagreements += !agree;
            tsv += s.id + "\t*\t\tmissing_equals_default\t\t" + codeOf(a) + "\t\t\t" + (agree ? "agree" : "DISAGREE") + "\n";
        }
        {
            auto unknown = base;
            unknown.params["zz_unknown"] = 1;
            const auto a = runOnce(reg, s.id, unknown);
            ++cases;
            const bool agree = a.kind == Outcome::Refused && a.code == "registry.unknown_param";
            disagreements += !agree;
            tsv += s.id + "\tzz_unknown\t\tunknown_name\t1\t" + codeOf(a) + "\t\t\t" + (agree ? "agree" : "DISAGREE") + "\n";
        }
        for (const auto& p : s.params) {
            const double width = p.max - p.min;
            std::vector<std::pair<std::string, double>> values{{"min", p.min}, {"max", p.max}, {"default", p.def},
                                                               {"below_min", p.min - std::max(1.0, width)},
                                                               {"above_max", p.max + std::max(1.0, width)},
                                                               {"nan", std::numeric_limits<double>::quiet_NaN()}};
            if (p.integer && width >= 1) values.emplace_back("fraction", std::floor(p.min) + 0.5);
            for (const auto& [name, v] : values) {
                ++cases;
                auto in = base;
                in.params[p.name] = v;
                const auto run = runOnce(reg, s.id, in);
                const auto st = checkParamValue(p, v);
                const std::string check = st ? "ok" : st.error().code;
                std::string edit = "-";
                if (profile) {
                    RandomStream rng(kCatalogFixtureSeed);
                    std::vector<Note> one{{1, 0, 240, (in.low + in.high) / 2, 90}};
                    const auto e = guarded([&] { return editPerformance(reg, s.id, one, in, rng, nullptr); });
                    // Only the parameter verdict is compared; other edit refusals are about the supplied events.
                    edit = e.kind == Outcome::Refused && e.code.starts_with("registry.") ? e.code : "accepted";
                }
                const bool inside = name == "min" || name == "max" || name == "default";
                std::string agreement;
                if (inside) {
                    const bool ok = check == "ok" && !(run.kind == Outcome::Refused && run.code.starts_with("registry.param")) &&
                                    (edit == "-" || edit == "accepted");
                    agreement = ok ? "agree" : "DISAGREE";
                } else if (name == "fraction") {
                    // MG-621: user-facing checks refuse fractions; registry.run keeps its documented truncation.
                    const bool users = check == "registry.param_integer" && (edit == "-" || edit == "registry.param_integer");
                    const bool runRefuses = run.kind == Outcome::Refused && run.code == "registry.param_integer";
                    agreement = !users ? "DISAGREE" : runRefuses ? "agree" : run.kind != Outcome::Refused ? "documented divergence (MG-621 run truncates)" : "DISAGREE";
                    documented += users && run.kind != Outcome::Refused;
                } else {
                    const bool ok = check == "registry.param_range" && run.kind == Outcome::Refused && run.code == "registry.param_range" &&
                                    (edit == "-" || edit == "registry.param_range");
                    agreement = ok ? "agree" : "DISAGREE";
                }
                if (agreement == "DISAGREE") {
                    ++disagreements;
                    std::printf("param %s.%s %s: run %s, check %s, edit %s\n", s.id.c_str(), p.name.c_str(), name.c_str(),
                                codeOf(run).c_str(), check.c_str(), edit.c_str());
                }
                std::ostringstream val;
                val << v;
                tsv += s.id + "\t" + p.name + "\t" + paramUnit(s.id, p.name) + "\t" + name + "\t" + val.str() + "\t" + codeOf(run) +
                       "\t" + check + "\t" + edit + "\t" + agreement + "\n";
            }
        }
    }
    // Morph policy keys: the MCP input schema against the native applyPolicy.
    const auto schema = mcp::performancePolicySchema(false);
    JsonArray lane;
    for (int i = 0; i < 16; ++i)
        lane.emplace_back(JsonObject{{"start", i * 240}, {"duration", 200}, {"pitch", 55 + (i * 5) % 24}, {"velocity", 60 + i * 3}});
    const int length = 16 * 240;
    std::set<int> all;
    for (int i = 1; i <= static_cast<int>(lane.size()); ++i) all.insert(i);
    int policyCases = 0, policyDisagree = 0, semantic = 0, scratchMutations = 0;
    auto probe = [&](const std::string& label, const Json& policy, bool schemaValid) {
        ++policyCases;
        JsonArray notes = lane;
        const auto r = applyPolicy(policy, JsonObject{{"channel", 0}}, length, all, notes);
        std::string verdict;
        if (!schemaValid && r) {
            verdict = "DISAGREE (schema refuses, native accepts)";
            ++policyDisagree;
            std::printf("policy %s: %s\n", label.c_str(), verdict.c_str());
        } else if (schemaValid && !r) {
            verdict = "semantic refusal: " + r.error().message;
            ++semantic;
        } else {
            verdict = "agree";
        }
        if (!r && Json(notes).dump() != Json(lane).dump()) {
            ++scratchMutations;  // the caller's scratch copy only; morphChart discards it with the refusal
            verdict += " (scratch copy touched before refusal)";
        }
        tsv += "policy\t" + label + "\t\t\t" + policy.dump() + "\t" + (r ? "accepted" : "refused") + "\t" +
               (schemaValid ? "schema-valid" : "schema-invalid") + "\t\t" + verdict + "\n";
    };
    for (const auto& [key, prop] : schema["properties"].asObject()) {
        if (key == "match" || key == "scope") continue;
        const auto type = prop["type"].asString();
        if (type == "integer") {
            const auto lo = prop["minimum"].asInt(), hi = prop["maximum"].asInt();
            probe(key + "=min", JsonObject{{key, lo}}, true);
            probe(key + "=max", JsonObject{{key, hi}}, true);
            if (lo > std::numeric_limits<std::int64_t>::min()) probe(key + "=min-1", JsonObject{{key, lo - 1}}, false);
            if (hi < std::numeric_limits<std::int32_t>::max()) probe(key + "=max+1", JsonObject{{key, hi + 1}}, false);
            probe(key + "=fraction", JsonObject{{key, static_cast<double>(lo) + 0.5}}, false);
            probe(key + "=string", JsonObject{{key, "1"}}, false);
        } else if (type == "boolean") {
            probe(key + "=true", JsonObject{{key, true}}, true);
            probe(key + "=string", JsonObject{{key, "yes"}}, false);
        } else if (type == "array") {
            const auto& items = prop["items"];
            if (items["type"].asString() == "integer") {
                const auto lo = items["minimum"].asInt(), hi = items["maximum"].asInt();
                const auto n = prop["minItems"].asInt();
                if (n == 2 && prop["maxItems"].asInt() == 2) {
                    probe(key + "=[min,max]", JsonObject{{key, JsonArray{lo, hi}}}, true);
                    probe(key + "=one item", JsonObject{{key, JsonArray{lo}}}, false);
                    probe(key + "=three items", JsonObject{{key, JsonArray{lo, lo, hi}}}, false);
                    if (hi < std::numeric_limits<std::int32_t>::max())
                        probe(key + "=[min,max+1]", JsonObject{{key, JsonArray{lo, hi + 1}}}, false);
                    probe(key + "=[min-1,max]", JsonObject{{key, JsonArray{lo - 1, hi}}}, false);
                } else {
                    probe(key + "=[min]", JsonObject{{key, JsonArray{lo}}}, true);
                    probe(key + "=empty", JsonObject{{key, JsonArray{}}}, false);
                    probe(key + "=[max+1]", JsonObject{{key, JsonArray{hi + 1}}}, false);
                }
            } else {
                probe(key + "=empty", JsonObject{{key, JsonArray{}}}, false);
                probe(key + "=not array", JsonObject{{key, 3}}, false);
            }
            probe(key + "=string", JsonObject{{key, "x"}}, false);
        }
    }
    probe("unknown key", JsonObject{{"zz_unknown", 1}}, false);
    probe("empty policy", JsonObject{}, false);
    // Illegal pairs: two catalogue actions at once, join_touching without its selector.
    probe("two actions", JsonObject{{"ax_register_exchange", JsonArray{48, 60}}, {"tr_dropout", JsonArray{0, 60}}}, true);
    probe("join_touching alone", JsonObject{{"join_touching", true}}, true);
    if (!outPath.empty() && outPath != "-" && !writeFile(outPath, tsv)) return 1;
    bool effectsOk = true;
    if (!root.empty()) {
        const auto table = effectTable(reg);
        if (table != effectTable(reg)) {
            effectsOk = false;
            std::printf("params: the contract and effect table differs between two derivations (nondeterministic)\n");
        }
        if (table.find("; UNDECLARED ") != std::string::npos || table.find("; control check refused ") != std::string::npos) {
            effectsOk = false;
            std::printf("params: a parameter changes a field its contract does not declare (see the effect column)\n");
        }
        const auto file = fs::path(root) / "tests" / "catalog" / "parameter-contracts.tsv";
        if (write && !writeFile(file, table)) return 1;
        std::string committed;
        if (!readFile(file, committed) || committed != table) {
            effectsOk = false;
            std::printf("params: tests/catalog/parameter-contracts.tsv is stale (run catalog_verify_tool params - ROOT --write)\n");
        }
        std::map<std::string, int> byEffect;
        int rows = -1;  // header
        for (std::size_t at = 0, next; (next = table.find('\n', at)) != std::string::npos; at = next + 1) {
            ++rows;
            if (rows > 0) ++byEffect[table.substr(table.rfind('\t', next) + 1, next - table.rfind('\t', next) - 1)];
        }
        std::printf("params: %d parameter rows", rows);
        for (const auto& [effect, n] : byEffect) std::printf(", %s %d", effect.c_str(), n);
        std::printf("%s\n", effectsOk ? ", effect table fresh" : "");
    }
    std::printf("params: %d strategy cases, %d disagreements, %d documented fraction divergences (MG-621)\n", cases, disagreements, documented);
    std::printf("policy: %d cases, %d disagreements, %d semantic refusals of schema-valid values, %d scratch copies touched before refusal\n",
                policyCases, policyDisagree, semantic, scratchMutations);
    const bool ok = !disagreements && !policyDisagree && effectsOk;
    std::printf("params: %s\n", ok ? "contracts agree across interfaces" : "FAILED");
    return ok ? 0 : 1;
}


// ---------------- F05 defect regressions (MG-3612) ----------------
int defects() {
    const auto& reg = GeneratorRegistry::builtin();
    int failures = 0, checks = 0;
    auto expect = [&](const std::string& what, bool ok, const Outcome& o) {
        ++checks;
        if (!ok) {
            ++failures;
            std::printf("defect regression FAILED: %s (%s %s)\n", what.c_str(),
                        o.kind == Outcome::Ok ? "ok" : o.kind == Outcome::Refused ? "refused" : "threw", o.code.c_str());
        }
    };
    auto input = [&](const std::string& id) { return catalogFixtureInput(reg.info(id).value()); };
    // Empty registers refuse instead of reading past an empty vector.
    for (const char* id : {"ca_rule90_texture", "life_texture", "tent_map_rhythm", "chord_tone_weighted"}) {
        auto in = input(id);
        in.ctx = makeContext(0, "major_pentatonic", 4, 4, 8);
        in.low = 65;
        in.high = 66;  // F and F sharp: no C major pentatonic pitch
        const auto o = runOnce(reg, id, in);
        expect(std::string(id) + " refuses a register without scale pitches", o.kind == Outcome::Refused && o.code == "generator.register", o);
    }
    {
        auto in = input("xenakis_sieve");
        in.low = 68;
        in.high = 69;  // no pitch in 3n+1 | 4n+2 | 5n
        const auto o = runOnce(reg, "xenakis_sieve", in);
        expect("xenakis_sieve refuses an empty sieve", o.kind == Outcome::Refused && o.code == "generator.register", o);
    }
    {
        auto in = input("tintinnabuli");
        in.ctx = makeContext(0, "major", 4, 4, 8);
        const auto o = runOnce(reg, "tintinnabuli", in);
        bool major = o.kind == Outcome::Ok && !o.notes.empty();
        for (const auto& n : o.notes)
            if (n.velocity == 65 && n.pitch % 12 != 0 && n.pitch % 12 != 4 && n.pitch % 12 != 7) major = false;
        expect("tintinnabuli T-voice sounds the C major triad in C major", major, o);
    }
    for (const char* id : {"at_ragtime_alternating", "at_sparse_comping_response", "at_stride", "at_waltz", "ax_register_exchange"})
        for (const auto* edge : {"power_chords", "single_pc_chords"}) {
            auto in = input(id);
            for (const auto& e : edgeCases())
                if (e.name == edge) e.apply(in);
            const auto o = runOnce(reg, id, in);
            expect(std::string(id) + " on " + edge + " does not throw", o.kind != Outcome::Threw && outputViolation(o, in).empty(), o);
        }
    for (int num : {1, 2})
        for (int variant : {0, 1, 2}) {
            for (const char* id : {"rg_additive_grouping", "rg_metric_displacement"}) {
                auto in = input(id);
                in.ctx = makeContext(2, "minor", num, 4, 8);
                in.params["variant"] = variant;
                const auto o = runOnce(reg, id, in);
                const bool refuse = std::string(id) == "rg_additive_grouping" || variant == 0 || num == 1;
                expect(std::string(id) + " in " + std::to_string(num) + "/4 variant " + std::to_string(variant),
                       refuse ? (o.kind == Outcome::Refused && o.code == "rhythm.infeasible")
                              : (o.kind == Outcome::Ok && outputViolation(o, in).empty() && !o.notes.empty()), o);
            }
        }
    for (int num : {9, 12}) {
        auto in = input("sp_weighted_grammar");
        in.ctx = makeContext(2, "minor", num, 8, 8);
        in.low = 60;
        in.high = 76;  // ten D minor pitches: the shortest register the engine accepts drifts the most
        const auto o = runOnce(reg, "sp_weighted_grammar", in);
        bool inside = o.kind == Outcome::Ok;
        for (const auto& n : o.notes) inside = inside && n.pitch >= in.low && n.pitch <= in.high;
        expect("sp_weighted_grammar stays inside the scale range in " + std::to_string(num) + "/8", inside, o);
    }
    std::printf("defect regressions: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}

// ---------------- F09 matrix ----------------
int matrix(const std::string& root, bool write) {
    const auto& reg = GeneratorRegistry::builtin();
    const auto dir = fs::path(root) / "tests" / "catalog";
    std::string text;
    Json fixtures, declared;
    if (readFile(dir / "fixtures.json", text)) fixtures = Json::parse(text).value();
    if (readFile(dir / "verification-exceptions.json", text)) declared = Json::parse(text).value();
    // Declared exceptions: "throws" are run and must still throw; "skipped" (undefined behaviour) are never run.
    std::map<std::string, Json> expected;
    for (const auto& e : declared["exceptions"].asArray()) expected[e["id"].asString() + "|" + e["context"].asString()] = e;
    auto list = reg.list(true);
    std::sort(list.begin(), list.end(), [](const auto& a, const auto& b) { return a.id < b.id; });
    // Serial forward pass, reverse pass (state isolation) and four threads over disjoint slices.
    std::map<std::string, Outcome> forward, reverse, threaded;
    for (const auto& s : list)
        if (reg.enabled(s.id)) forward[s.id] = runOnce(reg, s.id, catalogFixtureInput(s));
    for (auto it = list.rbegin(); it != list.rend(); ++it)
        if (reg.enabled(it->id)) reverse[it->id] = runOnce(reg, it->id, catalogFixtureInput(*it));
    {
        std::vector<std::map<std::string, Outcome>> parts(4);
        std::vector<std::thread> pool;
        for (std::size_t t = 0; t < parts.size(); ++t)
            pool.emplace_back([&, t] {
                for (std::size_t i = t; i < list.size(); i += parts.size())
                    if (reg.enabled(list[i].id)) parts[t][list[i].id] = runOnce(reg, list[i].id, catalogFixtureInput(list[i]));
            });
        for (auto& th : pool) th.join();
        for (auto& p : parts) threaded.merge(p);
    }
    int failures = 0, gaps = 0, edgeRuns = 0, edgeRefused = 0, throwsSeen = 0, skipped = 0;
    std::set<std::string> matched;
    std::map<std::string, int> statusCount;
    JsonArray rows;
    for (const auto& s : list) {
        JsonObject checks;
        JsonArray rowGaps;
        const bool enabled = reg.enabled(s.id);
        auto fail = [&](const std::string& why) {
            ++failures;
            std::printf("matrix %s: %s\n", s.id.c_str(), why.c_str());
        };
        // Source-only defects (undefined behaviour no test may execute) stay visible as gaps with their reproducer.
        for (const auto& [key, e] : expected)
            if (e["id"].asString() == s.id && e["kind"].asString() == "source-only") {
                rowGaps.emplace_back("source-only defect: " + e["reason"].asString());
                ++gaps;
            }
        if (!enabled) {
            rowGaps.emplace_back("disabled: not executed");
            ++gaps;
        } else {
            const auto& f = forward[s.id];
            const bool fixtureKnown = fixtures["fixtures"].contains(s.id);
            const bool fixtureOk = f.kind == Outcome::Ok && fixtureKnown && fixtures["fixtures"][s.id]["sha256"].asString() == f.fp;
            if (!fixtureKnown) {
                rowGaps.emplace_back("no committed fixture");
                ++gaps;
            } else if (!fixtureOk) {
                fail("fixture fingerprint differs from tests/catalog/fixtures.json");
            }
            checks["fixture"] = fixtureKnown ? (fixtureOk ? "pass" : "fail") : "gap";
            const auto again = runOnce(reg, s.id, catalogFixtureInput(s));
            const bool replay = again.kind == f.kind && again.fp == f.fp;
            if (!replay) fail("replay differs");
            checks["replay"] = replay ? "pass" : "fail";
            const bool isolation = reverse[s.id].fp == f.fp && reverse[s.id].kind == f.kind;
            if (!isolation) fail("reverse-order run differs (shared state)");
            checks["state_isolation"] = isolation ? "pass" : "fail";
            const bool concurrent = threaded[s.id].fp == f.fp && threaded[s.id].kind == f.kind;
            if (!concurrent) fail("4-thread run differs from serial");
            checks["serial_vs_concurrent"] = concurrent ? "pass" : "fail";
            JsonObject edges;
            for (const auto& edge : edgeCases()) {
                const auto key = s.id + "|" + edge.name;
                const auto dec = expected.find(key);
                if (dec != expected.end() && dec->second["kind"].asString() == "skipped") {
                    matched.insert(key);
                    edges[edge.name] = "skipped (declared undefined behaviour)";
                    ++skipped;
                    continue;
                }
                auto in = catalogFixtureInput(s);
                edge.apply(in);
                const auto o = runOnce(reg, s.id, in);
                ++edgeRuns;
                std::string verdict;
                if (o.kind == Outcome::Threw) {
                    ++throwsSeen;
                    if (dec != expected.end() && dec->second["kind"].asString() == "throws") {
                        matched.insert(key);
                        verdict = "throws (declared defect)";
                    } else {
                        fail(edge.name + ": undeclared exception: " + o.code);
                        verdict = "throws (UNDECLARED)";
                    }
                } else if (o.kind == Outcome::Refused) {
                    ++edgeRefused;
                    verdict = "refused: " + o.code;
                } else {
                    const auto bad = outputViolation(o, in);
                    if (!bad.empty()) {
                        if (dec != expected.end() && dec->second["kind"].asString() == "output") {
                            matched.insert(key);
                            verdict = "output defect (declared): " + bad;
                        } else {
                            fail(edge.name + ": " + bad);
                            verdict = "output defect (UNDECLARED): " + bad;
                        }
                    } else {
                        verdict = "pass";
                    }
                }
                if (dec != expected.end() && !matched.contains(key))
                    fail(edge.name + ": declared " + dec->second["kind"].asString() + " no longer reproduces (update the exceptions file)");
                edges[edge.name] = verdict;
            }
            checks["edges"] = std::move(edges);
        }
        // Test links: the named ctest entries that exercise this id.
        JsonArray tests{"catalog.integration", "catalog.cli_reachability", "catalog.f04_census", "catalog.f10_metadata",
                        "catalog.f09_matrix", "catalog.f08_params"};
        const auto klass = catalogClass(s.id);
        if (klass == "profile") tests.emplace_back("catalog.f06_profiles");
        if (klass == "selector" || klass == "action") tests.emplace_back("catalog.f08_params (policy)");
        // MG-3616: one explicit status per entry (failures fail the check and are never committed).
        const std::string status = !enabled ? "not executed" : rowGaps.empty() ? "verified" : "verified with gaps";
        ++statusCount[status];
        rows.emplace_back(JsonObject{{"id", s.id}, {"class", klass}, {"enabled", enabled}, {"status", status}, {"checks", std::move(checks)},
                                     {"tests", std::move(tests)}, {"gaps", std::move(rowGaps)}});
    }
    for (const auto& [key, e] : expected)
        if (!matched.contains(key) && e["kind"].asString() != "source-only") {
            ++failures;
            std::printf("matrix: declared exception %s did not occur\n", key.c_str());
        }
    const Json doc = JsonObject{{"schema", "midigenesis.catalog-verification-matrix"}, {"schema_version", 1},
                                {"scope", "Catalogue behaviour only: no music quality judgement and no music selection authority."},
                                {"denominator", static_cast<std::int64_t>(list.size())},
                                {"edge_contexts", [] {
                                     JsonArray a;
                                     for (const auto& e : edgeCases()) a.emplace_back(e.name);
                                     return Json(a);
                                 }()},
                                {"exceptions_file", "tests/catalog/verification-exceptions.json"}, {"entries", std::move(rows)}};
    const auto rendered = doc.dump(1) + "\n";
    if (write && !writeFile(dir / "verification-matrix.json", rendered)) return 1;
    std::string committed;
    const bool fresh = readFile(dir / "verification-matrix.json", committed) && committed == rendered;
    if (!fresh) {
        ++failures;
        std::printf("matrix: tests/catalog/verification-matrix.json is stale (run catalog_verify_tool matrix ROOT --write)\n");
    }
    std::printf("matrix status: verified %d, verified with gaps %d, not executed %d\n", statusCount["verified"],
                statusCount["verified with gaps"], statusCount["not executed"]);
    std::printf("matrix: %zu ids, %d edge runs (%d refused, %d threw, %d skipped as declared), %d gaps, %d failures%s\n", list.size(),
                edgeRuns, edgeRefused, throwsSeen, skipped, gaps, failures, failures ? "" : ", matrix fresh");
    return failures ? 1 : 0;
}

int usage() {
    std::fprintf(stderr, "usage: catalog_verify_tool profiles [OUT.tsv] | params [OUT.tsv|-] [ROOT [--write]] | defects | matrix ROOT [--write]\n");
    return 2;
}

}  // namespace

MG_TEST_MAIN_ARGS(catalog_verify_tool, int argc, char** argv) {
    if (argc < 2) return usage();
    const std::string cmd = argv[1];
    try {
        if (cmd == "profiles" && argc <= 3) return profiles(argc == 3 ? argv[2] : "");
        if (cmd == "defects" && argc == 2) return defects();
        if (cmd == "params" && argc <= 3) return params(argc == 3 ? argv[2] : "");
        if (cmd == "params" && (argc == 4 || (argc == 5 && std::string(argv[4]) == "--write"))) return params(argv[2], argv[3], argc == 5);
        if (cmd == "matrix" && (argc == 3 || (argc == 4 && std::string(argv[3]) == "--write"))) return matrix(argv[2], argc == 4);
    } catch (const std::exception& e) {
        std::printf("catalog_verify_tool: %s\n", e.what());
        return 1;
    }
    return usage();
}
