// MG-2574 (R8-301, extends MG-585): a declined consent prompt is one announced fallback of the online-offer policy
// (reason consent_declined) from Offered, Accepted and Connected; a repeat adds none; an offline choice is left alone;
// contact stays refused; the fixed texts suggest offline composing and copy no caller text. Qt-free.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/ai/online_offer.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg::ai;

namespace {
bool has(const std::string& s, const char* w) { return s.find(w) != std::string::npos; }
const ProviderTarget kClaude{"claude@api.anthropic.com", ProviderKind::Claude, true};
}  // namespace

MG_TEST_MAIN(online_offer_consent_declined_check) {
    CHECK(fallbackReasonId(FallbackReason::ConsentDeclined) == "consent_declined");
    bool listed = false;
    for (FallbackReason r : kAllFallbackReasons) listed = listed || r == FallbackReason::ConsentDeclined;
    CHECK(listed);

    for (int start = 0; start < 3; ++start) {  // Offered, Accepted, Connected
        OnlineOfferPolicy p;
        if (start >= 1) CHECK(p.accept(kClaude).ok());
        if (start == 2) CHECK(p.connected().ok());
        const auto a = p.fallback(FallbackReason::ConsentDeclined);
        CHECK(a.has_value());
        CHECK(p.mode() == OfferMode::Fallback);
        CHECK(p.choice() != OfferChoice::Offline);  // the AI choice is kept: a decline is not a stored refusal
        CHECK(a->reasonId == "consent_declined");
        CHECK(has(a->message, "Network use was not allowed") && has(a->message, "nothing was sent") && has(a->message, "offline"));
        CHECK(has(a->retryHint, "Continue offline") && has(a->retryHint, "next time"));
        CHECK(!has(a->message, "sk-") && !has(a->retryHint, "sk-"));
        CHECK(start == 0 ? a->provider.empty() : a->provider == kClaude.name);
        CHECK(p.announcements().size() == 1);
        CHECK(!p.fallback(FallbackReason::ConsentDeclined).has_value());  // repeated decline: no second announcement
        CHECK(p.announcements().size() == 1);
        CHECK(!p.mayContact(kClaude, false).allowed && !p.mayContact(kClaude, true).allowed);
        // The person asks for AI again: accepting again is possible; contact then still needs consent.
        CHECK(p.accept(kClaude).ok());
        CHECK(p.mayContact(kClaude, false).code == "offer.consent_missing");
    }
    // Offline by choice: a decline report changes nothing.
    OnlineOfferPolicy off(OfferChoice::Offline);
    CHECK(!off.fallback(FallbackReason::ConsentDeclined).has_value());
    CHECK(off.mode() == OfferMode::Offline && off.announcements().size() == 1);

    std::printf("online_offer_consent_declined_check: OK\n");
    return 0;
}
