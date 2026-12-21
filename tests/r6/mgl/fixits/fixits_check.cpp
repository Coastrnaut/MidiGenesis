// MG-750 (R6-170) core.r6_mgl_fixits: machine-applicable fixes offered with the most frequent MGL diagnostics.
//   US1-1 `ENGINE bass_octav`: one fix replacing exactly the misspelt word with bass_octave, rationale naming both;
//   US1-2 unclosed block: the fix inserts the closing brace; US1-3 duplicate section: the later name is renamed;
//   US1-4 no fixer or no near candidate: no fix (empty list, never a guess);
//   US1-5 / SC-005 validation never changes the text; JSON input gets a pointer fix; fixes are deterministic;
//   FR-003 at least 12 covered codes; SC-001 >= 95% of each code's seeded instances get a fix;
//   results.json equals tests/r6/mgl/fixits/results.json (rerun with --write and review the diff).
// Usage: fixits_check <fixits dir> [--write | --probe]
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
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

const mgl::Diagnostic* first(const mgl::PlanCheck& c, const std::string& code) {
    for (const auto& d : c.diagnostics)
        if (d.code == code) return &d;
    return nullptr;
}

std::string readText(const std::filesystem::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    std::string s = ss.str();
    std::erase(s, '\r');
    return s;
}

}  // namespace

MG_TEST_MAIN_ARGS(fixits_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: fixits_check <fixits dir> [--write | --probe]\n");
        return 2;
    }
    const std::filesystem::path dir(argv[1]);
    const std::string mode = argc > 2 ? argv[2] : "";

    // US1-1
    {
        const std::string text = "MGL 1\nTRACK T { ENGINE bass_octav }\n";
        const auto c = mgl::checkPlan(text);
        const auto* d = first(c, "mgl.sem.unknown_engine");
        EXPECT(d && d->fixes.size() == 1, "US1-1: one fix for bass_octav");
        if (d && d->fixes.size() == 1) {
            const auto& f = d->fixes.front();
            const auto at = text.find("bass_octav");
            EXPECT(f.edits.size() == 1 && f.edits[0].start == at && f.edits[0].end == at + 10 && f.edits[0].replacement == "bass_octave",
                   "US1-1: the edit replaces exactly the misspelt word");
            EXPECT(f.rationale.find("bass_octav") != std::string::npos && f.rationale.find("bass_octave") != std::string::npos &&
                       f.rationale.find('\n') == std::string::npos,
                   "US1-1: one-line rationale naming both");
        }
    }
    // US1-2
    {
        const std::string text = "MGL 1\nTRACK T { ROLE bass\n";
        const auto c = mgl::checkPlan(text);
        const auto* d = first(c, "mgl.parse.unclosed_block");
        EXPECT(d && d->fixes.size() == 1, "US1-2: unclosed block has a fix");
        if (d && !d->fixes.empty()) {
            auto r = mgl::applyFix(text, d->fixes.front());
            EXPECT(r.ok() && r->find('}') != std::string::npos, "US1-2: the fix inserts '}'");
            if (r.ok()) EXPECT(mgl::countCode(mgl::checkPlan(r.value()).diagnostics, "mgl.parse.unclosed_block") == 0, "US1-2: block closed");
        }
    }
    // US1-3
    {
        const std::string text = "MGL 1\nSECTION VERSE 4 BARS\nSECTION VERSE 8 BARS\n";
        const auto c = mgl::checkPlan(text);
        const auto* d = first(c, "mgl.sem.duplicate_name");
        EXPECT(d && d->fixes.size() == 1, "US1-3: duplicate name has a fix");
        if (d && !d->fixes.empty()) {
            const auto& e = d->fixes.front().edits.front();
            EXPECT(e.start == text.rfind("VERSE") && e.replacement == "VERSE_2", "US1-3: the later declaration becomes VERSE_2");
        }
    }
    // MG-2243 AC-3: channel overflow has a repair path: CHANNELS REPEAT on its own line before the first TRACK, nothing else
    // changed; no fix when the plan already says CHANNELS, or for MGL JSON.
    {
        std::string tracks;
        for (int i = 0; i < 17; ++i) tracks += "TRACK M" + std::to_string(i) + " { ROLE lead }\n";
        const std::string text = "MGL 1\nSECTION A 4 BARS\n" + tracks;
        const auto c = mgl::checkPlan(text);
        const auto* d = first(c, "mgl.arr.too_many_tracks");
        EXPECT(d && d->fixes.size() == 1, "MG-2243: channel overflow has a fix");
        if (d && d->fixes.size() == 1) {
            const auto& e = d->fixes.front().edits.front();
            EXPECT(d->fixes.front().edits.size() == 1 && e.start == text.find("TRACK M0") && e.end == e.start && e.replacement == "CHANNELS REPEAT\n",
                   "MG-2243: one insertion right before the first TRACK line");
            auto fixed = mgl::applyFix(text, d->fixes.front());
            EXPECT(fixed.ok() && fixed.value() == "MGL 1\nSECTION A 4 BARS\nCHANNELS REPEAT\n" + tracks, "MG-2243: only the one line is added");
            if (fixed.ok()) {
                const auto after = mgl::checkPlan(fixed.value());
                EXPECT(mgl::countCode(after.diagnostics, "mgl.arr.too_many_tracks") == 0, "MG-2243: the overflow is gone after the fix");
                for (const auto& x : after.diagnostics) EXPECT(x.severity != mgl::Severity::Error, "MG-2243: no error after the fix: " + x.code);
            }
        }
        // planted: a plan that already says CHANNELS gets no second statement
        const auto again = mgl::checkPlan("MGL 1\nCHANNELS REPEAT\nSECTION A 4 BARS\n" + tracks);
        const auto* d2 = first(again, "mgl.arr.too_many_tracks");
        EXPECT(!d2 || d2->fixes.empty(), "MG-2243: no fix when CHANNELS is already written");
        mgl::Diagnostic probe;
        probe.code = "mgl.arr.too_many_tracks";
        EXPECT(!mgl::computeFix(probe, R"({"mgl_version": 1, "tracks": []})"), "MG-2243: no fix for MGL JSON");
        EXPECT(!mgl::computeFix(probe, "MGL 1\nSECTION A 4 BARS\n"), "MG-2243: no fix without a TRACK line");
    }
    // US1-4
    {
        const auto c = mgl::checkPlan("MGL 1\nTRACK T { ENGINE no_such_engine_at_all }\n");
        const auto* d = first(c, "mgl.sem.unknown_engine");
        EXPECT(d && d->fixes.empty(), "US1-4: no near engine, no fix");
        const auto c2 = mgl::checkPlan("MGL 1\nPROGRESSION C Xq7\n");
        for (const auto& x : c2.diagnostics)
            if (std::find(mgl::fixedCodes().begin(), mgl::fixedCodes().end(), x.code) == mgl::fixedCodes().end())
                EXPECT(x.fixes.empty(), "US1-4: no fixer for " + x.code);
    }
    // US1-5 / SC-005 and determinism
    {
        const std::string text = "MGL 1\nTRACK T { ENGINE bass_octav }\n";
        const std::string copy = text;
        const auto a = mgl::checkPlan(text);
        const auto b = mgl::checkPlan(text);
        EXPECT(text == copy, "US1-5: validation leaves the text unchanged");
        EXPECT(a.diagnostics.size() == b.diagnostics.size(), "determinism: same diagnostics");
        for (std::size_t i = 0; i < a.diagnostics.size() && i < b.diagnostics.size(); ++i)
            EXPECT(a.diagnostics[i].fixes == b.diagnostics[i].fixes &&
                       mgl::fixesToJson(a.diagnostics[i]).dump() == mgl::fixesToJson(b.diagnostics[i]).dump(),
                   "determinism: same fixes byte for byte");
    }
    // JSON input: pointer fix
    {
        const std::string text = R"({"mgl_version": 1, "tracks": [{"name": "T", "engine": "bass_octav"}]})";
        const auto c = mgl::checkPlan(text);
        const auto* d = first(c, "mgl.sem.unknown_engine");
        if (d) {
            EXPECT(d->fixes.size() == 1 && !d->fixes[0].edits.empty() && !d->fixes[0].edits[0].pointer.empty() &&
                       d->fixes[0].edits[0].value == "bass_octave",
                   "JSON input: one pointer fix (path " + d->path + ")");
            if (!d->fixes.empty()) {
                auto r = mgl::applyFixJson(Json::parse(text).value(), d->fixes.front());
                EXPECT(r.ok() && mgl::countCode(mgl::checkPlan(r->dump()).diagnostics, "mgl.sem.unknown_engine") == 0, "JSON input: fix applies");
            }
        } else {
            std::printf("note: the JSON probe plan did not reach mgl.sem.unknown_engine; codes:");
            for (const auto& x : c.diagnostics) std::printf(" %s", x.code.c_str());
            std::printf("\n");
            fail("JSON input: unknown engine reached");
        }
    }
    // FR-003, SC-001, results.json
    {
        EXPECT(mgl::fixedCodes().size() >= 12, "FR-003: at least 12 covered codes");
        const auto plans = fixtest::seededPlans();
        const auto tally = fixtest::evaluate(plans);
        for (const auto& [code, r] : tally) {
            if (mode == "--probe" || r.planned < 20 || r.seeded < r.planned || r.offered * 100 < r.seeded * 95) {
                std::printf("%s planned %zu seeded %zu offered %zu clean %zu new %zu\n", code.c_str(), r.planned, r.seeded, r.offered,
                            r.appliedClean, r.newErrors);
                for (const auto& p : r.problems) std::printf("    %s\n", p.c_str());
            }
            EXPECT(r.planned >= 20, code + ": at least 20 seeded plans");
            EXPECT(r.seeded == r.planned, code + ": every seeded plan reaches its code");
            EXPECT(r.offered * 100 >= r.seeded * 95, code + ": >= 95% offered");
        }
        const std::string j = fixtest::tallyJson(tally).dump(2) + "\n";
        const auto path = dir / "results.json";
        if (mode == "--write") {
            std::ofstream(path, std::ios::binary) << j;
            std::printf("wrote %s\n", path.string().c_str());
        } else if (mode != "--probe") {
            EXPECT(readText(path) == j, "results.json equals the run (rerun with --write and review)");
        }
    }

    if (failures) {
        std::printf("fixits_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("fixits_check: OK (%zu codes, seeded set >= 95%% offered, results.json)\n", mgl::fixedCodes().size());
    return 0;
}
