// MG-828 (R6-252), RP-178 F1-02: Qt-free check of OnlineOfferPolicy::snapshot()/withdraw(). Links only mg_core; runs in
// every preset including core-only. A cancelled connection journey returns the session to exactly the state recorded
// at its start (mode, stored choice, provider) without an announcement; withdraw is refused once the journey connected
// or fell back (those have their own outcome) and for an inconsistent snapshot.
//   US3-1 offered -> accept -> withdraw = offered, no provider, previous choice, no announcement
//   US3-2 offline, fallback and connected starting states are restored; announcement count unchanged
//   US3-3 two acceptances in one journey (local search, then Claude) -> the state before the first returns
//   US3-4 connected or fell back after the snapshot -> offer.not_accepted, nothing changes
//   US3-5 snapshot accepted/connected without a provider -> offer.invalid_snapshot, nothing changes
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/ai/online_offer.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg::ai;
using mg::Status;

namespace {
const ProviderTarget kClaude{"claude@api.anthropic.com", ProviderKind::Claude, true};
const ProviderTarget kLocalSearch{"openai-compatible@127.0.0.1", ProviderKind::LocalCompatible, false};
const ProviderTarget kLocal{"openai-compatible@127.0.0.1:1234", ProviderKind::LocalCompatible, false};

bool sameSnapshot(const OfferSnapshot& a, const OfferSnapshot& b) {
    if (a.mode != b.mode || a.choice != b.choice || a.target.has_value() != b.target.has_value()) return false;
    return !a.target || sameTarget(*a.target, *b.target);
}

int offeredRestored() {  // US3-1
    for (OfferChoice stored : {OfferChoice::Undecided, OfferChoice::Ai}) {
        OnlineOfferPolicy p(stored);
        const OfferSnapshot before = p.snapshot();
        CHECK(before.mode == OfferMode::Offered && !before.target);
        const size_t n = p.announcements().size();
        CHECK(p.accept(kClaude).ok());
        CHECK(p.mode() == OfferMode::Accepted);
        const Status st = p.withdraw(before);
        CHECK(st.ok());
        CHECK(p.mode() == OfferMode::Offered);
        CHECK(!p.target());
        CHECK(p.choice() == stored);
        CHECK(p.announcements().size() == n);
        CHECK(sameSnapshot(p.snapshot(), before));
        // Contact is refused again, as before the journey.
        CHECK(!p.mayContact(kClaude, true).allowed);
        CHECK(p.mayContact(kClaude, true).code == "offer.not_accepted");
        CHECK(p.stateLine().find("mode=offered") != std::string::npos);
    }
    return 0;
}

int otherStartsRestored() {  // US3-2
    {  // offline (stored offline: one stored_offline announcement already made)
        OnlineOfferPolicy p(OfferChoice::Offline);
        const OfferSnapshot before = p.snapshot();
        const size_t n = p.announcements().size();
        CHECK(n == 1);
        CHECK(p.accept(kClaude).ok());
        CHECK(p.withdraw(before).ok());
        CHECK(p.mode() == OfferMode::Offline && p.choice() == OfferChoice::Offline && !p.target());
        CHECK(p.announcements().size() == n);
    }
    {  // fallback after a failed connect
        OnlineOfferPolicy p;
        CHECK(p.accept(kClaude).ok());
        CHECK(p.fallback(FallbackReason::ConnectionFailed).has_value());
        const OfferSnapshot before = p.snapshot();
        const size_t n = p.announcements().size();
        CHECK(p.accept(kLocal).ok());
        CHECK(p.withdraw(before).ok());
        CHECK(sameSnapshot(p.snapshot(), before));
        CHECK(p.mode() == OfferMode::Fallback && p.target() && sameTarget(*p.target(), kClaude));
        CHECK(p.announcements().size() == n);
    }
    {  // connected (File > Connect AI while connected), then a cancelled journey to another provider
        OnlineOfferPolicy p;
        CHECK(p.accept(kLocal).ok());
        CHECK(p.connected().ok());
        const OfferSnapshot before = p.snapshot();
        const size_t n = p.announcements().size();
        CHECK(p.accept(kClaude).ok());
        CHECK(p.withdraw(before).ok());
        CHECK(p.mode() == OfferMode::Connected && p.target() && sameTarget(*p.target(), kLocal));
        CHECK(p.choice() == OfferChoice::Ai);
        CHECK(p.announcements().size() == n);
        CHECK(p.mayContact(kLocal, true).allowed);
        CHECK(!p.mayContact(kClaude, true).allowed);
    }
    {  // accepted before the journey (an earlier route acceptance): stays accepted for the earlier provider
        OnlineOfferPolicy p;
        CHECK(p.accept(kClaude).ok());
        const OfferSnapshot before = p.snapshot();
        CHECK(p.accept(kLocalSearch).ok());
        CHECK(p.withdraw(before).ok());
        CHECK(p.mode() == OfferMode::Accepted && p.target() && sameTarget(*p.target(), kClaude));
    }
    return 0;
}

int twoAcceptancesOneJourney() {  // US3-3
    OnlineOfferPolicy p;
    const OfferSnapshot before = p.snapshot();
    CHECK(p.accept(kLocalSearch).ok());  // the journey looks for a local model first
    CHECK(p.accept(kClaude).ok());       // then opens the Claude step
    CHECK(p.withdraw(before).ok());
    CHECK(p.mode() == OfferMode::Offered && !p.target() && p.choice() == OfferChoice::Undecided);
    CHECK(p.announcements().empty());
    return 0;
}

int refusedAfterOutcome() {  // US3-4
    {
        OnlineOfferPolicy p;
        const OfferSnapshot before = p.snapshot();
        CHECK(p.accept(kClaude).ok());
        CHECK(p.connected().ok());
        const OfferSnapshot now = p.snapshot();
        const Status st = p.withdraw(before);
        CHECK(!st.ok());
        CHECK(st.error().code == "offer.not_accepted");
        CHECK(sameSnapshot(p.snapshot(), now));
    }
    {
        OnlineOfferPolicy p;
        const OfferSnapshot before = p.snapshot();
        CHECK(p.accept(kClaude).ok());
        CHECK(p.fallback(FallbackReason::ProviderRefused).has_value());
        const OfferSnapshot now = p.snapshot();
        const size_t n = p.announcements().size();
        const Status st = p.withdraw(before);
        CHECK(!st.ok() && st.error().code == "offer.not_accepted");
        CHECK(sameSnapshot(p.snapshot(), now) && p.announcements().size() == n);
    }
    {  // nothing to withdraw: offered and offline
        OnlineOfferPolicy p;
        const Status st = p.withdraw(p.snapshot());
        CHECK(!st.ok() && st.error().code == "offer.not_accepted");
        OnlineOfferPolicy q(OfferChoice::Offline);
        const Status st2 = q.withdraw(q.snapshot());
        CHECK(!st2.ok() && st2.error().code == "offer.not_accepted");
        CHECK(q.mode() == OfferMode::Offline);
    }
    return 0;
}

int invalidSnapshot() {  // US3-5
    for (OfferMode m : {OfferMode::Accepted, OfferMode::Connected}) {
        OnlineOfferPolicy p;
        CHECK(p.accept(kClaude).ok());
        const OfferSnapshot now = p.snapshot();
        OfferSnapshot bad;
        bad.mode = m;
        bad.choice = OfferChoice::Ai;
        const Status st = p.withdraw(bad);
        CHECK(!st.ok());
        CHECK(st.error().code == "offer.invalid_snapshot");
        CHECK(sameSnapshot(p.snapshot(), now));
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN(r6_online_offer_withdraw_check) {
    struct Part { const char* name; int (*fn)(); };
    const Part parts[] = {{"US3-1 offered restored", offeredRestored},
                          {"US3-2 offline/fallback/connected/accepted restored", otherStartsRestored},
                          {"US3-3 two acceptances in one journey", twoAcceptancesOneJourney},
                          {"US3-4 refused after connect or fallback", refusedAfterOutcome},
                          {"US3-5 invalid snapshot refused", invalidSnapshot}};
    int failed = 0;
    for (const auto& p : parts) {
        const int rc = p.fn();
        std::printf("[%s] %s\n", rc ? "FAIL" : "ok", p.name);
        failed += rc;
    }
    if (failed) {
        std::printf("r6_online_offer_withdraw_check: FAILED (%d parts)\n", failed);
        return 1;
    }
    std::printf("r6_online_offer_withdraw_check: OK (5 parts)\n");
    return 0;
}
