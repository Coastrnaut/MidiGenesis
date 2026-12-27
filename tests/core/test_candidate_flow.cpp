// MG-3590: the candidate flow over the song workspace (core.candidate_flow). Every contract row of
// specs/3590-mg-3590-candidate-store-wiring/contracts/candidate-flow.md: keep (saved as mg.candidate/2), list, apply
// (reserve, commit with the person's approval, confirm), discard, undo; save and reopen with the same ids and records;
// reopen never applies; the stop between commit and confirmation (label present and absent); legacy mg.candidate/1
// records listed read-only; two flows on one workspace (two windows); orphans; parameters never hold prompts or keys.
// Memory store only; no files, no provider.
#include "mg_test_main.h"

#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/generators/candidate_record.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/orchestration/candidate_flow.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/workspace/content_hash.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

#define CHECK(x) do { if (!(x)) { std::printf("candidate_flow_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { if (res_.ok()) std::printf("unexpected success\n"); else if (res_.error().code != (c)) std::printf("code %s: %s\n", res_.error().code.c_str(), res_.error().message.c_str()); return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg;
constexpr Tick kBar = 1920;

Composition song() {
    Composition c;
    c.title = "candidate flow";
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    for (int beat = 0; beat < 16; ++beat) {
        Note n;
        n.id = c.allocateId();
        n.start = beat * 480;
        n.duration = 400;
        n.pitch = 64 + beat % 5;
        n.velocity = 90;
        lead.notes.push_back(n);
    }
    c.tracks = {lead};
    return c;
}

Composition raised(const Composition& base, int semitones, Tick from = kBar, Tick to = 2 * kBar) {
    Composition r = base;
    for (auto& n : r.tracks[0].notes)
        if (n.start >= from && n.start < to) n.pitch += semitones;
    return r;
}

edit::RegenScope scopeOf(const Composition& c) {
    edit::RegenScope s;
    s.tracks = {c.tracks[0].id};
    s.begin = kBar;
    s.end = 2 * kBar;
    return s;
}

edit::CandidateDetails details(std::string tool, std::uint64_t seed) {
    edit::CandidateDetails d;
    d.tool = std::move(tool);
    d.parameters = {{"bars", "2"}};
    d.seed = seed;
    return d;
}

struct Fixture {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
};

bool seed(Fixture& f) {
    auto created = ws::WorkspaceService::create(f.store, "flow");
    if (!created.ok()) return false;
    f.svc.emplace(std::move(created).take());
    auto head = f.svc->snapshot("main").value();
    ws::ChangeRequest req{"main", head.token.str(), ws::envelopeFromScore(song()).value(), ws::ChangeKind::ManualEdit, "song", "song", {}};
    return f.svc->commit(req, ws::Actor::user()).ok();
}

edit::ScopedProposal proposal(ws::WorkspaceService& svc, int semitones) {
    auto head = svc.snapshot("main").value();
    const Composition& base = head.envelope.score;
    return edit::makeScopedProposal(base, head.token.str(), raised(base, semitones), scopeOf(base)).value();
}

std::string headHash(ws::WorkspaceService& svc) { return edit::canonicalEventHash(svc.snapshot("main").value().envelope.score); }

int contractRows() {
    Fixture f;
    CHECK(seed(f));
    auto& svc = *f.svc;
    auto flow = orch::CandidateFlow::open(svc, "main");
    CHECK(flow.ok());
    auto& fl = flow.value();
    const std::string baseHash = headHash(svc);

    // keep: saved, record fields, refusals
    auto a = fl.keep(proposal(svc, 2), details("generator.apply", 7), orch::CandidateSource::Tool);
    CHECK(a.ok());
    auto b = fl.keep(proposal(svc, 3), details("generator.apply", 8), orch::CandidateSource::AiVerb, "note b");
    CHECK(b.ok());
    CHECK(CODE(fl.keep(proposal(svc, 2), details("generator.apply", 7), orch::CandidateSource::Tool), "candidate.duplicate"));
    CHECK(CODE(fl.keep(proposal(svc, 0), details("generator.apply", 9), orch::CandidateSource::Tool), "candidate.unchanged"));
    {
        auto d = details("x", 1);
        d.parameters["prompt"] = "write me a song";
        CHECK(CODE(fl.keep(proposal(svc, 4), d, orch::CandidateSource::Tool), "candidate.parameters"));
        auto k = details("x", 1);
        k.parameters["model"] = "sk-ant-123";
        CHECK(CODE(fl.keep(proposal(svc, 4), k, orch::CandidateSource::Tool), "candidate.parameters"));
    }
    auto listed = fl.list();
    CHECK(listed.size() == 2);
    CHECK(listed[0].record.id == a.value() && listed[0].state == orch::CandidateState::Open && listed[0].source == orch::CandidateSource::Tool);
    CHECK(listed[1].note == "note b" && listed[1].source == orch::CandidateSource::AiVerb);
    CHECK(listed[0].record.details.tool == "generator.apply" && listed[0].record.details.seed == 7);
    CHECK(!listed[0].record.added.empty() && !listed[0].record.removed.empty());
    CHECK(!listed[0].baseRevision.empty());
    CHECK(headHash(svc) == baseHash);  // keeping writes no song version

    // apply: person only, then the stored result exactly, approval recorded
    CHECK(CODE(fl.apply(a.value(), ws::Actor::agent("arranger"), "try"), "candidate.person_only"));
    CHECK(CODE(fl.apply("nope", ws::Actor::user(), "try"), "candidate.unknown"));
    auto applied = fl.apply(a.value(), ws::Actor::user(), "raise bar 2");
    CHECK(applied.ok());
    CHECK(headHash(svc) == fl.find(a.value())->record.resultHash);
    CHECK(fl.find(a.value())->state == orch::CandidateState::Approved);
    CHECK(svc.snapshot("main").value().revision.reason.find("[candidate " + a.value() + "]") != std::string::npos);
    CHECK(CODE(fl.apply(a.value(), ws::Actor::user(), "again"), "candidate.applied"));
    CHECK(CODE(fl.apply(b.value(), ws::Actor::user(), "b"), "candidate.stale"));  // the song moved
    CHECK(CODE(fl.discard(a.value()), "candidate.approved"));

    // undo restores the base hash exactly and clears the approval
    CHECK(CODE(fl.undo(b.value(), ws::Actor::user()), "candidate.stale"));
    CHECK(fl.undo(a.value(), ws::Actor::user()).ok());
    CHECK(headHash(svc) == baseHash);
    CHECK(fl.find(a.value())->state == orch::CandidateState::Open);

    // the base token moved (undo is a new version): every candidate made on the old token is stale now
    CHECK(CODE(fl.apply(b.value(), ws::Actor::user(), "b"), "candidate.stale"));

    // discard
    CHECK(fl.discard(b.value()).ok());
    CHECK(CODE(fl.discard(b.value()), "candidate.unknown"));
    CHECK(fl.list().size() == 1);

    // sibling: two children of one parent on the current version
    auto root = fl.keep(proposal(svc, 5), details("generator.apply", 11), orch::CandidateSource::Tool);
    CHECK(root.ok());
    const Composition rootBase = *fl.baseOf(root.value());
    auto c1 = fl.keepEdit(root.value(), raised(rootBase, 6), details("edit", 12), orch::CandidateSource::Tool);
    auto c2 = fl.keepEdit(root.value(), raised(rootBase, 7), details("edit", 13), orch::CandidateSource::Tool);
    CHECK(c1.ok() && c2.ok());
    CHECK(CODE(fl.keepEdit(root.value(), raised(rootBase, 1, 0, kBar), details("edit", 14), orch::CandidateSource::Tool), "regen.outside_scope"));
    CHECK(fl.apply(c1.value(), ws::Actor::user(), "c1").ok());
    CHECK(CODE(fl.apply(c2.value(), ws::Actor::user(), "c2"), "candidate.sibling_approved"));
    CHECK(fl.undo(c1.value(), ws::Actor::user()).ok());
    // after the undo the head is a new version: c2 is stale but no longer blocked by its sibling
    CHECK(CODE(fl.apply(c2.value(), ws::Actor::user(), "c2"), "candidate.stale"));
    return 0;
}

int reopenAndWindows() {
    Fixture f;
    CHECK(seed(f));
    std::string a, b;
    {
        auto fl = orch::CandidateFlow::open(*f.svc, "main").value();
        a = fl.keep(proposal(*f.svc, 2), details("generator.apply", 7), orch::CandidateSource::Variant).value();
        b = fl.keep(proposal(*f.svc, 3), details("generator.apply", 8), orch::CandidateSource::Autonomy).value();
    }
    const std::string before = headHash(*f.svc);
    // reopen the project: same ids and records, none applied
    auto reopened = ws::WorkspaceService::open(f.store);
    CHECK(reopened.ok());
    auto& svc = reopened.value();
    auto w1 = orch::CandidateFlow::open(svc, "main");
    auto w2 = orch::CandidateFlow::open(svc, "main");
    CHECK(w1.ok() && w2.ok());
    CHECK(headHash(svc) == before);
    auto l = w1.value().list();
    CHECK(l.size() == 2 && l[0].record.id == a && l[1].record.id == b);
    CHECK(l[0].record.id == edit::recordHash(l[0].record));
    CHECK(l[0].state == orch::CandidateState::Open && l[1].state == orch::CandidateState::Open);
    CHECK(l[0].source == orch::CandidateSource::Variant && l[1].source == orch::CandidateSource::Autonomy);
    // two windows: applied in one, the other refuses
    CHECK(w1.value().apply(a, ws::Actor::user(), "window one").ok());
    CHECK(CODE(w2.value().apply(a, ws::Actor::user(), "window two"), "candidate.applied"));
    CHECK(CODE(w2.value().apply(b, ws::Actor::user(), "window two"), "candidate.stale"));
    // the approval survives a reopen
    auto again = orch::CandidateFlow::open(svc, "main").value();
    CHECK(again.find(a)->state == orch::CandidateState::Approved);
    return 0;
}

int crashWindow() {
    for (bool labelled : {true, false}) {
        Fixture f;
        CHECK(seed(f));
        auto fl = orch::CandidateFlow::open(*f.svc, "main").value();
        const auto p = proposal(*f.svc, 2);
        const std::string id = fl.keep(p, details("generator.apply", 7), orch::CandidateSource::Tool).value();
        // the commit happened, the confirmation did not (written here without the approval record)
        auto head = f.svc->snapshot("main").value();
        ws::ChangeRequest req{"main", head.token.str(), ws::applyManualEdit(head.envelope, p.result, "x").value(), ws::ChangeKind::Approval,
                              labelled ? orch::candidateChangeLabel("raise", id) : std::string("raise"), "song", {}};
        req.decision = ws::DecisionInput{ws::DecisionKind::Approve, std::nullopt, "person"};
        CHECK(f.svc->commit(req, ws::Actor::user()).ok());
        auto reopened = orch::CandidateFlow::open(*f.svc, "main").value();
        CHECK(reopened.find(id)->state == (labelled ? orch::CandidateState::Approved : orch::CandidateState::Open));
        if (labelled) CHECK(CODE(reopened.apply(id, ws::Actor::user(), "again"), "candidate.applied"));
        else CHECK(CODE(reopened.apply(id, ws::Actor::user(), "again"), "candidate.stale"));  // never applied twice
    }
    return 0;
}

int legacyAndOrphan() {
    Fixture f;
    CHECK(seed(f));
    auto& svc = *f.svc;
    // an mg.candidate/1 record of an older project
    {
        orch::CandidateRecord r;
        auto& ids = ws::processIdGenerator();
        r.task = ids.next<ws::IdKind::Task>().value();
        r.provenance = orch::CandidateProvenance{"arranger", "offline", "native", false};
        auto head = svc.snapshot("main").value();
        r.baseRevision = head.revision.id;
        r.baseToken = head.token.str();
        r.candidateRevision = head.revision.id;
        r.candidateBranch = "candidate/arranger-1";
        r.candidateHash = std::string(64, 'a');
        r.resultHash = std::string(64, 'b');
        r.patchHash = std::string(64, 'c');
        r.createdAt = ws::UtcTime{1};
        const std::string bytes = orch::candidateRecordToJson(r).dump();
        auto tx = svc.store().write();
        CHECK(tx.ok());
        auto put = tx.value()->writeBlobs().put(ws::BlobKind::Candidate, bytes);
        CHECK(put.ok());
        Json payload = Json::object();
        payload["schema"] = Json(orch::kCandidateEventSchema);
        payload["record"] = Json(put.value().ref.hash);
        CHECK(tx.value()->appendEvent(ws::EventRecord{ids.next<ws::IdKind::Event>().value(), orch::kCandidateStoredEvent, r.task.str(), payload.dump(), ws::UtcTime{1}}).ok());
        CHECK(tx.value()->commit().ok());
    }
    auto fl = orch::CandidateFlow::open(svc, "main").value();
    auto l = fl.list();
    CHECK(l.size() == 1 && l[0].legacy && l[0].state == orch::CandidateState::Legacy);
    CHECK(CODE(fl.apply(l[0].record.id, ws::Actor::user(), "old"), "candidate.legacy"));
    CHECK(CODE(fl.discard(l[0].record.id), "candidate.legacy"));

    // orphan: a proposal whose base token is not a version of this branch
    auto p = proposal(svc, 2);
    p.baseToken = "w1-999-" + std::string(64, 'f');
    auto id = fl.keep(p, details("generator.apply", 3), orch::CandidateSource::Tool);
    CHECK(id.ok());
    CHECK(fl.find(id.value())->state == orch::CandidateState::Orphan);
    CHECK(CODE(fl.apply(id.value(), ws::Actor::user(), "orphan"), "candidate.orphan"));
    return 0;
}

// MG-4132/4133: a later tempo change blocks Undo through the flow and the song keeps it; a notes-only record is written
// without resultContent (today's bytes) and reads back with the same id; a controller-only candidate is kept with
// resultContent, survives a reopen with the same id, applies and undoes.
bool commitScore(ws::WorkspaceService& svc, const Composition& score) {
    auto head = svc.snapshot("main").value();
    ws::ChangeRequest req{"main", head.token.str(), ws::applyManualEdit(head.envelope, score, "x").value(), ws::ChangeKind::ManualEdit,
                          "later edit", "song", {}};
    return svc.commit(req, ws::Actor::user()).ok();
}

// MG-4132 (reader's finding): Undo writes the whole base version back, so a later change of the intent constraints is
// refused and named; a change that was made and taken back before Undo does not block it.
bool commitConstraints(ws::WorkspaceService& svc, std::vector<orch::IntentConstraint> cs) {
    auto head = svc.snapshot("main").value();
    auto env = ws::withConstraints(head.envelope, std::move(cs));
    if (!env.ok()) return false;
    ws::ChangeRequest req{"main", head.token.str(), env.value(), ws::ChangeKind::Constraints, "constraints", "song", {}};
    return svc.commit(req, ws::Actor::user()).ok();
}

int beyondTheScore() {
    Fixture f;
    CHECK(seed(f));
    auto& svc = *f.svc;
    auto fl = orch::CandidateFlow::open(svc, "main").value();
    auto a = fl.keep(proposal(svc, 3), details("generator.apply", 31), orch::CandidateSource::Tool);
    CHECK(a.ok());
    CHECK(fl.apply(a.value(), ws::Actor::user(), "raise").ok());
    orch::IntentConstraint mood;
    mood.id = "mood_main";
    mood.kind = orch::ConstraintKind::Mood;
    mood.value = "dark and slow";
    CHECK(commitConstraints(svc, {mood}));
    const std::string head = svc.snapshot("main").value().revision.id.str();
    auto refused = fl.undo(a.value(), ws::Actor::user());
    CHECK(CODE(refused, "candidate.stale"));
    if (refused.error().message.find("(intent constraints)") == std::string::npos) std::printf("constraints: %s\n", refused.error().message.c_str());
    CHECK(refused.error().message.find("(intent constraints)") != std::string::npos);
    CHECK(svc.snapshot("main").value().revision.id.str() == head);
    CHECK(svc.snapshot("main").value().envelope.constraints.size() == 1);  // the constraint is kept
    // a later tempo change as well: both are named, score kinds first
    Composition later = svc.snapshot("main").value().envelope.score;
    later.timeMap.setTempo(0, 99);
    CHECK(commitScore(svc, later));
    auto both = fl.undo(a.value(), ws::Actor::user());
    CHECK(CODE(both, "candidate.stale") && both.error().message.find("(tempo or metre, intent constraints)") != std::string::npos);
    // taken back: the tempo and the constraints as Apply left them, then Undo works
    Composition back = svc.snapshot("main").value().envelope.score;
    back.timeMap = fl.resultOf(a.value())->timeMap;
    CHECK(commitScore(svc, back));
    CHECK(commitConstraints(svc, {}));
    auto undone = fl.undo(a.value(), ws::Actor::user());
    if (!undone.ok()) std::printf("reverted: %s %s\n", undone.error().code.c_str(), undone.error().message.c_str());
    CHECK(undone.ok());
    CHECK(edit::songChanges(svc.snapshot("main").value().envelope.score, *fl.baseOf(a.value())).empty());
    return 0;
}

// MG-4132 with MG-4053: a song carrying its plan text ("mgl.plan"). Apply may take the text out of the stored song (as
// MG-4053's Apply does; here the head is written that way), so Undo at once works; a note edit after Apply is refused
// "(notes)"; a different plan text is refused "(plan)"; a song applied by an older build (text kept) undoes as well.
int planText() {
    for (int c = 0; c < 4; ++c) {
        Fixture f;
        CHECK(seed(f));
        auto& svc = *f.svc;
        Composition withPlan = svc.snapshot("main").value().envelope.score;
        withPlan.metadata["mgl.plan"] = "song plan_a { }";
        CHECK(commitScore(svc, withPlan));
        auto fl = orch::CandidateFlow::open(svc, "main").value();
        auto a = fl.keep(proposal(svc, 2), details("generator.apply", 40 + c), orch::CandidateSource::Tool);
        CHECK(a.ok());
        CHECK(fl.apply(a.value(), ws::Actor::user(), "raise").ok());
        Composition head = svc.snapshot("main").value().envelope.score;
        CHECK(head.metadata.count("mgl.plan") == 1);
        if (c != 3) {  // the text taken out, as MG-4053's Apply writes it (c == 3: an older build kept it)
            head.metadata.erase("mgl.plan");
            CHECK(commitScore(svc, head));
        }
        if (c == 1) {
            head.tracks[0].notes[0].velocity = 33;
            CHECK(commitScore(svc, head));
        }
        if (c == 2) {
            head.metadata["mgl.plan"] = "song plan_b { }";
            CHECK(commitScore(svc, head));
        }
        auto u = fl.undo(a.value(), ws::Actor::user());
        if (c == 0 || c == 3) {
            if (!u.ok()) std::printf("plan text %d: %s %s\n", c, u.error().code.c_str(), u.error().message.c_str());
            CHECK(u.ok());
            CHECK(svc.snapshot("main").value().envelope.score.metadata["mgl.plan"] == "song plan_a { }");  // the version before Apply
        } else {
            CHECK(CODE(u, "candidate.stale"));
            const std::string want = c == 1 ? "(notes)" : "(plan)";
            if (u.error().message.find(want) == std::string::npos) std::printf("plan text %d: %s\n", c, u.error().message.c_str());
            CHECK(u.error().message.find(want) != std::string::npos);
        }
    }
    return 0;
}

int everyChange() {
    Fixture f;
    CHECK(seed(f));
    auto& svc = *f.svc;
    auto fl = orch::CandidateFlow::open(svc, "main").value();
    auto a = fl.keep(proposal(svc, 2), details("generator.apply", 21), orch::CandidateSource::Tool);
    CHECK(a.ok());
    const auto* fa = fl.find(a.value());
    CHECK(fa && fa->record.resultContent.empty());
    const Json saved = orch::flowCandidateToJson(*fa, *fl.baseOf(a.value()), *fl.resultOf(a.value()));
    CHECK(!saved.contains("resultContent"));  // AC-4: today's record bytes
    auto parsed = orch::flowCandidateFromJson(saved);
    CHECK(parsed.ok() && parsed.value().candidate.record.id == a.value() && parsed.value().candidate.record.resultContent.empty());

    // apply, then a later tempo change: Undo is refused, names it, and the song keeps it
    CHECK(fl.apply(a.value(), ws::Actor::user(), "raise").ok());
    Composition later = svc.snapshot("main").value().envelope.score;
    later.timeMap.setTempo(0, 101);
    CHECK(commitScore(svc, later));
    const std::string tempoHead = svc.snapshot("main").value().revision.id.str();
    auto refused = fl.undo(a.value(), ws::Actor::user());
    CHECK(CODE(refused, "candidate.stale"));
    CHECK(refused.error().message.find("(tempo or metre)") != std::string::npos);
    CHECK(svc.snapshot("main").value().revision.id.str() == tempoHead);
    CHECK(fl.find(a.value())->state == orch::CandidateState::Approved);

    // a controller-only candidate on the current version: kept with resultContent, reopened with the same id
    auto head = svc.snapshot("main").value();
    Composition withPedal = head.envelope.score;
    withPedal.tracks[0].controls.push_back({kBar, ControlType::ControlChange, 64, 127});
    // built as the AI verb path builds it (VerbCheck::proposal); makeScopedProposal admits note changes only
    edit::ScopedProposal pp;
    pp.baseToken = head.token.str();
    pp.base = head.envelope.score;
    pp.result = withPedal;
    pp.scope = scopeOf(head.envelope.score);
    pp.report.scope = pp.scope;
    pp.report.eventHash = edit::canonicalEventHash(pp.result, pp.scope.tracks);
    auto c = fl.keep(pp, details("ai.verb.section_edit", 22), orch::CandidateSource::AiVerb);
    if (!c.ok()) std::printf("controller keep: %s %s\n", c.error().code.c_str(), c.error().message.c_str());
    CHECK(c.ok());
    CHECK(!fl.find(c.value())->record.resultContent.empty());
    auto reopened = orch::CandidateFlow::open(svc, "main").value();
    const auto* rc = reopened.find(c.value());
    CHECK(rc && rc->record.id == c.value() && rc->record.resultContent == fl.find(c.value())->record.resultContent);
    CHECK(reopened.apply(c.value(), ws::Actor::user(), "pedal").ok());
    CHECK(svc.snapshot("main").value().envelope.score.tracks[0].controls == withPedal.tracks[0].controls);
    CHECK(reopened.undo(c.value(), ws::Actor::user()).ok());
    CHECK(svc.snapshot("main").value().envelope.score.tracks[0].controls == head.envelope.score.tracks[0].controls);
    return 0;
}

}  // namespace

MG_TEST_MAIN(candidate_flow_check) {
    if (int r = contractRows()) return r;
    if (int r = everyChange()) return r;
    if (int r = beyondTheScore()) return r;
    if (int r = planText()) return r;
    if (int r = reopenAndWindows()) return r;
    if (int r = crashWindow()) return r;
    if (int r = legacyAndOrphan()) return r;
    std::printf("candidate_flow_check: OK\n");
    return 0;
}
