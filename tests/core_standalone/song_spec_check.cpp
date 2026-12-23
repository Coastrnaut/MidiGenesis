// MG-3790 (specs/3790-mg-3790-engine-register-plan-rules). Case ac04: validation refuses a register that an engine cannot use and
// says what the engine needs; compiling replaces the engine under another code. Case ac05: the song spec, the prompts with the 7
// plan rules and the limits of the spec's engines, and the check of a plan against its spec, each rule with one planted fault.
// Arguments: <case> <fixture folder>. Nothing is sent. Prints "song_spec_check <case>: OK".
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "midigenesis/generators/engine_limits.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/orchestration/prompt_kit.h"
#include "midigenesis/orchestration/song_spec.h"

#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)
#define CHECK(x) CHECK_MSG(x, "")

using namespace mg;
using namespace mg::orch;

namespace {

bool contains(const std::string& s, const std::string& x) { return s.find(x) != std::string::npos; }

std::string readText(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    std::string s{std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
    std::erase(s, '\r');
    return s;
}

// The text with one place changed; empty when the place is not there, so that a planted fault cannot silently be none.
std::string with(const std::string& text, const std::string& from, const std::string& to) {
    const std::size_t at = text.find(from);
    return at == std::string::npos ? std::string() : text.substr(0, at) + to + text.substr(at + from.size());
}

std::string lines(const std::vector<SpecFinding>& findings) {
    std::string s;
    for (const auto& f : findings) s += formatSpecFinding(f) + "\n";
    return s;
}
bool has(const std::vector<SpecFinding>& findings, const std::string& rule) {
    return std::any_of(findings.begin(), findings.end(), [&](const SpecFinding& f) { return f.rule == rule; });
}
std::vector<SpecFinding> specFindings(const std::string& text) {
    const SongSpecReading r = readSongSpec(text);
    return r.spec ? checkSongSpec(*r.spec) : r.findings;
}

// ---- ac04 ----
std::string bassPlan(const std::string& high) {
    return "MGL 1\nKEY C_MAJOR\nSECTION VERSE 4 BARS\nHARMONY main { C | F | G | C }\nTRACK LOW { ENGINE bass_octave; ROLE BASS; REGISTER E1.." + high + " }\n";
}
const mgl::Diagnostic* find(const std::vector<mgl::Diagnostic>& ds, const std::string& code) {
    for (const auto& d : ds)
        if (d.code == code) return &d;
    return nullptr;
}
int ac04() {
    const auto& reg = gen::GeneratorRegistry::builtin();
    const gen::EngineLimits limits = gen::measureEngineLimits(reg, reg.info("bass_octave").value());
    CHECK(limits.minSpan == 12);

    // E1..A1 is 5 semitones wide
    const mgl::PlanCheck narrow = mgl::checkPlan(bassPlan("A1"));
    const mgl::Diagnostic* refused = find(narrow.diagnostics, "mgl.compile.engine_failed");
    CHECK(refused && refused->severity == mgl::Severity::Error);
    CHECK_MSG(contains(refused->message, "LOW") && contains(refused->message, "VERSE") && contains(refused->message, "bass_octave"), refused->message);
    const auto explains = [&](const std::string& hint) { return contains(hint, ">= 12 semitones") && contains(hint, "register 5 semitones") && contains(hint, "4 bars"); };
    CHECK_MSG(explains(refused->hint), refused->hint);
    CHECK(!explains("check the engine parameters and register"));  // planted: the advice before this feature

    // the width that the message names is enough
    CHECK(!find(mgl::checkPlan(bassPlan("E2")).diagnostics, "mgl.compile.engine_failed"));

    // late recovery: another code, a warning, and a song
    const mgl::CompileResult song = mgl::compile(*narrow.document);
    const mgl::Diagnostic* replaced = find(song.diagnostics, "mgl.compile.engine_fallback");
    CHECK(song.ok() && replaced && replaced->severity == mgl::Severity::Warning);
    CHECK(!find(song.diagnostics, "mgl.compile.engine_failed") && !find(narrow.diagnostics, "mgl.compile.engine_fallback"));
    return 0;
}

// ---- ac05 ----
struct Planted {
    const char *rule, *from, *to;
};
int ac05(const std::string& folder) {
    const std::string goodSpec = readText(folder + "/good.json"), goodPlan = readText(folder + "/good.mgl");
    const SongSpecReading read = readSongSpec(goodSpec);
    CHECK_MSG(read.spec.has_value(), lines(read.findings));
    const SongSpec& spec = *read.spec;
    CHECK_MSG(checkSongSpec(spec).empty(), lines(checkSongSpec(spec)));
    CHECK_MSG(checkPlanAgainstSpec(spec, goodPlan).empty(), lines(checkPlanAgainstSpec(spec, goodPlan)));

    // one wrong spec for each rule
    const std::vector<Planted> specs = {
        {"spec.format", "\"tempo\": 96", "\"tempo\": \"fast\""},
        {"spec.format", "\"preset\"", "\"colour\""},
        {"spec.text", "a rising fourth", "see http://example.test"},
        {"spec.length", "\"bars\": 16, \"energy\": 0.8", "\"bars\": 8, \"energy\": 0.8"},
        {"spec.section_length", "\"bars\": 16, \"energy\": 0.8", "\"bars\": 14, \"energy\": 0.8"},
        {"spec.loop", "F | G | C | Am", "F | G | C"},
        {"spec.harmony", "F | G | C | Am", "F | Nope | C | Am"},
        {"spec.harmony", "\"section_type\": \"CHORUS\"", "\"section_type\": \"BRIDGE\""},
        {"spec.engine", "bass_octave", "bass_of_dreams"},
        {"spec.engine", "\"comp_block\"", "\"vl_register_aware\""},
        {"spec.register", "E1..G2", "C1..G2"},
        {"spec.engine_limit", "E1..G2", "E1..A1"},
        {"spec.energy", "\"energy\": 0.8", "\"energy\": 0.4"},
        {"spec.contrast", "drums and lead come in", ""},
    };
    for (const Planted& p : specs) {
        const std::string wrong = with(goodSpec, p.from, p.to);
        CHECK_MSG(!wrong.empty(), std::string("the good spec has no ") + p.from);
        CHECK_MSG(has(specFindings(wrong), p.rule), std::string(p.rule) + " not found for " + p.to + "\n" + lines(specFindings(wrong)));
    }
    CHECK(has(readSongSpec("[1]").findings, "spec.format") && has(readSongSpec("{").findings, "spec.format"));

    // planted: the state after MG-636, without the limits of the engines, does not see the narrow register
    const SongSpecReading narrow = readSongSpec(with(goodSpec, "E1..G2", "E1..A1"));
    CHECK(narrow.spec && has(checkSongSpec(*narrow.spec, true), "spec.engine_limit") && !has(checkSongSpec(*narrow.spec, false), "spec.engine_limit"));

    // one wrong plan for each of the 7 plan rules, in their order
    const std::vector<Planted> plans = {
        {"plan.spec.follow", "TEMPO 96", "TEMPO 120"},
        {"plan.spec.harmony", "F | G | C | Am", "F | G | Am | C"},
        {"plan.spec.part", "REGISTER E1..G2", "REGISTER E1..A2"},
        {"plan.spec.melody", "ENGINE contour_arch", "ENGINE motif_sequence_up"},
        {"plan.spec.contrast", "IN INTRO { MUTE }", "IN INTRO { DENSITY 0.5 }"},
        {"plan.spec.statement", "ENERGY 0.5;", "ENERGY 0.5 TO 0.6;"},
        {"plan.spec.text", "MGL 1\n", "MGL 1\n// see http://example.test\n"},
    };
    CHECK(planSpecRules().size() == 7 && plans.size() == 7);
    for (std::size_t i = 0; i < plans.size(); ++i) {
        const Planted& p = plans[i];
        CHECK(planSpecRules()[i] == p.rule);
        const std::string wrong = with(goodPlan, p.from, p.to);
        CHECK_MSG(!wrong.empty(), std::string("the good plan has no ") + p.from);
        const auto found = checkPlanAgainstSpec(spec, wrong);
        CHECK_MSG(has(found, p.rule), std::string(p.rule) + "\n" + lines(found));
        for (const std::string& other : planSpecRules()) CHECK_MSG(other == p.rule || !has(found, other), other + " beside " + p.rule + "\n" + lines(found));
    }
    CHECK(has(checkPlanAgainstSpec(spec, "MGL 1\nTRACK {"), "plan.spec.invalid"));

    // the prompts: the 7 rules, the spec, and the limits of its engines only
    const PromptTexts plan = planFromSpecPrompt(spec), ask = songSpecPrompt("a calm evening song");
    for (int rule = 1; rule <= 7; ++rule) CHECK(contains(plan.system, "\n" + std::to_string(rule) + ". "));
    CHECK(!contains(plan.system, "\n8. ") && contains(plan.system, "MGL 1") && contains(plan.user, "mg.song_spec/1"));
    CHECK_MSG(contains(plan.user, "- bass_octave: at least 1 bar, register at least 12 semitones"), plan.user);
    CHECK(contains(plan.user, "- comp_block: ") && !contains(plan.user, "- bass_root_fifth: "));
    CHECK(contains(ask.system, "mg.song_spec/1") && contains(ask.user, "a calm evening song") && contains(ask.user, "vl_register_aware"));
    CHECK(contains(specRepairPrompt(checkSongSpec(*narrow.spec), false), "spec.engine_limit | parts[1].register"));
    for (const std::string* t : {&plan.system, &plan.user, &ask.system, &ask.user}) CHECK(!t->empty() && !contains(*t, "{{"));

    // MG-3950: text version 2 allows the directions that change the notes, and the check of its answer agrees; version 1 stays.
    const PromptTexts second = planFromSpecPrompt(spec, 2);
    CHECK(contains(plan.system, "6. Do not use FOLLOW, VARIATION, DEVELOPMENT or ENERGY ... TO") && plan.system == planFromSpecPrompt(spec, 1).system);
    CHECK(contains(second.system, "6. You may use FOLLOW HARMONY on a THEME track") && !contains(second.system, "{{") && second.user == plan.user);
    const SongSpecReading themed = readSongSpec(readText(folder + "/directions.json"));
    CHECK_MSG(themed.spec.has_value(), lines(themed.findings));
    const std::string four = readText(folder + "/directions.mgl");  // ENERGY 0.5 TO 0.8, VARIATION, DEVELOPMENT and FOLLOW HARMONY on a theme
    const auto older = checkPlanAgainstSpec(*themed.spec, four), newer = checkPlanAgainstSpec(*themed.spec, four, 2);
    CHECK_MSG(older.size() == 4 && std::all_of(older.begin(), older.end(), [](const SpecFinding& f) { return f.rule == "plan.spec.statement"; }), lines(older));
    CHECK_MSG(newer.empty(), lines(newer));
    const std::vector<Planted> wrongUses = {
        {"plan.spec.statement", "FOLLOW HARMONY verse;", "FOLLOW TRACK BASS;"},
        {"plan.spec.statement", "VARIATION 0.3", "VARIATION 0.3; FOLLOW HARMONY verse"},
        {"plan.spec.follow", "ENERGY 0.5 TO 0.8", "ENERGY 0.2 TO 0.8"},
    };
    for (const Planted& p : wrongUses) {
        const std::string wrong = with(four, p.from, p.to);
        CHECK_MSG(!wrong.empty(), std::string("the plan has no ") + p.from);
        CHECK_MSG(has(checkPlanAgainstSpec(*themed.spec, wrong), p.rule), p.to);
        const auto found = checkPlanAgainstSpec(*themed.spec, wrong, 2);
        CHECK_MSG(found.size() == 1 && found.front().rule == p.rule, std::string(p.to) + "\n" + lines(found));
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(song_spec_check, int argc, char** argv) {
    const std::string name = argc > 1 ? argv[1] : "", folder = argc > 2 ? argv[2] : "";
    CHECK_MSG(name == "ac04" || name == "ac05", "unknown case " + name);
    if ((name == "ac04" ? ac04() : ac05(folder)) != 0) return 1;
    std::printf("song_spec_check %s: OK\n", name.c_str());
    return 0;
}
