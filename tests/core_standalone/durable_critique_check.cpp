// Qt-free durable critique-revision loop check (MG-374): links only mg_core, runs in every preset including core-only.
// An inline MGL fixture (original material) is revised by the offline MG-216/217/219 roles one round at a time: every
// evaluated round and the stop are persisted with cited measured values and exact bars; kept rounds are candidates on
// draft branches (main unchanged); an interrupted loop resumed later ends exactly like an uninterrupted one; a
// candidate stored before a crash is found again, never duplicated; stale and foreign bases are refused; cancellation
// and "no findings" stop cleanly; citations are verified against recomputation (fabricated values refused); the three
// evaluation tools run in an MG-174 tool loop under an MG-373 shared budget (every turn charged). No provider is real.
#include "mg_test_main.h"
#include <atomic>
#include <cstdio>
#include <exception>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/durable_critique.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::orch;
namespace ai = mg::ai;

const char* kFixture =
    "MGL 1\nCOMPOSITION \"Critique loop fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\nHARMONY { C | Am | F | G }\n"
    "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";

struct World {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    mgl::Document plan;
    ws::Snapshot base;
    ws::TaskId task;
};

// With `earlyBass` bar 2 gets a bass note that starts 2 ticks before its line (384 ticks in a bar).
bool setup(World& w, bool earlyBass = false) {
    auto parsed = mgl::parseText(kFixture);
    if (!parsed.ok()) return false;
    w.plan = *parsed.document;
    auto compiled = mgl::compile(w.plan);
    if (!compiled.ok()) return false;
    if (earlyBass) {
        Note n;
        n.id = compiled.composition->allocateId();
        n.start = 382;
        n.duration = 60;
        n.pitch = 50;
        compiled.composition->tracks[1].notes.push_back(n);
        compiled.composition->tracks[1].sortEvents();
    }
    w.svc.emplace(ws::WorkspaceService::create(w.store, "critique").take());
    auto person = ws::DocumentBridge::attach(*w.svc).take();
    if (!person.edit(*compiled.composition, "seed").ok()) return false;
    w.base = w.svc->snapshot("main").take();
    w.task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
    return true;
}

CritiqueLoopConfig config(const World& w, const std::string& loop = "loop-a") {
    CritiqueLoopConfig c;
    c.loop = loop;
    c.task = w.task;
    c.base = w.base;
    c.plan = w.plan;
    c.options.maxRounds = 3;
    c.options.patience = 2;
    c.options.margin = 0.0;
    c.options.critic.flagThreshold = 0.05;
    c.options.seed = 7;
    return c;
}

std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }

// Every field that does not depend on store-generated ids.
bool sameContent(const CritiqueRoundRecord& a, const CritiqueRoundRecord& b) {
    return a.loop == b.loop && a.round == b.round && a.seed == b.seed && a.kept == b.kept && a.reason == b.reason && a.findingId == b.findingId &&
           a.citation == b.citation && a.loadBefore == b.loadBefore && a.loadAfter == b.loadAfter && a.findingsBefore == b.findingsBefore &&
           a.findingsAfter == b.findingsAfter && a.deviationBefore == b.deviationBefore && a.deviationAfter == b.deviationAfter &&
           a.objectiveDelta == b.objectiveDelta && a.notesAdded == b.notesAdded && a.notesRemoved == b.notesRemoved &&
           a.notesModified == b.notesModified && a.patchHash == b.patchHash && a.revisionAfter == b.revisionAfter && a.candidateHash == b.candidateHash;
}

int checkRecordsAndResume(CritiqueLoopState& reference) {
    World w;
    CHECK(setup(w));
    DurableCritiqueLoop loop(*w.svc);
    auto st = loop.run(config(w));
    CHECK(st.ok());
    const auto& s = st.value();
    CHECK(!s.rounds.empty() && s.stop);
    std::printf("loop: %zu round(s), stop %s\n", s.rounds.size(), s.stop->stop.c_str());
    int kept = 0;
    for (std::size_t i = 0; i < s.rounds.size(); ++i) {
        const auto& r = s.rounds[i];
        CHECK(r.round == static_cast<int>(i) + 1 && r.loop == "loop-a" && r.seed == 7u + static_cast<unsigned>(r.round));
        CHECK(!r.citation.metric.empty() && r.citation.bar >= 1 && r.citation.bars >= 1 && r.citation.tool == "critic");
        CHECK(!r.patchHash.empty() && !r.reason.empty());
        if (r.kept) {
            ++kept;
            CHECK(r.candidateBranch && r.candidateRevision && r.candidateHash);
            CHECK(r.candidateBranch->rfind("critique/loop-a/r" + std::to_string(r.round), 0) == 0);
            CHECK(r.loadAfter <= r.loadBefore);
        } else {
            CHECK(!r.candidateBranch && !r.candidateHash);  // rolled back: nothing stored
        }
    }
    CHECK(kept >= 1);
    CHECK(s.stop->kept == kept && s.stop->rounds == static_cast<int>(s.rounds.size()));
    // Round 1's citation reproduces on the base; each later round's on the previous kept candidate.
    Composition before = w.base.envelope.score;
    for (const auto& r : s.rounds) {
        CHECK(verifyFindingCitation(before, r.citation, w.base.envelope.constraints, config(w).options.critic).ok());
        if (r.kept) {
            auto rev = ws::RevisionId::parse(*r.candidateRevision);
            CHECK(rev.ok());
            auto env = ws::loadStoredCandidate(*w.svc, rev.value(), *r.candidateHash);
            CHECK(env.ok());
            before = env.value().score;
        }
    }
    // A fabricated value is refused, naming the field.
    CritiqueCitation fake = s.rounds[0].citation;
    fake.value += 0.125;
    auto refused = verifyFindingCitation(w.base.envelope.score, fake, w.base.envelope.constraints, config(w).options.critic);
    CHECK(!refused.ok() && refused.error().code == "orch.critique.citation" && refused.error().message.find("value") != std::string::npos);
    // Main never written; every record carries the basis and no aesthetic score.
    CHECK(w.svc->snapshot("main").take().token.str() == w.base.token.str());
    const auto allEvents = w.store.read().value()->events(100000).value();  // bound first (no range-for over a temporary Result)
    for (const auto& e : allEvents) {
        if (e.kind != kCritiqueRoundEvent && e.kind != kCritiqueStoppedEvent) continue;
        CHECK(e.payload.find(kMeasurementBasis) != std::string::npos);
        CHECK(e.payload.find("\"aesthetic_judgement\":false") != std::string::npos);
    }
    // A stopped loop does nothing more.
    const std::size_t n = events(w.store);
    auto again = loop.run(config(w));
    CHECK(again.ok() && events(w.store) == n && again.value().rounds.size() == s.rounds.size());
    // Stale base (manual edit on main) for a new loop; foreign base for the recorded loop.
    {
        auto person = ws::DocumentBridge::attach(*w.svc).take();
        Composition edited = w.base.envelope.score;
        edited.tracks[0].notes[0].velocity = edited.tracks[0].notes[0].velocity == 70 ? 71 : 70;
        CHECK(person.edit(edited, "manual edit").ok());
        auto stale = loop.run(config(w, "loop-b"));
        CHECK(!stale.ok() && stale.error().code == "orch.critique.stale");
        CritiqueLoopConfig foreign = config(w);
        foreign.base = w.svc->snapshot("main").take();
        auto f = loop.run(foreign);
        CHECK(!f.ok() && f.error().code == "orch.critique.base");
    }
    reference = s;
    return 0;
}

int checkInterruptedEqualsUninterrupted(const CritiqueLoopState& reference) {
    World w;
    CHECK(setup(w));
    DurableCritiqueLoop loop(*w.svc);
    auto first = loop.run(config(w), 1);  // "crash" after round 1
    CHECK(first.ok() && first.value().rounds.size() == 1 && !first.value().stop);
    DurableCritiqueLoop resumed(*w.svc);  // a new process
    auto rest = resumed.run(config(w));
    CHECK(rest.ok());
    const auto& s = rest.value();
    CHECK(s.rounds.size() == reference.rounds.size() && s.stop);
    for (std::size_t i = 0; i < s.rounds.size(); ++i) CHECK(sameContent(s.rounds[i], reference.rounds[i]));
    CHECK(s.stop->stop == reference.stop->stop && s.stop->rounds == reference.stop->rounds && s.stop->kept == reference.stop->kept &&
          s.stop->finalLoad == reference.stop->finalLoad && s.stop->finalFindings == reference.stop->finalFindings);
    // Same number of candidate branches as kept rounds.
    std::size_t candidates = 0;
    const auto allBranches = w.svc->branches().value();
    for (const auto& b : allBranches)
        if (b.name.rfind("critique/loop-a/", 0) == 0) ++candidates;
    CHECK(static_cast<int>(candidates) == reference.stop->kept);
    return 0;
}

// MG-2672: a loop that is interrupted after a round without a place in the song goes on like one whose first round has a
// place. The first round is written as the loop writes it: the loop itself can't give one, because it measures the same
// version twice with the same critic, and every finding has a bar.
int checkUnlocatedRoundResumes(const CritiqueLoopState& reference) {
    CritiqueLoopState ends[2];
    for (const bool located : {true, false}) {
        World w;
        CHECK(setup(w));
        CritiqueRoundRecord first = reference.rounds.front();
        first.baseToken = w.base.token.str();
        first.kept = false;
        first.candidateBranch = first.candidateRevision = first.candidateHash = std::nullopt;
        if (!located) first.citation = roundCitation(CriticReport{}, first.findingId, first.citation.metric, first.citation.track);
        CHECK(first.citation.located == located);
        const std::string written = critiqueRoundToJson(first).dump();
        {
            auto tx = w.store.write().take();
            CHECK(tx->appendEvent(ws::EventRecord{ws::processIdGenerator().next<ws::IdKind::Event>().take(), kCritiqueRoundEvent, w.task.str(), written, ws::utcNow()}).ok());
            CHECK(tx->commit().ok());
        }
        auto st = DurableCritiqueLoop(*w.svc).run(config(w));
        CHECK(st.ok() && st.value().stop && st.value().rounds.size() >= 2);
        CHECK(critiqueRoundToJson(st.value().rounds.front()).dump() == written);
        ends[located ? 0 : 1] = st.value();
    }
    CHECK(ends[0].rounds.size() == ends[1].rounds.size());
    for (std::size_t i = 1; i < ends[0].rounds.size(); ++i) CHECK(sameContent(ends[0].rounds[i], ends[1].rounds[i]));
    CHECK(ends[0].stop->stop == ends[1].stop->stop && ends[0].stop->kept == ends[1].stop->kept && ends[0].stop->finalLoad == ends[1].stop->finalLoad);
    return 0;
}

// MG-5404: a loop that stopped after a round from before the rule number goes on. The stored patch names no rule, so it leads to the
// version it led to then, without the early first note of bar 2; the next round names rule 1.
int checkOldRuleRoundResumes(const CritiqueLoopState& reference) {
    World w;
    CHECK(setup(w, true));
    mgl::Project base{w.plan, w.base.envelope.score};
    const std::string patch = R"({"mgl_patch":1,"base_revision":")" + mgl::revisionOf(base) +
                              R"(","ops":[{"op":"regenerate_phrase","track":"BASS","from":1,"to":1,"seed":7}]})";
    const auto stored = mgl::loadRecordedTransactionJson(patch), request = mgl::loadTransactionJson(patch);
    CHECK(stored.ok() && request.ok());
    mgl::Project was = base, now = base;
    CHECK(mgl::applyTransaction(was, *stored.transaction).ok && mgl::applyTransaction(now, *request.transaction).ok);
    CHECK(mgl::revisionOf(was) != mgl::revisionOf(now));  // the two rules give two versions here
    CritiqueRoundRecord first = reference.rounds.front();
    first.baseToken = w.base.token.str();
    first.kept = true;
    first.candidateBranch = first.candidateRevision = first.candidateHash = std::nullopt;
    first.revisionAfter = mgl::revisionOf(was);
    {
        auto tx = w.store.write().take();
        const auto put = tx->writeBlobs().put(ws::BlobKind::Patch, patch);
        CHECK(put.ok());
        first.patchHash = put.value().ref.hash;
        CHECK(tx->appendEvent(ws::EventRecord{ws::processIdGenerator().next<ws::IdKind::Event>().take(), kCritiqueRoundEvent, w.task.str(),
                                              critiqueRoundToJson(first).dump(), ws::utcNow()}).ok());
        CHECK(tx->commit().ok());
    }
    const auto st = DurableCritiqueLoop(*w.svc).run(config(w), 1);
    if (!st.ok()) std::fprintf(stderr, "%s: %s\n", st.error().code.c_str(), st.error().message.c_str());
    CHECK(st.ok() && st.value().rounds.size() == 2);
    const auto bytes = w.store.read().value()->blobs().get(st.value().rounds[1].patchHash, ws::BlobKind::Patch);
    CHECK(bytes.ok() && bytes.value().find("\"early_notes\":1") != std::string::npos);
    return 0;
}

int checkNoDuplicateAfterCrash(const CritiqueLoopState& reference) {
    // A crash after a kept round's candidate was stored but before its record: the candidate already exists.
    const CritiqueRoundRecord* firstKept = nullptr;
    for (const auto& r : reference.rounds)
        if (r.kept) {
            firstKept = &r;
            break;
        }
    CHECK(firstKept);
    World w;
    CHECK(setup(w));
    DurableCritiqueLoop loop(*w.svc);
    if (firstKept->round > 1) CHECK(loop.run(config(w), firstKept->round - 1).ok());
    // Rebuild the kept version the way the loop does and store it as the interrupted run would have.
    World scratch;
    CHECK(setup(scratch));
    DurableCritiqueLoop ref(*scratch.svc);
    auto refState = ref.run(config(scratch), firstKept->round);
    CHECK(refState.ok());
    const auto& rk = refState.value().rounds.back();
    auto rev = ws::RevisionId::parse(*rk.candidateRevision);
    auto env = ws::loadStoredCandidate(*scratch.svc, rev.value(), *rk.candidateHash);
    CHECK(env.ok());
    auto pre = ws::saveCandidate(*w.svc, w.base, "critique/loop-a/r" + std::to_string(firstKept->round), env.value(), "revision_specialist", "stored before the crash");
    CHECK(pre.ok());
    auto resumed = loop.run(config(w));
    CHECK(resumed.ok());
    const auto& again = resumed.value().rounds[static_cast<std::size_t>(firstKept->round - 1)];
    CHECK(again.kept && again.candidateRevision == pre.value().revision.str() && again.candidateHash == pre.value().hash);
    std::size_t copies = 0;
    const auto allBranches = w.svc->branches().value();
    for (const auto& b : allBranches)
        if (b.name.rfind("critique/loop-a/r" + std::to_string(firstKept->round) + "-", 0) == 0) ++copies;
    CHECK(copies == 1);
    return 0;
}

int checkStops() {
    {
        World w;
        CHECK(setup(w));
        std::atomic<bool> cancel{true};
        auto st = DurableCritiqueLoop(*w.svc).run(config(w), kMaxIterationRounds, &cancel);
        CHECK(st.ok() && st.value().rounds.empty() && st.value().stop && st.value().stop->stop == "cancelled");
    }
    {
        World w;
        CHECK(setup(w));
        auto c = config(w);
        c.options.critic.maxFindings = 0;  // the critic reports nothing
        auto st = DurableCritiqueLoop(*w.svc).run(c);
        CHECK(st.ok() && st.value().rounds.empty() && st.value().stop && st.value().stop->stop == "no_findings");
    }
    {
        World w;
        CHECK(setup(w));
        auto bad = config(w, "Bad Loop");
        CHECK(DurableCritiqueLoop(*w.svc).run(bad).error().code == "orch.critique.loop");
    }
    return 0;
}

Json parsed(const char* s) { return Json::parse(s).take(); }

int checkTools(const CritiqueLoopState& reference) {
    World w;
    CHECK(setup(w));
    const Composition current = w.base.envelope.score;
    const Composition previous = w.base.envelope.score;
    const auto tools = critiqueClientTools(CritiqueToolContext{&current, &previous});
    CHECK(tools.size() == 3 && tools.size() <= static_cast<std::size_t>(ai::kMaxStrictTools));
    const std::string metric = reference.rounds[0].citation.metric;
    ai::StructuredResponse t1, t2, t3, done;
    t1.ok = t2.ok = t3.ok = done.ok = true;
    t1.stopReason = t2.stopReason = t3.stopReason = ai::StopReason::ToolUse;
    t1.toolCalls = {{"c1", "evaluate_metrics", parsed(R"({"family":"pitch"})")}};
    Json m = Json::object();
    m["metric"] = metric;
    t2.toolCalls = {{"c2", "evaluate_diagnose", m}};
    t3.toolCalls = {{"c3", "evaluate_compare", m}};
    done.stopReason = ai::StopReason::EndTurn;
    done.text = "{}";
    ai::ScriptedModelProvider model("scripted-critic", ai::claudeCapabilities(), {t1, t2, t3, done});
    SharedBudget budget;
    SharedBudgetProvider guarded(model, budget);
    ai::StructuredRequest req;
    req.maxTokens = 128;
    req.turns = {{"user", "critique the draft"}};
    const auto r = ai::runToolLoop(guarded, req, tools);
    CHECK(r.ok && r.toolCallsExecuted == 3);
    CHECK(budget.usage().calls == 4 && guarded.sent() == 4);  // every tool-loop turn is a charged call
    // The diagnose result is cited and verified; a fabricated deviation is refused.
    std::string diagnose;
    for (const auto& turn : r.transcript)
        for (const auto& tr : turn.toolResults)
            if (tr.toolUseId == "c2") diagnose = tr.content;
    auto dj = Json::parse(diagnose);
    CHECK(dj.ok() && !dj.value()["aesthetic_judgement"].asBool(true) && dj.value()["slices"].size() > 0);
    const Json& s0 = dj.value()["slices"].asArray()[0];
    CritiqueCitation c{"evaluate_diagnose", metric, s0["kind"].asString(), s0["kind"].asString() == "track" ? s0["label"].asString() : std::string(),
                       static_cast<int>(s0["start_bar"].asInt()), static_cast<int>(s0["bars"].asInt()), s0["value"].asDouble(), 0.0,
                       s0["deviation"].asDouble()};
    CHECK(verifyToolCitation(current, c).ok());
    c.deviation += 0.25;
    auto bad = verifyToolCitation(current, c);
    CHECK(!bad.ok() && bad.error().code == "orch.critique.citation");
    std::printf("tools: 3 evaluation tools + final turn = 4 charged calls; diagnose citation verified, fabricated value refused\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN(durable_critique_core_check) {
    try {
        CritiqueLoopState reference;
        if (checkRecordsAndResume(reference) || checkInterruptedEqualsUninterrupted(reference) || checkUnlocatedRoundResumes(reference) ||
            checkOldRuleRoundResumes(reference) || checkNoDuplicateAfterCrash(reference) ||
            checkStops() || checkTools(reference))
            return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    std::printf("durable_critique_check: OK\n");
    return 0;
}
