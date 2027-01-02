// MG-4271: the report on brief and plan compares keys, not the words for them. ac01: the same key written another way is
// kept (E and E major, F#m and F# minor, B-flat and Bb major, A# and Bb major) and the changed text does not name the key;
// ac02: a different key is changed (E and E minor, D minor and its relative F major) and is named; a text that is no key
// is compared as words; ac03: a stored report is read as written and keeps its bytes, and a report of equal texts has the
// bytes it had before MG-3986. Synthetic inline plan, Qt-free, offline; no provider, no network.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/orchestration/plan_editing.h"
#include "midigenesis/orchestration/plan_report.h"

using namespace mg;

namespace {

int g_failures = 0;
void expect(bool ok, const std::string& what) {
    if (ok) return;
    ++g_failures;
    std::printf("mg4271_plan_report_keys_check: FAIL %s\n", what.c_str());
}

const char* const kPlan = R"MGL(MGL 1
COMPOSITION "Keys"
KEY C_MINOR
TEMPO 110
METER 4/4
SECTION Verse 8 BARS { TYPE VERSE; ENERGY 0.5; HARMONY low }
HARMONY low { Cm | Ab | Eb | Bb }
TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2 }
)MGL";

// The report's key row for a brief key against a plan whose KEY line is `planKey`.
struct Report {
    std::vector<orch::PlanPart> parts;
    const orch::PlanPart* key = nullptr;
};
Report reportFor(const std::string& briefKey, const std::string& planKey) {
    std::string plan = kPlan;
    plan.replace(plan.find("C_MINOR"), 7, planKey);
    Report r;
    const auto doc = mgl::loadPlanSource(plan).document;
    if (!doc) return r;
    orch::PlanDraft d = orch::defaultPlanDraft();
    d.name = "Keys";
    d.brief.key = briefKey;
    d.brief.tempoBpm = 110;
    d.sections = {orch::PlanSection{"Verse", 8}};
    r.parts = orch::planTranslation(d, *doc);
    for (const auto& p : r.parts)
        if (p.part == "key") r.key = &p;
    return r;
}

struct Pair { const char* brief; const char* plan; };

}  // namespace

MG_TEST_MAIN_ARGS(mg4271_plan_report_keys_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: mg4271_plan_report_keys_check ac01|ac02|ac03\n");
        return 2;
    }
    const std::string mode = argv[1];
    if (mode == "ac01") {  // FR-001, FR-003, SC-001
        for (const Pair& p : {Pair{"E", "E_MAJOR"}, Pair{"F#m", "F#_MINOR"}, Pair{"B-flat", "Bb_MAJOR"}, Pair{"A#", "Bb_MAJOR"}}) {
            const Report r = reportFor(p.brief, p.plan);
            expect(r.key && r.key->brief == p.brief && r.key->result == orch::kPartKept,
                   std::string("\"") + p.brief + "\" and " + p.plan + ": kept, got " + (r.key ? r.key->result : "no key row"));
            expect(orch::planTranslationText(r.parts).find("key") == std::string::npos,
                   std::string("the changed text names no key for \"") + p.brief + "\": " + orch::planTranslationText(r.parts));
        }
    } else if (mode == "ac02") {  // FR-002, FR-003, FR-004
        for (const Pair& p : {Pair{"E", "E_MINOR"}, Pair{"D minor", "F_MAJOR"}, Pair{"E and dark", "E_MAJOR"}}) {
            const Report r = reportFor(p.brief, p.plan);
            expect(r.key && r.key->result == orch::kPartChanged,
                   std::string("\"") + p.brief + "\" and " + p.plan + ": changed, got " + (r.key ? r.key->result : "no key row"));
            expect(orch::planTranslationText(r.parts).find(std::string("key changed (") + p.brief + " to ") != std::string::npos,
                   std::string("the changed text names the key for \"") + p.brief + "\": " + orch::planTranslationText(r.parts));
        }
    } else if (mode == "ac03") {  // FR-005, FR-006, SC-003
        // A report stored before the key rule: "E" against E major was "changed". Read as written, never computed again.
        const std::string stored =
            R"([{"brief":"E","part":"key","plan":"E major","result":"changed"},{"brief":"110","part":"tempo","plan":"110","result":"kept"}])";
        const auto parsed = Json::parse(stored);
        expect(parsed.ok(), "the stored report parses");
        if (parsed.ok()) {
            const auto rows = orch::planTranslationFromJson(parsed.value());
            expect(rows.size() == 2 && rows[0].part == "key" && rows[0].result == orch::kPartChanged,
                   "the stored key row is read as \"changed\", as written");
            const std::string again = orch::planTranslationJson(rows).dump();
            expect(again == stored, "the stored report written again keeps its bytes: " + again);
        }
        // Equal texts: the report made today has the bytes the words comparison gave before MG-3986.
        const Report r = reportFor("E major", "E_MAJOR");
        expect(r.key != nullptr, "a key row for \"E major\"");
        if (r.key) {
            const std::string before = R"([{"brief":"E major","part":"key","plan":"E major","result":"kept"}])";
            const std::string today = orch::planTranslationJson({*r.key}).dump();
            expect(today == before, "the report of equal texts keeps its bytes: " + today);
        }
    } else {
        std::printf("unknown mode %s\n", mode.c_str());
        return 2;
    }
    if (g_failures == 0) std::printf("mg4271_plan_report_keys_check %s: OK\n", mode.c_str());
    return g_failures == 0 ? 0 : 1;
}
