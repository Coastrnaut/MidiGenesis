// Qt-free guided tour check (MG-603): links only mg_core; runs in every preset including core-only.
// - state codec: empty and "not_seen" are NotSeen, the three answers round-trip, anything else reads as Declined;
// - offer rule: only NotSeen and not a smoke run; transitions after the start screen and after the tour;
// - steps: seven in the brief's order with title, text (<= 60 words), keys and a panel reference anchor;
// - navigation: Back is a no-op on step 1, Next walks to step 7 and finishes there, position text in words.
#include "mg_test_main.h"
#include <cstdio>
#include <set>
#include <string>

#include "midigenesis/shell/guided_tour.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg::shell;

namespace {
int codec() {
    static_assert(kTourStateKey == "ui/guidedTour/state");
    static_assert(kTourStepCount == 7 && kMaxTourStepWords == 60);
    CHECK(parseTourState("") == TourState::NotSeen);
    CHECK(parseTourState("not_seen") == TourState::NotSeen);
    CHECK(parseTourState("declined") == TourState::Declined);
    CHECK(parseTourState("skipped") == TourState::Skipped);
    CHECK(parseTourState("completed") == TourState::Completed);
    for (const char* v : {"Skipped", "done", " completed", "completed ", "0", "true", "not seen"}) CHECK(parseTourState(v) == TourState::Declined);
    for (TourState s : {TourState::NotSeen, TourState::Declined, TourState::Skipped, TourState::Completed})
        CHECK(parseTourState(tourStateText(s)) == s);
    CHECK(tourStateText(TourState::NotSeen) == "not_seen");
    CHECK(tourStateText(TourState::Completed) == "completed");
    return 0;
}

int rules() {
    int offered = 0;
    for (TourState s : {TourState::NotSeen, TourState::Declined, TourState::Skipped, TourState::Completed})
        for (bool smoke : {false, true}) offered += shouldOfferTour(s, smoke) ? 1 : 0;
    CHECK(offered == 1);
    CHECK(shouldOfferTour(TourState::NotSeen, false));
    CHECK(stateAfterStartScreen(TourState::NotSeen, false) == TourState::Declined);
    CHECK(stateAfterStartScreen(TourState::NotSeen, true) == TourState::NotSeen);
    for (TourState s : {TourState::Declined, TourState::Skipped, TourState::Completed}) {
        CHECK(stateAfterStartScreen(s, false) == s);
        CHECK(stateAfterStartScreen(s, true) == s);
        CHECK(!shouldOfferTour(s, false));
    }
    CHECK(stateAfterTour(true) == TourState::Completed);
    CHECK(stateAfterTour(false) == TourState::Skipped);
    // Every end of the tour leaves a state that never offers again.
    CHECK(!shouldOfferTour(stateAfterTour(true), false) && !shouldOfferTour(stateAfterTour(false), false));
    return 0;
}

int steps() {
    const auto& s = tourSteps();
    CHECK(s.size() == kTourStepCount);
    const char* order[] = {"start", "compose_ai", "connect", "generate", "edit", "panels", "review"};
    std::set<std::string> ids, refs;
    for (std::size_t i = 0; i < s.size(); ++i) {
        CHECK(s[i].id == order[i]);
        CHECK(!s[i].title.empty() && !s[i].text.empty() && !s[i].keys.empty());
        CHECK(wordCount(s[i].text) > 0 && wordCount(s[i].text) <= kMaxTourStepWords);
        CHECK(s[i].reference.rfind("ref-", 0) == 0);
        ids.insert(s[i].id);
        refs.insert(s[i].reference);
    }
    CHECK(ids.size() == kTourStepCount && refs.size() == kTourStepCount);
    // The brief's content: AI first, the paste-a-key connect with the local alternative, the Panels tab and Review.
    CHECK(s[1].title.find("Compose with AI") != std::string::npos);
    CHECK(s[2].text.find("key") != std::string::npos && s[2].text.find("LM Studio") != std::string::npos);
    CHECK(s[5].title.find("Panels") != std::string::npos);
    CHECK(s[6].title.find("Review") != std::string::npos);
    CHECK(wordCount("") == 0 && wordCount("  one  two\tthree\n") == 3);
    return 0;
}

int navigation() {
    CHECK(tourPositionText(0) == "Step 1 of 7");
    CHECK(tourPositionText(6) == "Step 7 of 7");
    TourSession t;
    CHECK(t.atFirst() && !t.atLast() && !t.finished() && t.index() == 0);
    t.back();
    CHECK(t.index() == 0);
    for (std::size_t i = 1; i < kTourStepCount; ++i) {
        CHECK(!t.next());
        CHECK(t.index() == i);
    }
    CHECK(t.atLast() && !t.finished());
    t.back();
    CHECK(t.index() == kTourStepCount - 2);
    CHECK(!t.next());
    CHECK(t.next());  // Finish on the last step
    CHECK(t.finished() && t.index() == kTourStepCount - 1);
    CHECK(!t.next());  // no effect once finished
    CHECK(t.step().id == "review");
    return 0;
}
}  // namespace

MG_TEST_MAIN(shell_guided_tour_check) {
    if (codec() || rules() || steps() || navigation()) return 1;
    std::printf("shell_guided_tour_check: OK\n");
    return 0;
}
