// MG-711 (R6-137) core.r6_property_shrink: the planted-bug violation shrinks to at most 4 notes and still violates
// (US2-1); the run reports shrink steps and the end reason (US2-2); the saved SMF and MGL replay the violation and the
// JSON record carries every field (US2-3). Qt-free, offline.
#include "mg_test_main.h"

#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "pbt_test_util.h"

using namespace pbttest;
namespace pbt = mg::analysis::pbt;

MG_TEST_MAIN(r6_property_shrink_check) {
    const auto metric = plantedBug();
    const auto r = pbt::runProperty(metric, "transpose", plantedConfig());
    check(r.counterexample.has_value(), "violation found and shrunk");
    if (!r.counterexample) {
        std::printf("r6_property_shrink_check: %d failure(s)\n", failures);
        return 1;
    }
    const auto& cx = *r.counterexample;
    std::printf("shrunk %zu -> %zu notes in %d tried / %d accepted steps (%s)\n", cx.originalNotes, cx.notes, cx.stepsTried, cx.stepsAccepted,
                cx.endReason.c_str());
    // US2-1
    check(cx.notes >= 1 && cx.notes <= 4, "counterexample has 1..4 notes");
    check(cx.notes == pbt::noteCount(cx.score), "note count matches the score");
    const auto again = pbt::applyCase(cx.score, cx.relationCase);
    check(pbt::judge(metric.decl, metric.fn(cx.score), metric.fn(again.score), cx.relationCase) == pbt::Verdict::Violation,
          "shrunk case still violates");
    // US2-2
    check(cx.stepsTried > 0 && cx.stepsAccepted > 0 && cx.stepsAccepted <= cx.stepsTried, "step counts reported");
    check(cx.stepsTried <= pbt::kMaxShrinkSteps, "at most 2,000 steps");
    check(cx.endReason == "fixpoint" || cx.endReason == "step_limit", "end reason reported");
    // A small step limit ends with step_limit.
    const auto limited = pbt::shrinkCounterexample(metric, pbt::generateScore(cx.caseSeed), cx.relationCase, 3);
    check(limited.endReason == "step_limit" && limited.stepsTried == 3, "step limit honoured and reported");

    // US2-3: files and replay.
    auto files = pbt::counterexampleFiles(r);
    check(files.ok(), "counterexample files produced");
    if (files.ok()) {
        const auto& f = files.value();
        auto smf = mg::midi::readSmf(f.smf);
        check(smf.ok(), "saved SMF reads back");
        if (smf.ok()) {
            mg::midi::ImportReport rep;
            auto comp = mg::midi::smfToComposition(smf.value(), rep);
            check(comp.ok(), "saved SMF imports");
            if (comp.ok()) {
                const auto a = pbt::applyCase(comp.value(), cx.relationCase);
                check(pbt::judge(metric.decl, metric.fn(comp.value()), metric.fn(a.score), cx.relationCase) == pbt::Verdict::Violation,
                      "replay from the saved SMF reproduces the violation");
            }
        }
        auto doc = mg::mgl::parseText(f.mgl);
        check(doc.ok(), "saved MGL parses");
        if (doc.ok()) {
            auto compiled = mg::mgl::compile(*doc.document);
            check(compiled.ok() && compiled.composition, "saved MGL compiles");
            if (compiled.ok() && compiled.composition) {
                check(pbt::noteCount(*compiled.composition) == cx.notes, "compiled MGL has the counterexample's notes");
                const auto a = pbt::applyCase(*compiled.composition, cx.relationCase);
                check(pbt::judge(metric.decl, metric.fn(*compiled.composition), metric.fn(a.score), cx.relationCase) == pbt::Verdict::Violation,
                      "replay from the saved MGL reproduces the violation");
            }
        }
        auto rec = mg::Json::parse(f.json);
        check(rec.ok(), "record JSON parses");
        if (rec.ok()) {
            const auto& j = rec.value();
            for (const char* k : {"schema", "metric", "relation", "kind", "tolerance", "seed", "case_index", "case_seed", "case", "before", "after",
                                  "notes", "steps_tried", "steps_accepted", "end_reason"})
                check(j.contains(k), std::string("record has ") + k);
            check(j["schema"].asString() == pbt::kCounterexampleSchema, "record schema");
        }
    }
    if (failures) {
        std::printf("r6_property_shrink_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_property_shrink_check: OK\n");
    return 0;
}
