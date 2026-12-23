// MG-4137 (specs/4137-mg-4137-cadence-checked-with-chord-names): a CADENCE goal is checked when its chords are given by
// name, read in the key in force at the goal bar, in the plan check and in mgl effects. Argument: ac01 | ac02 | ac03 |
// ac04 <repository root>. Each case also gives its assertion a planted wrong answer (today's rule) and expects the
// assertion to refuse it. Planted plans and committed plans only; no provider. Prints "mg4137_cadence_names_check <case>: OK".
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/direction_effects.h"
#include "midigenesis/mgl/harmony.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/semantic.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::mgl;

namespace {

const char* const kCode = "mgl.harm.cadence_mismatch";
const std::string kTracks = "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER G1..G3 }\n"
                            "TRACK KEYS { ENGINE comp_block; ROLE PIANO; REGISTER C3..C6 }\n";

struct Made {
    std::optional<Document> doc;
    SemanticResult check;
    CompileResult song;
    DirectionReport report;
    std::string error;
};
Made make(const std::string& text) {
    Made m;
    auto parsed = parseAny(text);
    for (const auto& d : parsed.diagnostics) m.error += d.code + ": " + d.message + "; ";
    if (!parsed.ok()) return m;
    m.doc = *parsed.document;
    CompileOptions o;
    o.seed = 3;
    m.check = validateSemantics(*m.doc);
    m.song = compile(*m.doc, o);
    m.report = directionEffects(*m.doc, o);
    return m;
}
std::string plan(const std::string& key, const std::string& sections, const std::string& harmony) {
    return "MGL 1\n" + (key.empty() ? std::string() : "KEY " + key + "\n") + "TEMPO 100\n" + sections + "\n" + harmony + "\n" + kTracks;
}
std::vector<Diagnostic> withCode(const std::vector<Diagnostic>& all) {
    std::vector<Diagnostic> out;
    for (const Diagnostic& d : all)
        if (d.code == kCode) out.push_back(d);
    return out;
}
std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    for (std::size_t p = s.find(from); p != std::string::npos; p = s.find(from, p + to.size())) s.replace(p, from.size(), to);
    return s;
}

// AC-1 assertion: the named plan has exactly one cadence finding, and it reads like the numeral one once the chords are
// swapped; with names it is a warning (the plan still opens), with numerals an error.
std::string sameFinding(const std::vector<Diagnostic>& named, const std::vector<Diagnostic>& numeral, const std::string& namedPair, const std::string& numeralPair) {
    if (named.size() != 1 || numeral.size() != 1) return "expected one finding each, got " + std::to_string(named.size()) + " and " + std::to_string(numeral.size());
    if (named[0].severity != Severity::Warning || numeral[0].severity != Severity::Error) return "severity: names warn, numerals refuse";
    if (named[0].message.find(namedPair) == std::string::npos) return "named message lacks '" + namedPair + "': " + named[0].message;
    if (replaceAll(named[0].message, namedPair, numeralPair) != numeral[0].message) return "messages differ: " + named[0].message + " | " + numeral[0].message;
    if (named[0].hint != numeral[0].hint || named[0].path != numeral[0].path) return "hint or path differ";
    return {};
}
// AC-1/AC-3 assertion on effects: the cadence is named with its goal state and reason, never "as planned".
std::string namesGoal(const DirectionReport& r, const std::string& goal, const std::string& reason) {
    if (r.cadences.size() != 1) return "expected one cadence, got " + std::to_string(r.cadences.size());
    const HeardCadence& c = r.cadences[0];
    const std::string text = directionText(r);
    const std::string json = directionJson(r).dump(0);
    const std::string word = goal == "missed" ? "missed" : "not checked";
    if (c.goal != goal || c.goalReason != reason) return "goal " + c.goal + " (" + c.goalReason + ")";
    if (c.confirmed || text.find("as planned") != std::string::npos) return "said as planned: " + text;
    if (text.find(": goal " + word + " (" + reason + ")") == std::string::npos) return "text lacks the goal: " + text;
    if (json.find("\"goal\":\"" + goal + "\"") == std::string::npos && json.find("\"goal\": \"" + goal + "\"") == std::string::npos) return "json lacks goal: " + json;
    return {};
}

// ---- ac01: a wrong goal by name gives the finding the numerals give, in validate and effects ----
int ac01() {
    struct Pair { const char *named, *numeral, *goal, *namedPair, *numeralPair, *reading; };
    for (const Pair& p : {Pair{"C | Am | Dm | F", "I | vi | ii | IV", "AUTHENTIC", "Dm -> F", "ii -> IV", "not a cadence"},
                          Pair{"C | F | G | C", "I | IV | V | I", "HALF", "G -> C", "V -> I", "a authentic cadence"},
                          Pair{"C | G | F | C", "I | V | IV | I", "AUTHENTIC", "F -> C", "IV -> I", "a plagal cadence"}}) {
        const std::string tail = std::string("; CADENCE ") + p.goal + " }";
        const Made named = make(plan("C_MAJOR", "SECTION A 4 BARS", std::string("HARMONY main { ") + p.named + tail));
        const Made numeral = make(plan("C_MAJOR", "SECTION A 4 BARS", std::string("HARMONY main { ") + p.numeral + tail));
        CHECK_MSG(named.doc && numeral.doc, named.error + numeral.error);
        // validate: the same finding; numerals refused as before (FR-006), names warned so the plan opens
        const auto a = withCode(named.check.diagnostics), b = withCode(numeral.check.diagnostics);
        const std::string problem = sameFinding(a, b, p.namedPair, p.numeralPair);
        CHECK_MSG(problem.empty(), problem);
        CHECK(!numeral.check.ok() && named.check.ok());
        CHECK_MSG(named.song.ok(), "the named plan must still compile");
        // effects: names the goal missed with the same reading, and lists the finding
        const std::string reason = std::string(p.namedPair) + " is " + p.reading;  // the wording of the plan check
        const std::string fx = namesGoal(named.report, "missed", reason);
        CHECK_MSG(fx.empty(), fx);
        CHECK(withCode(named.report.diagnostics).size() == 1 && withCode(named.report.diagnostics)[0].message == a[0].message);
        CHECK(!numeral.report.ok && withCode(numeral.report.diagnostics).size() == 1 && withCode(numeral.report.diagnostics)[0].message == b[0].message);
        // planted (fb5dd0b012): the goal compared only when both chords are numerals -> no finding for the names
        std::vector<Diagnostic> numeralsOnly;
        for (const Diagnostic& d : a)
            if (d.message.find(p.numeralPair) != std::string::npos) numeralsOnly.push_back(d);
        CHECK(!sameFinding(numeralsOnly, b, p.namedPair, p.numeralPair).empty());
        // planted (fb5dd0b012): effects confirmed from the heard chords alone
        DirectionReport today = named.report;
        today.cadences[0].goal = "met";
        today.cadences[0].goalReason.clear();
        today.cadences[0].confirmed = today.cadences[0].realised;
        CHECK(!namesGoal(today, "missed", reason).empty());
    }
    return 0;
}

// ---- ac02: a right goal by name passes, read in the key in force ----
int ac02() {
    struct Right { const char *key, *bars, *goal; };
    const std::vector<Right> rights = {
        {"C_MAJOR", "C | Am | F | G", "HALF"},      {"C_MAJOR", "F | Dm | G | C", "AUTHENTIC"}, {"C_MAJOR", "C | F | C", "PLAGAL"},
        {"C_MAJOR", "C | G | Am", "DECEPTIVE"},     {"D_MINOR", "Dm | Gm | A | Dm", "AUTHENTIC"}, {"D_MINOR", "Dm | Gm | C#dim | Dm", "AUTHENTIC"},
        {"C_MAJOR", "C | G7/B | C", "AUTHENTIC"},   {"C_MAJOR", "C | F | D | G; MODULATE G_MAJOR AT BAR 3", "AUTHENTIC"},
        {"C_MAJOR", "I | IV | G7 | C", "AUTHENTIC"},  // mixed spelling
    };
    for (const Right& r : rights) {
        const Made m = make(plan(r.key, "SECTION A 4 BARS", std::string("HARMONY main { ") + r.bars + "; CADENCE " + r.goal + " }"));
        CHECK_MSG(m.doc, m.error);
        CHECK_MSG(withCode(m.check.diagnostics).empty() && m.check.ok(), std::string(r.bars) + ": " + (withCode(m.check.diagnostics).empty() ? "" : withCode(m.check.diagnostics)[0].message));
        CHECK_MSG(m.song.ok() && m.report.cadences.size() == 1 && m.report.cadences[0].goal == "met", std::string(r.bars) + ": " + directionText(m.report));
    }
    // planted: the names read in the starting key instead of the key in force (D -> G in C major is a half cadence)
    KeySpec start;
    start.tonic = "C";
    start.mode = "major";
    KeySpec inForce;
    inForce.tonic = "G";
    inForce.mode = "major";
    CHECK(readCadence("D", "G", inForce).type == "authentic");
    CHECK(readCadence("D", "G", start).type != "authentic");
    // numerals keep their reading (FR-006): the degree classifier gives what the string classifier gave
    CHECK(readCadence("V7", "I", std::nullopt).type == theory::cadenceName(theory::classifyCadence(std::string("V7"), std::string("I"))));
    CHECK(readCadence("V", "vi", std::nullopt).type == "deceptive" && readCadence("IV", "I", std::nullopt).type == "plagal");
    return 0;
}

// ---- ac03: a chord that can't be read in the key is named as not checked, never "as planned" ----
int ac03() {
    struct Unread { const char *key, *sections, *harmony, *reason; };
    const std::vector<Unread> cases = {
        {"C_MAJOR", "SECTION A 4 BARS", "HARMONY main { C | F | Bb | C; CADENCE AUTHENTIC }", "Bb cannot be read in C major"},
        {"", "SECTION A 4 BARS", "HARMONY main { C | F | G | C; CADENCE AUTHENTIC }", "there is no key"},
        // a goal on the first bar: its arrival has no chord before it in the section
        {"C_MAJOR", "SECTION A 4 BARS", "HARMONY main { C | F | G | C; CADENCE AUTHENTIC AT BAR 1 }", "no chord before it in its section"},
    };
    for (const Unread& u : cases) {
        const Made m = make(plan(u.key, u.sections, u.harmony));
        CHECK_MSG(m.doc, m.error);
        CHECK_MSG(withCode(m.check.diagnostics).empty(), u.harmony);  // validation adds no refusal for it
        CHECK_MSG(m.song.ok(), u.harmony);
        const std::string problem = namesGoal(m.report, "not_checked", u.reason);
        CHECK_MSG(problem.empty(), std::string(u.harmony) + ": " + problem);
        // planted (fb5dd0b012): confirmed from the heard chords alone, the goal not looked at
        DirectionReport today = m.report;
        today.cadences[0].goal = "met";
        today.cadences[0].goalReason.clear();
        today.cadences[0].confirmed = true;
        CHECK(!namesGoal(today, "not_checked", u.reason).empty());
    }
    return 0;
}

// ---- ac04: the committed plans with a cadence goal still compile and get no cadence finding ----
// The 21 tracked .mgl plans that contain CADENCE (research R5), listed by hand: tests/ has paths this check never opens.
const std::vector<std::string> kCommitted = {
    "tests/fixtures/mgl/corpus/exercises/ex03_cadences.mgl",      "tests/fixtures/mgl/corpus/songs/folk_hill_country.mgl",
    "tests/fixtures/mgl/corpus/songs/pop_bright_window.mgl",      "tests/fixtures/mgl/directives/no_effect.mgl",
    "tests/fixtures/mgl/format/extended.canonical.mgl",           "tests/fixtures/mgl/format/extended.loose.mgl",
    "tests/fixtures/mgl/harmony/common_time.mgl",                 "tests/fixtures/mgl/harmony/mixed_meter.mgl",
    "tests/fixtures/mgl/harmony/pickup_compound.mgl",             "tests/fixtures/mgl/mg1723/grammar_2.mgl",
    "tests/fixtures/mgl/mg3812/anchors.mgl",                      "tests/fixtures/orchestration/theorist_project.mgl",
    "tests/fixtures/round5/mg620/pop_bright_window_follow.mgl",   "tests/fixtures/round5/mg620/pop_bright_window_transpose.mgl",
    "tests/fixtures/round5/pre-repair/pop_bright_window.mgl",     "tests/r6/boundary_melody/songs/cadence_end.mgl",
    "tests/r6/boundary_melody/songs/two_sections.mgl",            "tests/r6/boundary_transitions/songs/cadence_end.mgl",
    "tests/r6/mgl/versions/docs/r1-folk-hill-country.mgl",        "tests/r6/mgl/versions/docs/r1-pop-bright-window.mgl",
    "tests/r6/mgl/versions/docs/r2-morning-canon.mgl",
};
int ac04(const std::string& root) {
    int compiled = 0;
    for (const std::string& rel : kCommitted) {
        std::ifstream in(root + "/" + rel, std::ios::binary);
        CHECK_MSG(in, "cannot read " + rel);
        std::stringstream ss;
        ss << in.rdbuf();
        auto parsed = parseAny(ss.str());
        CHECK_MSG(parsed.ok(), rel);
        const SemanticResult check = validateSemantics(*parsed.document);
        // the two format fixtures already carry a numeral mismatch at fb5dd0b012 (iv -> V7/V under HALF): unchanged, an error
        const bool knownNumeral = rel.find("/format/extended.") != std::string::npos;
        const auto found = withCode(check.diagnostics);
        CHECK_MSG(found.size() == (knownNumeral ? 1u : 0u), rel + ": " + std::to_string(found.size()) + " cadence findings");
        CHECK_MSG(!knownNumeral || (found[0].severity == Severity::Error && found[0].message.find("iv -> V7/V is not a cadence") != std::string::npos), rel);
        CompileOptions o;
        o.seed = 3;
        const CompileResult song = compile(*parsed.document, o);
        if (song.ok()) ++compiled;
        CHECK_MSG(withCode(song.diagnostics).size() == (knownNumeral ? 1u : 0u), rel);
    }
    CHECK(compiled == 19);  // as at fb5dd0b012 (tests/fixtures/mgl/mg4137/base-hashes.tsv); the notes are compared by cli.mg4137_cadence_names
    std::printf("ac04: %zu committed plans with a goal, %d compile, no new cadence finding\n", kCommitted.size(), compiled);
    // planted: one committed plan with its goal moved to a chord pair that is not a cadence gets the finding
    const Made moved = make(plan("D_MAJOR", "SECTION A 4 BARS", "HARMONY chorus { IV | I | vi | V; CADENCE HALF AT BAR 3 }"));
    CHECK(moved.doc && withCode(moved.check.diagnostics).size() == 1);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg4137_cadence_names_check, int argc, char** argv) {
    const std::string name = argc > 1 ? argv[1] : "";
    int rc = 1;
    if (name == "ac01") rc = ac01();
    else if (name == "ac02") rc = ac02();
    else if (name == "ac03") rc = ac03();
    else if (name == "ac04") {
        CHECK_MSG(argc > 2, "ac04 needs the repository root");
        rc = ac04(argv[2]);
    } else CHECK_MSG(false, "unknown case " + name);
    if (rc != 0) return 1;
    std::printf("mg4137_cadence_names_check %s: OK\n", name.c_str());
    return 0;
}
