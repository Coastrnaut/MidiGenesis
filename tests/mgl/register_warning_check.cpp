// MG-1972: mgl.register_warning (specs/1972-mg-1972-mgl-plan-and-diagnostics-system-guard-part-2-of--part-6).
//   register_warning_check <tests/fixtures/mgl/mg1972>
// Cases: warn, first_fit, none_fits, clean, lint_agrees, compile_honest, timing. A REGISTER the track's engine refuses gives the
// warning mgl.sem.register_engine_fit at validation, naming the narrowest span it accepts and an engine of the role
// that plays the written band (whose own probe is feasible); the lint names the same engine; the compile either
// announces its fallback or fails with the engine's code, never plays the refused engine silently. Qt-free, offline.
#include "mg_test_main.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/generators/engine_limits.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/arrangement.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/semantic.h"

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

std::vector<const mgl::Diagnostic*> fitWarnings(const std::vector<mgl::Diagnostic>& ds) {
    std::vector<const mgl::Diagnostic*> out;
    for (const auto& d : ds)
        if (d.code == mgl::kRegisterEngineFitCode) out.push_back(&d);
    return out;
}

// The engine named by "; or use <fit>, which works in": empty when none.
std::string namedFit(const std::string& text) {
    const std::string a = "; or use ";
    const auto at = text.find(a);
    if (at == std::string::npos) return {};
    const auto end = text.find(',', at + a.size());
    return text.substr(at + a.size(), end - at - a.size());
}

void caseWarn(const std::string& fx) {
    const auto c = mgl::checkPlan(readText(fx + "/narrow_lead.mgl"));
    const auto w = fitWarnings(c.diagnostics);
    // The warning itself refuses nothing: validation's engine stage (engine fallback off) still decides whether the
    // plan is valid, and here reports the engine's own refusal as mgl.compile.engine_failed.
    for (const auto& d : c.diagnostics)
        check(d.code != mgl::kRegisterEngineFitCode || d.severity == mgl::Severity::Warning, "warn: the new code is never an error");
    check(w.size() == 1, "warn: exactly one mgl.sem.register_engine_fit");
    if (w.empty()) return;
    const auto& d = *w.front();
    std::printf("warn: %s\n", d.message.c_str());
    check(d.severity == mgl::Severity::Warning && d.path == "/tracks/0/register", "warn: a warning at /tracks/0/register");
    check(d.message.find("engine phrase_sentence cannot play track 'MELODY' in REGISTER C5..E5 (4 semitones); it needs at least ") == 0,
          "warn: names engine, track, written band and span");
    check(d.message.find(" semitones, e.g. C5..") != std::string::npos, "warn: an example range");
    const std::string fit = namedFit(d.message);
    check(!fit.empty() && fit != "phrase_sentence", "warn: names another engine that fits");
    const auto p = mgl::probeEngine(fit, TrackRole::Lead, 72, 76, gen::GeneratorRegistry::builtin());
    check(p.known && p.registerFeasible, "warn: the named engine's own probe plays C5..E5");
}

// T015, FR-003: the engine named is the first one that plays the band, in the order fallbackChain(role), then the
// catalogue; asking again names the same one.
void caseFirstFit(const std::string& fx) {
    const auto& reg = gen::GeneratorRegistry::builtin();
    std::vector<std::string> order;
    const auto add = [&](const std::string& id) {
        if (id != "phrase_sentence" && std::find(order.begin(), order.end(), id) == order.end()) order.push_back(id);
    };
    for (const auto& id : gen::fallbackChain(TrackRole::Lead)) add(id);
    for (const auto& s : reg.list(true))
        if (std::find(s.roles.begin(), s.roles.end(), TrackRole::Lead) != s.roles.end()) add(s.id);
    // C5..E5 of the plan, and C5..C#5, where the engines at the front of the order refuse
    std::size_t furthest = 0;
    for (const auto& [low, high] : {std::pair{72, 76}, std::pair{72, 73}, std::pair{72, 72}}) {
        std::string first;
        std::size_t at = 0;
        for (; at < order.size() && first.empty(); ++at) {
            const auto p = mgl::probeEngine(order[at], TrackRole::Lead, low, high, reg);
            if (p.known && p.registerFeasible) first = order[at];
        }
        if (!first.empty()) furthest = std::max(furthest, at);
        mgl::ProbeCache one, two;
        const auto a = mgl::registerFit("phrase_sentence", TrackRole::Lead, low, high, reg, one);
        const auto b = mgl::registerFit("phrase_sentence", TrackRole::Lead, low, high, reg, two);
        const std::string band = std::to_string(low) + ".." + std::to_string(high);
        std::printf("first_fit %s: %s (place %zu of %zu)\n", band.c_str(), a.fit.value_or("").c_str(), at, order.size());
        check(!a.feasible && a.fit.value_or("") == first, "first_fit " + band + ": names " + a.fit.value_or("none") + ", the first that plays it is " + first);
        check(b.fit == a.fit, "first_fit " + band + ": asked again it names " + b.fit.value_or("none"));
    }
    check(furthest > 1, "first_fit: in one band the first of the order refuses, so the order is walked");
    const std::string text = readText(fx + "/narrow_lead.mgl");
    const auto once = mgl::checkPlan(text), again = mgl::checkPlan(text);
    const auto w1 = fitWarnings(once.diagnostics), w2 = fitWarnings(again.diagnostics);
    check(w1.size() == 1 && w2.size() == 1 && w1.front()->message == w2.front()->message, "first_fit: the same plan gives the same sentence twice");
}

void caseNoneFits(const std::string& fx) {
    // Of the built-in engines one always fits a narrow lead, so the list of engines here holds the refused one only.
    const auto& builtin = gen::GeneratorRegistry::builtin();
    gen::GeneratorRegistry one;
    const auto info = builtin.info("phrase_sentence");
    check(info.ok() && one.add(info.value(), [&](const gen::StrategyInput& in, RandomStream& rs) { return builtin.run("phrase_sentence", in, rs, false); }).ok(),
          "none_fits: a registry with phrase_sentence only");
    const auto p = mgl::parseAny(readText(fx + "/none_fits.mgl"));
    check(p.ok(), "none_fits: parses");
    if (!p.ok()) return;
    const auto found = mgl::checkRegisterFit(*p.document, one);
    const auto w = fitWarnings(found);
    check(w.size() == 1, "none_fits: one warning");
    if (w.empty()) return;
    std::printf("none_fits: %s\n", w.front()->message.c_str());
    check(w.front()->message.find("; no built-in engine of role lead works in C5..C#5") != std::string::npos,
          "none_fits: says no built-in engine of role lead works in C5..C#5");
}

void caseClean(const std::string& fx) {
    const auto c = mgl::checkPlan(readText(fx + "/fits.mgl"));
    check(c.ok() && fitWarnings(c.diagnostics).empty(), "clean: a wide register gives no register_engine_fit");
    for (const auto& d : c.diagnostics) check(d.code != mgl::kRegisterEngineFitCode, "clean: no new code " + d.code);
}

void caseLintAgrees(const std::string& fx) {
    const auto text = readText(fx + "/narrow_lead.mgl");
    const auto c = mgl::checkPlan(text);
    const auto w = fitWarnings(c.diagnostics);
    const auto p = mgl::parseAny(text);
    check(p.ok(), "lint_agrees: parses");
    if (!p.ok() || w.empty()) return;
    const auto r = mgl::lintPlan(*p.document);
    bool found = false;
    for (const auto& f : r.findings) {
        if (f.rule != "lint.register.engine_minimum") continue;
        found = true;
        check(f.severity == mgl::Severity::Error, "lint_agrees: lint.register.engine_minimum stays an error");
        check(f.hint.find("narrower band") == std::string::npos, "lint_agrees: the old 'narrower band' suffix is gone");
        check(namedFit(f.hint) == namedFit(w.front()->message), "lint_agrees: the lint names the same engine (" + namedFit(f.hint) + ")");
    }
    check(found, "lint_agrees: the lint reports lint.register.engine_minimum");
}

void caseCompileHonest(const std::string& fx) {
    const auto p = mgl::parseAny(readText(fx + "/narrow_lead.mgl"));
    check(p.ok(), "compile_honest: parses");
    if (!p.ok()) return;
    for (bool fallback : {true, false}) {
        mgl::CompileOptions o;
        o.engineFallback = fallback;
        const auto r = mgl::compile(*p.document, o);
        bool announced = false, engineCode = false;
        for (const auto& d : r.diagnostics) {
            if (d.code == "mgl.compile.engine_fallback" && d.message.find("MELODY") != std::string::npos) announced = true;
            if (d.message.find("phrase.infeasible") != std::string::npos || d.code == "mgl.compile.engine_failed") engineCode = true;
        }
        const std::string tag = std::string("compile_honest (fallback ") + (fallback ? "on" : "off") + "): ";
        std::printf("%sok=%d announced=%d engine_code=%d\n", tag.c_str(), r.ok() ? 1 : 0, announced ? 1 : 0, engineCode ? 1 : 0);
        if (r.ok()) {
            check(announced, tag + "a compile that plays must announce the fallback");
            for (const auto& t : r.composition->tracks)
                if (t.name == "MELODY")
                    for (const auto& n : t.notes) check(n.pitch >= 72 && n.pitch <= 76, tag + "every note lies in C5..E5");
        } else {
            check(engineCode, tag + "a failed compile names the engine's refusal");
        }
    }
}

std::string eightTracks(const std::string& text) {
    const auto at = text.find("TRACK MELODY");
    const std::string head = text.substr(0, at), track = text.substr(at);
    std::string out = head;
    for (int i = 0; i < 8; ++i) {
        std::string t = track;
        t.replace(t.find("MELODY"), 6, "MELODY" + std::to_string(i));
        out += t;
    }
    return out;
}

double secondsToCheck(const std::string& text) {
    const auto t0 = std::chrono::steady_clock::now();
    (void)mgl::checkPlan(text);
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
}

void caseTiming(const std::string& fx) {
    const std::string narrow = eightTracks(readText(fx + "/narrow_lead.mgl")), wide = eightTracks(readText(fx + "/fits.mgl"));
    check(fitWarnings(mgl::checkPlan(narrow).diagnostics).size() == 8, "timing: eight warnings for eight narrow tracks");
    const double a = secondsToCheck(narrow), b = secondsToCheck(wide);
    std::printf("timing: 8 narrow tracks %.3f s, 8 wide tracks %.3f s\n", a, b);
    check(a - b < 1.0, "timing: the check adds under 1 s for eight tracks");
}
}  // namespace

MG_TEST_MAIN_ARGS(register_warning_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: register_warning_check <tests/fixtures/mgl/mg1972> [case]\n");
        return 2;
    }
    const std::string fx = argv[1], only = argc > 2 ? argv[2] : "";
    const std::pair<const char*, void (*)(const std::string&)> cases[] = {{"warn", caseWarn},       {"first_fit", caseFirstFit}, {"none_fits", caseNoneFits},
                                                                         {"clean", caseClean},     {"lint_agrees", caseLintAgrees},
                                                                         {"compile_honest", caseCompileHonest}, {"timing", caseTiming}};
    for (const auto& [name, fn] : cases) {
        if (!only.empty() && only != name) continue;
        const int before = failures;
        fn(fx);
        if (failures == before) std::printf("register_warning_check %s: OK\n", name);
    }
    if (failures) return 1;
    std::printf("register_warning_check: OK\n");
    return 0;
}
