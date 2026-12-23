// MG-2413 (extends MG-267): development views.
//   ac01 backlog.r8_140.ac01 seed sensitivity of takes for the candidate chooser (values, changes, range, sensitive names).
//   ac02 backlog.r8_140.ac02 melodic and rhythmic novelty apart in the variation report.
//   ac03 backlog.r8_140.ac03 a refine that loses the lead over its shuffled copy is flagged in the refine change report.
//   acNN-planted: the MG-267 state (one take only / one novelty only / no refine check) must fail the ask's oracle.
// Fixtures are the MG-267 test melodies (tests/unit/test_metric_development.cpp): the developed melody, its fixed
// shuffled control (kPerm), a repeat-only melody with changing rhythm, a flat melody and a short melody. Qt-free, offline.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/analysis/development_views.h"
#include "midigenesis/analysis/metric_registry.h"

using namespace mg;
using namespace mg::analysis;

namespace {

int g_failures = 0;
std::vector<std::string> g_why;  // oracle messages
bool expect(bool cond, const char* what) {
    if (!cond) {
        g_why.push_back(what);
        ++g_failures;
    }
    return cond;
}
bool near(const std::optional<double>& a, double b) { return a && std::abs(*a - b) < 1e-12; }

struct Cell { std::vector<int> iv; std::vector<Tick> ioi; };
const std::vector<int> M = {2, 2, -4, 7};
Cell cell(std::vector<int> iv, Tick ioi = 240) { return {std::move(iv), std::vector<Tick>(4, ioi)}; }

Composition melody(const std::vector<Cell>& cells, const std::vector<int>& perm = {}, bool flat = false) {
    std::vector<std::pair<Tick, int>> notes = {{0, 60}};
    Tick t = 0;
    int p = 60;
    for (const auto& c : cells)
        for (int k = 0; k < 4; ++k) {
            t += c.ioi[std::size_t(k)];
            p += c.iv[std::size_t(k)];
            notes.push_back({t, flat ? 60 : p});
        }
    if (!perm.empty()) {
        auto orig = notes;
        for (std::size_t i = 0; i < notes.size(); ++i) notes[i].second = orig[std::size_t(perm[i])].second;
    }
    Composition comp;
    comp.key = {0, "major"};
    comp.timeMap.setTempo(0, 120);
    Track tr;
    tr.id = comp.allocateId();
    tr.name = "LEAD";
    tr.role = TrackRole::Lead;
    for (std::size_t i = 0; i < notes.size(); ++i) {
        Note n;
        n.id = comp.allocateId();
        n.start = notes[i].first;
        n.duration = i + 1 < notes.size() ? notes[i + 1].first - notes[i].first : 480;
        n.pitch = notes[i].second;
        n.velocity = 90;
        tr.notes.push_back(n);
    }
    comp.tracks.push_back(tr);
    return comp;
}
std::vector<Cell> developed() {
    return {cell(M), cell(M), cell({-2, -2, 4, -7}), cell({-7, 4, -2, -2}), cell({7, -4, 2, 2}), cell(M, 480), cell(M, 120), cell({2, 2, -4, 5}), cell({1, 1, 1, 1})};
}
const std::vector<int> kPerm = {0, 13, 27, 5, 31, 19, 2, 36, 8, 22, 15, 33, 1, 29, 11, 24, 6, 35, 17, 3, 26, 10, 32, 20, 7, 14, 30, 4, 23, 12, 34, 18, 9, 28, 16, 25, 21};
Composition dev() { return melody(developed()); }
Composition shuffledControl() { return melody(developed(), kPerm); }
Composition flatMelody() { return melody(developed(), {}, true); }
Composition shortMelody() { return melody({Cell{{2, 2, -4}, {240, 240, 240}}}); }
// Repeat-only intervals; the first inter-onset interval of each cell is a marker that occurs once (240, 480, 120, 360).
Composition repeatChangingRhythm() {
    std::vector<Cell> cells;
    for (Tick first : {Tick(240), Tick(480), Tick(120), Tick(360)}) cells.push_back({M, {first, 240, 240, 240}});
    return melody(cells);
}

const char* kIds[] = {"development.motif_edit_distance", "development.transformation_diversity", "development.thematic_return_timing",
                      "development.novelty_ratio", "development.repetition_balance"};

// ---- AC-1 ----
// Oracle for the developed / shuffled control / developed take set (seeds 1, 2, 3).
bool oracle1(const DevelopmentSeedSensitivity& r) {
    const int before = g_failures;
    expect(r.labels.size() == 3 && r.seeds.size() == 3 && r.seeds[1] == 2, "three takes with their seeds");
    expect(r.rows.size() == 5, "five metric rows");
    for (std::size_t i = 0; i < r.rows.size() && i < 5; ++i) expect(r.rows[i].metric == kIds[i], "registry order");
    if (r.rows.size() == 5) {
        const auto& div = r.rows[1];
        expect(div.values.size() == 3 && near(div.values[0], 7) && near(div.values[1], 0) && near(div.values[2], 7), "diversity 7 | 0 | 7");
        expect(div.changes.size() == 3 && near(div.changes[0], 0) && near(div.changes[1], -7) && near(div.changes[2], 0), "diversity changes 0, -7, 0");
        expect(near(div.range, 7), "diversity range 7");
        const auto& ed = r.rows[0];
        expect(ed.values.size() == 3 && near(ed.values[0], 2.125) && near(ed.values[1], 3.875), "edit distance 2.125 | 3.875");
        expect(near(ed.range, 1.75), "edit distance range 1.75");
        const auto& ret = r.rows[2];
        expect(ret.values.size() == 3 && near(ret.values[0], 14.0 / 3.0) && !ret.values[1], "return timing 14/3 | unknown");
        expect(ret.changes.size() == 3 && !ret.changes[1], "unknown change stays unknown");
        expect(ret.seedSensitive, "knowability change is seed sensitive");
        const auto& nov = r.rows[3];
        expect(nov.values.size() == 3 && near(nov.values[0], 23.0 / 32.0) && near(nov.values[1], 1.0), "novelty 23/32 | 1");
        expect(r.sensitiveMetrics().size() == 5, "all five metrics seed sensitive");
        expect(r.text().find("seed sensitive: development.motif_edit_distance") == 0, "text names the sensitive metrics");
    }
    return g_failures == before;
}

DevelopmentSeedSensitivity revertedTakeView(const std::vector<DevelopmentTake>& takes) {
    // MG-267 as passed: one song's five values, no takes compared.
    DevelopmentSeedSensitivity r;
    r.labels = {takes.front().label};
    r.seeds = {takes.front().seed};
    for (const auto& v : computeDevelopmentDescriptors(takes.front().song)) {
        DevelopmentSeedRow row;
        row.metric = v.id;
        row.values = {v.unknown ? std::nullopt : std::optional<double>(v.raw)};
        r.rows.push_back(row);
    }
    return r;
}

std::vector<DevelopmentTake> takeSet() { return {{"seed 1", 1, dev()}, {"seed 2", 2, shuffledControl()}, {"seed 3", 3, dev()}}; }

void ac01() {
    auto r = developmentSeedSensitivity(takeSet());
    expect(r.ok(), "take set accepted");
    if (r.ok()) oracle1(r.value());
    // Identical takes: nothing seed sensitive, every change and range 0.
    auto same = developmentSeedSensitivity({{"a", 1, dev()}, {"b", 9, dev()}});
    expect(same.ok() && same.value().sensitiveMetrics().empty(), "identical takes: none sensitive");
    if (same.ok()) {
        for (const auto& row : same.value().rows) expect(row.changes.size() == 2 && (!row.values[0] || near(row.changes[1], 0)) && (!row.range || near(row.range, 0)), "identical: 0 change, 0 range");
        expect(same.value().text().find("seed sensitive: none") == 0, "text: none");
    }
    // A short take: unknown stays unknown, never zero.
    auto mixed = developmentSeedSensitivity({{"dev", 1, dev()}, {"short", 2, shortMelody()}});
    expect(mixed.ok(), "mixed accepted");
    if (mixed.ok()) {
        for (const auto& row : mixed.value().rows) {
            expect(!row.values[1] && !row.changes[1], "short take unknown");
            expect(row.seedSensitive, "known state changed: sensitive");
        }
        expect(mixed.value().text().find("unknown") != std::string::npos, "text prints unknown");
    }
    // Errors.
    auto one = developmentSeedSensitivity({{"a", 1, dev()}});
    expect(!one.ok() && one.error().code == "development.takes.count", "one take refused");
    std::vector<DevelopmentTake> many;
    for (int i = 0; i < 65; ++i) many.push_back({"t" + std::to_string(i), std::uint64_t(i), shortMelody()});
    auto lots = developmentSeedSensitivity(many);
    expect(!lots.ok() && lots.error().code == "development.takes.count", "65 takes refused");
    auto dup = developmentSeedSensitivity({{"a", 1, dev()}, {"a", 2, dev()}});
    expect(!dup.ok() && dup.error().code == "development.takes.label", "duplicate label refused");
    auto empty = developmentSeedSensitivity({{"", 1, dev()}, {"a", 2, dev()}});
    expect(!empty.ok() && empty.error().code == "development.takes.label", "empty label refused");
}

// ---- AC-2 ----
bool oracle2(const NoveltySplit& s) {
    const int before = g_failures;
    expect(near(s.melodic, 0.25), "melodic novelty 0.25 (repeat-only intervals)");
    expect(near(s.rhythmic, 1.0), "rhythmic novelty 1 (every later rhythm window new)");
    expect(s.windows == 12, "12 later windows");
    expect(s.text().find("rhythmic novelty 1") != std::string::npos, "text shows rhythmic novelty");
    return g_failures == before;
}

std::optional<double> registered(const Composition& c, const char* id) {
    for (const auto& v : computeDevelopmentDescriptors(c))
        if (v.id == id) return v.unknown ? std::nullopt : std::optional<double>(v.raw);
    return std::nullopt;
}

void ac02() {
    oracle2(developmentNoveltySplit(repeatChangingRhythm()));
    for (const Composition& c : {dev(), shuffledControl(), repeatChangingRhythm(), flatMelody()}) {
        const auto s = developmentNoveltySplit(c);
        const auto reg = registered(c, "development.novelty_ratio");
        expect(bool(s.melodic) == bool(reg) && (!reg || *s.melodic == *reg), "melodic equals the registered value bit for bit");
    }
    expect(near(developmentNoveltySplit(dev()).melodic, 23.0 / 32.0), "developed melodic 23/32 (MG-267 unchanged)");
    const auto shortSplit = developmentNoveltySplit(shortMelody());
    expect(!shortSplit.melodic && !shortSplit.rhythmic && shortSplit.windows == 0, "short melody: both unknown");
    expect(shortSplit.text().find("melodic novelty unknown, rhythmic novelty unknown") == 0, "text prints unknown");
}

// ---- AC-3 ----
bool oracle3(const RefineShuffleCheck& c) {
    const int before = g_failures;
    expect(c.originalAbove && *c.originalAbove, "original above its shuffled copy");
    expect(c.refinedAbove && !*c.refinedAbove, "refined not above its shuffled copy");
    expect(c.outcome == RefineShuffleOutcome::Lost && c.flagged(), "outcome lost, flagged");
    expect(c.text().find("refine lost development") != std::string::npos, "flag text");
    return g_failures == before;
}

void ac03() {
    oracle3(refineShuffleCheck(dev(), flatMelody()));
    const auto kept = refineShuffleCheck(dev(), dev());
    expect(kept.outcome == RefineShuffleOutcome::Kept && !kept.flagged(), "unchanged refine kept");
    const auto na = refineShuffleCheck(flatMelody(), dev());
    expect(na.outcome == RefineShuffleOutcome::NotApplicable && !na.flagged() && !na.reason.empty(), "nothing to keep: not_applicable");
    const auto unk = refineShuffleCheck(dev(), shortMelody());
    expect(unk.outcome == RefineShuffleOutcome::Unknown && !unk.flagged() && !unk.reason.empty(), "unknown with reason");
    expect(std::string(refineShuffleOutcomeName(RefineShuffleOutcome::NotApplicable)) == "not_applicable", "outcome names");
    // The shuffled copy: deterministic, same onsets and pitch multiset, pitch order changed.
    const auto a = developmentShuffledCopy(dev()), b = developmentShuffledCopy(dev());
    expect(a.tracks == b.tracks, "same input, same shuffled copy");
    const Composition base = dev();
    const auto& orig = base.tracks[0].notes;
    const auto& sh = a.tracks[0].notes;
    bool sameOnsets = orig.size() == sh.size(), differs = false;
    std::vector<int> p1, p2;
    for (std::size_t i = 0; i < orig.size() && sameOnsets; ++i) {
        sameOnsets = orig[i].start == sh[i].start && orig[i].duration == sh[i].duration && orig[i].velocity == sh[i].velocity && orig[i].id == sh[i].id;
        differs = differs || orig[i].pitch != sh[i].pitch;
        p1.push_back(orig[i].pitch);
        p2.push_back(sh[i].pitch);
    }
    std::sort(p1.begin(), p1.end());
    std::sort(p2.begin(), p2.end());
    expect(sameOnsets && differs && p1 == p2, "onsets kept, pitches permuted");
    const auto flatCopy = developmentShuffledCopy(flatMelody());
    expect(flatCopy.tracks == flatMelody().tracks, "flat melody: copy equals itself");
    // MG-267 registry values unchanged on the developed fixture.
    expect(near(registered(dev(), "development.transformation_diversity"), 7) && near(registered(dev(), "development.motif_edit_distance"), 2.125),
           "MG-267 values unchanged");
}

// Planted: run the ask's oracle on the MG-267 (reverted) state; the oracle must reject it.
bool planted(const std::string& ac) {
    const int saved = g_failures;
    bool passed = true;
    if (ac == "ac01") passed = oracle1(revertedTakeView(takeSet()));
    else if (ac == "ac02") {
        NoveltySplit reverted;  // MG-267: the interval novelty only
        reverted.melodic = registered(repeatChangingRhythm(), "development.novelty_ratio");
        passed = oracle2(reverted);
    } else if (ac == "ac03") {
        passed = oracle3(RefineShuffleCheck{});  // MG-267: no refine check, nothing flagged
    }
    g_failures = saved;  // the planted failures are the expected result
    g_why.clear();
    return !passed;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2413_development_views_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: mg2413_development_views_check <ac01|ac02|ac03>[-planted]\n");
        return 2;
    }
    const std::string arg = argv[1];
    const bool isPlanted = arg.size() > 8 && arg.substr(arg.size() - 8) == "-planted";
    const std::string ac = isPlanted ? arg.substr(0, arg.size() - 8) : arg;
    if (ac != "ac01" && ac != "ac02" && ac != "ac03") {
        std::fprintf(stderr, "unknown case %s\n", arg.c_str());
        return 2;
    }
    if (isPlanted) {
        if (!planted(ac)) {
            std::fprintf(stderr, "FAIL planted %s: the reverted MG-267 state passed the oracle\n", ac.c_str());
            return 1;
        }
        std::printf("mg2413_development_views_check %s: OK (reverted MG-267 state caught)\n", arg.c_str());
        return 0;
    }
    if (ac == "ac01") ac01();
    else if (ac == "ac02") ac02();
    else ac03();
    for (const auto& w : g_why) std::fprintf(stderr, "FAIL %s\n", w.c_str());
    if (g_failures) return 1;
    std::printf("mg2413_development_views_check %s: OK\n", ac.c_str());
    return 0;
}
