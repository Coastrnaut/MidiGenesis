// MG-4184 Qt-free check (WIP): `mgl validate --value-ranges` tries REGISTER and names what it never tries
// (specs/4184-mg-4184-value-ranges-names-register). Modes: register, nottried REPO, same, planted REPO.
// Each mode prints "value_ranges_register_check: OK" or "N failures".
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <functional>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/value_ranges.h"

namespace {
using namespace mg;
int failures = 0;
bool quiet = false;
void check(bool ok, const std::string& what) {
    if (ok) return;
    if (!quiet) std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

using Ranges = std::vector<mgl::ValueRange>;
using RangeFilter = std::function<Ranges(Ranges)>;
const RangeFilter asIs = [](Ranges r) { return r; };
const RangeFilter leftOut = [](Ranges r) {  // planted: today's command, which never tries REGISTER
    std::erase_if(r, [](const mgl::ValueRange& x) { return x.path.ends_with("/register"); });
    return r;
};
using WordFilter = std::function<std::vector<std::string>(std::vector<std::string>)>;
const WordFilter allWords = [](std::vector<std::string> w) { return w; };
const WordFilter dropOne = [](std::vector<std::string> w) {  // planted: a setting the list forgets
    if (!w.empty()) w.erase(w.begin() + static_cast<long>(w.size() / 2));
    return w;
};

std::optional<mgl::Document> parse(const std::string& text) {
    auto p = mgl::parseText(text);
    if (!p.document)
        for (const auto& d : p.diagnostics) std::printf("parse: %s %s\n", d.code.c_str(), d.message.c_str());
    return p.document;
}

const mgl::ValueRange* rangeOf(const Ranges& rs, const std::string& path) {
    for (const auto& r : rs)
        if (r.path == path) return &r;
    return nullptr;
}

const std::string kHead = "MGL 1\nKEY A_MINOR\nTEMPO 96\nMETER 4/4\nSECTION A 4 BARS\nHARMONY main { Am | F | C | G }\n"
                          "THEME HOOK { MOTIF A4 C5 E5 D5; RHYTHM 1/4 1/4 1/4 1/4 }\n";
// The theme's notes are A4..E5 whatever the register; the engine's melody takes its notes from the register.
const std::string kWide = kHead + "TRACK LEAD { ROLE LEAD; THEME HOOK; REGISTER C3..C7 }\n";
const std::string kTight = kHead + "TRACK LEAD { ENGINE contour_arch; ROLE LEAD; REGISTER C4..C5 }\n";
const std::string kTop = kHead + "TRACK LEAD { ROLE LEAD; THEME HOOK; REGISTER C4..G9 }\n";
// One note at the start of the section, so ENERGY a TO b is heard at a only.
const std::string kRamp = "MGL 1\nKEY A_MINOR\nTEMPO 96\nMETER 4/4\nSECTION A 1 BAR { ENERGY 0.2 TO 0.9 }\nHARMONY main { Am }\n"
                          "THEME ONE { MOTIF A4; RHYTHM 1/1 }\nTRACK LEAD { ROLE LEAD; THEME ONE }\n";
const std::string kNone = kHead + "TRACK LEAD { ROLE LEAD; THEME HOOK }\n";

void registerMode(const RangeFilter& f) {
    if (const auto wide = parse(kWide)) {
        const auto report = mgl::identicalOutputRanges(*wide);
        check(report.compiled && report.valuesTried == 1, "the wide plan compiles and its REGISTER is its one number");
        const auto rs = f(report.ranges);
        const auto* r = rangeOf(rs, "/tracks/0/register");
        check(r != nullptr, "the REGISTER of LEAD is tried and named");
        const std::string want = "track LEAD REGISTER C3..C7 moved by semitones 0: the same notes from -6 to 6 (13 values tried)";
        if (r) check(mgl::formatValueRange(*r) == want, "line '" + mgl::formatValueRange(*r) + "', want '" + want + "'");
    } else check(false, "the wide plan parses");
    if (const auto tight = parse(kTight)) {
        const auto report = mgl::identicalOutputRanges(*tight);
        check(report.compiled && report.valuesTried == 1, "the tight REGISTER is tried as one number");
        check(rangeOf(report.ranges, "/tracks/0/register") == nullptr, "a REGISTER that cannot move without other notes gets no line");
    }
    if (const auto top = parse(kTop)) {
        const auto rs = f(mgl::identicalOutputRanges(*top).ranges);
        const auto* r = rangeOf(rs, "/tracks/0/register");
        check(r && r->from == -6.0 && r->to == 0.0, "a move past MIDI 127 is not compiled and ends the range at 0");
    }
    if (const auto none = parse(kNone)) {
        const auto report = mgl::identicalOutputRanges(*none);
        check(report.compiled && report.valuesTried == 0 && report.ranges.empty(), "a track without REGISTER has no REGISTER number");
    }
}

// The word that starts an item: the first quoted capital word behind `at`.
void addWord(std::set<std::string>& out, const std::string& line, std::size_t at) {
    const auto a = line.find('"', at);
    if (a == std::string::npos) return;
    const auto b = line.find('"', a + 1);
    const std::string word = line.substr(a + 1, b == std::string::npos ? b : b - a - 1);
    if (!word.empty() && std::all_of(word.begin(), word.end(), [](char c) { return (c >= 'A' && c <= 'Z') || c == '_'; })) out.insert(word);
}

// The settings of the grammar's own rules (docs/mgl/grammar.md): each choice of sitem, level, kitem and oitem, and the
// statements under "Header and global statements" but COMPOSITION (a title). The keyword table alone leaves out contextual words.
std::vector<std::string> fromGrammar(const std::string& repo) {
    std::ifstream in(repo + "/docs/mgl/grammar.md");
    std::set<std::string> out;
    std::string line, heading;
    bool inItem = false;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.rfind("## ", 0) == 0) heading = line;
        const auto eq = line.find(" = ");
        const std::string rule = eq == std::string::npos ? std::string() : line.substr(0, line.find(' '));
        const bool starts = rule == "sitem" || rule == "level" || rule == "kitem" || rule == "oitem";
        if (starts) inItem = true;
        if (heading == "## Header and global statements" && line.find("= \"") != std::string::npos && line.find(" ;") != std::string::npos && rule != "composition")
            addWord(out, line, line.find('='));
        if (!inItem) continue;
        // One choice in each place where a `|` stands outside quotes and brackets, and one behind the `=`.
        int depth = 0;
        bool quoted = false;
        if (starts) addWord(out, line, line.find('='));
        for (std::size_t i = starts ? line.find('=') : 0; i < line.size(); ++i) {
            if (line[i] == '"') quoted = !quoted;
            if (quoted) continue;
            if (line[i] == '(' || line[i] == '[' || line[i] == '{') ++depth;
            if (line[i] == ')' || line[i] == ']' || line[i] == '}') --depth;
            if (line[i] == '|' && depth == 0) addWord(out, line, i);
            if (line[i] == '[' && rule == "level") addWord(out, line, i);  // INTENSITY n [ POLYPHONY n ]
        }
        if (line.ends_with(" ;")) inItem = false;
    }
    out.erase("IN");  // the block that holds the overrides, not a setting of its own
    return {out.begin(), out.end()};
}

void notTriedMode(const std::string& repo, const WordFilter& f) {
    const auto grammar = fromGrammar(repo);
    check(grammar.size() > 30, "the grammar's rules were read (" + std::to_string(grammar.size()) + " settings)");
    for (const char* w : {"ENDING", "KEY_CHANGE", "INTENSITY", "POLYPHONY", "DRUM_MAP", "ANCHOR", "SCALE", "TYPE", "MUTE"})
        check(std::find(grammar.begin(), grammar.end(), w) != grammar.end(), std::string("the reader finds ") + w + " in the grammar");
    const std::vector<std::string> tried = {"DENSITY", "ENERGY", "PARAM", "REGISTER", "TENSION", "VARIATION"};
    for (const auto& t : tried) check(std::find(grammar.begin(), grammar.end(), t) != grammar.end(), "the tried setting " + t + " is a grammar setting");
    const auto listed = f(mgl::settingsNotTried());
    check(std::is_sorted(listed.begin(), listed.end()), "the list is sorted");
    for (const auto& g : grammar) {
        const bool isTried = std::find(tried.begin(), tried.end(), g) != tried.end();
        const bool isListed = std::find(listed.begin(), listed.end(), g) != listed.end();
        check(isTried != isListed, g + " must be either tried or named in the list, not " + (isTried ? "both" : "neither"));
    }
    for (const auto& l : listed) check(std::find(grammar.begin(), grammar.end(), l) != grammar.end(), "the list names " + l + ", which is not a grammar setting");

    // A PARAM that the engine does not declare belongs to the plan's own line; one that it declares is tried.
    const auto plan = parse(kHead + "TRACK BASS { ENGINE bass_octave; ROLE BASS; DENSITY 0.5; PARAM energy_entry = 0.2; IN A { PARAM density_mode = 1 } }\n");
    check(plan.has_value(), "the plan with track parameters parses");
    if (!plan) return;
    check(mgl::identicalOutputRanges(*plan).compiled, "the plan with track parameters compiles, so the command prints its line");
    const auto own = f(mgl::settingsNotTried(*plan));
    for (const char* w : {"PARAM density_mode", "PARAM energy_entry"}) check(std::find(own.begin(), own.end(), w) != own.end(), std::string(w) + " is named for its plan");
    check(own.size() == listed.size() + 2 && std::is_sorted(own.begin(), own.end()), "nothing else is added and the line is sorted");
}

// ENERGY a TO b: both ends are numbers of the plan.
void energyRamp() {
    const auto plan = parse(kRamp);
    check(plan.has_value(), "the ramp plan parses");
    if (!plan) return;
    const auto report = mgl::identicalOutputRanges(*plan);
    check(report.compiled && report.valuesTried == 2, "ENERGY 0.2 TO 0.9 gives " + std::to_string(report.valuesTried) + " numbers, want 2");
    // The section holds no note after its first tick, so the ramp's end changes nothing and its range is the whole scale.
    const auto* end = rangeOf(report.ranges, "/sections/0/energy_to");
    const std::string want = "section A ENERGY TO 0.9: the same notes from 0 to 1 (11 values tried)";
    check(end && mgl::formatValueRange(*end) == want, "the end of the ramp: '" + (end ? mgl::formatValueRange(*end) : std::string("no line")) + "', want '" + want + "'");
    check(rangeOf(report.ranges, "/sections/0/energy") == nullptr, "the start of the ramp is heard, so it has no range");
}

void sameMode() {
    for (const std::string& text : {kWide, kTight, kTop}) {
        const auto plan = parse(text);
        check(plan.has_value(), "the plan parses");
        if (!plan) continue;
        const auto beforeText = mgl::formatText(*plan);
        const auto before = mgl::compile(*plan);
        (void)mgl::identicalOutputRanges(*plan);
        const auto after = mgl::compile(*plan);
        check(beforeText.ok() && mgl::formatText(*plan).text == beforeText.text, "the plan is unchanged");
        check(before.ok() && after.ok() && before.composition->tracks.size() == after.composition->tracks.size(), "it compiles the same tracks");
        if (before.ok() && after.ok())
            for (std::size_t i = 0; i < before.composition->tracks.size(); ++i)
                check(before.composition->tracks[i].notes == after.composition->tracks[i].notes, "track " + std::to_string(i) + " keeps its notes");
    }
}

void planted(const std::string& what, const std::function<void()>& run) {
    const int before = failures;
    quiet = true;
    run();
    quiet = false;
    const int caught = failures - before;
    failures = before;
    std::printf("planted %s: %d failing checks\n", what.c_str(), caught);
    if (caught == 0) {
        std::printf("FAIL planted fault not caught: %s\n", what.c_str());
        ++failures;
    }
}
}  // namespace

MG_TEST_MAIN_ARGS(value_ranges_register_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "register";
    const std::string repo = argc > 2 ? argv[2] : ".";
    if (mode == "register") registerMode(asIs);
    else if (mode == "nottried") {
        notTriedMode(repo, allWords);
        energyRamp();
    }
    else if (mode == "same") sameMode();
    else if (mode == "planted") {
        planted("register left out", [] { registerMode(leftOut); });
        planted("a setting dropped from the list", [&] { notTriedMode(repo, dropOne); });
    } else {
        std::printf("value_ranges_register_check: unknown mode %s\n", mode.c_str());
        return 2;
    }
    if (failures) { std::printf("value_ranges_register_check: %d failures\n", failures); return 1; }
    std::printf("value_ranges_register_check: OK\n");
    return 0;
}
