// Qt-free MG-457 variant job check: links only mg_core, runs in every preset including core-only. Over the MG-367
// session fixture (memory store): the person's request is stored before any variant runs, seeds are base + index,
// accepted variants become MG-363 candidates (loadable, hash-verified), refused / failed / identical variants are
// recorded honestly, cumulative request and token limits stop a provider-like job (unknown usage counted at the
// reservation), cancel, interrupted variants (native rerun; provider rerun only with the acknowledgement), reload from
// records with zero generator calls, and the accepted song (main head) and the task state never change. Scripted and
// mock generators only: nothing is sent to any provider.
#include "mg_test_main.h"
#include <cstdio>
#include <functional>
#include <set>
#include <string>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/engine_record.h"
#include "midigenesis/export/ab_audition.h"
#include "midigenesis/orchestration/candidate_rejection.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/orchestration/proposal_detail.h"
#include "midigenesis/orchestration/variant_jobs.h"
#include "midigenesis/workspace/provider_audit.h"
#include "session_mode_fixture.h"

using namespace mg;
using namespace mg::orch;
using namespace mg::ws;

#define VJ_CHECK(x) do { if (!(x)) return std::string("check failed: ") + #x + " (line " + std::to_string(__LINE__) + ")"; } while (0)

namespace {

Composition variantSong() {
    Composition c = mgtest::modeSong();
    Track keys;
    keys.id = c.allocateId();
    keys.name = "Keys";
    keys.role = TrackRole::Chords;
    keys.locked = true;
    Note n;
    n.id = c.allocateId();
    n.start = 0;
    n.duration = mgtest::kModeBar;
    n.pitch = 60;
    keys.notes.push_back(n);
    c.tracks.push_back(keys);
    return c;
}

struct World {
    MemoryWorkspaceStore store;
    IdGenerator ids;
    std::optional<WorkspaceService> song;
    std::optional<SessionService> sessions;
    std::optional<VariantJobService> jobs;
    SessionId sid;
    std::string error;
    explicit World(SessionMode mode = SessionMode::Guided, const Composition& first = variantSong()) {
        song.emplace(WorkspaceService::create(store, "variants", ids).take());
        auto person = DocumentBridge::attach(*song).take();
        if (!person.edit(first, "seed").ok()) error = "seed edit";
        sessions.emplace(store, ids, mgtest::StepClock{});
        auto s = mgtest::createModeSession(*sessions, mode, "main");
        if (!s.ok()) error = s.error().code;
        else sid = s.value();
        jobs.emplace(*song, *sessions, ids, mgtest::StepClock{});
    }
    TaskId task(const std::string& key) { return mgtest::taskId(*sessions, sid, key); }
    std::string mainHead() { return song->snapshot("main").value().revision.id.str(); }
};

VariantJobSpec bassSpec(const TaskId& t, int count = 3, std::uint64_t seed = 11) {
    VariantJobSpec s;
    s.task = t;
    s.count = count;
    s.baseSeed = seed;
    s.tracks = {"Bass"};
    return s;
}

VariantJobSpec providerSpec(const TaskId& t, int count) {
    VariantJobSpec s = bassSpec(t, count, 100);
    s.engine = "mock:claude";
    s.providerProfile = "pp_0011223344556677";
    s.model = "mock-model";
    s.mock = true;
    s.tokensPerVariant = 100;
    s.limits.maxRequests = 2;
    return s;
}

// A provider-like scripted generator: one counted "request" per variant, one added note in the task's first bar.
VariantGenerator scripted(int& calls, std::optional<std::int64_t> tokens) {
    return [&calls, tokens](const VariantWork& w) -> Result<VariantProduct> {
        ++calls;
        NotePatch p;
        const int bar = w.scope.wholeSong ? 1 : w.scope.fromBar;
        p.add = {NoteAdd{"Bass", 40 + static_cast<int>(w.seed % 12), (bar - 1) * mgtest::kModeBar + mgtest::kModeBar / 2, mgtest::kModeBar / 4, 90}};
        VariantProduct out;
        out.roleResult = roleResultDocument("scripted", {}, p);
        out.requests = 1;
        out.tokens = tokens;
        return out;
    };
}

std::string validation() {
    World w;
    VJ_CHECK(w.error.empty());
    const TaskId t = w.task("bass@s02");
    auto code = [&](VariantJobSpec s) { return validateVariantSpec(s).ok() ? std::string("ok") : validateVariantSpec(s).error().code; };
    VJ_CHECK(code(bassSpec(t)) == "ok");
    VJ_CHECK(code(bassSpec(t, 0)) == "orch.variant.count");
    VJ_CHECK(code(bassSpec(t, 9)) == "orch.variant.count");
    VJ_CHECK(code(bassSpec(t, 2, kMaxVariantSeed)) == "orch.variant.seed");
    VJ_CHECK(code(bassSpec(t, 1, kMaxVariantSeed)) == "ok");
    auto s = bassSpec(t);
    s.tracks = {};
    VJ_CHECK(code(s) == "orch.variant.tracks");
    s.tracks = {"Bass", "Bass"};
    VJ_CHECK(code(s) == "orch.variant.tracks");
    // MG-3538: tracks of one group are one choice; without groups the limit stays at 8 tracks.
    Composition song;
    std::vector<std::string> names;
    for (int i = 0; i < 12; ++i) {
        Track track;
        track.name = "LAYER_" + std::string(1, static_cast<char>('A' + i));
        names.push_back(track.name);
        song.tracks.push_back(track);
    }
    VJ_CHECK(variantChoices(song, names) == 12);
    for (int i = 0; i < 8; ++i) song.tracks[static_cast<std::size_t>(i)].group = "Guitars";
    VJ_CHECK(variantChoices(song, names) == 5);
    s = bassSpec(t);
    s.tracks = std::vector<std::string>(names.begin(), names.begin() + 9);
    VJ_CHECK(code(s) == "ok");  // the names alone do not tell the groups: the service counts the choices
    s = bassSpec(t);
    s.engine = "Bad Engine";
    VJ_CHECK(code(s) == "orch.variant.engine");
    s = bassSpec(t);
    s.providerProfile = "pp_0011223344556677";
    VJ_CHECK(code(s) == "orch.variant.profile");
    s = providerSpec(t, 2);
    s.providerProfile = "offline";
    VJ_CHECK(code(s) == "orch.variant.profile");
    s = providerSpec(t, 2);
    s.providerProfile = "sk-ant-fake-not-a-profile";
    VJ_CHECK(code(s) == "orch.variant.profile");
    s = bassSpec(t);
    s.limits.maxSeconds = -1;
    VJ_CHECK(code(s) == "orch.variant.limits");

    // Store-aware refusals: nothing is stored for any of them.
    auto eventsBefore = w.store.read().take()->eventsFor(t.str()).value().size();
    auto agent = w.jobs->request(bassSpec(t), TaskActor::agent("bass_specialist"));
    VJ_CHECK(!agent.ok() && agent.error().code == "orch.variant.not_permitted");
    s = bassSpec(t);
    s.tracks = {"Lead"};
    auto unknown = w.jobs->request(s, TaskActor::user());
    VJ_CHECK(!unknown.ok() && unknown.error().code == "orch.variant.tracks");
    s.tracks = std::vector<std::string>(names.begin(), names.begin() + 9);  // MG-3538: nine tracks without a group
    auto tooMany = w.jobs->request(s, TaskActor::user());
    VJ_CHECK(!tooMany.ok() && tooMany.error().code == "orch.variant.tracks" && tooMany.error().message.find("into one group") != std::string::npos);
    s.tracks = {"Keys"};
    auto locked = w.jobs->request(s, TaskActor::user());
    VJ_CHECK(!locked.ok() && locked.error().code == "orch.variant.tracks" && locked.error().message.find("locked") != std::string::npos);
    VJ_CHECK(w.store.read().take()->eventsFor(t.str()).value().size() == eventsBefore);

    // Final task, paused session, read-only project.
    VJ_CHECK(mgtest::moveTask(*w.sessions, w.sid, "bass@s03", TaskState::Cancelled, TaskActor::user()).ok());
    auto final = w.jobs->request(bassSpec(w.task("bass@s03")), TaskActor::user());
    VJ_CHECK(!final.ok() && final.error().code == "orch.variant.task_final");
    VJ_CHECK(w.sessions->pause(w.sid, TaskActor::user()).ok());
    auto paused = w.jobs->request(bassSpec(t), TaskActor::user());
    VJ_CHECK(!paused.ok() && paused.error().code == "orch.session.paused");
    VJ_CHECK(w.sessions->resume(w.sid, TaskActor::user()).ok());
    w.store.setReadOnly(true);
    auto ro = w.jobs->request(bassSpec(t), TaskActor::user());
    VJ_CHECK(!ro.ok() && ro.error().code == "ws.service.read_only");
    w.store.setReadOnly(false);
    return {};
}

std::string threeOfflineVariants() {
    World w;
    VJ_CHECK(w.error.empty());
    const TaskId t = w.task("bass@s02");
    const auto headBefore = w.mainHead();
    const auto taskBefore = w.sessions->load(w.sid).value().task(t)->transitionCount();
    auto job = w.jobs->request(bassSpec(t, 3, 11), TaskActor::user());
    VJ_CHECK(job.ok());
    VJ_CHECK(job->state == VariantJobState::Requested && job->rows.size() == 3);
    VJ_CHECK(job->rows[0].seed == 11 && job->rows[1].seed == 12 && job->rows[2].seed == 13);
    VJ_CHECK(variantLimitsText(job->spec).find("no provider request") != std::string::npos);

    // The generator sees the job record and the variant's start record already stored (saved before work).
    const auto native = nativeVariantGenerator();
    int observed = 0;
    VariantGenerator watching = [&](const VariantWork& work) -> Result<VariantProduct> {
        auto evs = w.store.read().take()->eventsFor(t.str()).value();
        bool jobSeen = false, startSeen = false;
        for (const auto& e : evs) {
            if (e.kind == kVariantJobEvent && e.id == job->id) jobSeen = true;
            if (e.kind == kVariantStartEvent && e.payload.find("\"index\":" + std::to_string(work.index)) != std::string::npos) startSeen = true;
        }
        if (jobSeen && startSeen && work.seed == 11 + static_cast<std::uint64_t>(work.index)) ++observed;
        return native(work);
    };
    auto done = w.jobs->run(job->id, watching, TaskActor::user());
    VJ_CHECK(done.ok());
    VJ_CHECK(observed == 3);
    VJ_CHECK(done->state == VariantJobState::Complete && done->remaining() == 0);
    int stored = 0;
    for (const auto& row : done->rows) {
        VJ_CHECK(row.result.has_value());
        if (row.state == VariantRowState::Stored) {
            ++stored;
            auto loaded = loadCandidate(*w.song, row.result->candidate);
            VJ_CHECK(loaded.ok());
            VJ_CHECK(loaded->record.task == t && loaded->record.provenance.providerProfile == "offline");
            VJ_CHECK(!row.result->created == row.result->sameAs.has_value());
            VJ_CHECK(row.result->tokens.has_value() && *row.result->tokens == 0 && row.result->requests == 0);
        } else {
            VJ_CHECK(row.state == VariantRowState::Refused && row.result->code == "ingest.no_change");
        }
    }
    VJ_CHECK(stored >= 1);
    auto cands = listCandidates(*w.song, t);
    VJ_CHECK(cands.ok());
    // Determinism: the same request on a fresh project yields the same candidate hashes.
    World w2;
    auto job2 = w2.jobs->request(bassSpec(w2.task("bass@s02"), 3, 11), TaskActor::user());
    auto done2 = w2.jobs->run(job2->id, nativeVariantGenerator(), TaskActor::user());
    VJ_CHECK(done2.ok());
    for (std::size_t i = 0; i < 3; ++i) {
        VJ_CHECK(done2->rows[i].state == done->rows[i].state);
        if (done->rows[i].result->outcome == VariantOutcome::Stored) {
            auto a = loadCandidate(*w.song, done->rows[i].result->candidate).take();
            auto b = loadCandidate(*w2.song, done2->rows[i].result->candidate).take();
            VJ_CHECK(a.record.resultHash == b.record.resultHash);
        }
    }
    // The accepted song and the task did not change.
    VJ_CHECK(w.mainHead() == headBefore);
    VJ_CHECK(w.sessions->load(w.sid).value().task(t)->transitionCount() == taskBefore);
    VJ_CHECK(variantLimitsText(done.value()).find("of 3 variants stored") != std::string::npos);
    return {};
}

// MG-2232: in a song that came from a plan, a variant says which bars its engine wrote.
std::string variantsKeepTheEngineRecord() {
    Composition planned = variantSong();
    planned.metadata[kPlanCompilerMetadata] = "test";
    World w(SessionMode::Guided, planned);
    VJ_CHECK(w.error.empty());
    auto job = w.jobs->request(bassSpec(w.task("bass@s02"), 3, 11), TaskActor::user());
    VJ_CHECK(job.ok());
    auto done = w.jobs->run(job->id, nativeVariantGenerator(), TaskActor::user());
    VJ_CHECK(done.ok());
    int stored = 0;
    for (const auto& row : done->rows) {
        if (row.state != VariantRowState::Stored) continue;
        ++stored;
        const auto loaded = loadCandidate(*w.song, row.result->candidate);
        VJ_CHECK(loaded.ok());
        const auto& facts = loaded->envelope.score.metadata;
        const auto record = facts.find(engineRecordKey(planned.tracks[0].id));
        VJ_CHECK(record != facts.end() && record->second.rfind("plan;5-12=", 0) == 0);  // the bars of the task
    }
    VJ_CHECK(stored >= 1);
    return {};
}

std::string refusedFailedSame() {
    World w;
    VJ_CHECK(w.error.empty());
    const TaskId t = w.task("bass@s02");
    auto job = w.jobs->request(bassSpec(t, 4, 7), TaskActor::user());
    VJ_CHECK(job.ok());
    int k = 0;
    VariantGenerator g = [&](const VariantWork& work) -> Result<VariantProduct> {
        ++k;
        NotePatch p;
        if (work.index == 0 || work.index == 1) {  // identical scripted note
            p.add = {NoteAdd{"Bass", 41, 4 * mgtest::kModeBar + 240, 240, 90}};
        } else if (work.index == 2) {  // outside the task's bars 5-12
            p.add = {NoteAdd{"Bass", 41, 0, 240, 90}};
        } else {
            return Error{"test.generator_failed", "scripted failure"};
        }
        VariantProduct out;
        out.roleResult = roleResultDocument("s", {}, p);
        out.tokens = 0;
        return out;
    };
    auto done = w.jobs->run(job->id, g, TaskActor::user());
    VJ_CHECK(done.ok() && k == 4);
    VJ_CHECK(done->rows[0].state == VariantRowState::Stored && done->rows[0].result->created);
    VJ_CHECK(done->rows[1].state == VariantRowState::Stored && !done->rows[1].result->created && done->rows[1].result->sameAs == 0);
    VJ_CHECK(done->rows[1].result->candidate == done->rows[0].result->candidate);
    VJ_CHECK(done->rows[2].state == VariantRowState::Refused && done->rows[2].result->code.rfind("ingest.", 0) == 0);
    VJ_CHECK(done->rows[3].state == VariantRowState::Failed && done->rows[3].result->code == "test.generator_failed");
    // MG-3472: the reason is kept with the record and read again; other results have none.
    const auto stored = w.jobs->load(job->id);
    VJ_CHECK(stored.ok() && stored->rows[3].result->message == "scripted failure" && stored->rows[0].result->message.empty());
    VJ_CHECK(listCandidates(*w.song, t).value().size() == 1);
    return {};
}

std::string limits() {
    World w;
    VJ_CHECK(w.error.empty());
    const TaskId t = w.task("bass@s02");
    // Request limit 2 on four provider variants.
    auto job = w.jobs->request(providerSpec(t, 4), TaskActor::user());
    VJ_CHECK(job.ok());
    VJ_CHECK(variantLimitsText(job->spec).find("Requests: at most 2") != std::string::npos);
    int calls = 0;
    auto done = w.jobs->run(job->id, scripted(calls, 50), TaskActor::user());
    VJ_CHECK(done.ok());
    VJ_CHECK(calls == 2);
    VJ_CHECK(done->rows[2].state == VariantRowState::NotRun && done->rows[2].result->code == "limit.requests");
    VJ_CHECK(done->rows[3].state == VariantRowState::NotRun && done->rows[3].result->code == "limit.requests");
    VJ_CHECK(done->state == VariantJobState::Stopped && done->stopCode == "limit.requests");
    const auto text = variantLimitsText(done.value());
    VJ_CHECK(text.find("Requests 2 of 2") != std::string::npos && text.find("request limit") != std::string::npos);
    VJ_CHECK(done->usage.countedTokens == 100);

    // Token limit 250 with unknown usage: each variant counts at its reservation (100); the third would exceed.
    auto s = providerSpec(w.task("bass@s01"), 4);
    s.limits.maxRequests = 10;
    s.limits.maxTokens = 250;
    auto job2 = w.jobs->request(s, TaskActor::user());
    VJ_CHECK(job2.ok());
    int calls2 = 0;
    auto done2 = w.jobs->run(job2->id, scripted(calls2, std::nullopt), TaskActor::user());
    VJ_CHECK(done2.ok() && calls2 == 2);
    VJ_CHECK(done2->usage.countedTokens == 200 && done2->usage.unknownTokenVariants == 2);
    VJ_CHECK(done2->rows[2].result->code == "limit.tokens");
    const auto text2 = variantLimitsText(done2.value());
    VJ_CHECK(text2.find("unknown for 2 variant(s)") != std::string::npos);
    VJ_CHECK(text2.find("Tokens counted 0") == std::string::npos);

    // Cancel during a job, and cancelRemaining.
    auto job3 = w.jobs->request(bassSpec(w.task("bass@s03"), 3, 1), TaskActor::user());
    VJ_CHECK(job3.ok());
    int seen = 0;
    VariantRunOptions o;
    o.cancelled = [&] { return seen >= 1; };
    const auto native = nativeVariantGenerator();
    auto done3 = w.jobs->run(job3->id, [&](const VariantWork& wk) { ++seen; return native(wk); }, TaskActor::user(), o);
    VJ_CHECK(done3.ok() && seen == 1);
    VJ_CHECK(done3->rows[1].result->code == "cancelled" && done3->rows[2].result->code == "cancelled");
    auto job4 = w.jobs->request(bassSpec(w.task("bass@s03"), 2, 1), TaskActor::user());
    VJ_CHECK(!w.jobs->cancelRemaining(job4->id, TaskActor::agent("bass_specialist")).ok());
    VJ_CHECK(w.jobs->cancelRemaining(job4->id, TaskActor::user()).ok());
    auto view4 = w.jobs->load(job4->id);
    VJ_CHECK(view4.ok() && view4->state == VariantJobState::Stopped && view4->stopCode == "cancelled");
    return {};
}

std::string interruptedAndReload() {
    World w;
    VJ_CHECK(w.error.empty());
    const TaskId t = w.task("bass@s02");
    // Native job: the first variant starts, then the process "dies" (no result).
    auto job = w.jobs->request(bassSpec(t, 3, 21), TaskActor::user());
    VJ_CHECK(job.ok());
    auto first = w.jobs->next(job->id, TaskActor::user());
    VJ_CHECK(first.ok() && first.value().has_value() && first.value()->index == 0);
    // Reopen: new service objects over the same store; records only, no generator involved.
    auto song2 = WorkspaceService::open(w.store, w.ids).take();
    SessionService sessions2(w.store, w.ids, mgtest::StepClock{});
    VariantJobService jobs2(song2, sessions2, w.ids, mgtest::StepClock{});
    auto listed = jobs2.list(t);
    VJ_CHECK(listed.ok() && listed->size() == 1);
    const auto& v = listed->front();
    VJ_CHECK(v.state == VariantJobState::Interrupted);
    VJ_CHECK(v.rows[0].state == VariantRowState::Interrupted && v.rows[1].state == VariantRowState::NotRunYet);
    int calls = 0;
    const auto native = nativeVariantGenerator();
    VariantGenerator counting = [&](const VariantWork& wk) { ++calls; return native(wk); };
    // Continue: the interrupted native variant runs again (no charge possible), then the others.
    auto cont = jobs2.run(job->id, counting, TaskActor::user());
    VJ_CHECK(cont.ok() && calls == 3 && cont->remaining() == 0);
    // Continuing a finished job runs nothing.
    auto again = jobs2.run(job->id, counting, TaskActor::user());
    VJ_CHECK(again.ok() && calls == 3);

    // Provider-backed: an interrupted variant reruns only with the acknowledgement.
    auto ps = providerSpec(w.task("bass@s01"), 3);
    ps.limits.maxRequests = 10;
    auto pjob = jobs2.request(ps, TaskActor::user());
    VJ_CHECK(pjob.ok());
    auto pfirst = jobs2.next(pjob->id, TaskActor::user());
    VJ_CHECK(pfirst.ok() && pfirst.value().has_value());
    int pcalls = 0;
    auto noAck = jobs2.run(pjob->id, scripted(pcalls, 10), TaskActor::user());
    VJ_CHECK(noAck.ok() && pcalls == 2);
    VJ_CHECK(noAck->rows[0].state == VariantRowState::Interrupted && noAck->state == VariantJobState::Interrupted);
    VariantRunOptions ack;
    ack.acknowledgeCharged = true;
    auto withAck = jobs2.run(pjob->id, scripted(pcalls, 10), TaskActor::user(), ack);
    VJ_CHECK(withAck.ok() && pcalls == 3 && withAck->rows[0].state == VariantRowState::Stored);
    VJ_CHECK(withAck->state == VariantJobState::Complete);
    // An agent cannot continue a job.
    auto agentNext = jobs2.next(pjob->id, TaskActor::agent("bass_specialist"));
    VJ_CHECK(!agentNext.ok() && agentNext.error().code == "orch.variant.not_permitted");
    auto unknown = jobs2.load(ws::EventId{});
    VJ_CHECK(!unknown.ok() && unknown.error().code == "orch.variant.unknown_job");
    return {};
}

std::string convergence() {
    World w;
    VJ_CHECK(w.error.empty());
    const TaskId t = w.task("bass@s02");
    // Storage failure in finish: nothing is recorded, the variant stays interrupted, the error is returned.
    auto job = w.jobs->request(bassSpec(t, 2, 3), TaskActor::user());
    VJ_CHECK(job.ok());
    auto work = w.jobs->next(job->id, TaskActor::user());
    VJ_CHECK(work.ok() && work.value().has_value());
    auto product = nativeVariantGenerator()(*work.value());
    VJ_CHECK(product.ok());
    w.store.setReadOnly(true);
    auto failed = w.jobs->finish(*work.value(), product, 5);
    VJ_CHECK(!failed.ok());
    w.store.setReadOnly(false);
    auto after = w.jobs->load(job->id);
    VJ_CHECK(after.ok() && after->rows[0].state == VariantRowState::Interrupted && !after->rows[0].result);
    VJ_CHECK(listCandidates(*w.song, t).value().empty());

    // Cumulative time limit: the elapsed time of earlier runs counts; the job stops with limit.time.
    auto spec = bassSpec(w.task("bass@s03"), 3, 9);
    spec.limits.maxSeconds = 2;
    auto tj = w.jobs->request(spec, TaskActor::user());
    VJ_CHECK(tj.ok());
    auto w1 = w.jobs->next(tj->id, TaskActor::user());
    VJ_CHECK(w1.ok() && w1.value().has_value());
    VJ_CHECK(w.jobs->finish(*w1.value(), nativeVariantGenerator()(*w1.value()), 2500).ok());
    auto w2 = w.jobs->next(tj->id, TaskActor::user());  // 2.5 s already used of 2 s
    VJ_CHECK(w2.ok() && !w2.value().has_value());
    auto tv = w.jobs->load(tj->id);
    VJ_CHECK(tv.ok() && tv->state == VariantJobState::Stopped && tv->stopCode == "limit.time");
    VJ_CHECK(tv->rows[1].result->code == "limit.time" && tv->rows[2].result->code == "limit.time");
    VJ_CHECK(variantLimitsText(tv.value()).find("time limit") != std::string::npos);

    // The branch head moves after the task was assigned: variants still use the assigned base.
    const TaskId t1 = w.task("bass@s01");
    const auto assignedBase = w.sessions->load(w.sid).value().task(t1)->assignment.baseRevision;
    auto person = DocumentBridge::attach(*w.song).take();
    Composition moved = person.score();
    moved.title = "Moved";
    VJ_CHECK(person.edit(moved, "move main").ok());
    VJ_CHECK(w.song->snapshot("main").value().revision.id != assignedBase);
    auto bj = w.jobs->request(bassSpec(t1, 1, 4), TaskActor::user());
    VJ_CHECK(bj.ok());
    auto bw = w.jobs->next(bj->id, TaskActor::user());
    VJ_CHECK(bw.ok() && bw.value().has_value() && bw.value()->base.revision.id == assignedBase);
    auto br = w.jobs->finish(*bw.value(), nativeVariantGenerator()(*bw.value()), 1);
    VJ_CHECK(br.ok());
    if (br->outcome == VariantOutcome::Stored) {
        auto lc = loadCandidate(*w.song, br->candidate);
        VJ_CHECK(lc.ok() && lc->record.baseRevision == assignedBase);
    }
    return {};
}

}  // namespace

// MG-466 follow-up (MG-455 links in the provider result path): a scripted mock provider behind the persistent audit
// layer answers each variant request with a role result (summary, a bar-linked finding, one note). Each validated
// result stored as a candidate gets its MG-455 rationale (source result) and its audit row linked to the candidate
// record and version, so the proposal detail shows the summary and the request. A native job records the native-engine
// source when its result states a summary. Nothing is sent: the provider is a scripted mock.
std::string providerTrace() {
    World w;
    VJ_CHECK(w.error.empty());
    const TaskId t = w.task("bass@s02");
    std::vector<ai::StructuredResponse> script;
    for (int i = 0; i < 2; ++i) {
        NotePatch p;
        p.add = {NoteAdd{"Bass", 40 + i, 4 * mgtest::kModeBar + mgtest::kModeBar / 2, mgtest::kModeBar / 4, 90}};
        ai::StructuredResponse r;
        r.ok = true;
        r.stopReason = ai::StopReason::EndTurn;
        r.text = roleResultDocument("Walks the bass up into bar 5.", {Finding{"Bass", 5, "approach note on beat 3"}}, p).dump();
        r.usage.reported = true;
        r.usage.inputTokens = 30;
        r.usage.outputTokens = 20;
        script.push_back(r);
    }
    ai::ScriptedModelProvider mock("scripted-role", ai::claudeCapabilities(), script);
    DirectAuditPort port(w.store);
    PersistentAuditProvider audited(mock, port, AuditBinding{"variants-trace", "bass_specialist", "pp_0011223344556677"});
    VariantGenerator viaProvider = [&audited](const VariantWork& work) -> Result<VariantProduct> {
        ai::StructuredRequest req;
        req.model = "mock-model";
        req.maxTokens = 256;
        req.turns = {{"user", "Vary the bass, variant " + std::to_string(work.index)}};
        const auto resp = audited.send(req);
        if (!resp.ok) return Result<VariantProduct>::fail(resp.failure.code, resp.failure.message);
        auto doc = Json::parse(resp.text);
        if (!doc.ok()) return doc.error();
        VariantProduct out;
        out.roleResult = doc.value();
        out.requests = 1;
        out.tokens = resp.usage.inputTokens + resp.usage.outputTokens;
        out.auditSeq = audited.lastSeq();
        return out;
    };
    auto spec = providerSpec(t, 2);
    auto job = w.jobs->request(spec, TaskActor::user());
    VJ_CHECK(job.ok());
    auto done = w.jobs->run(job->id, viaProvider, TaskActor::user());
    VJ_CHECK(done.ok());
    VJ_CHECK(mock.calls() == 2);
    int stored = 0;
    for (const auto& row : done->rows) {
        VJ_CHECK(row.result && row.result->outcome == VariantOutcome::Stored);
        ++stored;
        const std::string cand = row.result->candidate;
        auto rat = candidateRationale(*w.song, cand);
        VJ_CHECK(rat.ok() && rat.value().has_value());
        VJ_CHECK(rat.value()->source == RationaleSource::Result && rat.value()->summary == "Walks the bass up into bar 5.");
        VJ_CHECK(rat.value()->findings.size() == 1 && rat.value()->findings[0].bar == 5);
        ProviderAuditLog log(w.store);
        auto linked = log.forResult(cand);
        VJ_CHECK(linked.ok() && linked.value().size() == 1 && linked.value()[0].mock);
        auto loaded = loadCandidate(*w.song, cand);
        VJ_CHECK(loaded.ok() && linked.value()[0].revision == loaded.value().record.candidateRevision);
        auto detail = proposalDetail(*w.song, cand);
        VJ_CHECK(detail.ok() && detail->rationale && detail->audit.size() == 1);
        VJ_CHECK(detail->text().find(kRationaleHeading) != std::string::npos);
        VJ_CHECK(detail->audit[0].find("mock") != std::string::npos);
    }
    VJ_CHECK(stored == 2);
    // Every audit row is linked exactly once; nothing was sent (scripted mock rows only).
    ProviderAuditLog log(w.store);
    auto all = log.entries(100);
    VJ_CHECK(all.ok() && all.value().size() == 2);
    for (const auto& a : all.value()) VJ_CHECK(a.resultHash.has_value() && a.mock);

    // The trace helper directly: a missing audit row is reported, not fatal; the rationale stays idempotent.
    auto first = loadCandidate(*w.song, done->rows[0].result->candidate);
    VJ_CHECK(first.ok());
    StoredCandidate sc{first.value().record, first.value().recordHash, false};
    IngestResult again;
    again.outcome = IngestOutcome::Accepted;
    again.summary = "Walks the bass up into bar 5.";
    again.findings = {Finding{"Bass", 5, "approach note on beat 3"}};
    auto tr = traceStoredResult(*w.song, w.ids, sc, again, RationaleSource::Result, std::int64_t{999}, ws::utcNow());
    VJ_CHECK(tr.ok() && tr->rationale && !tr->auditLinked && !tr->notes.empty());
    VJ_CHECK(tr->notes[0].find("ws.audit.entry") != std::string::npos);
    again.summary = "A different story.";
    auto other = traceStoredResult(*w.song, w.ids, sc, again, RationaleSource::Result, std::nullopt, ws::utcNow());
    VJ_CHECK(other.ok() && !other->rationale && !other->notes.empty() && other->notes[0].find("orch.rationale.exists") != std::string::npos);
    VJ_CHECK(candidateRationale(*w.song, sc.recordHash).value()->summary == "Walks the bass up into bar 5.");
    return {};
}

// ---------------- MG-1072 reject-all (refactor group F20-AC04 core cases) ----------------

std::size_t rejectionEvents(World& w) {
    auto evs = w.store.read().take()->events(200000).value();
    std::size_t n = 0;
    for (const auto& e : evs)
        if (e.kind == kCandidateRejectedEvent) ++n;
    return n;
}

struct Stored5 {
    World w;
    TaskId t;
    EventId job;
    std::vector<std::string> hashes;  // by variant index
    std::string headBefore, songKeyBefore;
    std::size_t branchesBefore = 0, versionsBefore = 0;
    std::string error;
    Stored5() {
        if (!w.error.empty()) { error = w.error; return; }
        t = w.task("bass@s02");
        int calls = 0;
        auto j = w.jobs->request(bassSpec(t, 5, 11), TaskActor::user());
        if (!j.ok()) { error = j.error().code; return; }
        job = j->id;
        auto done = w.jobs->run(job, scripted(calls, 0), TaskActor::user());
        if (!done.ok()) { error = done.error().code; return; }
        for (const auto& row : done->rows) {
            if (row.state != VariantRowState::Stored) { error = "variant not stored"; return; }
            hashes.push_back(row.result->candidate);
        }
        headBefore = w.mainHead();
        branchesBefore = w.song->branches().value().size();
        songKeyBefore = songKey();
        versionsBefore = w.song->history("main", 1000).value().size();
    }
    // The accepted song's canonical event hash (its locked Keys track included).
    std::string songKey() { return distinctKey(w.song->snapshot("main").value().envelope.score); }
    bool songUnchanged() {
        return w.mainHead() == headBefore && songKey() == songKeyBefore && w.song->history("main", 1000).value().size() == versionsBefore &&
               w.song->branches().value().size() == branchesBefore;
    }
    Status decide(int index, DecisionChoice choice) {
        ModeDecision d;
        d.subject = DecisionSubject::Patch;
        d.choice = choice;
        d.actor = "user";
        d.rationale = "planted";
        d.task = t;
        d.candidate = hashes[static_cast<std::size_t>(index)];
        d.baseRevision = loadCandidate(*w.song, d.candidate).value().record.baseRevision;
        auto r = recordModeDecision(w.store, w.ids, w.sid, d, utcNow());
        if (!r.ok()) return r.error();
        return okStatus();
    }
    RevisionId revisionOf(int index) { return loadCandidate(*w.song, hashes[static_cast<std::size_t>(index)]).value().record.candidateRevision; }
};

std::string rejectAllSkips() {
    Stored5 s;
    VJ_CHECK(s.error.empty());
    VJ_CHECK(s.hashes.size() == 5);
    std::set<std::string> distinct(s.hashes.begin(), s.hashes.end());
    VJ_CHECK(distinct.size() == 5);
    VJ_CHECK(s.decide(0, DecisionChoice::Approve).ok());
    VJ_CHECK(s.decide(1, DecisionChoice::Revise).ok());
    VJ_CHECK(s.decide(2, DecisionChoice::Reject).ok());
    auto loaded3 = loadCandidate(*s.w.song, s.hashes[3]).take();
    VJ_CHECK(rejectCandidate(*s.w.song, s.w.ids, CandidateSelection{s.hashes[3], loaded3.record.candidateHash}, "earlier", Actor::user(), utcNow()).ok());
    const auto before = rejectionEvents(s.w);
    auto r = s.w.jobs->rejectAll(s.t, std::nullopt, "none of these", Actor::user());
    VJ_CHECK(r.ok());
    VJ_CHECK(r->rejected == std::vector<std::string>({s.hashes[4]}));
    VJ_CHECK(r->skipped.size() == 4);
    VJ_CHECK(r->skipped[0].candidate == s.hashes[0] && r->skipped[0].reason == "approved");
    VJ_CHECK(r->skipped[1].reason == "revise" && r->skipped[2].reason == "rejected" && r->skipped[3].reason == "already_rejected");
    VJ_CHECK(rejectionEvents(s.w) == before + 1);
    VJ_CHECK(candidateDisposition(*s.w.song, s.revisionOf(4)).value().rejected);
    VJ_CHECK(!candidateDisposition(*s.w.song, s.revisionOf(0)).value().rejected);
    // Nothing else changed: the accepted song (head, versions, canonical event hash with the locked track), the
    // branches; the candidates stay loadable (retained) and a rejected one can be reinstated.
    VJ_CHECK(s.songUnchanged());
    for (const auto& h : s.hashes) VJ_CHECK(loadCandidate(*s.w.song, h).ok());
    {
        auto main = s.w.song->snapshot("main").value().envelope.score;
        bool lockedKeys = false;
        for (const auto& tr : main.tracks)
            if (tr.name == "Keys" && tr.locked) lockedKeys = true;
        VJ_CHECK(lockedKeys);
    }
    auto back = reinstateCandidate(*s.w.song, s.w.ids, s.revisionOf(4), "second look", Actor::user(), utcNow());
    VJ_CHECK(back.ok() && !back->rejected);
    VJ_CHECK(s.w.jobs->rejectAll(s.t, std::nullopt, "none of these", Actor::user()).ok());
    // Again: nothing left to reject, nothing written.
    auto again = s.w.jobs->rejectAll(s.t, std::nullopt, "again", Actor::user());
    VJ_CHECK(again.ok() && again->nothingToReject() && again->skipped.size() == 5 && again->skipped[4].reason == "already_rejected");
    VJ_CHECK(rejectionEvents(s.w) == before + 2);
    VJ_CHECK(s.songUnchanged());
    std::printf("variant_jobs_check: R8F20-AC04 reject_all, reject_all_skips: 1 rejected, approved/revise/rejected/already_rejected skipped\n");
    return {};
}

std::string rejectAllJob() {
    Stored5 s;
    VJ_CHECK(s.error.empty());
    int calls = 0;
    auto j2 = s.w.jobs->request(bassSpec(s.t, 2, 40), TaskActor::user());
    VJ_CHECK(j2.ok());
    auto done2 = s.w.jobs->run(j2->id, scripted(calls, 0), TaskActor::user());
    VJ_CHECK(done2.ok());
    auto r = s.w.jobs->rejectAll(s.t, j2->id, "not this batch", Actor::user());
    VJ_CHECK(r.ok());
    std::set<std::string> job2;
    for (const auto& row : done2->rows)
        if (row.state == VariantRowState::Stored) job2.insert(row.result->candidate);
    VJ_CHECK(!r->rejected.empty() && std::set<std::string>(r->rejected.begin(), r->rejected.end()) == job2);
    for (int i = 0; i < 5; ++i)
        if (!job2.count(s.hashes[static_cast<std::size_t>(i)])) VJ_CHECK(!candidateDisposition(*s.w.song, s.revisionOf(i)).value().rejected);
    auto other = s.w.jobs->rejectAll(s.w.task("bass@s03"), j2->id, "x", Actor::user());
    VJ_CHECK(!other.ok() && other.error().code == "orch.variant.unknown_job");
    // A task without candidates: nothing to reject.
    auto empty = s.w.jobs->rejectAll(s.w.task("bass@s03"), std::nullopt, "x", Actor::user());
    VJ_CHECK(empty.ok() && empty->nothingToReject() && empty->skipped.empty());
    std::printf("variant_jobs_check: R8F20-AC04 reject_all_job, reject_all_empty\n");
    return {};
}

std::string rejectAllFailures() {
    Stored5 s;
    VJ_CHECK(s.error.empty());
    const auto before = rejectionEvents(s.w);
    // The commit fails: all or none, nothing rejected.
    s.w.store.failNextCommitForTest();
    auto failed = s.w.jobs->rejectAll(s.t, std::nullopt, "none", Actor::user());
    VJ_CHECK(!failed.ok() && failed.error().code == "ws.store.io");
    VJ_CHECK(rejectionEvents(s.w) == before);
    for (int i = 0; i < 5; ++i) VJ_CHECK(!candidateDisposition(*s.w.song, s.revisionOf(i)).value().rejected);
    {  // reopened over the same store: the same state
        auto reopened = WorkspaceService::open(s.w.store, s.w.ids);
        VJ_CHECK(reopened.ok());
        VJ_CHECK(reopened->snapshot("main").value().revision.id.str() == s.headBefore);
        VJ_CHECK(distinctKey(reopened->snapshot("main").value().envelope.score) == s.songKeyBefore);
    }
    VJ_CHECK(s.songUnchanged());
    // A preview that crashes after its pairs and a switch were planned changes nothing in the store: reopened, the head,
    // the accepted hash and the candidate list are unchanged and the candidates stay undecided.
    const auto listBefore = listCandidates(*s.w.song, s.t).value().size();
    {
        auto base = s.w.song->snapshot("main").value().envelope.score;
        auto cand = loadCandidate(*s.w.song, s.hashes[0]).value().envelope.score;
        auto pair = exporter::prepareAbPair(base, cand, exporter::PreviewMix{}, "base", s.hashes[0]);
        VJ_CHECK(!pair.keyB.empty());
        auto sw = exporter::planAbSwitch(pair.a, pair.b, 3.0, true, exporter::AbSide::B);
        VJ_CHECK(sw.resume);
    }  // the preview dies here
    {
        auto reopened = WorkspaceService::open(s.w.store, s.w.ids);
        VJ_CHECK(reopened.ok());
        VJ_CHECK(reopened->snapshot("main").value().revision.id.str() == s.headBefore);
        VJ_CHECK(listCandidates(reopened.value(), s.t).value().size() == listBefore);
    }
    VJ_CHECK(rejectionEvents(s.w) == before && s.songUnchanged());
    // Read-only and not permitted: refused before anything is read or written.
    s.w.store.setReadOnly(true);
    auto ro = s.w.jobs->rejectAll(s.t, std::nullopt, "none", Actor::user());
    VJ_CHECK(!ro.ok() && ro.error().code == "ws.service.read_only");
    s.w.store.setReadOnly(false);
    auto agent = s.w.jobs->rejectAll(s.t, std::nullopt, "none", Actor::agent("bass"));
    VJ_CHECK(!agent.ok() && agent.error().code == "ws.service.not_permitted");
    VJ_CHECK(rejectionEvents(s.w) == before);
    // After the failures the person's reject-all works.
    auto ok = s.w.jobs->rejectAll(s.t, std::nullopt, "none", Actor::user());
    VJ_CHECK(ok.ok() && ok->rejected.size() == 5 && rejectionEvents(s.w) == before + 5);
    VJ_CHECK(s.songUnchanged());
    std::printf("variant_jobs_check: R8F20-AC04 reject_all_commit_fails, preview_crash, reject_all_read_only, reject_all_not_permitted\n");
    return {};
}

MG_TEST_MAIN(variant_jobs_check) {
    struct Case {
        const char* name;
        std::string (*run)();
    };
    static const Case cases[] = {
        {"validation and refusals", validation},
        {"three offline variants", threeOfflineVariants},
        {"variants keep the engine record", variantsKeepTheEngineRecord},
        {"refused, failed and identical variants", refusedFailedSame},
        {"limits and cancel", limits},
        {"interrupted jobs and reload", interruptedAndReload},
        {"storage failure, time limit and assigned base", convergence},
        {"provider result rationale and audit links", providerTrace},
        {"reject-all skips", rejectAllSkips},
        {"reject-all by job and empty", rejectAllJob},
        {"reject-all failures", rejectAllFailures},
    };
    for (const auto& c : cases) {
        std::string err;
        try {
            err = c.run();
        } catch (const std::exception& e) {
            err = std::string("exception: ") + e.what();
        }
        if (!err.empty()) {
            std::fprintf(stderr, "variant_jobs_check: %s: %s\n", c.name, err.c_str());
            return 1;
        }
        std::printf("variant_jobs_check: %s passed\n", c.name);
    }
    std::printf("variant_jobs_check: OK\n");
    return 0;
}
