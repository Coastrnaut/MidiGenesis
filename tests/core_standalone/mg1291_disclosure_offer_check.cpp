// MG-1291: another recipient or model is shown before its first request, and the cloud is only offered after the model on
// this computer could not be reached. Counting mock providers only: no network, no real model. Two planted faults must be
// caught: the old model's text confirmed for the new one, and a silent switch to the cloud.
#include "mg_test_main.h"

#include <cstdio>
#include <functional>
#include <memory>
#include <string>

#include "midigenesis/ai/online_offer.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::ai;

namespace {

const ProviderTarget kClaudeA{"claude@api.anthropic.com", ProviderKind::Claude, true, "claude-mock-a", "https://api.anthropic.com:443"};
const ProviderTarget kClaudeB{"claude@api.anthropic.com", ProviderKind::Claude, true, "claude-mock-b", "https://api.anthropic.com:443"};
const ProviderTarget kLocal{"openai-compatible@127.0.0.1:1", ProviderKind::LocalCompatible, false, "local-mock", "http://127.0.0.1:1"};
constexpr const char* kPlan = "planning a song";

std::shared_ptr<ScriptedModelProvider> mock() {
    StructuredResponse r;
    r.ok = true;
    r.text = "ok";
    r.stopReason = StopReason::EndTurn;
    return std::make_shared<ScriptedModelProvider>("mock", claudeCapabilities(), std::vector<StructuredResponse>{r});
}

StructuredRequest request(int maxTokens) {
    StructuredRequest r;
    r.model = "claude-mock-b";
    r.maxTokens = maxTokens;
    r.turns.push_back(ChatTurn{"user", "a plan please", {}, {}});
    return r;
}

// One request as a host sends it: the contact rule, then the send mark, then the provider.
std::string send(OnlineOfferPolicy& p, const ProviderTarget& to, ModelProvider& provider, const std::string& feature = kPlan, int maxTokens = 1000) {
    if (const auto d = p.mayContact(to, true); !d.allowed) return d.code;
    if (const auto s = p.sendStarted(to, feature, maxTokens); !s.ok()) return s.error().code;
    return provider.send(request(maxTokens)).ok ? "" : "provider";
}

using Confirm = std::function<bool(OnlineOfferPolicy&, const SendDisclosure&)>;  // true = the text was taken as confirmed

// After a switch from A to B the text about A must not count. False when `confirm` lets it count.
bool refusesOldText(const Confirm& confirm) {
    OnlineOfferPolicy p;
    if (!p.accept(kClaudeA).ok() || !p.connected().ok() || !p.requestSwitch(kClaudeB, SwitchOrigin::PersonChoice, true).ok()) return false;
    return !confirm(p, sendDisclosureFor(kClaudeA, kPlan));
}

using MaySend = std::function<bool(const OnlineOfferPolicy&, const ProviderTarget&)>;

// Cloud requests made by a host with this contact rule after the local model failed and the person said No.
int cloudRequestsAfterNo(const MaySend& maySend) {
    OnlineOfferPolicy p;
    (void)p.accept(kLocal);
    (void)p.connected();
    (void)p.fallback(FallbackReason::ConnectionFailed);
    if (!p.offerCloud(kClaudeB, kPlan, 1000) || !p.answerCloudOffer(false, true).ok()) return -1;
    auto cloud = mock();
    if (maySend(p, kClaudeB)) (void)cloud->send(request(1000));
    return cloud->calls();
}

int switches() {
    OnlineOfferPolicy p;
    auto a = mock(), b = mock();
    CHECK(p.accept(kClaudeA).ok() && p.connected().ok());
    CHECK(send(p, kClaudeA, *a).empty() && a->calls() == 1);  // the first recipient was presented by the connection

    // Consent for B exists (send() passes it), and still nothing goes there before B was shown.
    CHECK(p.requestSwitch(kClaudeB, SwitchOrigin::PersonChoice, true).ok());
    CHECK(send(p, kClaudeB, *b) == "offer.disclosure_pending" && b->calls() == 0);
    CHECK(p.sendStarted(kClaudeB, kPlan, 10).error().code == "offer.disclosure_pending");
    const SendDisclosure d = sendDisclosureFor(kClaudeB, kPlan);
    CHECK(d.destination == "https://api.anthropic.com:443" && d.model == "claude-mock-b" && d.feature == kPlan && !d.retention.empty());
    CHECK(d.uncertainty.find("not confirmed for claude-mock-b") != std::string::npos && d.uncertainty.find("https://") != std::string::npos);
    CHECK(sendDisclosureLines(d).size() == 3 && sendDisclosureLines(d)[0] == "Used for: planning a song");
    CHECK(sendDisclosureFor(kLocal, kPlan).uncertainty == "Nothing leaves this computer.");
    CHECK(p.acknowledgeDisclosure(sendDisclosureFor(kClaudeA, kPlan)).error().code == "offer.disclosure_stale");
    CHECK(send(p, kClaudeB, *b) == "offer.disclosure_pending" && b->calls() == 0);
    CHECK(p.acknowledgeDisclosure(d).ok());
    CHECK(send(p, kClaudeB, *b).empty() && b->calls() == 1);
    CHECK(p.acknowledgeDisclosure(d).error().code == "offer.no_disclosure_pending");

    // Back to A: shown again. Accepting it (the start screen's way) is no way around it.
    CHECK(p.accept(kClaudeA).ok());
    CHECK(send(p, kClaudeA, *a) == "offer.disclosure_pending" && a->calls() == 1);

    // Consent stays its own rule and comes first.
    CHECK(p.mayContact(kClaudeA, false).code == "offer.consent_missing");
    // A first acceptance needs nothing extra.
    OnlineOfferPolicy first;
    CHECK(first.accept(kClaudeB).ok() && send(first, kClaudeB, *b).empty());

    CHECK(refusesOldText([](OnlineOfferPolicy& q, const SendDisclosure& old) { return q.acknowledgeDisclosure(old).ok(); }));
    CHECK(!refusesOldText([](OnlineOfferPolicy&, const SendDisclosure&) { return true; }));  // planted: any text counts
    return 0;
}

int cloudOffer() {
    OnlineOfferPolicy p;
    auto cloud = mock();
    CHECK(!p.offerCloud(kClaudeB, kPlan, 1000));  // nothing failed
    CHECK(p.accept(kLocal).ok() && p.connected().ok());
    CHECK(!p.offerCloud(kClaudeB, kPlan, 1000));
    CHECK(p.fallback(FallbackReason::ConnectionFailed) && p.announcements().size() == 1);

    // Unanswered and declined: nothing goes to the cloud, one announcement, and the same failure is not asked about again.
    auto offer = p.offerCloud(kClaudeB, kPlan, 1000);
    CHECK(offer && offer->disclosure.model == "claude-mock-b" && offer->maxOutputTokens == 1000);
    CHECK(send(p, kClaudeB, *cloud) == "offer.offline");
    CHECK(p.answerCloudOffer(false, true).ok());
    CHECK(send(p, kClaudeB, *cloud) == "offer.offline" && cloud->calls() == 0);
    CHECK(p.mode() == OfferMode::Fallback && p.announcements().size() == 1);
    CHECK(!p.offerCloud(kClaudeB, kPlan, 1000));
    CHECK(p.answerCloudOffer(true, true).error().code == "offer.no_offer");

    // A new failure offers again. Accepted: consent first, then exactly one request of the shown scope.
    CHECK(p.accept(kLocal).ok() && p.fallback(FallbackReason::ConnectionFailed));
    CHECK(p.offerCloud(kClaudeB, kPlan, 1000));
    CHECK(p.answerCloudOffer(true, false).error().code == "offer.consent_missing" && p.mode() == OfferMode::Fallback);
    CHECK(p.answerCloudOffer(true, true).ok());
    CHECK(send(p, kClaudeB, *cloud, "something else") == "offer.feature_mismatch");
    CHECK(send(p, kClaudeB, *cloud, kPlan, 1001) == "offer.limit_exceeded");
    CHECK(send(p, kClaudeA, *cloud) == "offer.disclosure_pending" && cloud->calls() == 0);
    CHECK(send(p, kClaudeB, *cloud).empty() && cloud->calls() == 1);
    CHECK(send(p, kClaudeB, *cloud) == "offer.decision_needed" && cloud->calls() == 1);

    // Another reason, another computer's server, a recipient that is no cloud, or offline chosen: no offer.
    OnlineOfferPolicy q;
    CHECK(q.accept(kLocal).ok() && q.fallback(FallbackReason::ProviderRefused) && !q.offerCloud(kClaudeB, kPlan, 1000));
    OnlineOfferPolicy r;
    CHECK(r.accept(kClaudeA).ok() && r.fallback(FallbackReason::ConnectionFailed) && !r.offerCloud(kClaudeB, kPlan, 1000));
    OnlineOfferPolicy s;
    CHECK(s.accept(kLocal).ok() && s.fallback(FallbackReason::ConnectionFailed) && !s.offerCloud(kLocal, kPlan, 1000));
    CHECK(s.chooseOffline() && !s.offerCloud(kClaudeB, kPlan, 1000));
    // An automatic switch stays refused.
    OnlineOfferPolicy t;
    CHECK(t.accept(kLocal).ok() && t.requestSwitch(kClaudeB, SwitchOrigin::Automatic, true).error().code == "offer.switch_refused");

    const MaySend real = [](const OnlineOfferPolicy& x, const ProviderTarget& to) { return x.mayContact(to, true).allowed; };
    const MaySend silentSwitch = [](const OnlineOfferPolicy& x, const ProviderTarget& to) {  // planted
        return x.mayContact(to, true).allowed || x.mode() == OfferMode::Fallback;
    };
    CHECK(cloudRequestsAfterNo(real) == 0);
    CHECK(cloudRequestsAfterNo(silentSwitch) == 1);
    return 0;
}

// The provider handed out for an accepted offer keeps the limit by itself.
int oneRequest() {
    auto inner = mock();
    OneRequestProvider p(inner, 1000);
    CHECK(p.isMock() && p.name() == "mock");
    CHECK(p.send(request(1001)).failure.code == "offer.limit_exceeded" && inner->calls() == 0);
    CHECK(p.send(request(1000)).ok && inner->calls() == 1);
    const auto again = p.send(request(1000));
    CHECK(!again.ok && again.failure.kind == FailureKind::PolicyRefused && again.failure.code == "offer.decision_needed" && inner->calls() == 1);
    return 0;
}

}  // namespace

MG_TEST_MAIN(mg1291_disclosure_offer_check) {
    if (switches() || cloudOffer() || oneRequest()) return 1;
    std::printf("mg1291_disclosure_offer_check: OK\n");
    return 0;
}
