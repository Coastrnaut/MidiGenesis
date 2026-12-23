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

std::vector<std::string> fromGrammar(const std::string& repo) {
    std::ifstream in(repo + "/docs/mgl/grammar.md");
    std::set<std::string> out;
    std::string line;
    bool inIndex = false;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.rfind("## ", 0) == 0) inIndex = line == "## Keyword index";
        if (!inIndex || line.rfind("| `", 0) != 0) continue;
        const auto a = line.find('`', 3);
        if (a == std::string::npos) continue;
        const auto bar = line.find('|', a);
        if (bar == std::string::npos) continue;
        const std::string word = line.substr(3, a - 3), used = line.substr(bar + 1);
        if (used.find("TRACK item") != std::string::npos || used.find("SECTION item") != std::string::npos || used.find("IN override") != std::string::npos)
            out.insert(word);
    }
    for (const char* w : {"KEY", "METER", "PICKUP", "PPQ", "TEMPO"}) out.insert(w);
    return {out.begin(), out.end()};
}

void notTriedMode(const std::string& repo, const WordFilter& f) {
    const auto grammar = fromGrammar(repo);
    check(grammar.size() > 20, "the grammar's keyword index was read (" + std::to_string(grammar.size()) + " settings)");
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
    else if (mode == "nottried") notTriedMode(repo, allWords);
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
