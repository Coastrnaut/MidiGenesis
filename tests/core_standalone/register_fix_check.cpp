// MG-1456 (CAP-0135) core.findings.stage_register_fix: for a planted plan whose two sustained harmony parts share one
// band, staging the fix stores the plan with one part's REGISTER moved as an mgl_compile version on a new draft branch;
// that plan lints without the pair's band finding; the head of main stays byte-identical. Refusals (no plan, no
// finding, not the person) store nothing. Planted plan only.
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/register_fix.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { if (res_.ok()) std::fprintf(stderr, "expected %s, got ok\n", c); else if (res_.error().code != (c)) std::fprintf(stderr, "expected %s, got %s: %s\n", c, res_.error().code.c_str(), res_.error().message.c_str()); return !res_.ok() && res_.error().code == (c); }(r))

using namespace mg;

namespace {

const char* kPlan = R"(MGL 1
COMPOSITION "Planted band check"
KEY D_MINOR
TEMPO 96
METER 4/4
SECTION A 8 BARS { TYPE VERSE; HARMONY loop }
SECTION B 8 BARS { TYPE CHORUS; HARMONY loop }
HARMONY loop { Dm | Bb | F | C }
TRACK LOW { ENGINE bass_octave; ROLE BASS; REGISTER D1..A2; PROGRAM 33 }
TRACK WASH { ENGINE pad_voice_led; ROLE PAD; REGISTER D3..A4; PROGRAM 89 }
TRACK COMP { ENGINE comp_comping; ROLE PIANO; REGISTER D3..A4; PROGRAM 0 }
)";

const char* kClean = R"(MGL 1
COMPOSITION "Planted clean check"
KEY D_MINOR
TEMPO 96
METER 4/4
SECTION A 8 BARS { TYPE VERSE; HARMONY loop }
HARMONY loop { Dm | Bb | F | C }
TRACK LOW { ENGINE bass_octave; ROLE BASS; REGISTER D1..A2; PROGRAM 33 }
TRACK WASH { ENGINE pad_voice_led; ROLE PAD; REGISTER D3..A4; PROGRAM 89 }
)";

bool hasBand(const std::string& text) {
    auto p = mgl::parseAny(text);
    if (!p.ok()) return true;
    for (const auto& f : mgl::lintPlan(*p.document).findings)
        if (f.rule == "lint.band.sustained_overlap") return true;
    return false;
}

std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }

}  // namespace

MG_TEST_MAIN(register_fix_check) {
    CHECK(hasBand(kPlan));
    CHECK(!hasBand(kClean));
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "fix", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();

    // No plan attached yet: refused, nothing stored.
    {
        const std::size_t before = events(store);
        CHECK(CODE(orch::stageRegisterFix(song, "main", ws::Actor::user()), "orch.fix.no_plan"));
        CHECK(events(store) == before);
    }
    CHECK(ws::compilePlan(person, {kPlan, 1, person.token(), "compile planted plan"}).ok());
    const auto head = song.snapshot("main").take();
    const std::size_t before = events(store);

    // Not the person: refused.
    CHECK(CODE(orch::stageRegisterFix(song, "main", ws::Actor::agent("arranger")), "orch.fix.not_permitted"));
    CHECK(events(store) == before);

    auto fix = orch::stageRegisterFix(song, "main", ws::Actor::user());
    if (!fix.ok()) std::fprintf(stderr, "%s: %s\n", fix.error().code.c_str(), fix.error().message.c_str());
    CHECK(fix.ok());
    std::printf("%s\n", fix.value().text().c_str());
    CHECK(fix.value().track == "WASH" || fix.value().track == "COMP");
    CHECK(fix.value().branch == "fix/register-" + fix.value().track);
    CHECK(fix.value().baseRevision == head.revision.id);
    CHECK(fix.value().oldBand && !(fix.value().newBand == *fix.value().oldBand));

    // The head of main is unchanged.
    const auto after = song.snapshot("main").take();
    CHECK(after.revision.id == head.revision.id);
    CHECK(after.token.str() == head.token.str());

    // The proposal: a draft branch whose head is a compiled plan without the band finding, parent = main's head.
    auto branches = song.branches().take();
    bool draft = false;
    for (const auto& b : branches)
        if (b.name == fix.value().branch) draft = b.kind == ws::BranchKind::Draft;
    CHECK(draft);
    const auto prop = song.snapshot(fix.value().branch).take();
    CHECK(prop.revision.id == fix.value().revision);
    CHECK(prop.revision.parents.size() == 1 && prop.revision.parents[0] == head.revision.id);
    CHECK(prop.revision.author == head.revision.author);  // the person, as for the first compile
    const auto view = ws::planViewOf(prop.envelope);
    CHECK(view.state == ws::PlanState::Attached);
    CHECK(!hasBand(view.planText));

    // Staging again names the next free branch.
    auto again = orch::stageRegisterFix(song, "main", ws::Actor::user());
    CHECK(again.ok());
    CHECK(again.value().branch == fix.value().branch + "-2");

    // A plan without the finding: refused, nothing stored.
    ws::MemoryWorkspaceStore cleanStore;
    auto other = ws::WorkspaceService::create(cleanStore, "clean", ids).take();
    auto otherPerson = ws::DocumentBridge::attach(other).take();
    CHECK(ws::compilePlan(otherPerson, {kClean, 1, otherPerson.token(), "compile clean plan"}).ok());
    const std::size_t cleanBefore = events(cleanStore);
    CHECK(CODE(orch::stageRegisterFix(other, "main", ws::Actor::user()), "orch.fix.no_finding"));
    CHECK(events(cleanStore) == cleanBefore);

    std::printf("register_fix_check: OK\n");
    return 0;
}
