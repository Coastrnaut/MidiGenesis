// Qt-free MG-2517 check (specs/2517-mg-2517-extends-mg-457-candidate-generation-ui): critique rounds grouped by their
// shared fact, one label per group. ac01: a 4-round loop where rounds 1 and 3 cite the same fact gives 3 groups in
// first-round order with the contract's labels; different bars, slice kinds and tracks never share a group; an
// all-rolled-back group reads "0 kept" and "no candidate"; a kept round without a stored branch reads "candidate not
// stored"; no rounds give no groups; the same records give the same groups. ac01-planted: the passed MG-457 state
// (every round its own unlabelled row) must be caught by the same oracle.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/orchestration/critique_groups.h"

using namespace mg;

namespace {

int fail(const std::string& what) {
    std::fprintf(stderr, "critique_groups_check: FAIL %s\n", what.c_str());
    return 1;
}
bool has(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }

orch::CritiqueRoundRecord round(int n, std::string metric, std::string kind, std::string track, int bar, int bars,
                                bool kept, std::optional<std::string> branch, double value = 0.92, double typical = 0.4) {
    orch::CritiqueRoundRecord r;
    r.loop = "loop-1";
    r.round = n;
    r.kept = kept;
    r.citation.tool = "critic";
    r.citation.metric = std::move(metric);
    r.citation.kind = std::move(kind);
    r.citation.track = std::move(track);
    r.citation.bar = bar;
    r.citation.bars = bars;
    r.citation.value = value;
    r.citation.typical = typical;
    if (kept) r.candidateBranch = std::move(branch);
    return r;
}

std::vector<orch::CritiqueRoundRecord> fixture() {
    return {round(1, "note_density", "track", "Bass", 5, 4, true, "critique/loop-1/r1"),
            round(2, "pitch_range", "bar", "", 9, 1, false, std::nullopt, 14, 9),
            round(3, "note_density", "track", "Bass", 5, 4, false, std::nullopt, 0.7, 0.4),
            round(4, "note_density", "track", "Bass", 9, 4, true, "critique/loop-1/r4")};
}

// The oracle: rows (here groups) must say which rounds share a fact. Every round's fact must appear in exactly one
// labelled row, rows must never mix facts, and the row's label must name the fact, its rounds and its counts.
struct Row {
    std::vector<int> rounds;
    std::string label;
};

std::string fixtureFailure(const std::vector<Row>& rows) {
    if (rows.size() != 3) return "the 4-round fixture gives " + std::to_string(rows.size()) + " rows, not 3";
    if (rows[0].rounds != std::vector<int>{1, 3}) return "rounds 1 and 3 (same fact) are not in the first row";
    if (rows[1].rounds != std::vector<int>{2} || rows[2].rounds != std::vector<int>{4}) return "rows out of order";
    const std::string& l = rows[0].label;
    for (const char* part : {"note_density", "Bass track", "bars 5-8", "value 0.92", "typical 0.4", "rounds 1, 3",
                             "2 rounds, 1 kept", "candidate: critique/loop-1/r1"})
        if (!has(l, part)) return std::string("first label lacks \"") + part + "\": " + l;
    if (has(l, "r4")) return "first label names another fact's candidate";
    if (!has(rows[1].label, "pitch_range, bar 9") || !has(rows[1].label, "1 round, 0 kept; no candidate"))
        return "rolled-back label wrong: " + rows[1].label;
    if (!has(rows[2].label, "bars 9-12") || !has(rows[2].label, "candidate: critique/loop-1/r4"))
        return "third label wrong: " + rows[2].label;
    return {};
}

std::vector<Row> rowsOf(const std::vector<orch::CritiqueFactGroup>& groups) {
    std::vector<Row> rows;
    for (const orch::CritiqueFactGroup& g : groups) rows.push_back({g.rounds, g.label});
    return rows;
}

// The passed MG-457 state: one row per round, no label.
std::vector<Row> passedStateRows(const std::vector<orch::CritiqueRoundRecord>& rounds) {
    std::vector<Row> rows;
    for (const orch::CritiqueRoundRecord& r : rounds) rows.push_back({{r.round}, {}});
    return rows;
}

int ac01() {
    const auto records = fixture();
    const auto groups = orch::groupCritiqueRounds(records);
    if (const std::string f = fixtureFailure(rowsOf(groups)); !f.empty()) return fail(f);
    if (groups[0].kept != 1 || groups[0].candidates.size() != 1) return fail("first group counts wrong");

    // Different slice kinds, tracks and bar counts never share a group.
    const auto split = orch::groupCritiqueRounds({round(1, "m", "track", "Bass", 1, 2, false, std::nullopt),
                                                  round(2, "m", "track", "Lead", 1, 2, false, std::nullopt),
                                                  round(3, "m", "bar", "", 1, 2, false, std::nullopt),
                                                  round(4, "m", "track", "Bass", 1, 3, false, std::nullopt),
                                                  round(5, "m2", "track", "Bass", 1, 2, false, std::nullopt)});
    if (split.size() != 5) return fail("different facts shared a group (" + std::to_string(split.size()) + " groups)");

    // A kept round without a stored branch.
    const auto unstored = orch::groupCritiqueRounds({round(1, "m", "bar", "", 2, 1, true, std::nullopt)});
    if (unstored.size() != 1 || !has(unstored[0].label, "1 kept; candidate: candidate not stored"))
        return fail("kept without a branch: " + (unstored.empty() ? std::string("no group") : unstored[0].label));

    // Measured values never split a group; rounds given out of order are put in round order.
    const auto values = orch::groupCritiqueRounds({round(2, "m", "bar", "", 2, 1, false, std::nullopt, 3, 1),
                                                   round(1, "m", "bar", "", 2, 1, false, std::nullopt, 5, 1)});
    if (values.size() != 1 || values[0].rounds != std::vector<int>{1, 2} || !has(values[0].label, "value 5"))
        return fail("measured values split the group or the order is wrong");

    if (!orch::groupCritiqueRounds({}).empty()) return fail("no rounds gave a group");
    const auto again = orch::groupCritiqueRounds(records);
    for (std::size_t i = 0; i < groups.size(); ++i)
        if (again[i].label != groups[i].label || again[i].rounds != groups[i].rounds) return fail("not deterministic");

    std::printf("critique_groups_check: OK ac01 (%zu groups from 4 rounds; label \"%s\")\n", groups.size(),
                groups[0].label.c_str());
    return 0;
}

int ac01Planted() {
    const auto records = fixture();
    if (!fixtureFailure(rowsOf(orch::groupCritiqueRounds(records))).empty()) return fail("the real groups fail the oracle");
    const std::string caught = fixtureFailure(passedStateRows(records));
    if (caught.empty()) return fail("planted: the passed state (one unlabelled row per round) was not caught");
    std::printf("critique_groups_check: OK planted ac01 (passed state caught: %s)\n", caught.c_str());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(critique_groups_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "ac01") return ac01();
    if (mode == "ac01-planted") return ac01Planted();
    std::fprintf(stderr, "usage: critique_groups_check ac01|ac01-planted\n");
    return 2;
}
