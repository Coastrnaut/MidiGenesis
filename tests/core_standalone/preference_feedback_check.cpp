// Qt-free MG-504 preference feedback check (mg_core only; every preset including core-only): the person records
// pairwise choices with optional reasons between three scripted candidates of bass@s01. Refusals (agent, same candidate,
// different tasks, over-long or key-shaped reason, unknown candidate) store nothing; tallies and the local Bradley-Terry
// summary (user provenance, sufficiency label) equal an independent fit; reset retires the task's choices while every
// candidate, version, annotation and the music stay; choices after a reset count again; nothing creates a provider
// attempt and no reason appears in the task's role context; everything survives reopen; read-only refuses changes.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/orchestration/candidate_annotations.h"
#include "midigenesis/orchestration/preference_feedback.h"
#include "midigenesis/orchestration/role_context.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {
std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }
std::string heads(ws::WorkspaceService& song) {
    std::string s;
    for (const auto& b : song.branches().take()) s += b.name + "=" + song.snapshot(b.name).take().token.str() + ";";
    return s;
}
}  // namespace

MG_TEST_MAIN(preference_feedback_check) {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "prefer", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    auto a = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43).take();
    auto b = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 45).take();
    auto c = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 47).take();
    auto x = mgtest::produceCandidate(song, sessions, sid, "bass@s02", "main", 47).take();
    const ws::TaskId task = a.record.task;
    CHECK(saveCandidateAnnotation(song, ids, a.recordHash, {"kept note", true, {"keeper"}}, TaskActor::user(), ws::UtcTime{1700000400000}).ok());
    const std::string headsBefore = heads(song);
    const std::size_t revisions = song.graph().take().size();

    // Refusals store nothing.
    const std::size_t e0 = events(store);
    CHECK(recordPreference(song, ids, {a.recordHash, b.recordHash, PreferenceChoice::First, ""}, TaskActor::agent("bass_specialist"), ws::UtcTime{1})
              .error().code == "orch.preference.not_permitted");
    CHECK(recordPreference(song, ids, {a.recordHash, a.recordHash, PreferenceChoice::First, ""}, TaskActor::user(), ws::UtcTime{1}).error().code ==
          "orch.preference.same");
    CHECK(recordPreference(song, ids, {a.recordHash, x.recordHash, PreferenceChoice::First, ""}, TaskActor::user(), ws::UtcTime{1}).error().code ==
          "orch.preference.task");
    CHECK(recordPreference(song, ids, {a.recordHash, b.recordHash, PreferenceChoice::First, std::string(kMaxPreferenceReasonBytes + 1, 'r')},
                           TaskActor::user(), ws::UtcTime{1}).error().code == "orch.preference.reason");
    CHECK(recordPreference(song, ids, {a.recordHash, b.recordHash, PreferenceChoice::First, "key sk-ant-fake12345678"}, TaskActor::user(),
                           ws::UtcTime{1}).error().code == "orch.preference.reason");
    CHECK(recordPreference(song, ids, {a.recordHash, b.recordHash, PreferenceChoice::First, "two\nlines"}, TaskActor::user(), ws::UtcTime{1})
              .error().code == "orch.preference.reason");
    CHECK(!recordPreference(song, ids, {a.recordHash, std::string(64, 'e'), PreferenceChoice::First, ""}, TaskActor::user(), ws::UtcTime{1}).ok());
    CHECK(resetPreferences(song, ids, task, TaskActor::user(), ws::UtcTime{1}).error().code == "orch.preference.noop");
    CHECK(events(store) == e0);

    // Record choices: a > b, a > c, b ~ c (no preference), c > b.
    auto r1 = recordPreference(song, ids, {a.recordHash, b.recordHash, PreferenceChoice::First, "SECRET-REASON warmer bass"}, TaskActor::user(),
                               ws::UtcTime{1700000401000});
    CHECK(r1.ok() && r1.value().preferred() == a.recordHash && r1.value().task == task);
    CHECK(recordPreference(song, ids, {c.recordHash, a.recordHash, PreferenceChoice::Second, ""}, TaskActor::user(), ws::UtcTime{1700000402000}).ok());
    auto r3 = recordPreference(song, ids, {b.recordHash, c.recordHash, PreferenceChoice::NoPreference, "same to me"}, TaskActor::user(),
                               ws::UtcTime{1700000403000});
    CHECK(r3.ok() && r3.value().preferred().empty());
    CHECK(recordPreference(song, ids, {c.recordHash, b.recordHash, PreferenceChoice::First, ""}, TaskActor::user(), ws::UtcTime{1700000404000}).ok());
    CHECK(activePreferences(song, task).take().size() == 4);

    // Summary: tallies and the Bradley-Terry fit equal an independent fit on the same comparisons.
    auto sum = preferenceSummary(song, task).take();
    CHECK(sum.choices == 4 && sum.tallies.size() == 3);
    CHECK(sum.tallies[0].candidate == a.recordHash && sum.tallies[0].chosen == 2 && sum.tallies[0].notChosen == 0);
    CHECK(sum.tallies[1].candidate == b.recordHash && sum.tallies[1].chosen == 0 && sum.tallies[1].notChosen == 2 && sum.tallies[1].noPreference == 1);
    CHECK(sum.tallies[2].candidate == c.recordHash && sum.tallies[2].chosen == 1 && sum.tallies[2].notChosen == 1 && sum.tallies[2].noPreference == 1);
    std::vector<pref::Comparison> oracle = {{a.recordHash, b.recordHash, 1, "", pref::Provenance::User},
                                            {c.recordHash, a.recordHash, -1, "", pref::Provenance::User},
                                            {b.recordHash, c.recordHash, 0, "", pref::Provenance::User},
                                            {c.recordHash, b.recordHash, 1, "", pref::Provenance::User}};
    auto fit = pref::fitBradleyTerry(oracle).take();
    CHECK(sum.fit.ranking.size() == fit.ranking.size() && sum.fit.ranking.front().id == a.recordHash);
    for (std::size_t i = 0; i < fit.ranking.size(); ++i)
        CHECK(sum.fit.ranking[i].id == fit.ranking[i].id && sum.fit.ranking[i].strength == fit.ranking[i].strength);
    CHECK(sum.fit.userComparisons == 4 && sum.fit.syntheticComparisons == 0 && sum.fit.sufficiency == "insufficient");
    CHECK(sum.text.find("provisional") != std::string::npos && sum.text.find("not a measure of quality") != std::string::npos);

    // Local only: no attempts, reasons never in the role context.
    CHECK(store.read().take()->attemptsForSession(sid).take().empty());
    {
        auto view = sessions.load(sid).take();
        auto ctx = buildTaskContextFor(song, *view.task("bass@s01"));
        CHECK(ctx.ok() && ctx.value().text.find("SECRET-REASON") == std::string::npos && ctx.value().text.find("same to me") == std::string::npos);
    }

    // Reset: choices retired; music, candidates and annotations unchanged.
    const auto aBefore = loadCandidate(song, a.recordHash).take();
    auto reset = resetPreferences(song, ids, task, TaskActor::user(), ws::UtcTime{1700000405000});
    CHECK(reset.ok() && reset.value().retired == 4);
    CHECK(activePreferences(song, task).take().empty());
    CHECK(preferenceSummary(song, task).take().choices == 0);
    CHECK(preferenceResets(song, task).take().size() == 1);
    CHECK(heads(song) == headsBefore && song.graph().take().size() == revisions);
    CHECK(listCandidates(song, task).take().size() == 3);
    auto aAfter = loadCandidate(song, a.recordHash).take();
    CHECK(aAfter.record == aBefore.record && aAfter.patch == aBefore.patch && toJson(aAfter.envelope.score).dump() == toJson(aBefore.envelope.score).dump());
    CHECK(candidateAnnotation(song, a.recordHash).take()->content.note == "kept note");
    CHECK(std::string(kPreferenceResetNotice).find("music are kept") != std::string::npos);
    CHECK(resetPreferences(song, ids, task, TaskActor::user(), ws::UtcTime{2}).error().code == "orch.preference.noop");
    CHECK(resetPreferences(song, ids, task, TaskActor::agent("bass_specialist"), ws::UtcTime{2}).error().code == "orch.preference.not_permitted");
    // Choices after the reset count again; other tasks are untouched by this task's reset.
    CHECK(recordPreference(song, ids, {b.recordHash, a.recordHash, PreferenceChoice::First, ""}, TaskActor::user(), ws::UtcTime{1700000406000}).ok());
    CHECK(activePreferences(song, task).take().size() == 1);

    // Reopen and read-only.
    {
        auto reopened = ws::WorkspaceService::open(store, ids).take();
        auto act = activePreferences(reopened, task).take();
        CHECK(act.size() == 1 && act[0].first == b.recordHash && act[0].choice == PreferenceChoice::First && act[0].at.ms == 1700000406000);
        CHECK(preferenceResets(reopened, task).take().front().retired == 4);
        store.setReadOnly(true);
        auto ro = ws::WorkspaceService::open(store, ids).take();
        CHECK(activePreferences(ro, task).take().size() == 1);
        CHECK(recordPreference(ro, ids, {a.recordHash, b.recordHash, PreferenceChoice::First, ""}, TaskActor::user(), ws::UtcTime{3}).error().code ==
              "ws.service.read_only");
        CHECK(resetPreferences(ro, ids, task, TaskActor::user(), ws::UtcTime{3}).error().code == "ws.service.read_only");
        store.setReadOnly(false);
    }
    // MG-4175 (replaces the MG-504 step that failed every read): a damaged stored choice (unknown choice value) is left
    // out and named; the other choices still count; a reset retires it; a later choice counts again.
    {
        const std::size_t before = activePreferences(song, task).take().size();
        auto tx = store.write().take();
        Json p = Json::object();
        p["schema"] = Json(kPreferenceEventSchema);
        p["first"] = Json(a.recordHash);
        p["second"] = Json(b.recordHash);
        p["choice"] = Json("maybe");
        const auto damagedId = ids.next<ws::IdKind::Event>().take();
        CHECK(tx->appendEvent(ws::EventRecord{damagedId, kPreferenceEvent, task.str(), p.dump(), ws::UtcTime{11}}).ok());
        CHECK(tx->commit().ok());
        auto act = activePreferences(song, task);
        CHECK(act.ok() && act.value().size() == before);
        auto dmg = damagedPreferences(song, task);
        CHECK(dmg.ok() && dmg.value().size() == 1 && dmg.value()[0].id == damagedId.str() && dmg.value()[0].reason == "unknown choice value 'maybe'");
        auto damagedSum = preferenceSummary(song, task);
        CHECK(damagedSum.ok() && damagedSum.value().choices == before && damagedSum.value().damaged.size() == 1);
        CHECK(damagedSum.ok() && damagedSum.value().text.find("1 stored choice(s) could not be read and are left out: " + damagedId.str() + ".") != std::string::npos);
        auto r = resetPreferences(song, ids, task, TaskActor::user(), ws::UtcTime{12});
        CHECK(r.ok() && r.value().retired == before && r.value().retiredDamaged == 1);
        CHECK(damagedPreferences(song, task).take().empty() && activePreferences(song, task).take().empty());
        auto last = preferenceResets(song, task).take().back();
        CHECK(last.retiredDamaged == 1);
        CHECK(recordPreference(song, ids, {a.recordHash, b.recordHash, PreferenceChoice::Second, ""}, TaskActor::user(), ws::UtcTime{13}).ok());
        auto after = preferenceSummary(song, task);
        CHECK(after.ok() && after.value().choices == 1 && after.value().damaged.empty() && after.value().text.find("could not be read") == std::string::npos);
    }
    // MG-4175 T014: the other damage reasons, oldest first, each left out; a long stored value is quoted to 64 bytes.
    {
        auto put = [&](const std::string& payload) -> std::string {  // "" when the store refused it
            const auto id = ids.next<ws::IdKind::Event>().take();
            auto tx = store.write().take();
            if (!tx->appendEvent(ws::EventRecord{id, kPreferenceEvent, task.str(), payload, ws::UtcTime{14}}).ok()) return {};
            if (!tx->commit().ok()) return {};
            return id.str();
        };
        Json other = Json::object();
        other["schema"] = Json("mg.candidate.preference/9");
        Json noSchema = Json::object();
        noSchema["choice"] = Json("first");
        Json longChoice = Json::object();
        longChoice["schema"] = Json(kPreferenceEventSchema);
        longChoice["choice"] = Json(std::string(80, 'x'));
        const std::string i1 = put("{not json"), i2 = put("[1, 2]"), i3 = put(noSchema.dump()), i4 = put(other.dump()), i5 = put(longChoice.dump());
        CHECK(!i1.empty() && !i2.empty() && !i3.empty() && !i4.empty() && !i5.empty());
        auto dmg = damagedPreferences(song, task);
        CHECK(dmg.ok() && dmg.value().size() == 5);
        if (dmg.ok() && dmg.value().size() == 5) {
            const auto& d = dmg.value();
            CHECK(d[0].id == i1 && d[0].reason == "not readable data");
            CHECK(d[1].id == i2 && d[1].reason == "not a choice record");
            CHECK(d[2].id == i3 && d[2].reason == "not a choice record");
            CHECK(d[3].id == i4 && d[3].reason == "format mg.candidate.preference/9 is not readable by this build");
            CHECK(d[4].id == i5 && d[4].reason == "unknown choice value '" + std::string(64, 'x') + "'");
        }
        auto act = activePreferences(song, task);
        CHECK(act.ok() && act.value().size() == 1);  // the choice recorded after the reset still counts
    }
    std::printf("preference_feedback_check: OK\n");
    return 0;
}
