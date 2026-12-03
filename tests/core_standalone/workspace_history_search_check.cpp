// Qt-free history search check (MG-387): links only mg_core and runs in every preset including core-only.
// Planted history: the person edits Piano in the intro and Strings in the chorus on main; agents `bass` (profile
// local-qwen, model qwen3) and `harmony` (profile claude-main, model claude-x) edit Bass and chords on drafts; a merge,
// an approval, a restore and a rejected proposal; a fixed clock gives exact window edges. Every filter category has
// positive and negative cases. 200 seeded histories x 20 random queries compare the index with the reference scan
// (content and order), paging (no repeat, no skip), the examined bound (never more than the matches of the most
// selective single filter), incremental extension against a rebuild, and that searching writes nothing.
#include "mg_test_main.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <functional>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/workspace/history_search.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;

constexpr mg::Tick kBar = 1920;  // 4/4 at 480 ppq

struct Clock {
    std::int64_t ms = 1'800'000'000'000;
    UtcTime operator()() const { return UtcTime{ms}; }
};

mg::Composition baseSong() {
    mg::Composition c;
    c.title = "Search";
    const char* names[] = {"Piano", "Bass", "Strings"};
    const int programs[] = {0, 33, 48};
    for (int t = 0; t < 3; ++t) {
        mg::Track tr;
        tr.id = c.allocateId();
        tr.name = names[t];
        tr.program = programs[t];
        tr.channel = t;
        c.tracks.push_back(tr);
    }
    mg::Section intro;
    intro.label = "Intro";
    intro.type = "intro";
    intro.startBar = 0;
    intro.bars = 8;
    mg::Section chorus;
    chorus.label = "Chorus";
    chorus.type = "chorus";
    chorus.startBar = 8;
    chorus.bars = 8;
    c.sections = {intro, chorus};
    return c;
}

// Adds a note to track index `t` in bar `bar`.
void addNote(mg::Composition& c, int t, int bar, int pitch) {
    mg::Note n;
    n.id = c.allocateId();
    n.start = bar * kBar;
    n.duration = 240;
    n.pitch = pitch;
    c.tracks[static_cast<std::size_t>(t)].notes.push_back(n);
    c.tracks[static_cast<std::size_t>(t)].sortEvents();
}

void addChord(mg::Composition& c, int bar) {
    mg::ChordEvent ch;
    ch.start = bar * kBar;
    ch.duration = kBar;
    ch.symbol = "C";
    ch.root = 0;
    ch.pitchClasses = {0, 4, 7};
    c.chords.push_back(ch);
    std::sort(c.chords.begin(), c.chords.end(), [](const auto& a, const auto& b) { return a.start < b.start; });
}

struct Commit {
    std::string branch;
    Actor actor = Actor::user();
    ChangeKind kind = ChangeKind::ManualEdit;
    std::optional<ProviderRef> provider;
    std::optional<DecisionInput> decision;
    std::vector<RevisionId> mergeParents;
    std::optional<RevisionId> restoreTarget;
};

mg::Result<CommitResult> apply(WorkspaceService& s, const Commit& c, const std::function<void(mg::Composition&)>& change) {
    auto snap = s.snapshot(c.branch);
    if (!snap.ok()) return snap.error();
    mg::Composition score = snap->envelope.score;
    if (change) change(score);
    ChangeRequest r;
    r.branch = c.branch;
    r.baseToken = snap->token.str();
    auto env = envelopeFromScore(score, snap->envelope.constraints);
    if (!env.ok()) return env.error();
    r.proposed = std::move(env).take();
    r.kind = c.kind;
    r.reason = "edit";
    r.provider = c.provider;
    r.decision = c.decision;
    r.mergeParents = c.mergeParents;
    r.restoreTarget = c.restoreTarget;
    return s.commit(r, c.actor);
}

mg::Status insertReject(MemoryWorkspaceStore& store, IdGenerator& ids, const RevisionId& base, UtcTime at) {
    auto tx = store.write();
    if (!tx.ok()) return tx.error();
    DecisionRecord d;
    d.id = ids.next<IdKind::Decision>().value();
    d.kind = DecisionKind::Reject;
    d.baseRevision = base;
    d.actor = "user";
    d.rationale = "not this one";
    d.createdAt = at;
    if (auto st = tx.value()->insertDecision(d); !st.ok()) return st;
    return tx.value()->commit();
}

std::vector<std::string> idsOf(const HistoryPage& p) {
    std::vector<std::string> out;
    for (const auto& e : p.entries) out.push_back(e.revision.str());
    return out;
}

HistoryQuery all() {
    HistoryQuery q;
    q.limit = kMaxHistoryPage;
    return q;
}

int checkPlanted() {
    MemoryWorkspaceStore store;
    Clock clock;
    auto& gen = processIdGenerator();
    auto svc = WorkspaceService::create(store, "Search", gen, [&] { return clock(); });
    CHECK(svc.ok());
    auto& s = svc.value();
    clock.ms += 1000;
    auto v1 = apply(s, {"main"}, [](mg::Composition& c) { c = baseSong(); });  // initial song: all tracks/sections
    CHECK(v1.ok());
    clock.ms += 1000;
    const UtcTime tPiano{clock.ms};
    auto pianoIntro = apply(s, {"main"}, [](mg::Composition& c) { addNote(c, 0, 2, 60); });
    CHECK(pianoIntro.ok());
    clock.ms += 1000;
    auto stringsChorus = apply(s, {"main"}, [](mg::Composition& c) { addNote(c, 2, 9, 72); });
    CHECK(stringsChorus.ok());
    CHECK(s.createBranch("bass-draft", BranchKind::Draft, "main", Actor::user()).ok());
    CHECK(s.createBranch("harmony-draft", BranchKind::Draft, "main", Actor::user()).ok());
    clock.ms += 1000;
    const ProviderRef qwen{"local-qwen", "qwen3"};
    const ProviderRef claude{"claude-main", "claude-x"};
    auto bassChorus = apply(s, {"bass-draft", Actor::agent("bass"), ChangeKind::AgentPatch, qwen},
                            [](mg::Composition& c) { addNote(c, 1, 10, 36); });
    CHECK(bassChorus.ok());
    clock.ms += 1000;
    auto harmonyChorus = apply(s, {"harmony-draft", Actor::agent("harmony"), ChangeKind::AgentPatch, claude},
                               [](mg::Composition& c) { addChord(c, 12); });
    CHECK(harmonyChorus.ok());
    clock.ms += 1000;
    const UtcTime tMerge{clock.ms};
    Commit merge{"main"};
    merge.kind = ChangeKind::Merge;
    merge.mergeParents = {bassChorus->revision};
    merge.decision = DecisionInput{DecisionKind::Merge, std::nullopt, "take the bass"};
    auto merged = apply(s, merge, [](mg::Composition& c) { addNote(c, 1, 10, 36); });
    CHECK(merged.ok());
    clock.ms += 1000;
    Commit approve{"main"};
    approve.kind = ChangeKind::Approval;
    approve.provider = claude;
    approve.decision = DecisionInput{DecisionKind::Approve, std::nullopt, "chord idea"};
    auto approved = apply(s, approve, [](mg::Composition& c) { addChord(c, 12); });
    CHECK(approved.ok());
    clock.ms += 1000;
    Commit restore{"main"};
    restore.kind = ChangeKind::Restore;
    restore.restoreTarget = stringsChorus->revision;
    restore.decision = DecisionInput{DecisionKind::Restore, std::nullopt, "back"};
    auto restoreTo = s.snapshotAt(stringsChorus->revision.str());
    CHECK(restoreTo.ok());
    auto restored = apply(s, restore, [&](mg::Composition& c) { c = restoreTo->envelope.score; });
    CHECK(restored.ok());
    clock.ms += 1000;
    CHECK(insertReject(store, gen, pianoIntro->revision, UtcTime{clock.ms}).ok());

    const auto statsBefore = store.read().value()->blobs().stats();
    const auto seqBefore = store.read().value()->maxSequence().value();
    const auto eventsBefore = store.read().value()->events(100000).value().size();
    auto built = HistoryIndex::build(s);
    if (!built.ok()) std::fprintf(stderr, "build: %s\n", built.error().message.c_str());
    CHECK(built.ok());
    const HistoryIndex& index = built.value();
    CHECK(index.size() == 9);  // initial empty version + 8 commits

    auto run = [&](const HistoryQuery& q) {
        auto a = index.query(q);
        auto b = scanHistory(index.entries(), index.branches(), q);
        if (!a.ok() || !b.ok() || a->entries != b->entries) {
            std::fprintf(stderr, "index and scan differ\n");
            return std::vector<std::string>{"<mismatch>"};
        }
        return idsOf(a.value());
    };
    using V = std::vector<std::string>;
    // Agent and provider.
    HistoryQuery q = all();
    q.role = " BASS ";
    CHECK(run(q) == V{bassChorus->revision.str()});
    q = all();
    q.authorType = ActorKind::Agent;
    CHECK(run(q) == (V{harmonyChorus->revision.str(), bassChorus->revision.str()}));
    q = all();
    q.authorType = ActorKind::User;
    CHECK(run(q).size() == 6);  // v1, piano, strings, merge, approval, restore (initial version is system)
    q = all();
    q.providerProfile = "Claude-Main";
    CHECK(run(q) == (V{approved->revision.str(), harmonyChorus->revision.str()}));
    q = all();
    q.model = "qwen3";
    CHECK(run(q) == V{bassChorus->revision.str()});
    q.model = "qwen9";
    CHECK(run(q).empty());
    // Time window inclusive at both ends.
    q = all();
    q.from = tPiano;
    q.to = tMerge;
    CHECK(run(q) == (V{merged->revision.str(), harmonyChorus->revision.str(), bassChorus->revision.str(),
                       stringsChorus->revision.str(), pianoIntro->revision.str()}));
    q.from = tMerge;
    q.to = tPiano;
    CHECK(CODE(index.query(q), "ws.search.query"));
    CHECK(CODE(scanHistory(index.entries(), index.branches(), q), "ws.search.query"));
    // Instrument: name, program, track id.
    q = all();
    q.instrument = "strings";
    const V strings = run(q);
    CHECK(std::find(strings.begin(), strings.end(), stringsChorus->revision.str()) != strings.end());
    CHECK(std::find(strings.begin(), strings.end(), pianoIntro->revision.str()) == strings.end());
    CHECK(std::find(strings.begin(), strings.end(), bassChorus->revision.str()) == strings.end());
    // The restore removed the merged bass note and the chord relative to the approval: it touched Bass.
    q.instrument = "program:33";
    const V bass = run(q);
    CHECK(std::find(bass.begin(), bass.end(), bassChorus->revision.str()) != bass.end());
    CHECK(std::find(bass.begin(), bass.end(), merged->revision.str()) != bass.end());
    CHECK(std::find(bass.begin(), bass.end(), restored->revision.str()) != bass.end());
    CHECK(std::find(bass.begin(), bass.end(), pianoIntro->revision.str()) == bass.end());
    const auto pianoId = s.snapshot("main")->envelope.score.tracks[0].id;
    q.instrument = "trk:" + std::to_string(pianoId);
    const V piano = run(q);
    CHECK(std::find(piano.begin(), piano.end(), pianoIntro->revision.str()) != piano.end());
    CHECK(std::find(piano.begin(), piano.end(), stringsChorus->revision.str()) == piano.end());
    q.instrument = "program:128";
    CHECK(CODE(index.query(q), "ws.search.query"));
    q.instrument = "trk:x";
    CHECK(CODE(index.query(q), "ws.search.query"));
    q.instrument = "Kazoo";
    CHECK(run(q).empty());
    // Section: label and start bar.
    q = all();
    q.section = "chorus";
    const V chorus = run(q);
    for (const auto* r : {&stringsChorus, &bassChorus, &harmonyChorus, &merged, &approved})
        CHECK(std::find(chorus.begin(), chorus.end(), (*r)->revision.str()) != chorus.end());
    CHECK(std::find(chorus.begin(), chorus.end(), pianoIntro->revision.str()) == chorus.end());
    q.section = "bar:0";
    const V intro = run(q);
    CHECK(std::find(intro.begin(), intro.end(), pianoIntro->revision.str()) != intro.end());
    CHECK(std::find(intro.begin(), intro.end(), bassChorus->revision.str()) == intro.end());
    q.section = "bar:-1";
    CHECK(CODE(index.query(q), "ws.search.query"));
    // Decision.
    q = all();
    q.decision = DecisionKind::Merge;
    CHECK(run(q) == V{merged->revision.str()});
    q.decision = DecisionKind::Approve;
    CHECK(run(q) == V{approved->revision.str()});
    q.decision = DecisionKind::Restore;
    CHECK(run(q) == V{restored->revision.str()});
    q.decision = DecisionKind::Reject;
    CHECK(run(q) == V{pianoIntro->revision.str()});
    q.decision = DecisionKind::Promote;
    CHECK(run(q).empty());
    // Combined (AND), branch filter, unknown branch.
    q = all();
    q.section = "chorus";
    q.authorType = ActorKind::Agent;
    q.instrument = "bass";
    CHECK(run(q) == V{bassChorus->revision.str()});
    q = all();
    q.branch = "harmony-draft";
    CHECK(run(q) == V{harmonyChorus->revision.str()});
    q.branch = "nope";
    CHECK(CODE(index.query(q), "ws.service.branch"));
    // Limits and cursor validation.
    q = all();
    q.limit = 0;
    CHECK(CODE(index.query(q), "ws.search.query"));
    q.limit = kMaxHistoryPage + 1;
    CHECK(CODE(index.query(q), "ws.search.query"));
    q = all();
    q.before = 0;
    CHECK(CODE(index.query(q), "ws.search.query"));
    // Attribution facts.
    for (const auto& e : index.entries()) {
        if (e.revision == bassChorus->revision) {
            CHECK(e.authorType == ActorKind::Agent && e.role == "bass" && e.provider == qwen && e.recorded);
            CHECK(e.operation == "agent_patch" && !e.summary.empty());
        }
        if (e.sequence == 1) CHECK(e.operation == "create" && !e.recorded && !e.provider);
    }
    // Nothing written.
    const auto statsAfter = store.read().value()->blobs().stats();
    CHECK(statsAfter.blobs == statsBefore.blobs && statsAfter.bytes == statsBefore.bytes);
    CHECK(store.read().value()->maxSequence().value() == seqBefore);
    CHECK(store.read().value()->events(100000).value().size() == eventsBefore);
    // Read-only workspace: building and querying need no write access and give the same result.
    store.setReadOnly(true);
    auto readOnly = HistoryIndex::build(s);
    CHECK(readOnly.ok() && readOnly->entries() == index.entries());
    q = all();
    q.section = "chorus";
    auto ro = readOnly->query(q);
    auto rw = index.query(q);
    CHECK(ro.ok() && rw.ok() && ro->entries == rw->entries);
    store.setReadOnly(false);
    std::printf("planted: 9 versions, every filter category positive and negative; read-only search equal\n");
    return 0;
}

// ---------------- seeded comparison with the reference scan ----------------

struct Pools {
    std::vector<std::string> roles = {"bass", "harmony", "drums", "ghost"};
    std::vector<ProviderRef> providers = {{"local-qwen", "qwen3"}, {"claude-main", "claude-x"}, {"claude-alt", "claude-y"}};
};

HistoryQuery randomQuery(std::mt19937& rng, const HistoryIndex& index, std::int64_t t0, std::int64_t t1) {
    Pools p;
    HistoryQuery q;
    auto coin = [&](int pct) { return static_cast<int>(rng() % 100) < pct; };
    if (coin(20)) q.authorType = static_cast<ActorKind>(rng() % 3);
    if (coin(20)) q.role = p.roles[rng() % p.roles.size()];
    if (coin(15)) q.providerProfile = p.providers[rng() % p.providers.size()].profile;
    if (coin(10)) q.model = p.providers[rng() % p.providers.size()].model;
    if (coin(25)) {
        const std::int64_t a = t0 + static_cast<std::int64_t>(rng() % static_cast<std::uint32_t>(t1 - t0 + 1));
        const std::int64_t b = a + static_cast<std::int64_t>(rng() % 5000);
        q.from = UtcTime{a};
        q.to = UtcTime{b};
    }
    if (coin(25)) {
        const char* forms[] = {"Piano", "bass", "STRINGS", "program:0", "program:33", "program:48", "trk:1", "trk:2", "trk:3", "Organ"};
        q.instrument = forms[rng() % 10];
    }
    if (coin(25)) {
        const char* forms[] = {"intro", "Chorus", "bar:0", "bar:8", "bar:4", "outro"};
        q.section = forms[rng() % 6];
    }
    if (coin(15)) {
        const DecisionKind kinds[] = {DecisionKind::Approve, DecisionKind::Merge, DecisionKind::Reject, DecisionKind::Restore};
        q.decision = kinds[rng() % 4];
    }
    if (coin(15) && !index.branches().empty()) {
        const auto& b = index.branches()[rng() % index.branches().size()];
        q.branch = coin(50) ? b.name : b.id.str();
    }
    q.limit = coin(50) ? kMaxHistoryPage : 1 + rng() % 7;
    return q;
}

// Matches of the most selective single active filter, via the scan (an upper bound for `examined`).
std::size_t selectiveBound(const HistoryIndex& index, const HistoryQuery& q) {
    std::size_t best = index.size();
    auto count = [&](const std::function<void(HistoryQuery&)>& set) {
        HistoryQuery one;
        one.limit = kMaxHistoryPage;
        set(one);
        auto r = scanHistory(index.entries(), index.branches(), one);
        if (r.ok()) best = std::min(best, r->entries.size());
    };
    if (q.authorType) count([&](HistoryQuery& o) { o.authorType = q.authorType; });
    if (!q.role.empty()) count([&](HistoryQuery& o) { o.role = q.role; });
    if (!q.providerProfile.empty()) count([&](HistoryQuery& o) { o.providerProfile = q.providerProfile; });
    if (!q.model.empty()) count([&](HistoryQuery& o) { o.model = q.model; });
    if (q.from) count([&](HistoryQuery& o) { o.from = q.from; o.to = q.to; });
    if (!q.instrument.empty()) count([&](HistoryQuery& o) { o.instrument = q.instrument; });
    if (!q.section.empty()) count([&](HistoryQuery& o) { o.section = q.section; });
    if (q.decision) count([&](HistoryQuery& o) { o.decision = q.decision; });
    if (!q.branch.empty()) count([&](HistoryQuery& o) { o.branch = q.branch; });
    return best;
}

int seededHistory(unsigned seed, std::size_t& queries) {
    std::mt19937 rng(seed);
    Pools pools;
    MemoryWorkspaceStore store;
    Clock clock;
    auto& gen = processIdGenerator();
    auto svc = WorkspaceService::create(store, "Seeded", gen, [&] { return clock(); });
    CHECK(svc.ok());
    auto& s = svc.value();
    const std::int64_t t0 = clock.ms;
    CHECK(apply(s, {"main"}, [](mg::Composition& c) { c = baseSong(); }).ok());
    std::vector<std::string> drafts;
    std::optional<HistoryIndex> partial;
    const int steps = 8 + static_cast<int>(rng() % 10);
    int pitch = 40;
    for (int i = 0; i < steps; ++i) {
        clock.ms += (rng() % 3 == 0) ? 0 : 700;  // equal times happen
        const int op = static_cast<int>(rng() % 10);
        const int track = static_cast<int>(rng() % 3);
        const int bar = static_cast<int>(rng() % 16);
        ++pitch;
        auto note = [track, bar, pitch](mg::Composition& c) { addNote(c, track, bar, pitch % 100 + 20); };
        if (op < 4) {
            CHECK(apply(s, {"main"}, note).ok());
        } else if (op < 7) {
            if (drafts.empty() || rng() % 3 == 0) {
                const std::string name = "d" + std::to_string(drafts.size());
                CHECK(s.createBranch(name, BranchKind::Draft, "main", Actor::user()).ok());
                drafts.push_back(name);
            }
            const auto& d = drafts[rng() % drafts.size()];
            Commit c{d, Actor::agent(pools.roles[rng() % 3]), ChangeKind::AgentPatch};
            if (rng() % 4 != 0) c.provider = pools.providers[rng() % pools.providers.size()];
            auto chord = [bar](mg::Composition& sc) { addChord(sc, bar); };
            CHECK((rng() % 2 ? apply(s, c, note) : apply(s, c, chord)).ok());
        } else if (op < 8 && !drafts.empty()) {
            const auto& d = drafts[rng() % drafts.size()];
            const auto head = s.snapshot(d)->revision.id;
            if (head == s.snapshot("main")->revision.id) continue;
            Commit m{"main"};
            m.kind = ChangeKind::Merge;
            m.mergeParents = {head};
            m.decision = DecisionInput{DecisionKind::Merge, std::nullopt, "merge"};
            CHECK(apply(s, m, note).ok());
        } else if (op < 9) {
            Commit a{"main"};
            a.kind = ChangeKind::Approval;
            if (rng() % 2) a.provider = pools.providers[rng() % pools.providers.size()];
            a.decision = DecisionInput{DecisionKind::Approve, std::nullopt, "ok"};
            CHECK(apply(s, a, note).ok());
        } else {
            const auto hist = s.history("main", 1000);
            CHECK(hist.ok());
            const auto& pick = hist.value()[rng() % hist.value().size()].record;
            CHECK(insertReject(store, gen, pick.id, UtcTime{clock.ms}).ok());
        }
        if (i == steps / 2) {
            auto p = HistoryIndex::build(s);
            CHECK(p.ok());
            partial = std::move(p).take();
        }
    }
    auto built = HistoryIndex::build(s);
    CHECK(built.ok());
    const HistoryIndex& index = built.value();
    // Incremental extension equals a rebuild (entries, decisions added to old versions, branches).
    CHECK(partial.has_value());
    CHECK(partial->extend(s).ok());
    CHECK(partial->entries() == index.entries());
    CHECK(partial->lastSequence() == index.lastSequence());
    const auto statsBefore = store.read().value()->blobs().stats();
    const auto eventsBefore = store.read().value()->events(100000).value().size();
    for (int k = 0; k < 20; ++k) {
        HistoryQuery q = randomQuery(rng, index, t0, clock.ms);
        auto a = index.query(q);
        auto b = scanHistory(index.entries(), index.branches(), q);
        CHECK(a.ok() == b.ok());
        if (!a.ok()) {
            CHECK(a.error().code == b.error().code);
            continue;
        }
        CHECK(a->entries == b->entries && a->next == b->next);
        CHECK(a->examined <= selectiveBound(index, q));
        for (std::size_t i = 1; i < a->entries.size(); ++i) CHECK(a->entries[i - 1].sequence > a->entries[i].sequence);
        // Paging: concatenated pages equal the unpaged result; no repeat, no skip.
        HistoryQuery whole = q;
        whole.limit = kMaxHistoryPage;
        auto full = index.query(whole);
        CHECK(full.ok());
        std::vector<std::string> paged;
        HistoryQuery page = q;
        for (int guard = 0; guard < 1000; ++guard) {
            auto pr = index.query(page);
            CHECK(pr.ok());
            for (const auto& e : pr->entries) paged.push_back(e.revision.str());
            if (!pr->next) break;
            page.before = pr->next;
        }
        CHECK(paged == idsOf(full.value()));
        // Stable: the same query again gives the same page.
        auto again = index.query(q);
        CHECK(again.ok() && again->entries == a->entries);
        ++queries;
    }
    CHECK(store.read().value()->blobs().stats().blobs == statsBefore.blobs);
    CHECK(store.read().value()->events(100000).value().size() == eventsBefore);
    return 0;
}

int checkSeeded() {
    std::size_t queries = 0;
    for (unsigned seed = 1; seed <= 200; ++seed)
        if (seededHistory(seed, queries) != 0) {
            std::fprintf(stderr, "seed %u failed\n", seed);
            return 1;
        }
    std::printf("seeded: 200 histories, %zu queries equal to the reference scan, paging and examined bound hold\n", queries);
    return 0;
}

int checkTiming() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "Timing");
    CHECK(svc.ok());
    auto& s = svc.value();
    CHECK(apply(s, {"main"}, [](mg::Composition& c) { c = baseSong(); }).ok());
    for (int i = 0; i < 499; ++i)
        CHECK(apply(s, {"main"}, [i](mg::Composition& c) { addNote(c, i % 3, i % 16, 30 + i % 60); }).ok());
    const auto t0 = std::chrono::steady_clock::now();
    auto built = HistoryIndex::build(s);
    CHECK(built.ok() && built->size() == 501);
    const auto t1 = std::chrono::steady_clock::now();
    HistoryQuery q;
    q.instrument = "strings";
    q.section = "chorus";
    auto r = built->query(q);
    CHECK(r.ok() && !r->entries.empty());
    const auto t2 = std::chrono::steady_clock::now();
    using ms = std::chrono::duration<double, std::milli>;
    std::printf("timing (this host, informational): index of 501 versions %.1f ms, query %.3f ms (%zu results, %zu examined)\n",
                ms(t1 - t0).count(), ms(t2 - t1).count(), r->entries.size(), r->examined);
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_history_search_core_check) {
    if (checkPlanted() != 0) return 1;
    if (checkSeeded() != 0) return 1;
    if (checkTiming() != 0) return 1;
    std::printf("workspace_history_search_check: OK\n");
    return 0;
}
