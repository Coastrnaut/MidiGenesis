// MG-4253: a drum row longer than one bar that stops inside a bar is read as if rests followed to the end of that bar, and
// is named in a warning. Every chart is made up. For each case the MIDI must equal that of the row written out with dots.
// The reading from before the feature (ReadOptions::wholeDrumRows) still refuses the row with the old words.
// Planted faults: the old rule for every reader (no case is accepted); the bars counted from the rounded-down length (the
// half-step case differs); "1 step over" for every row.
// The library function that saves a whole edited chart text still refuses one that brings such a row (FR-019).
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/mgl/chart_format.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/chart_refresh.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

using namespace mg;
using namespace mg::chart;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

std::string times(const std::string& text, int n) {
    std::string out;
    while (n-- > 0) out += text;
    return out;
}

// Bass and one drum pattern; the row is line 10 with a CHART line and line 9 without one.
std::string song(const std::string& row, const std::string& metre = "4/4", const std::string& options = "", const std::string& version = "CHART 3\n") {
    return version + "SONG \"Test Row\"\nTEMPO 100\nMETRE " + metre + "\nKEY E F# G A B C D\nPAT low BASS\nN 1:4:E2:100\nPAT beat KIT" + options +
           "\nkick X\nsnare " + row + "\nSECTION \"Groove\" bars=6\n1-6 low, beat\nEND OF SONG\n";
}

std::vector<std::uint8_t> midi(const std::string& text, Dialect d, bool wholeDrumRows = false) {
    ExpandOptions options;
    options.wholeDrumRows = wholeDrumRows;
    auto r = compileChart(text, d, options);
    return r.ok() ? r.value().smf : std::vector<std::uint8_t>{};
}

const Diagnostic* rowFinding(const ChartCheck& c) {
    for (const auto& f : c.findings)
        if (f.code == "chart.count.bar_steps") return &f;
    return nullptr;
}

struct Case {
    std::string what, row, rests, metre, options, message;
};

}  // namespace

MG_TEST_MAIN(chart_filled_row_check) {
    const std::string bar = "....X...", seven = "X.....x.......";
    const std::string head = "the drum row stops inside a bar: ";
    const std::vector<Case> cases{
        {"36 steps in 4/4", times(bar, 4) + "...x", times(".", 12), "4/4", "", "36 steps, bars here have 16; filled with 12 rests to 3 bars"},
        {"33 steps in 4/4", times(bar, 4) + "x", times(".", 15), "4/4", "",
         "33 steps, bars here have 16, 1 step over (maybe a miscount); filled with 15 rests to 3 bars"},
        {"47 steps in 4/4", times(bar, 5) + "....X..", ".", "4/4", "", "47 steps, bars here have 16; filled with 1 rest to 3 bars"},
        {"46 steps in 7/8", times(seven, 3) + "X..x", times(".", 10), "7/8", "", "46 steps, bars here have 14; filled with 10 rests to 4 bars"},
        {"half steps, the step over is a rest", times("X...", 8) + ".", times(".", 31), "4/4", " unit=0.5",
         "33 steps, bars here have 32, 1 step over (maybe a miscount); filled with 31 rests to 2 bars"},
        {"triplet steps, rounded", times("X..x..", 4) + "x", times(".", 11), "4/4", " unit=1.3333",
         "25 steps, bars here have 12, 1 step over (maybe a miscount); filled with 11 rests to 3 bars"},
    };
    for (const Dialect d : {Dialect::Funk, Dialect::Industrial}) {
        const std::string in = std::string(" (") + dialectName(d) + ")";
        for (const auto& c : cases) {
            const std::string text = song(c.row, c.metre, c.options), written = song(c.row + c.rests, c.metre, c.options);
            const auto k = checkChart(text, d);
            const auto* f = rowFinding(k);
            check(k.accepted && f && f->severity == Severity::Warning && f->span.line == 10 && f->message == head + c.message,
                  c.what + in + ": accepted with the warning: " + (f ? f->text() : firstErrorText(k)));
            check(k.filledRows.size() == 1 && k.filledRows[0].line == 10 && k.filledRows[0].steps == static_cast<int>(c.row.size()),
                  c.what + in + ": the row is listed");
            const auto a = midi(text, d), b = midi(written, d);
            check(!a.empty() && a == b, c.what + in + ": the MIDI is that of the row written out");
            const auto w = checkChart(written, d);
            const bool rounded = c.options == " unit=1.3333";  // whole bars only by the later rule
            check(w.accepted && !rowFinding(w) && w.filledRows.empty() && std::string(w.rules()) == (rounded ? kCheckRulesFilledV3 : kCheckRulesV3),
                  c.what + in + ": the row written out has no warning and the check keeps its version");
            CheckOptions before;
            before.wholeDrumRows = true;
            const auto old = checkChart(text, d, before);
            const auto* o = rowFinding(old);
            check(!old.accepted && o && o->severity == Severity::Error && o->message.rfind("drum row has " + std::to_string(c.row.size()) + " steps, not whole bars of ", 0) == 0 &&
                      old.filledRows.empty() && std::string(old.rules()) == kCheckRulesV3,
                  c.what + in + ": the reading from before refuses it with the old words");
        }
        // The format preview and the refresh from the score refused such a chart before; now they take it and list the row once.
        // The kept text stays as it is: no rests are written into it.
        const auto named = [](const Json& findings) {
            int n = 0;
            for (const auto& f : findings.asArray()) n += f["code"].asString() == "chart.count.bar_steps" && f["line"].asInt() == 10;
            return n;
        };
        for (const bool filled : {false, true}) {
            const std::string text = song(cases[0].row + (filled ? cases[0].rests : ""));
            const int wanted = filled ? 0 : 1;
            const auto preview = previewFormat(text, d);
            check(preview.ok() && preview.value().verdict != "refused" && preview.value().check.accepted && named(checkJson(preview.value().check)["findings"]) == wanted,
                  std::string("the format preview, row ") + (filled ? "written out" : "filled") + in);
            const auto kept = ws::chartproj::chartEnvelope(text, d, "test-writer");
            check(kept.ok(), std::string("the chart is kept as a project") + in);
            if (!kept.ok()) continue;
            const auto again = ws::chartproj::refreshFromScore(kept.value().score, "rev");
            check(again.ok() && again.value().verdict == "unchanged" && again.value().text == text && named(again.value().diagnostics) == wanted,
                  std::string("the refresh from the score, row ") + (filled ? "written out" : "filled") + in);
        }
        // FR-019: commitChartEdit refuses an edited text that brings a new such row, and nothing is saved. A song that has the row
        // already takes another change. (`studio chart patch` and an applied AI edit take the row and name it.)
        for (const bool had : {false, true}) {
            const std::string text = song(cases[0].row + (had ? "" : cases[0].rests));
            ws::MemoryWorkspaceStore store;
            auto created = ws::WorkspaceService::create(store, "row");
            check(created.ok(), "a workspace for the chart song" + in);
            if (!created.ok()) continue;
            auto svc = std::move(created).take();
            ws::Actor person = ws::Actor::user();
            person.fileImport = true;
            check(ws::chartproj::importChart(svc, "main", text, d, "test-writer", person).ok(), "the chart song is imported" + in);
            const std::string token = svc.snapshot("main").value().token.str();
            std::string changed = song(cases[0].row);
            if (had) changed.replace(changed.find("kick X\n"), 7, "kick x\n");
            const auto r = ws::chartproj::commitChartEdit(svc, "main", changed, ws::Actor::user());
            const bool same = svc.snapshot("main").value().token.str() == token;
            if (had) check(r.ok() && !same, "a change of a song that has the row already is saved" + in + ": " + (r.ok() ? "" : r.error().message));
            else check(!r.ok() && r.error().code == "chart.project.problems" && r.error().message.find("line 10: " + head) != std::string::npos && same,
                       "a change that brings a new row is refused" + in + ": " + (r.ok() ? "saved" : r.error().message));
        }
        // Every chart version names its own later version of the rules, only with such a row.
        const std::vector<std::vector<std::string>> versions{{"", kCheckRules, kCheckRulesFilled},
                                                             {"CHART 2\n", kCheckRulesV2, kCheckRulesFilledV2},
                                                             {"CHART 3\n", kCheckRulesV3, kCheckRulesFilledV3}};
        for (const auto& v : versions) {
            const auto with = checkChart(song(cases[0].row, "4/4", "", v[0]), d), without = checkChart(song(cases[0].row + cases[0].rests, "4/4", "", v[0]), d);
            check(with.accepted && v[2] == with.rules() && v[1] == without.rules() && checkJson(with)["rules"].asString() == v[2] &&
                      rulesFillDrumRows(with.rules()) && !rulesFillDrumRows(without.rules()),
                  "rules version of \"" + v[0] + "\"" + in + ": " + with.rules() + ", " + without.rules());
        }
        // Whole bars by a rounded step size: accepted, no warning, but read by the later rule.
        const auto rounded = checkChart(song(times("X..x..", 4), "4/4", " unit=1.3333"), d);
        check(rounded.accepted && !rowFinding(rounded) && std::string(rounded.rules()) == kCheckRulesFilledV3, "24 steps of 1.3333 are two bars" + in);
        check(!midi(song(times("X..x..", 4), "4/4", " unit=1.3333"), d).empty(), "and export" + in);
        // A bar that is no whole number of steps: the text gives no number of rests.
        const auto uneven = checkChart(song(times("X..x..", 5), "4/4", " unit=0.75"), d);
        const auto* u = rowFinding(uneven);
        check(uneven.accepted && u && u->message == head + "30 steps, bars here have 21.3333; filled with rests to 2 bars",
              "30 steps of 0.75" + in + ": " + (u ? u->message : firstErrorText(uneven)));
        // Two such rows: two warnings, in line order.
        std::string two = song(cases[0].row);
        two.replace(two.find("kick X\n"), 7, "kick " + times("X...", 5) + "\n");
        const auto t = checkChart(two, d);
        check(t.accepted && t.warnings == 2 && t.filledRows.size() == 2 && t.filledRows[0].line == 9 && t.filledRows[1].line == 10, "two rows" + in);
        // Rows up to one bar are filled without a word, as before; the other refusals stay.
        check(checkChart(song("X...x...X..."), d).warnings == 0 && midi(song("X...x...X..."), d) == midi(song("X...x...X......."), d), "12 steps" + in);
        check(!checkChart(song(times("X", 16 * 64 + 1)), d).accepted, "a row of more than 64 bars is refused" + in);
        check(!checkChart(song("X..q" + times(".", 20)), d).accepted, "a wrong letter is refused" + in);
        std::string grid = song("X...");
        grid.replace(grid.find("N 1:4:E2:100"), 12, "G X...x...X...x...X... : E2");
        check(!checkChart(grid, d).accepted, "a G line of 20 steps is refused" + in);
    }
    if (failures == 0) std::printf("chart_filled_row_check: OK\n");
    return failures == 0 ? 0 : 1;
}
