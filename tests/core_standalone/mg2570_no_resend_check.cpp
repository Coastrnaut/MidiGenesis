// MG-2570 (R8-297, extends MG-559): the plan request never sends a failed provider call again. For a timeout, a dropped
// connection, a server error, a 401, a 403 and a rate limit the scripted provider is called exactly once (attempt limit
// 3 and 1), the plan falls back offline with the announcement naming the failure and "not resent"; a reply that arrived
// but is not a valid plan is still repaired (bounded). Planted fault: the pre-change loop (re-request after a provider
// error) is refused by the same assertions. Registered as backlog.r8_297.ac01 (tests/privacy_provider.cmake).
// Scripted providers only: no network, no spend. Qt-free.
#include "mg_test_main.h"
#include <cstdio>
#include <algorithm>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/ai/provider.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::ai;

namespace {
const char* kGoodPlan = R"({"title":"Night Drive","genre":"synthwave","tempo":100,"key":{"tonic":4,"scale":"minor"},
 "meter":[4,4],"mood":"nostalgic","themes":["rising arpeggio"],
 "sections":[{"label":"intro","type":"intro","bars":8,"energy":0.3},{"label":"verse1","type":"verse","bars":16,"energy":0.5},
             {"label":"chorus1","type":"chorus","bars":16,"energy":0.85},{"label":"outro","type":"outro","bars":8,"energy":0.25}],
 "tracks":[{"role":"drums","engine":"drums_rock"},{"role":"bass","engine":"bass_octave"},{"role":"lead","engine":"contour_wave"}]})";

// One scripted step: a failure, or a reply text.
struct Step {
    std::optional<ProviderFailure> failure;
    std::string text;
};

// A scripted model provider counting sends; repeats its last step.
class Scripted : public ModelProvider {
public:
    explicit Scripted(std::vector<Step> steps) : steps_(std::move(steps)) {}
    std::string name() const override { return "scripted"; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override {
        auto c = offlineCapabilities();
        c.systemPrompt = true;
        return c;
    }
    StructuredResponse send(const StructuredRequest&) override {
        const Step& s = steps_[std::min<std::size_t>(static_cast<std::size_t>(sends), steps_.size() - 1)];
        ++sends;
        if (s.failure) return failedResponse(*this, *s.failure);
        StructuredResponse r;
        r.ok = true;
        r.text = s.text;
        r.model = "scripted-model";
        r.providerName = name();
        return r;
    }
    int sends = 0;

private:
    std::vector<Step> steps_;
};

// The plan path under test: planWithModelFallback (the shipped one) or the planted pre-change loop.
using PlanFn = std::function<Result<SongPlan>(ModelProvider&, int maxAttempts, FallbackReport&)>;

Result<SongPlan> shipped(ModelProvider& p, int maxAttempts, FallbackReport& rep) {
    return planWithModelFallback(&p, "make a synthwave song", maxAttempts, 7, &rep);
}

// Planted MG-559-era behaviour: a provider error is sent again up to the attempt limit before falling back.
Result<SongPlan> planted(ModelProvider& p, int maxAttempts, FallbackReport& rep) {
    for (int a = 1; a < maxAttempts; ++a) {
        StructuredRequest req;
        req.turns = {{"user", "make a synthwave song"}};
        if (p.send(req).ok) break;
    }
    return planWithModelFallback(&p, "make a synthwave song", 1, 7, &rep);
}

bool has(const std::string& s, const std::string& w) { return s.find(w) != std::string::npos; }

int noResendChecks(const PlanFn& plan) {
    const std::vector<std::pair<ProviderFailure, std::string>> kinds = {
        {makeFailure(FailureKind::Timeout, "net.timeout", "no answer in time"), "[timeout]"},
        {makeFailure(FailureKind::Network, "net.connection_reset", "the connection dropped"), "[network]"},
        {makeFailure(FailureKind::ServerError, "http.500", "server error", 500), "[server_error]"},
        {makeFailure(FailureKind::Authentication, "http.401", "the key was refused", 401), "[authentication]"},
        {makeFailure(FailureKind::Permission, "http.403", "not permitted", 403), "[permission]"},
        {makeFailure(FailureKind::RateLimited, "http.429", "rate limited", 429), "[rate_limited]"},
    };
    for (const auto& [failure, tag] : kinds) {
        for (int limit : {3, 1}) {
            Scripted p({Step{failure, {}}, Step{std::nullopt, kGoodPlan}});  // a resend would even succeed
            FallbackReport rep;
            auto r = plan(p, limit, rep);
            CHECK(p.sends == 1);                    // called once: never resent
            CHECK(r.ok());                          // the algorithmic plan
            CHECK(!rep.usedProvider);
            CHECK(has(rep.note, "algorithmic fallback"));  // announced, never silent
            CHECK(has(rep.note, "not resent") && has(rep.note, tag));
        }
    }
    return 0;
}
}  // namespace

MG_TEST_MAIN(mg2570_no_resend_check) {
    CHECK(noResendChecks(&shipped) == 0);
    CHECK(noResendChecks(&planted) != 0);  // the planted pre-change loop is refused

    // The bounded repair stays: an invalid reply, then a valid plan -> 2 calls and a provider plan.
    {
        Scripted p({Step{std::nullopt, "not json"}, Step{std::nullopt, kGoodPlan}});
        FallbackReport rep;
        auto r = shipped(p, 3, rep);
        CHECK(r.ok() && rep.usedProvider && p.sends == 2);
        CHECK(r.value().provenance.rfind("mock", 0) == 0);  // a mock is never reported as a real model
    }
    // An invalid reply, then a provider error -> 2 calls (no third) and the announced fallback.
    {
        Scripted p({Step{std::nullopt, "not json"}, Step{makeFailure(FailureKind::Timeout, "net.timeout", "no answer in time"), {}},
                    Step{std::nullopt, kGoodPlan}});
        FallbackReport rep;
        auto r = shipped(p, 3, rep);
        CHECK(r.ok() && !rep.usedProvider && p.sends == 2);
        CHECK(has(rep.note, "not resent"));
        CHECK(rep.retries.failures.size() == 2 && has(rep.retries.failures.back(), "provider error (not resent)"));
    }
    std::printf("mg2570_no_resend_check: OK\n");
    return 0;
}
