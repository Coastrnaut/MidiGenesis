// research.r6_e64_dry_run (MG-977 Round 7 HE): the bounded dry run of the registered E64 entry, moved out of the old
// tests/r6/e64/test_e64.py (its bounded_dry_run block) because it needs the Qt studio binaries (registered only
// if(TARGET midigenesis_ws)). The repository's runner runs the entry on a planted root (two songs, the voice
// transposition kind only) with the slot binaries; the bounds go only through test-overrides.json (`entry describe` lists
// SONGS and KINDS as overridable), never by editing the analysis. The step list always runs the three levels of a kind,
// so the old one-strength bound is now one kind of three cells. Never of record.
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

MG_TEST_MAIN_ARGS(r6_e64_dry_run, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e64");
    mgh::Report r("r6_e64_dry_run");
    if (!r.check(a.error.empty() && !a.devBin.empty(), "E64-DARGS", a.error + " (--dev-bin required)")) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E64");
    // Old: three planted analysis line edits (SONGS, the transpose strengths, KINDS); new: overridable constants.
    const r7e::Envelope d = e.describe();
    r.check(d.exit == 0 && d.str("/result/constants/SONGS/overridable") == "true" &&
                d.str("/result/constants/KINDS/overridable") == "true",
            "E64-190", "bounded dry run: SONGS and KINDS are overridable constants: " + d.brief());
    const auto* transpose = d.at("/result/constants/KINDS/value/transpose");
    const std::string kinds = transpose ? "{\"transpose\":" + r7e::dump(*transpose) + "}" : std::string("{}");
    const auto run = r7e::dryRun(a, "E64", {"tests/fixtures/r6/main/songs/main-01.mgl", "tests/fixtures/r6/main/songs/main-02.mgl"},
                                 {}, "{\"SONGS\":[\"main-01\",\"main-02\"],\"KINDS\":" + kinds + "}");
    const auto field = [&](const std::string& p) { return run.result ? r7e::text(r7e::pointer(*run.result, p)) : std::string(); };
    const std::string outcome = field("/outcome");
    // The outcome is reported, never asserted beyond its kind: the dry run checks the pipeline, not the result.
    r.check(outcome == "support" || outcome == "contrary", "E64-196",
            "bounded dry run: a null-control outcome: " + outcome + " " + field("/reason") + " " + run.brief());
    const auto* mm = run.result ? r7e::pointer(*run.result, "/primary/moved_metrics") : nullptr;
    bool crossings = mm != nullptr;
    if (mm)
        for (const auto& m : mm->items) crossings = crossings && m.find("crossings") && !m.find("crossings")->items.empty();
    r.check(field("/primary/n_songs") == "2" && mm && field("/primary/estimate") == std::to_string(mm->items.size()) && crossings,
            "E64-198", "bounded dry run: violations over 2 songs, each with its crossing: " + field("/primary/estimate"));
    const auto* loss = run.result ? r7e::pointer(*run.result, "/secondary/format_loss") : nullptr;
    r.check(loss && loss->find("harmony.chord_tone_ratio"), "E64-200", "bounded dry run: the SMF crossing's format loss is described");
    std::vector<std::string> arms;
    bool observed = true;
    if (const auto* cov = run.result ? r7e::pointer(*run.result, "/coverage") : nullptr)
        for (const auto& c : cov->items) {
            arms.push_back(r7e::text(c.find("arm")));
            observed = observed && r7e::text(c.find("status")) == "observed";
        }
    std::vector<std::string> sorted = arms;
    std::sort(sorted.begin(), sorted.end());
    const std::vector<std::string> want = {"null", "null", "transpose-1", "transpose-1", "transpose-2", "transpose-2",
                                           "transpose-3", "transpose-3"};
    r.check(sorted == want && observed, "E64-202", "bounded dry run: null + the transposition cells per song observed: " + r7e::join(arms));
    std::string seed, rule;
    bool hasTranspose = false;
    try {
        const auto pj = mgh::parseJson(mgh::readBytes(run.outDir / "perturbations.json"));
        seed = r7e::text(pj.find("seed_base"));
        hasTranspose = r7e::pointer(pj, "/kinds/transpose") != nullptr;
        const auto* ci = r7e::pointer(pj, "/format_loss_rule/card_inputs");
        rule = ci && ci->kind != mgh::JsonValue::Kind::Null ? r7e::dump(*ci) : std::string();
    } catch (const std::exception&) {
    }
    r.check(seed == "20261203" && hasTranspose && !rule.empty() && rule != "{}", "E64-204",
            "bounded dry run: perturbations.json records seeds, kinds, expected metrics and the card-named inputs: " + rule);
    int exports = 0, analyses = 0;
    for (const auto& args : run.callArgs()) {
        exports += args.size() >= 2 && args[0] == "export" && args[1] == "--input";
        analyses += args.size() >= 2 && args[0] == "analyze" && args[1] == "--all";
    }
    // Per song 3 exports and 8 analyses (plan, project, 2 SMF, identity, 3 cells).
    r.check(exports == 6 && analyses == 16, "E64-206",
            "bounded dry run: 6 exports and 16 analyses: " + std::to_string(exports) + " " + std::to_string(analyses));
    std::string mode;
    try {
        mode = r7e::text(mgh::parseJson(mgh::readBytes(run.outDir / "manifest.json")).find("mode"));
    } catch (const std::exception&) {
    }
    r.check(mode == "dry", "E64-208", "never of record: mode " + mode);
    std::printf("dry run (not of record): outcome %s, %s null-control violation(s)\n", outcome.c_str(),
                field("/primary/estimate").c_str());
    return r.finish();
}
