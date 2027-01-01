// Qt-free composer session record check (MG-330): links only mg_core and runs in every preset including core-only.
// Round trip of mg.composer.session/1, bounds and refusals (schema, field types, limits), markInterrupted, and
// CompositionState::pendingResult returning exactly the snapshot an approval installs (read only, gone after approval).
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/session_record.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;

SessionRecord sample() {
    SessionRecord r;
    r.origin = "plan";
    r.genre = "ambient";
    r.durationSeconds = 60;
    r.seed = 7;
    r.maxSteps = 16;
    r.providerCalls = 4;
    r.providerMode = "offline";
    r.status = "completed";
    r.baseToken = "w1-3-" + std::string(64, 'a');
    r.note = "approved s1";
    r.tasks = {{"lead_composer", "done"}, {"harmony_specialist", "running"}, {"bass_specialist", "queued"}};
    SessionProposalRecord p;
    p.id = "s2";
    p.role = "harmony_specialist";
    p.summary = "reharmonize bar 3";
    p.status = "staged";
    p.baseToken = r.baseToken;
    p.candidateRevision = processIdGenerator().next<IdKind::Revision>().value();
    p.candidateHash = std::string(64, 'b');
    p.candidateBranch = "session/s2-3";
    r.proposals.push_back(p);
    SessionProposalRecord q;
    q.id = "s3";
    q.role = "rhythm_specialist";
    q.status = "rejected";
    r.proposals.push_back(q);
    return r;
}

int checkRoundTripAndRefusals() {
    const SessionRecord r = sample();
    const std::string text = sessionRecordToJson(r).dump();
    auto back = parseSessionRecord(text);
    CHECK(back.ok());
    CHECK(sessionRecordToJson(back.value()).dump() == text);
    CHECK(back->proposals.size() == 2 && back->proposals[0].candidateRevision == r.proposals[0].candidateRevision);
    CHECK(!back->proposals[1].candidateRevision);
    // No credentials or paths can be represented: the schema has no such field, and unknown fields are ignored.
    CHECK(text.find("path") == std::string::npos);
    CHECK(CODE(parseSessionRecord("not json"), "ws.session.schema"));
    CHECK(CODE(parseSessionRecord(R"({"schema":"mg.composer.session/2"})"), "ws.session.schema"));
    CHECK(CODE(parseSessionRecord(R"({"schema":"mg.composer.session/1","origin":"elsewhere"})"), "ws.session.field"));
    CHECK(CODE(parseSessionRecord(R"({"schema":"mg.composer.session/1","origin":"plan","seed":"x"})"), "ws.session.field"));
    CHECK(CODE(parseSessionRecord(R"({"schema":"mg.composer.session/1","origin":"plan","proposals":[{"candidate_revision":"nope"}]})"),
               "ws.session.field"));
    mg::Json many = sessionRecordToJson(r);
    mg::JsonArray tasks;
    for (std::size_t i = 0; i <= kMaxSessionTasks; ++i) {
        mg::Json t = mg::Json::object();
        t["role"] = mg::Json(std::string("r"));
        t["status"] = mg::Json(std::string("done"));
        tasks.push_back(std::move(t));
    }
    many["tasks"] = mg::Json(std::move(tasks));
    CHECK(CODE(sessionRecordFromJson(many), "ws.session.limit"));
    mg::Json longNote = sessionRecordToJson(r);
    longNote["note"] = mg::Json(std::string(kMaxSessionText + 1, 'n'));
    CHECK(CODE(sessionRecordFromJson(longNote), "ws.session.field"));
    return 0;
}

// A record holds every change of a long session. The first 64, waiting ones first, are where older programs read them; the rest is under a
// name that they skip.
int checkManyProposals() {
    SessionRecord r = sample();
    const SessionProposalRecord waiting = r.proposals[0], decided = r.proposals[1];
    r.proposals.clear();
    for (int i = 0; i < 105; ++i) {
        r.proposals.push_back(i < 5 ? decided : waiting);
        r.proposals.back().id = "s" + std::to_string(i);
    }
    const mg::Json j = sessionRecordToJson(r);
    CHECK(j["proposals"].asArray().size() == kMaxSessionProposals);
    for (const auto& p : j["proposals"].asArray()) CHECK(p["status"].asString() == "staged");
    const std::string text = j.dump();
    auto back = parseSessionRecord(text);
    CHECK(back.ok());
    CHECK(back->proposals.size() == 105);
    CHECK(back->proposals[0].id == "s5" && back->proposals[99].id == "s104" && back->proposals[100].id == "s0");
    CHECK(back->proposals[99].candidateRevision == waiting.candidateRevision && back->proposals[104].status == "rejected");
    CHECK(sessionRecordToJson(back.value()).dump() == text);

    mg::Json tooLong = j;  // the first list keeps its limit
    mg::JsonArray all = j["proposals"].asArray();
    all.push_back(all.front());
    tooLong["proposals"] = mg::Json(std::move(all));
    CHECK(CODE(sessionRecordFromJson(tooLong), "ws.session.limit"));
    mg::Json noList = j;
    noList["more_proposals"] = mg::Json(std::string("x"));
    CHECK(CODE(sessionRecordFromJson(noList), "ws.session.field"));
    CHECK(!sessionRecordToJson(sample()).contains("more_proposals"));
    return 0;
}

// MG-3013 FR-005/FR-006: an unfinished role's reason round-trips; a task without one loads with no reason; a record of
// a fully finished session keeps its bytes (PF-5). No program of the base build (fb5dd0b012) writes an
// mg.composer.session/1 record (only the studio's composer session does, through a person's run), so no base literal can
// be taken from it, and none is taken from this build's own output. The bytes are held instead by what the base
// serializer wrote for a task: exactly "role" and "status", in that order, so a finished task here must serialize to
// the same two keys and nothing else.

int checkTaskReasons() {
    SessionRecord fin;
    fin.origin = "plan";
    fin.genre = "pop";
    fin.status = "completed";
    fin.providerMode = "offline";
    fin.tasks = {{"form_architect", "done"}, {"bass_specialist", "done"}};
    const std::string finished = sessionRecordToJson(fin).dump();
    CHECK(finished.find("reason") == std::string::npos);
    CHECK(finished.find(R"("tasks":[{"role":"form_architect","status":"done"},{"role":"bass_specialist","status":"done"}])") !=
          std::string::npos);
    SessionRecord r = fin;
    r.tasks.push_back({"drum_specialist", "skipped", "step_budget"});
    auto back = sessionRecordFromJson(sessionRecordToJson(r));
    CHECK(back.ok());
    CHECK(back->tasks.size() == 3 && back->tasks[2].status == "skipped" && back->tasks[2].reason == "step_budget");
    CHECK(back->tasks[0].reason.empty());
    auto old = parseSessionRecord(R"({"schema":"mg.composer.session/1","origin":"plan","tasks":[{"role":"bass_specialist","status":"done"}]})");
    CHECK(old.ok() && old->tasks.size() == 1 && old->tasks[0].reason.empty());
    mg::Json longReason = sessionRecordToJson(r);
    mg::JsonArray t = longReason["tasks"].asArray();
    t[2]["reason"] = mg::Json(std::string(33, 'x'));
    longReason["tasks"] = mg::Json(std::move(t));
    CHECK(CODE(sessionRecordFromJson(longReason), "ws.session.field"));
    return 0;
}

int checkInterrupted() {
    SessionRecord r = sample();
    r.status = "running";
    const SessionRecord m = markInterrupted(r);
    CHECK(m.status == "interrupted");
    CHECK(m.tasks[0].status == "done" && m.tasks[1].status == "interrupted" && m.tasks[2].status == "interrupted");
    CHECK(m.proposals[0].status == "staged");  // staged proposals stay approvable through their candidates
    return 0;
}

int checkPendingResult() {
    const char* plan =
        "MGL 1\nCOMPOSITION \"Record\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\n"
        "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n";
    auto parsed = mg::mgl::parseText(plan);
    CHECK(parsed.ok());
    mg::mgl::Project p;
    p.plan = *parsed.document;
    auto c = mg::mgl::compile(p.plan);
    CHECK(c.ok());
    p.score = *c.composition;
    auto created = mg::orch::CompositionState::create(p);
    CHECK(created.ok());
    auto& st = *created.state;
    auto req = mg::orch::requestOn(*st.current(), "agent", mg::orch::ChangeKind::LockUpdate);
    req.author = "user";
    mg::orch::LockEdit e;
    e.target = mg::orch::LockTarget::Section;
    e.name = st.current()->project.score.sections.front().label;
    req.lockEdits = {e};
    auto staged = st.stage(req);
    CHECK(staged.ok());
    CHECK(!st.pendingResult("p999"));
    auto result = st.pendingResult(staged.pending->id);
    CHECK(result != nullptr);
    const std::string expected = mg::toJson(result->project.score).dump();
    auto approved = st.approve({staged.pending->id, staged.pending->baseRevision, "user"});
    CHECK(approved.ok());
    CHECK(mg::toJson(approved.snapshot->project.score).dump() == expected);  // exactly what the approval installs
    CHECK(!st.pendingResult(staged.pending->id));                            // no longer pending
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_session_record_core_check) {
    int fails = 0;
    fails += checkRoundTripAndRefusals();
    fails += checkManyProposals();
    fails += checkInterrupted();
    fails += checkTaskReasons();
    fails += checkPendingResult();
    if (fails) {
        std::fprintf(stderr, "workspace_session_record_check: %d group(s) failed\n", fails);
        return 1;
    }
    std::printf("workspace_session_record_check: OK\n");
    return 0;
}
