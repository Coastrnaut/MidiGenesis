// MG-750 (R6-170) core.r6_mgl_fixits_no_new_errors: every offered fix is safe to apply.
//   US2-1 / SC-002: each offered fix of the seeded set, applied alone, removes its diagnostic (the code's count drops)
//         and adds no error code that was not there before;
//   US2-2: per covered code, >= 95% of the seeded instances received a fix;
//   US2-3: planted overlapping, out-of-range and wrong-form fixes are refused and the input is unchanged.
// Usage: fixits_no_new_errors_check
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "fixit_seeds.h"

namespace {
using namespace mg;

int failures = 0;
void fail(const std::string& what) {
    if (failures < 80) std::printf("FAIL %s\n", what.c_str());
    ++failures;
}
#define EXPECT(cond, what) do { if (!(cond)) fail(what); } while (0)

mgl::FixEdit textEdit(std::size_t s, std::size_t e, std::string r) {
    mgl::FixEdit x;
    x.start = s;
    x.end = e;
    x.replacement = std::move(r);
    return x;
}

}  // namespace

MG_TEST_MAIN(fixits_no_new_errors_check) {
    std::size_t offered = 0, clean = 0;
    for (const auto& [code, r] : fixtest::evaluate(fixtest::seededPlans())) {
        offered += r.offered;
        clean += r.appliedClean;
        EXPECT(r.newErrors == 0, code + ": no new error code after any fix");
        EXPECT(r.appliedClean == r.offered, code + ": every offered fix removes its diagnostic (" + std::to_string(r.appliedClean) + "/" +
                                                std::to_string(r.offered) + ")");
        EXPECT(r.seeded > 0 && r.offered * 100 >= r.seeded * 95, code + ": >= 95% offered");
        if (r.appliedClean != r.offered || r.newErrors)
            for (const auto& p : r.problems) std::printf("    %s %s\n", code.c_str(), p.c_str());
    }
    // US2-3 planted fixes
    {
        const std::string text = "MGL 1\nTEMPO 10\n";
        const std::string copy = text;
        mgl::Fix overlap;
        overlap.rationale = "planted";
        overlap.edits = {textEdit(6, 11, "X"), textEdit(9, 14, "Y")};
        auto r1 = mgl::applyFix(text, overlap);
        EXPECT(!r1.ok() && r1.error().code == "fix.overlap", "overlapping edits refused with fix.overlap");
        mgl::Fix outside;
        outside.rationale = "planted";
        outside.edits = {textEdit(10, 400, "X")};
        auto r2 = mgl::applyFix(text, outside);
        EXPECT(!r2.ok() && r2.error().code == "fix.range", "an edit outside the text refused with fix.range");
        mgl::Fix backwards;
        backwards.rationale = "planted";
        backwards.edits = {textEdit(8, 6, "X")};
        auto r3 = mgl::applyFix(text, backwards);
        EXPECT(!r3.ok() && r3.error().code == "fix.range", "start > end refused with fix.range");
        mgl::Fix empty;
        auto r4 = mgl::applyFix(text, empty);
        EXPECT(!r4.ok() && r4.error().code == "fix.form", "a fix without edits refused with fix.form");
        mgl::Fix pointer;
        pointer.rationale = "planted";
        mgl::FixEdit pe;
        pe.pointer = "/tracks/0/engine";
        pe.value = "x";
        pointer.edits = {pe};
        auto r5 = mgl::applyFix(text, pointer);
        EXPECT(!r5.ok() && r5.error().code == "fix.form", "a pointer edit on text refused with fix.form");
        const Json doc = Json::parse(R"({"tracks": [{"engine": "a"}]})").value();
        const std::string docText = doc.dump();
        pointer.edits[0].pointer = "/tracks/3/engine";
        auto r6 = mgl::applyFixJson(doc, pointer);
        EXPECT(!r6.ok() && r6.error().code == "fix.range", "a pointer to a missing element refused with fix.range");
        auto r7 = mgl::applyFixJson(doc, outside);
        EXPECT(!r7.ok() && r7.error().code == "fix.form", "a text edit on JSON refused with fix.form");
        EXPECT(text == copy && doc.dump() == docText, "refused fixes leave the documents unchanged");
        // adjacent edits are fine
        mgl::Fix adjacent;
        adjacent.rationale = "planted";
        adjacent.edits = {textEdit(12, 14, "20"), textEdit(6, 11, "TEMPO")};
        auto r8 = mgl::applyFix(text, adjacent);
        EXPECT(r8.ok() && r8.value() == "MGL 1\nTEMPO 20\n", "non-overlapping edits apply in offset order");
    }

    if (failures) {
        std::printf("fixits_no_new_errors_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("fixits_no_new_errors_check: OK (%zu offered fixes applied alone, %zu clean, 0 new errors; planted fixes refused)\n",
                offered, clean);
    return 0;
}
