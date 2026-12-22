// MG-2441 backlog.r8_168.ac01: after a manual edit detaches the plan (MG-328) and the song's section lengths change,
// the plan screen lists each plan section whose song section has another length (plan and song bars) and offers the
// reference plan with the song's lengths, through the core plan view and `studio plan show`; nothing is written (no
// version, reference plan, state and reason unchanged). Attached, no-plan and all-equal views carry no new field. The
// planted fault is the plan view as the passed MG-328 built it (no section lengths): the scenario check must reject it.
// Qt-free, in-memory workspace, offline. Prints "studio_plan_section_lengths_mg2441_check: OK".
#include "mg_test_main.h"

#include <cstdio>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "studio_core.h"

using mg::Json;
using namespace mg::ws;
namespace st = mg::studio;

namespace {
int g_failures = 0;
#define EXPECT(cond, what)                                                                    \
    do {                                                                                      \
        if (!(cond)) {                                                                        \
            ++g_failures;                                                                     \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                     \
    } while (0)

const char* kPlan =
    "MGL 1\nCOMPOSITION \"Section lengths\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "SECTION C 2 BARS\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";

std::shared_ptr<MemoryWorkspaceStore> g_store;

st::Host testHost() {
    st::Host h;
    h.program = "studio_plan_section_lengths_mg2441_check";
    h.openProject = [](const std::string&, bool, bool) -> mg::Result<st::ProjectAccess> {
        st::ProjectAccess a;
        a.store = g_store;
        return a;
    };
    return h;
}

Json planShow() {
    std::ostringstream out, err;
    std::istringstream in;
    const int code = st::run({"studio", "plan", "show", "--project", "song", "--json"}, testHost(), out, err, in);
    EXPECT(code == 0, "studio plan show exits 0: " + out.str().substr(0, 400) + err.str().substr(0, 200));
    auto j = Json::parse(out.str());
    return j.ok() ? j.value()["result"] : Json::object();
}

std::size_t versions(WorkspaceService& svc) {
    auto h = svc.history("main", 1000);
    return h.ok() ? h->size() : 0;
}

// The AC-1 scenario on a view: A 4 -> 6 and B 4 -> 2 listed in plan order, C (unchanged) not listed, the updated plan
// differs from the reference only in those two SECTION lines. Returns the number of failed conditions.
int scenarioFailures(const PlanView& v) {
    int bad = 0;
    bad += v.state != PlanState::Detached;
    bad += v.sectionLengths.size() != 2;
    if (v.sectionLengths.size() == 2) {
        bad += !(v.sectionLengths[0].name == "A" && v.sectionLengths[0].planBars == 4 && v.sectionLengths[0].songBars == 6);
        bad += !(v.sectionLengths[1].name == "B" && v.sectionLengths[1].planBars == 4 && v.sectionLengths[1].songBars == 2);
    }
    std::string expected = v.planText;
    for (const auto& [from, to] : {std::pair<std::string, std::string>{"SECTION A 4 BARS", "SECTION A 6 BARS"},
                                   std::pair<std::string, std::string>{"SECTION B 4 BARS", "SECTION B 2 BARS"}}) {
        const auto at = expected.find(from);
        if (at == std::string::npos) { ++bad; continue; }
        expected.replace(at, from.size(), to);
    }
    bad += v.updatedPlanText.empty() || v.updatedPlanText != expected;
    return bad;
}
}  // namespace

MG_TEST_MAIN_ARGS(studio_plan_section_lengths_mg2441_check, int, char**) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    g_store = std::make_shared<MemoryWorkspaceStore>();
    auto svc = WorkspaceService::create(*g_store, "song");
    if (!svc.ok()) { std::printf("cannot create workspace\n"); return 1; }
    {
        auto none = planShow();  // no plan: no new field
        EXPECT(none["plan_state"].asString() == "none" && !none.contains("section_lengths") && !none.contains("updated_plan_text"),
               "no plan: no section lengths");
    }
    auto bridge = DocumentBridge::attach(svc.value(), "main");
    if (!bridge.ok()) { std::printf("cannot attach bridge\n"); return 1; }
    auto& b = bridge.value();
    auto compiled = compilePlan(b, CompileRequest{kPlan, 7, b.token(), "compile"});
    EXPECT(compiled.ok(), "the plan compiles");
    if (!compiled.ok()) { std::printf("compile refused: %s\n", compiled.error().message.c_str()); return 1; }
    {
        const auto v = planViewOf(b.head().envelope);
        EXPECT(v.state == PlanState::Attached && v.sectionLengths.empty() && v.updatedPlanText.empty(), "attached: no section lengths");
        auto j = planShow();
        EXPECT(j["plan_state"].asString() == "attached" && !j.contains("section_lengths"), "attached: plan show unchanged");
    }

    // A hand edit of one note detaches the plan; the lengths still match the plan.
    mg::Composition edited = b.score();
    for (auto& t : edited.tracks)
        if (!t.notes.empty()) { t.notes.front().pitch += 1; break; }
    EXPECT(b.edit(edited, "nudge").ok(), "manual edit committed");
    {
        const auto v = planViewOf(b.head().envelope);
        EXPECT(v.state == PlanState::Detached && v.sectionLengths.empty() && v.updatedPlanText.empty(), "detached, all equal: no section lengths");
        auto j = planShow();
        EXPECT(j["plan_state"].asString() == "detached" && !j.contains("section_lengths") && !j.contains("updated_plan_text"),
               "detached, all equal: plan show prints only the MG-328 fields");
    }

    // The song's sections change: A 4 -> 6 bars, B 4 -> 2 bars (C keeps 2), and a section D added by hand.
    mg::Composition resized = b.score();
    EXPECT(resized.sections.size() == 3, "three song sections");
    if (resized.sections.size() == 3) {
        resized.sections[0].bars = 6;
        resized.sections[1].startBar = 6;
        resized.sections[1].bars = 2;
        resized.sections[2].startBar = 8;
        mg::Section d = resized.sections[2];
        d.label = "D";
        d.startBar = 10;
        d.bars = 3;
        resized.sections.push_back(d);
    }
    EXPECT(b.edit(resized, "resize sections").ok(), "section lengths committed");
    const std::string reasonBefore = b.head().envelope.detachReason;
    const std::string planBefore = planViewOf(b.head().envelope).planText;
    const std::size_t versionsBefore = versions(svc.value());

    const auto v = planViewOf(b.head().envelope);
    EXPECT(scenarioFailures(v) == 0, "AC-1 scenario on the core plan view");
    for (const auto& s : v.sectionLengths) EXPECT(s.name != "C" && s.name != "D", "unchanged and added sections are not listed: " + s.name);
    EXPECT(v.planText.find("SECTION A 4 BARS") != std::string::npos, "the reference plan keeps its lengths");
    EXPECT(v.detachReason == "manual edit: nudge", "first detach reason kept: " + v.detachReason);

    auto j = planShow();
    EXPECT(j["plan_state"].asString() == "detached", "plan show: detached");
    const Json& rows = j["section_lengths"];
    EXPECT(rows.isArray() && rows.size() == 2, "plan show: two section lengths");
    if (rows.isArray() && rows.size() == 2) {
        EXPECT(rows.asArray()[0]["section"].asString() == "A" && rows.asArray()[0]["plan_bars"].asInt() == 4 && rows.asArray()[0]["song_bars"].asInt() == 6, "plan show: A 4 -> 6");
        EXPECT(rows.asArray()[1]["section"].asString() == "B" && rows.asArray()[1]["plan_bars"].asInt() == 4 && rows.asArray()[1]["song_bars"].asInt() == 2, "plan show: B 4 -> 2");
    }
    EXPECT(j["updated_plan_text"].asString() == v.updatedPlanText, "plan show: updated plan text equals the core view");
    EXPECT(j["plan_text"].asString() == planBefore, "plan show: the reference plan text");

    // Read only: nothing was written.
    EXPECT(versions(svc.value()) == versionsBefore, "no version added by reading the plan screen");
    EXPECT(planViewOf(b.head().envelope).planText == planBefore && b.head().envelope.detachReason == reasonBefore &&
               b.head().envelope.planState == PlanState::Detached,
           "reference plan, reason and state unchanged");

    // Planted fault: the MG-328 view (no section lengths, no updated text) fails the scenario check.
    PlanView reverted = v;
    reverted.sectionLengths.clear();
    reverted.updatedPlanText.clear();
    EXPECT(scenarioFailures(reverted) > 0, "planted MG-328 view is caught");
    std::printf("section lengths: A 4 -> 6, B 4 -> 2 listed; planted MG-328 view: caught\n");

    if (g_failures) { std::printf("studio_plan_section_lengths_mg2441_check: %d failure(s)\n", g_failures); return 1; }
    std::printf("studio_plan_section_lengths_mg2441_check: OK\n");
    return 0;
}
