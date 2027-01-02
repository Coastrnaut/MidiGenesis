// MG-2524 (extends MG-468 role task cards), Qt-free on the memory store, mock records only, no provider.
// ac01 (backlog.r8_251.ac01): three tasks with stored candidates; the second task's candidate record is damaged on disk.
// All three cards load; the first and third are byte-identical to the cards built before the damage; the second shows
// "Last result: unreadable (<code>) <record>". A task whose older candidate reads and whose newer one is damaged lists
// both and marks the last result unreadable. A session that cannot be read still fails the whole load. Nothing is
// written by building the cards.
// ac02 (backlog.r8_251.ac02): the grouped view: "Whole song" first, then the song's sections by start bar (two sections
// both labelled "Chorus" told apart by their bars, a task whose region spans both placed by its start), then "Other
// regions"; queue order inside a group; task and done counts; every card in exactly one group; the empty text.
#include "mg_test_main.h"
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/role_task_cards.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/task_dag.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::orch;
constexpr Tick kBar = 1920;

Composition song(std::vector<Section> sections) {
    Composition c;
    c.sections = std::move(sections);
    Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    for (int b = 0; b < 12; ++b) {
        Note n;
        n.id = c.allocateId();
        n.start = b * kBar;
        n.duration = 480;
        n.pitch = 40;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

std::string digest(ws::WorkspaceStore& store) {
    auto r = store.read().value();
    std::string d = std::to_string(r->maxSequence().value()) + "|" + std::to_string(r->events(100000).value().size());
    for (const auto& s : r->sessions().value()) {
        for (const auto& t : r->tasks(s.id).value()) d += t.id.str() + std::to_string(t.updatedAt.ms);
        d += "|a" + std::to_string(r->attemptsForSession(s.id).value().size());
    }
    return d;
}

const TaskCard* card(const TaskCardSet& set, const std::string& key) {
    for (const auto& c : set.cards)
        if (c.key == key) return &c;
    return nullptr;
}

struct World {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::optional<SessionService> sessions;
    ws::SessionId sid;
    std::optional<SessionView> created;
    bool build(const std::vector<Section>& songSections, const std::vector<SongSection>& sessionSections) {
        svc.emplace(ws::WorkspaceService::create(store, "cards").take());
        auto person = ws::DocumentBridge::attach(*svc).take();
        if (!person.edit(song(songSections), "seed").ok()) return false;
        sessions.emplace(store);
        DurableSessionConfig cfg;
        cfg.branch = "main";
        auto c = sessions->create(cfg, planSongDag(sessionSections).value(), TaskActor::user());
        if (!c.ok()) return false;
        sid = c.value().record.id;
        created.emplace(std::move(c).take());
        return true;
    }
    ws::TaskId task(const char* key) { return created->task(key)->record.id; }
    Result<StoredCandidate> store1(const char* key, int pitch, bool mock = true) {
        const auto base = svc->snapshot("main").take();
        NotePatch p;
        p.add = {NoteAdd{"Bass", pitch, 2 * kBar + 960, 240, 90}};
        const auto r = checkNotePatch(base.envelope.score, IngestScope::bars("melody_specialist", 1, 12, {"Bass"}), p);
        if (r.outcome != IngestOutcome::Accepted) return Error{"test.patch", "patch refused"};
        return storeIngestedCandidate(*svc, ws::processIdGenerator(), task(key),
                                      CandidateProvenance{"melody_specialist", mock ? "pp_0123456789abcdef" : "offline", mock ? "scripted-mock" : "", mock},
                                      base, r, ws::UtcTime{1700000002000});
    }
};

int ac01() {
    World w;
    CHECK(w.build({{"verse", "verse", 0, 12, 0.5, 0.5, false}}, {{"verse", 1, 12}}));
    auto c1 = w.store1("form@song", 43, false);
    auto c2 = w.store1("harmony@song", 44);
    auto c3 = w.store1("motif@song", 45);
    CHECK(c1.ok() && c2.ok() && c3.ok());
    auto before = roleTaskCardsFor(*w.svc, w.sid);
    CHECK(before.ok());
    CHECK(w.store.corruptBlobForTest(c2.value().recordHash, "not a record"));
    const std::string d0 = digest(w.store);
    auto after = roleTaskCardsFor(*w.svc, w.sid);
    if (!after.ok()) std::fprintf(stderr, "load failed: %s %s\n", after.error().code.c_str(), after.error().message.c_str());
    CHECK(after.ok());
    CHECK(digest(w.store) == d0);
    CHECK(after.value().cards.size() == before.value().cards.size());
    for (const char* key : {"form@song", "motif@song"}) {
        CHECK(card(before.value(), key) && card(after.value(), key));
        CHECK(card(after.value(), key)->text() == card(before.value(), key)->text());
    }
    const TaskCard* bad = card(after.value(), "harmony@song");
    CHECK(bad && bad->lastResult.unreadable.has_value());
    CHECK(bad->lastResult.unreadable->record == c2.value().recordHash && !bad->lastResult.unreadable->code.empty());
    const std::string row = "Last result: unreadable (" + bad->lastResult.unreadable->code + ") " + c2.value().recordHash;
    CHECK(bad->text().find(row) != std::string::npos);
    CHECK(bad->results.size() == 1 && bad->results.back().unreadable.has_value());
    CHECK(!bad->lastResult.mock);

    // An older readable and a newer damaged candidate: both listed, the last result unreadable (no fall back).
    auto older = w.store1("form@song", 47, false);
    auto newer = w.store1("form@song", 48, false);
    CHECK(older.ok() && newer.ok() && older.value().created && newer.value().created);
    CHECK(w.store.corruptBlobForTest(newer.value().recordHash, "{}"));
    auto mixed = roleTaskCardsFor(*w.svc, w.sid);
    CHECK(mixed.ok());
    const TaskCard* form = card(mixed.value(), "form@song");
    CHECK(form && form->results.size() == 3);
    CHECK(!form->results[0].unreadable && !form->results[1].unreadable && form->results[2].unreadable);
    CHECK(form->results[1].recordHash == older.value().recordHash);
    CHECK(form->lastResult.unreadable && form->lastResult.unreadable->record == newer.value().recordHash);

    // The session itself cannot be read: the whole load still fails with the MG-468 error.
    auto missing = roleTaskCardsFor(*w.svc, ws::processIdGenerator().next<ws::IdKind::Session>().value());
    CHECK(!missing.ok() && missing.error().code.rfind("orch.session", 0) == 0);
    std::printf("task_cards_ext_check: OK (ac01)\n");
    return 0;
}

int ac02() {
    World w;
    // The song: two sections both labelled "Chorus" (bars 1-2 and 3-8); bars 9-12 belong to no section.
    CHECK(w.build({{"Chorus", "chorus", 0, 2, 0.5, 0.5, false}, {"Chorus", "chorus", 2, 6, 0.5, 0.5, false}},
                  {{"A", 1, 4}, {"B", 5, 8}, {"C", 9, 12}}));
    // One task of the second Chorus group done.
    const auto sys = TaskActor::systemActor();
    auto t = w.task("bass@s02");
    CHECK(w.sessions->transition(t, TaskState::Queued, 0, TaskState::Ready, sys, "").ok());
    CHECK(w.sessions->transition(t, TaskState::Ready, 1, TaskState::Running, sys, "").ok());
    CHECK(w.sessions->transition(t, TaskState::Running, 2, TaskState::Succeeded, sys, "done").ok());
    const std::string d0 = digest(w.store);
    auto set = roleTaskCardsFor(*w.svc, w.sid);
    CHECK(set.ok());
    const auto groups = groupTaskCards(set.value(), w.svc->snapshot("main").take().envelope.score.sections);
    CHECK(digest(w.store) == d0);
    CHECK(groups.groups.size() == 4);
    CHECK(groups.groups[0].heading == "Whole song");
    CHECK(groups.groups[1].heading == "Chorus, bars 1-2");  // s01 (bars 1-4) starts in the first Chorus
    CHECK(groups.groups[2].heading == "Chorus, bars 3-8");  // s02 (bars 5-8) starts in the second
    CHECK(groups.groups[3].heading == "Other regions");     // s03 (bars 9-12) starts in no section
    std::set<const TaskCard*> seen;
    for (const auto& g : groups.groups) {
        std::size_t lastIndex = 0, done = 0;
        for (const TaskCard* c : g.cards) {
            CHECK(seen.insert(c).second);  // exactly one group
            const std::size_t idx = static_cast<std::size_t>(c - set.value().cards.data());
            CHECK(idx >= lastIndex);  // queue order
            lastIndex = idx;
            if (c->state == TaskState::Succeeded) ++done;
            if (g.heading == "Whole song") CHECK(c->regionScope.song);
        }
        CHECK(g.done == done);
    }
    CHECK(seen.size() == set.value().cards.size());
    for (const TaskCard* c : groups.groups[1].cards) CHECK(c->key.find("@s01") != std::string::npos);
    for (const TaskCard* c : groups.groups[2].cards) CHECK(c->key.find("@s02") != std::string::npos);
    for (const TaskCard* c : groups.groups[3].cards) CHECK(c->key.find("@s03") != std::string::npos);
    CHECK(groups.groups[2].done == 1);
    const std::string text = groups.text();
    CHECK(text.find("Chorus, bars 3-8 (" + std::to_string(groups.groups[2].cards.size()) + " tasks, 1 done)") != std::string::npos);
    CHECK(text.find("  " + groups.groups[0].cards.front()->title()) != std::string::npos);
    CHECK(groupTaskCards(TaskCardSet{}, {}).text() == "No tasks in this session");
    std::printf("task_cards_ext_check: OK (ac02)\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(task_cards_ext_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "ac01") return ac01();
    if (mode == "ac02") return ac02();
    std::fprintf(stderr, "usage: task_cards_ext_check ac01|ac02\n");
    return 2;
}
