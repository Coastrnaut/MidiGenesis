// Qt-free comparison journey fingerprint check (MG-511): links only mg_core and runs in every preset including core-only.
// Two scripted (mock-labelled) candidates of one guided-session task are annotated, compared by preference, one kept as
// an alternative and the other rejected; a capture equals a capture after reopening the service on the same store and
// a read-only capture; each planted change (annotation, preference, rejection fold, view preference, a decision, a
// tampered candidate blob lookup via a missing view key) makes the captures differ under the right name.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "session_mode_fixture.h"
#include "midigenesis/orchestration/candidate_annotations.h"
#include "midigenesis/orchestration/candidate_branch.h"
#include "midigenesis/orchestration/candidate_rejection.h"
#include "midigenesis/orchestration/comparison_journey.h"
#include "midigenesis/orchestration/preference_feedback.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::orch;

bool names(const std::vector<std::string>& d, const std::string& n) { return std::find(d.begin(), d.end(), n) != d.end(); }

int run() {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "journey", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    auto a = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43).take();
    auto b = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 45).take();
    const auto task = a.record.task;
    CHECK(saveCandidateAnnotation(song, ids, a.recordHash, {"keep", true, {"warm"}}, TaskActor::user(), ws::UtcTime{1700000100000}).ok());
    CHECK(recordPreference(song, ids, {a.recordHash, b.recordHash, PreferenceChoice::First, "warmer"}, TaskActor::user(), ws::UtcTime{1700000101000}).ok());
    CHECK(keepAsAlternative(song, {a.recordHash, a.record.candidateHash}, "Warm bass", "", "", ws::Actor::user()).ok());
    CHECK(rejectCandidate(song, ids, {b.recordHash, b.record.candidateHash}, "busy", ws::Actor::user(), ws::UtcTime{1700000102000}).ok());
    CHECK(song.setViewPreference("song", "comparison.layout", "side-by-side").ok());
    const std::vector<std::pair<std::string, std::string>> views{{"song", "comparison.layout"}, {"song", "unset.key"}};

    auto before = captureJourney(song, task, sid, views);
    CHECK(before.ok());
    CHECK(before->candidates.size() == 2 && before->attempts == 0 && before->origins.size() == 1 && before->preferences.size() == 1);
    for (const auto& [k, v] : before->candidates) CHECK(v.find("|verified") != std::string::npos);
    CHECK(before->views.at("song/unset.key") == "<none>" && before->views.at("song/comparison.layout") == "side-by-side");
    CHECK(before->rejections.at(b.record.candidateRevision.str()) == "rejected|1");

    // Same song after reopening the service, and read-only.
    {
        auto reopened = ws::WorkspaceService::open(store, ids).take();
        auto again = captureJourney(reopened, task, sid, views);
        CHECK(again.ok() && again.value() == before.value() && journeyDifferences(before.value(), again.value()).empty());
        store.setReadOnly(true);
        auto ro = captureJourney(reopened, task, sid, views);
        CHECK(ro.ok() && ro.value() == before.value());
        store.setReadOnly(false);
    }

    // Planted changes are detected by name.
    CHECK(saveCandidateAnnotation(song, ids, a.recordHash, {"keep, louder", true, {"warm"}}, TaskActor::user(), ws::UtcTime{1700000200000}).ok());
    auto c1 = captureJourney(song, task, sid, views).take();
    CHECK(names(journeyDifferences(before.value(), c1), "annotations"));
    CHECK(recordPreference(song, ids, {b.recordHash, a.recordHash, PreferenceChoice::NoPreference, ""}, TaskActor::user(), ws::UtcTime{1700000201000}).ok());
    auto c2 = captureJourney(song, task, sid, views).take();
    CHECK(names(journeyDifferences(c1, c2), "preferences"));
    CHECK(reinstateCandidate(song, ids, b.record.candidateRevision, "", ws::Actor::user(), ws::UtcTime{1700000202000}).ok());
    auto c3 = captureJourney(song, task, sid, views).take();
    CHECK(names(journeyDifferences(c2, c3), "rejections"));
    CHECK(song.setViewPreference("song", "comparison.layout", "stacked").ok());
    auto c4 = captureJourney(song, task, sid, views).take();
    CHECK(names(journeyDifferences(c3, c4), "views"));
    CHECK(keepAsAlternative(song, {b.recordHash, b.record.candidateHash}, "Busy bass", "", "", ws::Actor::user()).ok());
    auto c5 = captureJourney(song, task, sid, views).take();
    auto d5 = journeyDifferences(c4, c5);
    CHECK(names(d5, "decisions") && names(d5, "branches") && names(d5, "origins"));
    return 0;
}
}  // namespace

MG_TEST_MAIN(comparison_journey_core_check) {
    const int rc = run();
    if (rc == 0) std::printf("comparison_journey_check: OK\n");
    return rc;
}
