// Qt-free MG-2546 section-level preference check (extends MG-504; contract
// specs/2546-mg-2546-extends-mg-504-preference-feedback/contracts/section-preference.md). Two takes of bass@s01 with
// sections intro, verse and chorus, and a third take made after the chorus was removed from the song. Section choices
// are stored with their section and listed only under it; the whole-take choice is stored byte for byte as MG-504 and
// is the only one the whole-take readers see; refusals (agent, unknown section, a section one take lacks, long label,
// line break) store nothing; the section summary counts only that section and names it; reset retires both kinds; a
// planted reader that ignores the section is caught. Mock-free and offline: nothing is sent anywhere.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/orchestration/preference_feedback.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {
std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }

// The payload of the newest candidate.preference event.
std::string lastPreferencePayload(ws::WorkspaceStore& s) {
    const auto evs = s.read().value()->events(100000).value();
    for (auto it = evs.rbegin(); it != evs.rend(); ++it)
        if (it->kind == kPreferenceEvent) return it->payload;
    return {};
}

// Empty = every record is a whole-take choice (what a whole-take reader may see).
std::string judgeWholeTake(const std::vector<PreferenceRecord>& rs) {
    for (const auto& r : rs)
        if (!r.section.empty()) return "a whole-take reader saw a section choice (" + r.section + ")";
    return {};
}

PreferenceInput in(const std::string& a, const std::string& b, PreferenceChoice c, std::string reason, std::string section) {
    PreferenceInput i;
    i.first = a;
    i.second = b;
    i.choice = c;
    i.reason = std::move(reason);
    i.section = std::move(section);
    return i;
}
}  // namespace

MG_TEST_MAIN(section_preference_check) {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "sections", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    auto a = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43).take();
    auto b = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 45).take();
    const ws::TaskId task = a.record.task;
    // A third take made after the chorus was removed from the song.
    {
        Composition c = song.snapshot("main").take().envelope.score;
        c.sections.pop_back();
        CHECK(person.edit(c, "drop the chorus").ok());
    }
    auto c = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 47).take();
    CHECK(c.record.task == task);
    CHECK(loadCandidate(song, c.recordHash).take().envelope.score.sections.size() == 2);

    // Refusals store nothing.
    const std::size_t e0 = events(store);
    CHECK(recordPreference(song, ids, in(a.recordHash, b.recordHash, PreferenceChoice::First, "", "verse"), TaskActor::agent("bass_specialist"),
                           ws::UtcTime{1}).error().code == "orch.preference.not_permitted");
    CHECK(recordPreference(song, ids, in(a.recordHash, b.recordHash, PreferenceChoice::First, "", "bridge"), TaskActor::user(), ws::UtcTime{1})
              .error().code == "orch.preference.section");
    CHECK(recordPreference(song, ids, in(a.recordHash, c.recordHash, PreferenceChoice::First, "", "chorus"), TaskActor::user(), ws::UtcTime{1})
              .error().code == "orch.preference.section");  // the third take has no chorus
    CHECK(recordPreference(song, ids, in(a.recordHash, b.recordHash, PreferenceChoice::First, "", "Verse"), TaskActor::user(), ws::UtcTime{1})
              .error().code == "orch.preference.section");  // exact label
    CHECK(recordPreference(song, ids, in(a.recordHash, b.recordHash, PreferenceChoice::First, "", std::string(kMaxPreferenceSectionBytes + 1, 'v')),
                           TaskActor::user(), ws::UtcTime{1}).error().code == "orch.preference.section");
    CHECK(recordPreference(song, ids, in(a.recordHash, b.recordHash, PreferenceChoice::First, "", "ver\nse"), TaskActor::user(), ws::UtcTime{1})
              .error().code == "orch.preference.section");
    CHECK(events(store) == e0);

    // Whole-take choice: the MG-504 payload byte for byte.
    auto w = recordPreference(song, ids, in(a.recordHash, b.recordHash, PreferenceChoice::Second, "fuller", ""), TaskActor::user(), ws::UtcTime{1700000401000});
    CHECK(w.ok() && w.value().section.empty());
    {
        Json p = Json::object();
        p["schema"] = Json(kPreferenceEventSchema);
        p["first"] = Json(a.recordHash);
        p["second"] = Json(b.recordHash);
        p["choice"] = Json("second");
        p["reason"] = Json("fuller");
        p["actor"] = Json("user");
        CHECK(lastPreferencePayload(store) == p.dump());
    }
    // Section choices: verse prefers a, chorus prefers b; a reversed pair for the verse is its own choice.
    auto v1 = recordPreference(song, ids, in(a.recordHash, b.recordHash, PreferenceChoice::First, "tighter verse", "verse"), TaskActor::user(),
                               ws::UtcTime{1700000402000});
    CHECK(v1.ok() && v1.value().section == "verse");
    CHECK(Json::parse(lastPreferencePayload(store)).value()["section"].asString() == "verse");
    CHECK(recordPreference(song, ids, in(b.recordHash, a.recordHash, PreferenceChoice::Second, "", "verse"), TaskActor::user(), ws::UtcTime{1700000403000}).ok());
    CHECK(recordPreference(song, ids, in(a.recordHash, b.recordHash, PreferenceChoice::Second, "", "chorus"), TaskActor::user(), ws::UtcTime{1700000404000}).ok());
    CHECK(recordPreference(song, ids, in(a.recordHash, c.recordHash, PreferenceChoice::NoPreference, "", "intro"), TaskActor::user(), ws::UtcTime{1700000405000}).ok());

    // Readers.
    const auto whole = activePreferences(song, task).take();
    CHECK(whole.size() == 1 && judgeWholeTake(whole).empty() && whole[0].preferred() == b.recordHash);
    const auto verse = activeSectionPreferences(song, task, "verse").take();
    CHECK(verse.size() == 2 && verse[0].preferred() == a.recordHash && verse[1].preferred() == a.recordHash);
    CHECK(activeSectionPreferences(song, task, "chorus").take().size() == 1);
    CHECK(activeSectionPreferences(song, task, "bridge").take().empty());
    const auto ws0 = preferenceSummary(song, task).take();
    CHECK(ws0.choices == 1 && ws0.text.find("for section") == std::string::npos);
    const auto vs = preferenceSummary(song, task, {}, "verse").take();
    CHECK(vs.choices == 2 && vs.text.find("for section verse") != std::string::npos);
    CHECK(vs.tallies[0].candidate == a.recordHash && vs.tallies[0].chosen == 2 && vs.tallies[1].notChosen == 2);
    CHECK(!vs.fit.ranking.empty() && vs.fit.ranking.front().id == a.recordHash && vs.fit.userComparisons == 2);
    CHECK(preferenceSummary(song, task, {}, "bridge").take().choices == 0);
    // Planted: a reader that ignores the section sees section choices.
    {
        std::vector<PreferenceRecord> all = whole;
        for (const char* s : {"intro", "verse", "chorus"})
            for (auto& r : activeSectionPreferences(song, task, s).take()) all.push_back(r);
        const std::string v = judgeWholeTake(all);
        std::printf("planted section-blind reader -> %s\n", v.c_str());
        CHECK(!v.empty());
    }

    // Reset retires every kind and counts them; takes unchanged.
    const auto aBefore = loadCandidate(song, a.recordHash).take();
    auto reset = resetPreferences(song, ids, task, TaskActor::user(), ws::UtcTime{1700000406000});
    CHECK(reset.ok() && reset.value().retired == 5);
    CHECK(activePreferences(song, task).take().empty() && activeSectionPreferences(song, task, "verse").take().empty());
    CHECK(loadCandidate(song, a.recordHash).take().envelope.score.tracks.size() == aBefore.envelope.score.tracks.size());
    // Only section choices active: reset is allowed.
    CHECK(recordPreference(song, ids, in(a.recordHash, b.recordHash, PreferenceChoice::First, "", "chorus"), TaskActor::user(), ws::UtcTime{1700000407000}).ok());
    auto reset2 = resetPreferences(song, ids, task, TaskActor::user(), ws::UtcTime{1700000408000});
    CHECK(reset2.ok() && reset2.value().retired == 1);
    CHECK(store.read().take()->attemptsForSession(sid).take().empty());  // nothing sent anywhere

    std::printf("section choices: verse 2, chorus 1, intro 1 apart from 1 whole-take choice; 6 refusals stored nothing; reset retired 5 then 1\n");
    std::printf("section_preference_check: OK\n");
    return 0;
}
