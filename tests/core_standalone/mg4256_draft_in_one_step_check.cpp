// MG-4256: a new draft and everything it holds are stored in one step, or nothing is. Made-up plans and a memory store whose
// n-th write can be made to fail; no provider, no network.
//   register fix  a failed write, a refused plan name and a song that moved on leave drafts and events as they were (SC-001);
//                 a plan that declares locks stores the draft with both versions, or nothing.
//   import        a failed write leaves no recovered draft without its version (SC-002).
//   paid run      its draft and the record of the send are stored when the (stand-in) transport is called (SC-003).
// Contract: specs/4256-mg-4256-every-new-draft-is-written-in-one-step/spec.md.
#include "mg_test_main.h"

#include <cstdio>
#include <optional>
#include <string>
#include <utility>

#include "midigenesis/ai/brief.h"
#include "midigenesis/orchestration/chart_patch.h"
#include "midigenesis/orchestration/register_fix.h"
#include "midigenesis/orchestration/sentence_song.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/legacy_import.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;

std::string plan(const std::string& title, const std::string& harmonyEnd = {}) {
    return "MGL 1\nCOMPOSITION \"" + title + "\"\nKEY D_MINOR\nTEMPO 96\nMETER 4/4\n"
           "SECTION A 8 BARS { TYPE VERSE; HARMONY loop }\nSECTION B 8 BARS { TYPE CHORUS; HARMONY loop }\n"
           "HARMONY loop { Dm | Bb | F | C" + harmonyEnd + " }\n"
           "TRACK LOW { ENGINE bass_octave; ROLE BASS; REGISTER D1..A2; PROGRAM 33 }\n"
           "TRACK WASH { ENGINE pad_voice_led; ROLE PAD; REGISTER D3..A4; PROGRAM 89 }\n"
           "TRACK COMP { ENGINE comp_comping; ROLE PIANO; REGISTER D3..A4; PROGRAM 0 }\n";
}

struct Song {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    bool ready = false;
    explicit Song(bool planned = true) {
        auto made = ws::WorkspaceService::create(store, "Made up");
        if (!made.ok()) return;
        svc.emplace(std::move(made).take());
        ready = !planned || compile();
    }
    bool compile() {
        auto bridge = ws::DocumentBridge::attach(*svc);
        if (!bridge.ok()) return false;
        ws::CompileRequest req;
        req.source = plan("Made up");
        req.baseToken = bridge.value().token();
        return ws::compilePlan(bridge.value(), req).ok();
    }
    std::pair<std::size_t, std::size_t> counts() {  // branches, events
        auto branches = svc->branches();
        auto events = store.read().value()->events(100000);
        return {branches.ok() ? branches->size() : 0, events.ok() ? events->size() : 0};
    }
    bool has(const std::string& name) {
        auto branches = svc->branches();
        if (branches.ok())
            for (const auto& b : branches.value())
                if (b.name == name) return true;
        return false;
    }
};

Result<ws::CommitResult> stagePlan(Song& s, const std::string& text, const std::string& token = {}) {
    auto bridge = ws::DocumentBridge::attach(*s.svc);
    if (!bridge.ok()) return bridge.error();
    ws::CompileRequest req;
    req.source = text;
    req.baseToken = token.empty() ? bridge.value().token() : token;
    req.newDraft = ws::CompileRequest::NewDraft{"staged", ws::Actor::user()};
    return ws::compilePlan(bridge.value(), req);
}

int checkRegisterFix() {
    // The write fails at each place where the two old steps wrote: nothing may be left.
    for (const int letThrough : {0, 1}) {
        Song s;
        CHECK(s.ready);
        const auto before = s.counts();
        s.store.failCommitAfterForTest(letThrough);
        auto fix = orch::stageRegisterFix(*s.svc, "main", ws::Actor::user());
        CHECK(letThrough > 0 || !fix.ok());
        if (!fix.ok()) CHECK(s.counts() == before);
    }
    Song s;
    CHECK(s.ready);
    const auto head = s.svc->snapshot("main").take();
    const std::size_t writes = s.store.publishedCommitsForTest();
    auto fix = orch::stageRegisterFix(*s.svc, "main", ws::Actor::user());
    CHECK(fix.ok());
    CHECK(s.store.publishedCommitsForTest() == writes + 1);  // one write
    const auto draft = s.svc->snapshot(fix.value().branch).take();
    CHECK(draft.revision.id == fix.value().revision && draft.revision.author == head.revision.author);
    CHECK(draft.revision.parents.size() == 1 && draft.revision.parents[0] == head.revision.id);
    CHECK(s.svc->snapshot("main")->token.str() == head.token.str());
    return 0;
}

int checkPlanOnNewDraft() {
    Song s;
    CHECK(s.ready);
    const auto before = s.counts();
    const std::string old = s.svc->snapshot("main")->token.str();
    // Refused by the name check: an invisible code point in the title.
    auto name = stagePlan(s, plan("Made\xE2\x80\x8Bup"));
    CHECK(!name.ok() && name.error().code == "ws.plan.name");
    CHECK(s.counts() == before);
    // The plan the song already has: nothing changes, so it is refused and leaves no draft.
    auto same = stagePlan(s, plan("Made up"));
    CHECK(!same.ok() && same.error().code == "ws.bridge.noop");
    CHECK(s.counts() == before && !s.has("staged"));
    // A plan that declares a lock: two versions, music first.
    const std::string locking = plan("Made up", "; LOCK BAR 2");
    for (const int letThrough : {0, 1, 2}) {
        Song f;
        CHECK(f.ready);
        const auto clean = f.counts();
        f.store.failCommitAfterForTest(letThrough);
        auto r = stagePlan(f, locking);
        CHECK(letThrough > 0 || !r.ok());
        if (!r.ok()) CHECK(f.counts() == clean);
    }
    const std::size_t writes = s.store.publishedCommitsForTest();
    auto locked = stagePlan(s, locking);
    if (!locked.ok()) std::fprintf(stderr, "%s: %s\n", locked.error().code.c_str(), locked.error().message.c_str());
    CHECK(locked.ok());
    CHECK(s.store.publishedCommitsForTest() == writes + 1);
    auto history = s.svc->history("staged", 10);
    auto main = s.svc->history("main", 10);
    CHECK(history.ok() && main.ok() && history->size() == main->size() + 2);
    CHECK(s.svc->snapshot("staged")->revision.id == locked.value().revision);
    CHECK(s.svc->snapshot("main")->token.str() == old);  // the song itself is as it was
    // The song moved on since the plan was made: refused, and no draft.
    Song m;
    CHECK(m.ready);
    const std::string stale = m.svc->history("main", 10)->back().token.str();
    const auto still = m.counts();
    auto late = stagePlan(m, plan("Another title"), stale);
    CHECK(!late.ok() && late.error().code == "ws.service.stale");
    CHECK(m.counts() == still);
    return 0;
}

ws::LegacyRead source(ws::LegacyFormat format, const std::string& name, int pitch) {
    Composition c;
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    Note n;
    n.id = c.allocateId();
    n.duration = 480;
    n.pitch = pitch;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    ws::LegacyRead r;
    r.format = format;
    r.fileName = name;
    r.sourceSha256 = std::string(64, 'a');
    r.title = "Made up";
    r.envelope = ws::envelopeFromScore(c).value();
    return r;
}

int checkImport() {
    const auto song = source(ws::LegacyFormat::Project, "made-up.mgproj", 60);
    const auto journal = source(ws::LegacyFormat::Journal, "made-up.mgj", 62);
    for (const int letThrough : {0, 1, 2}) {  // the song; the recovered draft; where its version was written before
        Song s(false);
        CHECK(s.ready);
        s.store.failCommitAfterForTest(letThrough);
        auto out = ws::importLegacy(*s.svc, song, journal, ws::Actor::user());
        CHECK(letThrough > 1 || !out.ok());
        if (!out.ok()) CHECK(!s.has(ws::kRecoveredBranchName));
    }
    Song s(false);
    CHECK(s.ready);
    const auto start = s.svc->snapshot("main").take();
    const std::size_t writes = s.store.publishedCommitsForTest();
    auto out = ws::importLegacy(*s.svc, song, journal, ws::Actor::user());
    CHECK(out.ok() && out->recovered);
    CHECK(s.store.publishedCommitsForTest() == writes + 2);  // the song, then the recovered draft with its version
    auto draft = s.svc->snapshot(ws::kRecoveredBranchName);
    CHECK(draft.ok() && draft->envelope.score.tracks.at(0).notes.at(0).pitch == 62);
    CHECK(draft->branch.forkedFrom && *draft->branch.forkedFrom == start.revision.id);
    CHECK(s.svc->snapshot("main")->envelope.score.tracks.at(0).notes.at(0).pitch == 60);
    return 0;
}

int checkPaidRunHasItsPlace() {
    namespace se = orch::sentence;
    const std::string backend = "stand-in";
    Song s(false);
    CHECK(s.ready);
    auto run = se::startRun(*s.svc, backend, true, ws::Actor::user());
    CHECK(run.ok());
    auto send = se::prepareBrief(*s.svc, run.value(), "funk at 104 bpm in E minor");
    CHECK(send.ok());
    int calls = 0;
    bool placed = false, recorded = false;
    const se::Transport transport = [&](const std::string&) {
        ++calls;
        placed = s.has(run.value().branch);
        const auto events = s.store.read().value()->events(100000);
        for (const auto& e : events.value()) recorded = recorded || e.kind == orch::chartpatch::kRepairSentEvent;
        return orch::chartpatch::Dispatch{orch::chartpatch::DispatchStatus::Failed, {}};
    };
    (void)se::sendBrief(*s.svc, run.value(), send.value(), backend, transport);
    CHECK(calls == 1 && placed && recorded);
    // No place, no run: nothing can be sent.
    Song full(false);
    CHECK(full.ready);
    const auto before = full.counts();
    full.store.failNextCommitForTest();
    CHECK(!se::startRun(*full.svc, backend, true, ws::Actor::user()).ok());
    CHECK(full.counts() == before);
    return 0;
}

}  // namespace

MG_TEST_MAIN(mg4256_draft_in_one_step_check) {
    if (int rc = checkRegisterFix()) return rc;
    if (int rc = checkPlanOnNewDraft()) return rc;
    if (int rc = checkImport()) return rc;
    if (int rc = checkPaidRunHasItsPlace()) return rc;
    std::printf("mg4256_draft_in_one_step_check: OK\n");
    return 0;
}
