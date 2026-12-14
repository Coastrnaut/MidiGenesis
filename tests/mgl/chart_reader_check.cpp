// MG-3570: the MG Chart reader. Expected counts come from the pipeline builders' own reading of the same text
// (reference run 2026-12-14, recorded in specs/3570-*/tasks.md). Written and compiled; run deferred to the one full
// test run (BUILD-1000). Argument: the fixture folder tests/fixtures/chart.
#include "mg_test_main.h"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_text.h"

using namespace mg::chart;

#define CR_CHECK(x) do { if (!(x)) { std::printf("chart_reader_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

std::string slurp(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

std::size_t uses(const ChartDocument& d) {
    std::size_t n = 0;
    for (const auto& s : d.sections) n += s.uses.size();
    return n;
}
std::size_t events(const ChartDocument& d) {
    std::size_t n = 0;
    for (const auto& p : d.patterns) n += p.events.size();
    return n;
}
bool hasProblem(const ChartDocument& d, const std::string& part) {
    for (const auto& p : d.problems)
        if (p.text().find(part) != std::string::npos) return true;
    return false;
}

const std::string kHead = "SONG \"T\"\nTEMPO 120\nMETRE 4/4\n";

}  // namespace

MG_TEST_MAIN_ARGS(chart_reader_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("chart_reader_check: FAIL no fixture folder\n");
        return 1;
    }
    const std::string dir = argv[1];

    // US1: industrial 035 (the builder reads 143 patterns, 32 sections, 314 occurrences, 3598 events, no problems)
    const std::string ind = slurp(dir + "/industrial-035.mgchart");
    CR_CHECK(!ind.empty());
    const ChartDocument a = readChart(ind, Dialect::Industrial);
    CR_CHECK(a.finished && a.fatal.empty());
    CR_CHECK(a.patterns.size() == 143 && a.sections.size() == 32 && uses(a) == 314 && events(a) == 3598);
    CR_CHECK(a.problems.empty());
    CR_CHECK(a.title == "Two-Second Fuse");

    // US2: funk 002 (47 patterns, 10 sections, 153 occurrences, 646 events, no problems: DECISIONS 12 readings)
    const std::string fk = slurp(dir + "/funk-002.mgchart");
    const ChartDocument b = readChart(fk, Dialect::Funk);
    CR_CHECK(b.finished && b.fatal.empty());
    CR_CHECK(b.patterns.size() == 47 && b.sections.size() == 10 && uses(b) == 153 && events(b) == 646);
    CR_CHECK(b.problems.empty());

    // US2: the three lenient readings in funk, and O refused in an industrial drum row
    {
        const ChartDocument n = readChart(kHead + "PAT c CLAV\nN 11:0.4:[E3 A3 C#4]:56\nEND OF SONG\n", Dialect::Funk);
        CR_CHECK(n.problems.empty() && n.patterns.size() == 1 && n.patterns[0].events.size() == 1);
        CR_CHECK((n.patterns[0].events[0].pitches == std::vector<int>{52, 57, 61}));
        const ChartDocument m = readChart(kHead + "PAT l TPT\nM A4 4\\ r 12\nEND OF SONG\n", Dialect::Funk);
        CR_CHECK(m.problems.empty() && m.patterns[0].events.size() == 1 && m.patterns[0].events[0].marks == "\\");
        const ChartDocument o = readChart(kHead + "PAT d KIT\nkick O...............\nEND OF SONG\n", Dialect::Funk);
        CR_CHECK(o.problems.empty() && o.patterns[0].events.size() == 1 && o.patterns[0].events[0].vel == 106);
        const ChartDocument oi = readChart(kHead + "PAT d KIT\nkick O...............\nEND OF SONG\n", Dialect::Industrial);
        CR_CHECK(oi.patterns[0].events.empty() && hasProblem(oi, "line 5: drum grids use only X x o g ."));
        const ChartDocument part = readChart(kHead + "PART GL guitar pan=24\nEND OF SONG\n", Dialect::Funk);
        CR_CHECK(hasProblem(part, "PART lines are not used here"));
    }

    // US1: the older PART form puts own parts on lanes, with a note; an unknown drum keeps the builder's wording
    {
        const ChartDocument p = readChart(kHead + "PART GL guitar pan=24\nPART SYN notes program=81\nPAT r SYN\nM D5 16\nEND OF SONG\n", Dialect::Industrial);
        CR_CHECK(p.aliasOf("GL").value_or("") == "GTL");
        CR_CHECK(p.aliasOf("SYN").value_or("") == "LEAD" && hasProblem(p, "note: own part SYN goes to lane LEAD"));
        CR_CHECK(p.patterns.size() == 1 && p.patterns[0].part == "LEAD");
        const ChartDocument u = readChart(kHead + "PAT d KIT\nbongo X...............\nEND OF SONG\n", Dialect::Industrial);
        CR_CHECK(hasProblem(u, "line 5: unknown drum 'bongo' (known: kick kick2"));
        const ChartDocument cut = readChart(kHead + "PAT d KIT\nkick X...\n", Dialect::Industrial);
        CR_CHECK(!cut.finished && hasProblem(cut, "no END OF SONG line: the text may be cut off"));
        const ChartDocument bad = readChart(kHead + "PAT d KIT\nBAR x\nEND OF SONG\n", Dialect::Industrial);
        CR_CHECK(hasProblem(bad, "cannot read this line (invalid literal for int() with base 10: 'x')"));
    }

    // US3: IDs and spans depend only on the text; a comment above keeps IDs
    {
        const ChartDocument again = readChart(ind, Dialect::Industrial);
        CR_CHECK(again.patterns.size() == a.patterns.size());
        for (std::size_t i = 0; i < a.patterns.size(); ++i) {
            CR_CHECK(again.patterns[i].events.size() == a.patterns[i].events.size());
            for (std::size_t k = 0; k < a.patterns[i].events.size(); ++k) CR_CHECK(again.patterns[i].events[k].id == a.patterns[i].events[k].id);
        }
        const ChartDocument shifted = readChart("# a comment\n" + ind, Dialect::Industrial);
        CR_CHECK(shifted.sections.size() == a.sections.size());
        for (std::size_t s = 0; s < a.sections.size(); ++s)
            for (std::size_t u = 0; u < a.sections[s].uses.size(); ++u) {
                CR_CHECK(shifted.sections[s].uses[u].id == a.sections[s].uses[u].id);
                CR_CHECK(shifted.sections[s].uses[u].line == a.sections[s].uses[u].line + 1);
            }
        CR_CHECK(a.patterns[0].events.empty() || a.patterns[0].events[0].id == a.patterns[0].name + "#1");
        // FR-004: every statement has a column span; an indented use with a comment spans only its code
        const ChartDocument sp = readChart(kHead + "PAT d KIT\nkick X...............\nSECTION A bars=1\n  1 d   // here\nEND OF SONG\n", Dialect::Industrial);
        CR_CHECK(sp.sections.size() == 1 && sp.sections[0].uses.size() == 1);
        const Span us = statementSpan(sp, sp.sections[0].uses[0].line);
        CR_CHECK(us.line == 7 && us.col == 3 && us.endCol == 6);
    }

    // Python-equal helpers
    CR_CHECK(py::expandRepeats("(A (B)x2)x2") == "A B B A B B");
    CR_CHECK(py::cutComment("kick X... // note") == "kick X...");
    CR_CHECK(py::cutComment("kick X...#x") == "kick X...#x");
    CR_CHECK(py::floorDiv(-1.0, 4.0) == -1.0 && py::mod(-1.0, 4.0) == 3.0);
    CR_CHECK(py::splitlines("a\r\nb\x0c" "c").size() == 3);

    std::printf("chart_reader_check: OK\n");
    return 0;
}
