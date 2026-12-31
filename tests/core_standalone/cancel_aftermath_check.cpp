// MG-2725 (R8-452, extends MG-832): what a cancelled or stopped generation leaves for the person. Qt-free (links mg_core
// only); in-memory store, offline critique roles and scripted slow mock providers; nothing is sent anywhere.
//   ac01: every evaluated critique round records its revision count, its MG-498 note diff and the exported MIDI
//         fingerprints; MG-374-era records without the fields still read and keep their bytes; planted fault.
//   ac02: verifyUncertain completes an uncertain call only with a stored receipt, releases one never dispatched, holds
//         the rest; idempotent; sends nothing; read-only refused; planted fault (reconcile without proof).
//   ac03: a track mute committed while a provider send is blocked on another thread takes < 100 ms in 50 of 50;
//         the late result is stored as a candidate; a locked track's mute is refused at once; planted fault (a write
//         transaction held across the send).
#include "mg_test_main.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <optional>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/export/mixer.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/candidate_note_diff.h"
#include "midigenesis/orchestration/durable_critique.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "../r6/provider_cancel/slow_provider.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::orch;

const char* kFixture =
    "MGL 1\nCOMPOSITION \"Cancel aftermath fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\nHARMONY { C | Am | F | G }\n"
    "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";

struct World {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    mgl::Document plan;
    ws::Snapshot base;
    ws::TaskId task;
};

bool setup(World& w, const std::string& source = kFixture) {
    auto parsed = mgl::parseText(source);
    if (!parsed.ok()) return false;
    w.plan = *parsed.document;
    auto compiled = mgl::compile(w.plan);
    if (!compiled.ok()) return false;
    w.svc.emplace(ws::WorkspaceService::create(w.store, "aftermath").take());
    auto person = ws::DocumentBridge::attach(*w.svc).take();
    if (!person.edit(*compiled.composition, "seed").ok()) return false;
    w.base = w.svc->snapshot("main").take();
    w.task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
    return true;
}

CritiqueLoopConfig config(const World& w) {
    CritiqueLoopConfig c;
    c.loop = "loop-a";
    c.task = w.task;
    c.base = w.base;
    c.plan = w.plan;
    c.options.maxRounds = 3;
    c.options.patience = 3;
    c.options.margin = 0.0;
    c.options.critic.flagThreshold = 0.05;
    c.options.seed = 7;
    return c;
}

std::string midiHash(const Composition& c) {
    const auto bytes = midi::writeSmf(midi::compositionToSmf(c));
    return sha256Hex(std::string(bytes.begin(), bytes.end()));
}

// The AC-1 check on one record against an independent diff of the version before it and the version it evaluated.
bool roundShowsChange(const CritiqueRoundRecord& r, const Composition& before, const Composition& evaluated, int keptSoFar) {
    if (!r.revisionCount || *r.revisionCount != keptSoFar || !r.noteDiff || !r.renderedChange) return false;
    auto d = diffNotes(before, evaluated);
    if (!d.ok()) return false;
    const auto& nd = *r.noteDiff;
    if (nd.added != static_cast<int>(d.value().added) || nd.removed != static_cast<int>(d.value().removed) ||
        nd.modified != static_cast<int>(d.value().changed))
        return false;
    if (nd.added != r.notesAdded || nd.removed != r.notesRemoved || nd.modified != r.notesModified) return false;
    const std::size_t total = d.value().changes.size();
    if (nd.changes.size() != std::min<std::size_t>(total, kRoundNoteChangesMax) || nd.cut != (total > kRoundNoteChangesMax)) return false;
    for (std::size_t i = 0; i < nd.changes.size(); ++i) {
        const auto& a = nd.changes[i];
        const auto& b = d.value().changes[i];
        if (a.track != b.track.substr(0, 64) || a.bar != b.bar || a.beat != b.beat || a.fields.size() != b.fields.size()) return false;
        if (b.after && (!a.after || a.after->pitch != b.after->pitch || a.after->velocity != b.after->velocity)) return false;
    }
    const auto& rc = *r.renderedChange;
    return rc.error.empty() && rc.beforeHash == midiHash(before) && rc.afterHash == midiHash(evaluated) &&
           rc.changed == (rc.beforeHash != rc.afterHash);
}

int ac01() {
    World w;
    CHECK(setup(w));
    DurableCritiqueLoop loop(*w.svc);
    auto st = loop.run(config(w));
    CHECK(st.ok() && !st.value().rounds.empty());
    Composition current = w.base.envelope.score;
    int kept = 0;
    bool sawKept = false;
    for (const auto& r : st.value().rounds) {
        if (r.kept) {
            ++kept;
            sawKept = true;
            auto rev = ws::RevisionId::parse(*r.candidateRevision);
            CHECK(rev.ok());
            auto env = ws::loadStoredCandidate(*w.svc, rev.value(), *r.candidateHash);
            CHECK(env.ok());
            CHECK(roundShowsChange(r, current, env.value().score, kept));
            current = env.value().score;
        } else {
            // Rolled back: the count stays; the diff is of the evaluated (not kept) version, so only its counts are checked.
            CHECK(r.revisionCount && *r.revisionCount == kept && r.noteDiff && r.renderedChange);
            CHECK(r.noteDiff->added == r.notesAdded && r.noteDiff->removed == r.notesRemoved && r.noteDiff->modified == r.notesModified);
            CHECK(r.renderedChange->beforeHash == midiHash(current));
        }
        // The record round-trips through its JSON form.
        auto back = critiqueRoundFromJson(critiqueRoundToJson(r));
        CHECK(back.ok() && back.value().revisionCount == r.revisionCount && back.value().noteDiff == r.noteDiff &&
              back.value().renderedChange == r.renderedChange);
        CHECK(critiqueRoundToJson(r).dump().find("\"aesthetic_judgement\":false") != std::string::npos);
    }
    CHECK(sawKept);
    // A velocity-only change renders as changed (the fingerprint sees what revisionOf-equal checks might not).
    {
        Composition v = w.base.envelope.score;
        CHECK(!v.tracks.empty() && !v.tracks[0].notes.empty());
        v.tracks[0].notes[0].velocity = v.tracks[0].notes[0].velocity == 64 ? 65 : 64;
        CHECK(midiHash(v) != midiHash(w.base.envelope.score));
        auto d = diffNotes(w.base.envelope.score, v);
        CHECK(d.ok() && d.value().changed == 1 && d.value().changes[0].fields.size() == 1);
    }
    // An MG-374-era record (fields absent) reads and keeps its bytes.
    Json old = critiqueRoundToJson(st.value().rounds.front());
    Json stripped = Json::object();
    for (const auto& [k, v] : old.asObject())
        if (k != "revision_count" && k != "note_diff" && k != "rendered_change") stripped[k] = v;
    auto oldRec = critiqueRoundFromJson(stripped);
    CHECK(oldRec.ok() && !oldRec.value().revisionCount && !oldRec.value().noteDiff && !oldRec.value().renderedChange);
    CHECK(critiqueRoundToJson(oldRec.value()).dump() == stripped.dump());
    // A loop resumed after a stop reads its records unchanged.
    auto again = DurableCritiqueLoop(*w.svc).run(config(w));
    CHECK(again.ok() && again.value().rounds == st.value().rounds);
    // T021, FR-002, US1 AC4: a round that changes more than 64 notes lists the first 64 in song order, says that it is
    // cut and counts them all. A round writes one track new in the window of its finding, here one bar, so the size of a bar
    // counts, not the length of the song: a random arpeggio in sixteenths has 48 notes in a bar of 12/4, and each is replaced.
    {
        World c;
        std::string wide = kFixture;
        for (const auto& [from, to] : {std::pair{"METER 4/4", "METER 12/4"}, std::pair{"ENGINE contour_arch", "ENGINE arp_random"}})
            wide.replace(wide.find(from), std::string(from).size(), to);
        CHECK(setup(c, wide));
        auto s = DurableCritiqueLoop(*c.svc).run(config(c));
        CHECK(s.ok());
        Composition now = c.base.envelope.score;
        int keptHere = 0, cutRounds = 0;
        for (const auto& r : s.value().rounds) {
            CHECK(r.noteDiff);
            std::printf("ac01 wide bars: round %d %s, %d added, %d removed, %d modified, %zu listed%s\n", r.round, r.kept ? "kept" : "rolled back",
                        r.noteDiff->added, r.noteDiff->removed, r.noteDiff->modified, r.noteDiff->changes.size(), r.noteDiff->cut ? ", cut" : "");
            CHECK(r.noteDiff->added == r.notesAdded && r.noteDiff->removed == r.notesRemoved && r.noteDiff->modified == r.notesModified);
            const int all = r.noteDiff->added + r.noteDiff->removed + r.noteDiff->modified;
            CHECK(r.noteDiff->cut == (all > 64) && r.noteDiff->changes.size() == static_cast<std::size_t>(std::min(all, 64)));
            if (!r.kept) continue;
            auto rev = ws::RevisionId::parse(*r.candidateRevision);
            CHECK(rev.ok());
            auto env = ws::loadStoredCandidate(*c.svc, rev.value(), *r.candidateHash);
            CHECK(env.ok());
            CHECK(roundShowsChange(r, now, env.value().score, ++keptHere));  // the 64 listed are the first of the independent diff
            if (r.noteDiff->cut) {
                ++cutRounds;
                CritiqueRoundRecord planted = r;  // planted: the cut not told, and a later change listed among the first 64
                planted.noteDiff->cut = false;
                CHECK(!roundShowsChange(planted, now, env.value().score, keptHere));
                planted = r;
                planted.noteDiff->changes.erase(planted.noteDiff->changes.begin());
                CHECK(!roundShowsChange(planted, now, env.value().score, keptHere));
            }
            now = env.value().score;
        }
        CHECK(cutRounds > 0);
    }
    // A cancelled loop writes no round record.
    {
        World c;
        CHECK(setup(c));
        std::atomic<bool> cancel{true};
        auto s = DurableCritiqueLoop(*c.svc).run(config(c), kMaxIterationRounds, &cancel);
        CHECK(s.ok() && s.value().rounds.empty());
    }
    // Cancelled during the second round: round 1's record keeps its bytes and the stopped round has no record (FR-005).
    // The offline loop sees the cancel at the start of a round's work.
    {
        World c;
        CHECK(setup(c));
        DurableCritiqueLoop dl(*c.svc);
        auto first = dl.run(config(c), 1);
        CHECK(first.ok() && first.value().rounds.size() == 1 && !first.value().stop);
        const std::string round1 = critiqueRoundToJson(first.value().rounds.front()).dump();
        std::atomic<bool> cancel{true};
        auto stopped = dl.run(config(c), kMaxIterationRounds, &cancel);
        CHECK(stopped.ok() && stopped.value().rounds.size() == 1);
        CHECK(critiqueRoundToJson(stopped.value().rounds.front()).dump() == round1);
        auto reread = dl.state(c.task, "loop-a");
        CHECK(reread.ok() && reread.value().rounds.size() == 1 && critiqueRoundToJson(reread.value().rounds.front()).dump() == round1);
        for (const auto& r : reread.value().rounds) CHECK(r.round == 1);
    }
    // A rendering failure is recorded as such: no fingerprints, not "changed" (FR-003).
    {
        const Composition& song = w.base.envelope.score;
        auto ok = roundRenderedChange(song, song);
        CHECK(ok.error.empty() && ok.beforeHash == midiHash(song) && ok.afterHash == ok.beforeHash && !ok.changed);
        auto failed = roundRenderedChange(song, song, [](const Composition&) -> std::string { throw std::runtime_error("export"); });
        CHECK(failed.error == "orch.critique.render" && failed.beforeHash.empty() && failed.afterHash.empty() && !failed.changed);
        RoundRenderedChange planted = failed;  // planted: a failure recorded as a change must not pass
        planted.changed = true;
        CHECK(planted != failed);
        CritiqueRoundRecord rec = st.value().rounds.front();
        rec.renderedChange = failed;
        auto back = critiqueRoundFromJson(critiqueRoundToJson(rec));
        CHECK(back.ok() && back.value().renderedChange == failed);
    }
    // Planted fault: a record without the fields fails the AC-1 check.
    CritiqueRoundRecord planted = st.value().rounds.front();
    planted.revisionCount.reset();
    planted.noteDiff.reset();
    planted.renderedChange.reset();
    CHECK(!roundShowsChange(planted, w.base.envelope.score, w.base.envelope.score, 1));
    return 0;
}

// ---------------- ac02 ----------------
ws::ReservationRequest reservation(const std::string& profile = "mock:planted") {
    ws::ReservationRequest r;
    r.sessionLabel = "song";
    r.role = "melody";
    r.providerProfile = profile;
    r.model = "mock-model";
    r.inputTokens = 100;
    r.outputTokens = 50;
    r.costMicros = 1000;
    return r;
}

// The AC-2 check for a call without proof: held, never reconciled.
bool heldWithoutProof(const ws::VerifyReport& r, const ws::ProviderAttemptId& id) {
    const auto in = [&](const std::vector<ws::ProviderAttemptId>& v) { return std::find(v.begin(), v.end(), id) != v.end(); };
    bool held = false;
    for (const auto& h : r.held) held |= h.attempt == id;
    return held && !in(r.reconciledCompleted) && !in(r.reconciledUnsent);
}

int ac02() {
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "verify");
    CHECK(svc.ok());
    auto head = svc.value().snapshot("main");
    CHECK(head.ok());
    ws::IdGenerator& g = ws::processIdGenerator();
    ws::TaskRecord task;
    {
        auto tx = std::move(store.write()).take();
        const ws::UtcTime t = ws::utcNow();
        ws::WorkspaceSessionRecord s{g.next<ws::IdKind::Session>().value(), head->branch.id, ws::SessionMode::Guided, std::nullopt, "{}",
                                     ws::SessionStatus::Active, t, t};
        task.id = g.next<ws::IdKind::Task>().value();
        task.session = s.id;
        task.role = "melody";
        task.baseRevision = head->revision.id;
        task.providerProfile = "mock:planted";
        task.createdAt = task.updatedAt = t;
        CHECK(tx->insertSession(s).ok());
        CHECK(tx->insertTask(task).ok());
        CHECK(tx->commit().ok());
    }
    ws::ProviderBudgetLedger ledger(store);
    ws::RequestJournal journal(store);
    CHECK(ledger.openSession("song", ws::BudgetLimitValues{}).ok());
    r6test::SlowScriptedProvider provider(10);  // never called: the count proves nothing was sent
    // Three linked calls (receipt, never dispatched, dispatched without proof) and one unlinked call.
    std::vector<ws::ProviderAttemptId> pa;
    std::vector<ws::AttemptId> ja;
    for (int i = 0; i < 3; ++i) {
        auto a = ledger.reserve(reservation());
        CHECK(a.ok());
        ws::IntentInput in;
        in.task = task.id;
        in.requestDigest = std::string(64, static_cast<char>('a' + i));
        in.providerAttempt = a->id;
        auto intent = journal.recordIntent(in);
        CHECK(intent.ok());
        pa.push_back(a->id);
        ja.push_back(intent->attempt);
    }
    auto unlinked = ledger.reserve(reservation("prof_claude_main"));
    CHECK(unlinked.ok());
    CHECK(ledger.markDispatched(pa[0]).ok() && ledger.markDispatched(pa[2]).ok() && ledger.markDispatched(unlinked->id).ok());
    // A completed and a cancelled attempt that must never be touched.
    auto done = ledger.reserve(reservation());
    CHECK(done.ok() && ledger.markDispatched(done->id).ok());
    CHECK(ledger.settle(done->id, ws::Settlement{ws::SettleOutcome::Completed, true, 90, 40, 900, ""}).ok());
    auto cancelled = ledger.reserve(reservation());
    CHECK(cancelled.ok() && ledger.settle(cancelled->id, ws::Settlement{ws::SettleOutcome::Cancelled, false, 0, 0, std::nullopt, ""}).ok());
    CHECK(ledger.recoverInterrupted().value() == 4);  // the crash: four calls uncertain
    // The journal's stored proof: a receipt for call 0, a dispatch mark without an answer for call 2.
    {
        auto tx = std::move(store.write()).take();
        const ws::UtcTime t = ws::utcNow();
        ws::Usage usage;
        usage.known = true;
        usage.inputTokens = 80;
        usage.outputTokens = 30;
        usage.costMicros = 700;
        CHECK(tx->transitionAttempt(ja[0], ws::DispatchState::Intent, ws::DispatchState::Dispatched, ws::Usage{}, std::nullopt, t).ok());
        CHECK(tx->transitionAttempt(ja[0], ws::DispatchState::Dispatched, ws::DispatchState::Completed, usage, std::nullopt, t).ok());
        CHECK(tx->transitionAttempt(ja[2], ws::DispatchState::Intent, ws::DispatchState::Dispatched, ws::Usage{}, std::nullopt, t).ok());
        for (int i : {0, 2}) {
            auto e = tx->journalEntry(ja[static_cast<std::size_t>(i)]);
            CHECK(e.ok() && e.value());
            auto entry = *e.value();
            entry.dispatchedAt = t;
            CHECK(tx->updateJournalEntry(entry).ok());
        }
        CHECK(tx->commit().ok());
    }
    const auto eventsOf = [&](const ws::ProviderAttemptId& id) {
        int n = 0;
        auto rd = store.read();
        auto ev = rd.value()->eventsFor(id.str());
        for (const auto& e : ev.value()) n += e.kind == "budget.attempt_reconciled";
        return n;
    };
    auto rep = ledger.verifyUncertain("song", ws::Actor::user());
    CHECK(rep.ok() && rep->sent == 0);
    CHECK(rep->reconciledCompleted.size() == 1 && rep->reconciledCompleted[0] == pa[0]);
    CHECK(rep->reconciledUnsent.size() == 1 && rep->reconciledUnsent[0] == pa[1]);
    CHECK(rep->held.size() == 2);
    bool heldMock = false, heldReal = false;
    for (const auto& h : rep->held) {
        CHECK(h.attempt == pa[2] || h.attempt == unlinked->id);
        CHECK(h.reason.find("no stored proof") != std::string::npos);
        if (h.attempt == pa[2]) heldMock = h.mock;
        if (h.attempt == unlinked->id) heldReal = !h.mock;
    }
    CHECK(heldMock && heldReal);
    auto atts = ledger.attempts("song");
    CHECK(atts.ok());
    for (const auto& a : atts.value()) {
        if (a.id == pa[0]) CHECK(a.state == ws::AttemptState::Completed && a.usageKnown && a.costMicros == 700 && a.inputTokens == 80);
        if (a.id == pa[1]) CHECK(a.state == ws::AttemptState::FailedUnsent && ws::attemptCharge(a).costMicros == 0);
        if (a.id == pa[2] || a.id == unlinked->id) CHECK(a.state == ws::AttemptState::Uncertain);
        if (a.id == done->id) CHECK(a.state == ws::AttemptState::Completed && a.costMicros == 900);
        if (a.id == cancelled->id) CHECK(a.state == ws::AttemptState::Cancelled);
    }
    CHECK(eventsOf(pa[0]) == 1 && eventsOf(pa[1]) == 1 && eventsOf(pa[2]) == 0);
    {
        auto rd = store.read();
        auto ev = rd.value()->eventsFor(pa[0].str());
        bool payloadOk = false;
        for (const auto& e : ev.value())
            if (e.kind == "budget.attempt_reconciled")
                payloadOk = e.payload.find("\"proof\":\"receipt\"") != std::string::npos && e.payload.find("\"actor\":\"system\"") != std::string::npos &&
                            e.payload.find("\"invoked_by\":\"user\"") != std::string::npos;
        CHECK(payloadOk);
    }
    // Idempotent: a second run changes nothing and writes no event.
    auto rep2 = ledger.verifyUncertain("song", ws::Actor::user());
    CHECK(rep2.ok() && rep2->reconciledCompleted.empty() && rep2->reconciledUnsent.empty() && rep2->held.size() == 2);
    CHECK(eventsOf(pa[0]) == 1 && eventsOf(pa[1]) == 1);
    // settle() still refuses a settled attempt.
    CHECK(ledger.settle(pa[0], ws::Settlement{}).error().code == "ws.budget.state");
    CHECK(ledger.verifyUncertain("nosuch", ws::Actor::user()).error().code == "ws.budget.no_session");
    store.setReadOnly(true);
    CHECK(ledger.verifyUncertain("song", ws::Actor::user()).error().code == "ws.store.read_only");
    store.setReadOnly(false);
    CHECK(provider.sends() == 0);
    // Planted fault: a reconciliation without proof (the unlinked call completed) fails the held check.
    CHECK(heldWithoutProof(rep.value(), unlinked->id) && heldWithoutProof(rep.value(), pa[2]));
    ws::VerifyReport planted = rep.value();
    planted.reconciledCompleted.push_back(unlinked->id);
    planted.held.erase(std::remove_if(planted.held.begin(), planted.held.end(), [&](const ws::VerifyHeld& h) { return h.attempt == unlinked->id; }),
                       planted.held.end());
    CHECK(!heldWithoutProof(planted, unlinked->id));
    return 0;
}

// ---------------- ac03 ----------------
double commitMuteMs(ws::WorkspaceService& svc, StableId track, bool muted, bool* ok, std::string* code = nullptr) {
    const auto t0 = std::chrono::steady_clock::now();
    auto bridge = ws::DocumentBridge::attach(svc);
    bool done = false;
    if (bridge.ok()) {
        Composition c = bridge.value().score();
        if (exporter::setTrackMute(c, track, muted).ok()) {
            auto r = bridge.value().edit(c, muted ? "mute" : "unmute");
            done = r.ok();
            if (!r.ok() && code) *code = r.error().code;
        }
    }
    *ok = done;
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
}

int ac03() {
    World w;
    CHECK(setup(w));
    const StableId bass = w.base.envelope.score.tracks.back().id;
    r6test::SlowScriptedProvider provider(30000);
    std::optional<ai::StructuredResponse> answer;
    std::thread worker([&] {
        ai::StructuredRequest req;
        req.turns = {{"user", "generate"}};
        req.maxTokens = 64;
        answer = provider.send(req);  // outside any workspace transaction, as every provider send
    });
    CHECK(provider.waitInFlight(5000));
    int fast = 0;
    for (int i = 0; i < 50; ++i) {
        bool ok = false;
        const double ms = commitMuteMs(*w.svc, bass, i % 2 == 0, &ok);
        if (ok && ms < 100.0) ++fast;
    }
    // Leave it muted.
    bool ok = false;
    (void)commitMuteMs(*w.svc, bass, true, &ok);
    CHECK(fast == 50 && ok);
    provider.release();
    worker.join();
    CHECK(answer && answer->ok);
    // The late result is a candidate on its base; main keeps the mute.
    Composition late = w.base.envelope.score;
    late.tracks.front().notes.front().pitch += 1;
    auto env = ws::envelopeWithScore(w.base.envelope, late, "late generation answer");
    CHECK(env.ok());
    auto saved = ws::saveCandidate(*w.svc, w.base, "generation/late", env.value(), "melody_specialist", "late answer after a mute");
    CHECK(saved.ok());
    auto mainNow = w.svc->snapshot("main");
    CHECK(mainNow.ok() && mainNow.value().envelope.score.findTrack(bass) && mainNow.value().envelope.score.findTrack(bass)->muted);
    CHECK(provider.sends() == 1 && provider.cancels() == 0);
    // A locked track's mute is refused at once.
    {
        auto bridge = ws::DocumentBridge::attach(*w.svc).take();
        Composition c = bridge.score();
        c.findTrack(bass)->locked = true;
        CHECK(bridge.edit(c, "lock bass").ok());
        bool lockedOk = true;
        std::string code;
        const double ms = commitMuteMs(*w.svc, bass, false, &lockedOk, &code);
        CHECK(!lockedOk && code == "ws.service.locked" && ms < 100.0);
    }
    // Planted fault: a write transaction held across a send blocks the mute well past 100 ms.
    {
        World p;
        CHECK(setup(p));
        const StableId pb = p.base.envelope.score.tracks.back().id;
        std::atomic<bool> holding{false};
        std::thread wrong([&] {
            auto tx = p.store.write();
            holding = true;
            std::this_thread::sleep_for(std::chrono::milliseconds(400));  // "the send" inside the transaction
        });
        while (!holding) std::this_thread::sleep_for(std::chrono::milliseconds(1));
        bool pok = false;
        const double ms = commitMuteMs(*p.svc, pb, true, &pok);
        wrong.join();
        CHECK(ms >= 100.0);
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(cancel_aftermath_check, int argc, char** argv) {
    const std::string part = argc > 1 ? argv[1] : "";
    int rc = 1;
    if (part == "ac01") rc = ac01();
    else if (part == "ac02") rc = ac02();
    else if (part == "ac03") rc = ac03();
    else std::fprintf(stderr, "usage: cancel_aftermath_check ac01|ac02|ac03\n");
    if (rc) return rc;
    std::printf("cancel_aftermath_check: OK %s\n", part.c_str());
    return 0;
}
