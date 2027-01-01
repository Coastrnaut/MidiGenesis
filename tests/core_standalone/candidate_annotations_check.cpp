// Qt-free MG-503 candidate annotations check (mg_core only; every preset including core-only): three scripted
// candidates of bass@s01 are annotated by the person. Validation table (note size, control characters, key-shaped text,
// tag characters, tag length and count) refuses with nothing stored; tags are normalized; only the person annotates;
// unknown candidates are refused; versions, idempotent repeats and clearing; history; tag and favourite filters; saving
// changes no version, branch head, revision count, candidate record or candidate music, task or proposal; the role
// context of the task never contains annotation text; everything survives reopen; read-only reads but refuses saves;
// a damaged annotation record is reported.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/orchestration/candidate_annotations.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/role_context.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {
std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }
// Branch heads with tokens, as one string.
std::string heads(ws::WorkspaceService& song) {
    std::string s;
    for (const auto& b : song.branches().take()) s += b.name + "=" + song.snapshot(b.name).take().token.str() + ";";
    return s;
}
}  // namespace

MG_TEST_MAIN(candidate_annotations_check) {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "annotate", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    auto c1 = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43).take();
    auto c2 = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 45).take();
    auto c3 = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 47).take();
    const ws::TaskId task = c1.record.task;
    const auto before1 = loadCandidate(song, c1.recordHash).take();
    const std::string headsBefore = heads(song);
    const std::size_t revisionsBefore = song.graph().take().size();
    const std::size_t candidatesBefore = listCandidates(song, task).take().size();

    // Validation table: every invalid input refused, nothing stored.
    const std::size_t e0 = events(store);
    struct Bad {
        AnnotationContent c;
        const char* code;
    };
    const Bad bad[] = {
        {{std::string(kMaxAnnotationNoteBytes + 1, 'a'), false, {}}, "orch.annotation.note"},
        {{"bell\x07", false, {}}, "orch.annotation.note"},
        {{"my key sk-ant-fake12345678", false, {}}, "orch.annotation.note"},
        {{"my keysk-ant-fake12345678", false, {}}, "orch.annotation.note"},
        {{"", false, {""}}, "orch.annotation.tag"},
        {{"", false, {"   "}}, "orch.annotation.tag"},
        {{"", false, {std::string(kMaxAnnotationTagChars + 1, 'x')}}, "orch.annotation.tag"},
        {{"", false, {"dark;er"}}, "orch.annotation.tag"},
        {{"", false, {"caf\xc3\xa9"}}, "orch.annotation.tag"},
    };
    for (const auto& b : bad) {
        auto r = saveCandidateAnnotation(song, ids, c1.recordHash, b.c, TaskActor::user(), ws::UtcTime{1});
        CHECK(!r.ok() && r.error().code == b.code);
    }
    AnnotationContent many;
    for (int i = 0; i < 17; ++i) many.tags.push_back("t" + std::to_string(i));
    CHECK(saveCandidateAnnotation(song, ids, c1.recordHash, many, TaskActor::user(), ws::UtcTime{1}).error().code == "orch.annotation.tags");
    CHECK(saveCandidateAnnotation(song, ids, c1.recordHash, {"ok", true, {}}, TaskActor::agent("bass_specialist"), ws::UtcTime{1}).error().code ==
          "orch.annotation.not_permitted");
    CHECK(saveCandidateAnnotation(song, ids, c1.recordHash, {"ok", true, {}}, TaskActor::systemActor(), ws::UtcTime{1}).error().code ==
          "orch.annotation.not_permitted");
    CHECK(!saveCandidateAnnotation(song, ids, std::string(64, 'e'), {"ok", true, {}}, TaskActor::user(), ws::UtcTime{1}).ok());
    CHECK(clearCandidateAnnotation(song, ids, c1.recordHash, TaskActor::user(), ws::UtcTime{1}).error().code == "orch.annotation.noop");
    CHECK(events(store) == e0);
    // Line breaks and tabs are allowed in notes; a 2000-byte note is accepted.
    CHECK(validatePersonText(std::string(kMaxAnnotationNoteBytes, 'a'), kMaxAnnotationNoteBytes, true, "x").ok());
    CHECK(validatePersonText("a\tb\nc", 100, true, "x").ok());
    CHECK(!validatePersonText("a\nb", 100, false, "x").ok());

    // Save: normalized tags, version 1.
    const std::string note = "Great groove,\ntoo busy in bar 3.";
    auto a1 = saveCandidateAnnotation(song, ids, c1.recordHash, {note, true, {" Keeper", "darker ", "keeper", "Dark-er_2"}}, TaskActor::user(),
                                      ws::UtcTime{1700000100000});
    CHECK(a1.ok() && a1.value().created && a1.value().version == 1 && a1.value().task == task);
    CHECK(a1.value().content.note == note && a1.value().content.favorite);
    CHECK((a1.value().content.tags == std::vector<std::string>{"dark-er_2", "darker", "keeper"}));
    // Identical content again: nothing new.
    const std::size_t e1 = events(store);
    auto again = saveCandidateAnnotation(song, ids, c1.recordHash, {note, true, {"keeper", "DARKER", "dark-er_2"}}, TaskActor::user(), ws::UtcTime{2});
    CHECK(again.ok() && !again.value().created && again.value().version == 1 && events(store) == e1);
    // Other candidates.
    CHECK(saveCandidateAnnotation(song, ids, c2.recordHash, {"", false, {"darker"}}, TaskActor::user(), ws::UtcTime{1700000101000}).ok());
    CHECK(saveCandidateAnnotation(song, ids, c3.recordHash, {"maybe", true, {"brighter"}}, TaskActor::user(), ws::UtcTime{1700000102000}).ok());
    // Edit c1: version 2.
    auto a2 = saveCandidateAnnotation(song, ids, c1.recordHash, {"Keep this one.", true, {"keeper"}}, TaskActor::user(), ws::UtcTime{1700000103000});
    CHECK(a2.ok() && a2.value().version == 2);
    CHECK(candidateAnnotation(song, c1.recordHash).take()->content.note == "Keep this one.");
    auto hist = annotationHistory(song, c1.recordHash).take();
    CHECK(hist.size() == 2 && hist[0].content.note == note && hist[1].version == 2);

    // Filters.
    CHECK((candidatesWithTag(song, task, "darker").take() == std::vector<std::string>{c2.recordHash}));
    CHECK((candidatesWithTag(song, task, " KEEPER ").take() == std::vector<std::string>{c1.recordHash}));
    CHECK(candidatesWithTag(song, task, "none").take().empty());
    CHECK((favoriteCandidates(song, task).take() == std::vector<std::string>{c1.recordHash, c3.recordHash}));
    CHECK(taskAnnotations(song, task).take().size() == 3);

    // Clear c3: empty latest version, no longer listed.
    auto cl = clearCandidateAnnotation(song, ids, c3.recordHash, TaskActor::user(), ws::UtcTime{1700000104000});
    CHECK(cl.ok() && cl.value().content.empty() && cl.value().version == 2);
    CHECK((favoriteCandidates(song, task).take() == std::vector<std::string>{c1.recordHash}));
    CHECK(taskAnnotations(song, task).take().size() == 2);
    CHECK(annotationHistory(song, c3.recordHash).take().size() == 2);
    CHECK(std::string(kAnnotationHistoryNotice).find("history") != std::string::npos);

    // Nothing musical changed.
    CHECK(heads(song) == headsBefore);
    CHECK(song.graph().take().size() == revisionsBefore);
    CHECK(listCandidates(song, task).take().size() == candidatesBefore);
    auto after1 = loadCandidate(song, c1.recordHash).take();
    CHECK(after1.record == before1.record && after1.patch == before1.patch);
    CHECK(toJson(after1.envelope.score).dump() == toJson(before1.envelope.score).dump());
    CHECK(store.read().take()->attemptsForSession(sid).take().empty());

    // The role context of the task never contains annotation text.
    {
        auto view = sessions.load(sid).take();
        const auto* t = view.task("bass@s01");
        CHECK(t);
        auto ctx = buildTaskContextFor(song, *t);
        CHECK(ctx.ok());
        for (const char* s : {"Keep this one", "too busy in bar 3", "dark-er_2", "brighter", "keeper"}) CHECK(ctx.value().text.find(s) == std::string::npos);
    }

    // Reopen and read-only.
    {
        auto reopened = ws::WorkspaceService::open(store, ids).take();
        auto h = annotationHistory(reopened, c1.recordHash).take();
        CHECK(h.size() == 2 && h[1].content.note == "Keep this one." && h[1].event == a2.value().event && h[1].at.ms == 1700000103000);
        CHECK(taskAnnotations(reopened, task).take().size() == 2);
        store.setReadOnly(true);
        auto ro = ws::WorkspaceService::open(store, ids).take();
        CHECK(candidateAnnotation(ro, c1.recordHash).take()->version == 2);
        CHECK(saveCandidateAnnotation(ro, ids, c1.recordHash, {"x", false, {}}, TaskActor::user(), ws::UtcTime{9}).error().code == "ws.service.read_only");
        store.setReadOnly(false);
    }

    // A damaged annotation record (event naming a missing blob) is reported, not hidden.
    {
        auto tx = store.write().take();
        Json p = Json::object();
        p["schema"] = Json(kAnnotationEventSchema);
        p["candidate"] = Json(c2.recordHash);
        p["annotation"] = Json(std::string(64, '0'));
        p["version"] = Json(2);
        CHECK(tx->appendEvent(ws::EventRecord{ids.next<ws::IdKind::Event>().take(), kAnnotationEvent, task.str(), p.dump(), ws::UtcTime{10}}).ok());
        CHECK(tx->commit().ok());
        CHECK(annotationHistory(song, c2.recordHash).error().code == "orch.annotation.record");
    }
    std::printf("candidate_annotations_check: OK\n");
    return 0;
}
