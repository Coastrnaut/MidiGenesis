// MG-1971: mgl.integer_param_fraction and mgl.integer_param_fraction_audit
// (specs/1971-mg-1971-mgl-plan-and-diagnostics-system-guard-part-2-of--part-5).
//   integer_param_fraction_check paths <tests/fixtures/mgl/mg1971>
//     a fraction for a whole-number parameter is refused on every path that takes one (track PARAM, section override
//     PARAM, the JSON form, the shared strategy-parameter check of the CLI --param and MCP generator tools); a
//     parameter the engine rounds down is warned about and compiles.
//   integer_param_fraction_check audit <tests/mgl/integer_param_fraction_allow.txt>
//     every built-in parameter that is neither marked integer nor truncated changes the notes somewhere between k and
//     k + 0.5; a planted strategy that floors an unmarked parameter is reported.
// The engine and parameter of the planted plans are chosen at run time, so no engine id is pinned. Qt-free, offline.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/core/random.h"
#include "midigenesis/core/score.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/parser.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
using namespace mg;

std::string readText(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

std::string replaceAll(std::string s, const std::string& a, const std::string& b) {
    for (std::size_t at = s.find(a); at != std::string::npos; at = s.find(a, at + b.size())) s.replace(at, a.size(), b);
    return s;
}

struct Pick {
    gen::StrategyInfo info;
    gen::ParamSpec spec;
};

// The first enabled built-in strategy with a parameter marked `integer` (or `truncated`) whose range holds 2..3.
std::optional<Pick> firstWith(bool truncated) {
    for (const auto& info : gen::GeneratorRegistry::builtin().list()) {
        if (info.roles.empty()) continue;
        for (const auto& p : info.params)
            if ((truncated ? p.truncated : p.integer) && p.min <= 2 && p.max >= 3) return Pick{info, p};
    }
    return std::nullopt;
}

std::string fill(const std::string& text, const Pick& p, const std::string& value) {
    std::string role = roleName(p.info.roles.front());
    for (char& c : role) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return replaceAll(replaceAll(replaceAll(replaceAll(text, "@ENGINE@", p.info.id), "@ROLE@", role), "@PARAM@", p.spec.name), "@VALUE@", value);
}

const mgl::Diagnostic* find(const mgl::PlanCheck& c, const std::string& code) {
    for (const auto& d : c.diagnostics)
        if (d.code == code) return &d;
    return nullptr;
}

void dump(const mgl::PlanCheck& c) {
    for (const auto& d : c.diagnostics) std::printf("  %s %s\n", d.code.c_str(), d.message.c_str());
}

void casePaths(const std::string& fx) {
    const auto whole = firstWith(false);
    check(whole.has_value(), "a built-in strategy has an integer parameter with 2..3 in range");
    if (whole) {
        std::printf("integer parameter: %s %s\n", whole->info.id.c_str(), whole->spec.name.c_str());
        for (const char* name : {"track_param.mgl", "override_param.mgl", "json_param.json"}) {
            const auto c = mgl::checkPlan(fill(readText(fx + "/" + name), *whole, "2.7"));
            const auto* d = find(c, "mgl.sem.param_integer");
            check(!c.ok() && d && d->message.find("'" + whole->spec.name + "'") != std::string::npos && d->hint == "use 2 or 3",
                  std::string(name) + ": mgl.sem.param_integer naming the parameter, hint 'use 2 or 3'");
            if (!d) dump(c);
            check(!c.preview || !c.flags.size(), std::string(name) + ": nothing was compiled");
            const auto ok = mgl::checkPlan(fill(readText(fx + "/" + name), *whole, "3"));
            check(!find(ok, "mgl.sem.param_integer"), std::string(name) + ": 3 is accepted");
            const auto out = mgl::checkPlan(fill(readText(fx + "/" + name), *whole, std::to_string(whole->spec.max + 0.5)));
            check(find(out, "mgl.sem.param_range") && !find(out, "mgl.sem.param_integer"), std::string(name) + ": an out-of-range fraction gives param_range first");
        }
        const auto st = gen::checkStrategyParam(whole->info, whole->spec.name, 2.7);
        check(!st.ok() && st.error().code == "params.integer", "checkStrategyParam (CLI --param, MCP generator tools): params.integer");
        check(gen::checkStrategyParam(whole->info, whole->spec.name, 3.0).ok(), "checkStrategyParam accepts 3");
    }
    const auto cut = firstWith(true);
    if (cut) {
        std::printf("truncated parameter: %s %s\n", cut->info.id.c_str(), cut->spec.name.c_str());
        const auto c = mgl::checkPlan(fill(readText(fx + "/truncated_param.mgl"), *cut, "2.7"));
        const auto* d = find(c, "mgl.sem.param_truncated");
        check(c.ok() && d && d->message.find("is played as 2") != std::string::npos, "truncated_param: a warning 'is played as 2' and the plan is ok");
        if (!d) dump(c);
        auto p = mgl::parseAny(fill(readText(fx + "/truncated_param.mgl"), *cut, "2.7"));
        check(p.ok() && mgl::compile(*p.document).ok(), "truncated_param compiles");
    } else {
        std::printf("no built-in truncated parameter holds 2..3; the truncated path is covered by the audit marks\n");
    }
}

// ---------------- audit ----------------
using NoteKey = std::tuple<Tick, Tick, int, int>;
std::vector<NoteKey> keys(const std::vector<Note>& ns) {
    std::vector<NoteKey> out;
    for (const auto& n : ns) out.emplace_back(n.start, n.duration, n.pitch, n.velocity);
    return out;
}

std::optional<std::vector<NoteKey>> runAt(const gen::GeneratorRegistry& reg, const gen::StrategyInfo& info, const std::string& param, double v) {
    gen::StrategyInput in = gen::catalogFixtureInput(info);
    for (const auto& p : info.params)
        if (p.optIn) in.params[p.name] = p.max;  // opt-in parameters on
    in.params[param] = v;
    auto r = reg.run(info.id, in, RandomStream(2026));
    if (!r.ok()) return std::nullopt;
    return keys(r.value());
}

// Parameters that give the same notes at k and k + 0.5 for all three probes.
std::vector<std::pair<std::string, std::string>> suspects(const gen::GeneratorRegistry& reg) {
    std::vector<std::pair<std::string, std::string>> out;
    for (const auto& info : reg.list()) {
        for (const auto& p : info.params) {
            if (p.integer || p.truncated || p.max - p.min < 1) continue;
            const double hi = p.max - 0.5;
            std::vector<double> ks{std::ceil(p.min), std::floor((p.min + p.max) / 2), std::floor(p.max) - 1};
            bool same = true, probed = false;
            for (double k : ks) {
                k = std::max(p.min, std::min(k, hi));
                const auto a = runAt(reg, info, p.name, k), b = runAt(reg, info, p.name, k + 0.5);
                if (!a || !b) continue;  // the engine refuses this input: no evidence either way
                probed = true;
                if (*a != *b) {
                    same = false;
                    break;
                }
            }
            if (probed && same) out.emplace_back(info.id, p.name);
        }
    }
    return out;
}

void caseAudit(const std::string& allowPath) {
    std::set<std::pair<std::string, std::string>> allow;
    std::istringstream in(readText(allowPath));
    std::string line;
    std::getline(in, line);  // header
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        const auto t1 = line.find('\t'), t2 = line.find('\t', t1 + 1);
        check(t1 != std::string::npos && t2 != std::string::npos && t2 + 1 < line.size(), "allow-list row has engine, param and reason: " + line);
        if (t2 != std::string::npos) allow.insert({line.substr(0, t1), line.substr(t1 + 1, t2 - t1 - 1)});
    }
    std::size_t found = 0;
    for (const auto& [engine, param] : suspects(gen::GeneratorRegistry::builtin())) {
        ++found;
        std::printf("suspect %s %s%s\n", engine.c_str(), param.c_str(), allow.count({engine, param}) ? " (allowed)" : "");
        check(allow.count({engine, param}) == 1, "unmarked parameter rounded down: " + engine + " " + param);
    }
    std::printf("suspects: %zu\n", found);

    // Planted: a strategy that floors an unmarked parameter must be reported.
    gen::GeneratorRegistry planted;
    gen::StrategyInfo info;
    info.id = "planted_floor";
    info.name = "planted floor";
    info.category = "melody";
    info.roles = {TrackRole::Lead};
    info.description = "test strategy: notes = floor(count)";
    info.provenance = "test";
    info.params = {gen::ParamSpec{"count", 1, 8, 4, "notes", false, false, false}};
    check(planted
              .add(info,
                   [](const gen::StrategyInput& in, RandomStream&) -> Result<std::vector<Note>> {
                       std::vector<Note> ns;
                       const int n = static_cast<int>(std::floor(in.param("count")));
                       for (int i = 0; i < n; ++i) ns.push_back(Note{0, i * 480, 480, 60 + i, 90});
                       return ns;
                   })
              .ok(),
          "planted strategy registered");
    const auto s = suspects(planted);
    check(s.size() == 1 && s[0].second == "count", "the planted floor is reported");
}
}  // namespace

MG_TEST_MAIN_ARGS(integer_param_fraction_check, int argc, char** argv) {
    if (argc < 3) {
        std::printf("usage: integer_param_fraction_check paths|audit <path>\n");
        return 2;
    }
    const std::string which = argv[1];
    if (which == "paths") casePaths(argv[2]);
    else if (which == "audit") caseAudit(argv[2]);
    else {
        std::printf("unknown case %s\n", which.c_str());
        return 2;
    }
    if (failures) return 1;
    std::printf("integer_param_fraction_check %s: OK\n", which.c_str());
    return 0;
}
