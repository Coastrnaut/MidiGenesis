// MG-4735: several providers (the AI song flow and the Composer session) draw on one SpendCount. Each looks at the limit and
// holds its worst case in one step, so that together they never pass a request, token or cost limit, also at the same time.
// Parts: threads (N of many simultaneous sends), held (a request on its way and what frees it), booked (no reported use, an
// unknown price, separate counts). Scripted provider only: no network, no spend. Qt-free.
#include "mg_test_main.h"
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/provider.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::ai;

namespace {
// Each answer reports 1000 input and 200 output tokens: 0.006 at the test prices.
class Scripted : public ModelProvider {
public:
    std::string name() const override { return "scripted"; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override { return offlineCapabilities(); }
    StructuredResponse send(const StructuredRequest&) override {
        ++sends;
        if (onSend) onSend();
        StructuredResponse r;
        r.model = "test-model";
        r.providerName = name();
        if (notSent) {
            r.failure = makeFailure(FailureKind::CredentialMissing, "test.no_key", "no key; nothing was sent");
            return r;
        }
        r.ok = true;
        r.text = "ok";
        if (reports) r.usage = {1000, 200, 0, 0, true};
        return r;
    }
    std::atomic<int> sends{0};
    std::function<void()> onSend;
    bool notSent = false, reports = true;
};

PriceTable prices() {
    PriceTable t;
    ModelPrice p;
    p.model = "test-model";
    p.inputPerMTok = 3.0;  // arbitrary test numbers, not provider prices
    p.outputPerMTok = 15.0;
    p.currency = "USD";
    t.set(p);
    return t;
}
StructuredRequest request(const char* model = "test-model") {
    StructuredRequest r;
    r.model = model;
    r.turns = {{"user", "short prompt"}};
    r.maxTokens = 1000;
    return r;
}
double worstCost() { return preflightEstimate(request(), prices(), "test-model").cost.amount; }

struct Way {  // one page: its own provider and budget layer, the count of both
    Scripted inner;
    BudgetedProvider budget;
    Way(const BudgetLimits& l, std::shared_ptr<SpendCount> count) : budget(inner, l, prices()) { budget.shareCount(std::move(count)); }
};

int threads() {
    for (int round = 0; round < 20; ++round) {
        for (int kind = 0; kind < 3; ++kind) {
            const int allowed = 5;
            const auto est = preflightEstimate(request(), prices(), "test-model");
            BudgetLimits l;
            if (kind == 0) l.maxRequests = allowed;
            if (kind == 1) l.maxTotalTokens = allowed * (est.inputTokens + est.outputTokens);
            if (kind == 2) l.maxCost = allowed * worstCost() + 1e-9;
            auto count = std::make_shared<SpendCount>();
            std::atomic<bool> go{false}, end{false};
            std::vector<std::unique_ptr<Way>> ways;
            for (int i = 0; i < 8; ++i) {
                ways.push_back(std::make_unique<Way>(l, count));
                // Nothing ends before all have looked: every request that passed is on its way at the same time.
                ways.back()->inner.onSend = [&end] { while (!end) std::this_thread::yield(); };
            }
            std::atomic<int> refused{0};
            std::vector<std::thread> all;
            for (auto& w : ways)
                all.emplace_back([&, way = w.get()] {
                    while (!go) std::this_thread::yield();
                    if (!way->budget.send(request()).ok) ++refused;
                });
            go = true;
            const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(20);
            auto sent = [&] { int n = 0; for (auto& w : ways) n += w->inner.sends; return n; };
            while (sent() + refused < 8 && std::chrono::steady_clock::now() < until) std::this_thread::yield();
            const int onTheWay = sent();
            end = true;
            for (auto& t : all) t.join();
            if (onTheWay != allowed) std::fprintf(stderr, "kind %d round %d: %d requests, %d allowed\n", kind, round, onTheWay, allowed);
            CHECK(onTheWay == allowed && refused == 8 - allowed);
            CHECK(count->totals().requestsSent == allowed);
            CHECK(std::fabs(count->totals().knownCost - allowed * 0.006) < 1e-9);
        }
    }
    return 0;
}

int held() {
    BudgetLimits l;
    l.maxCost = worstCost() * 1.5;  // room for one worst case, not for two
    auto count = std::make_shared<SpendCount>();
    Way flow(l, count), session(l, count);
    StructuredResponse meanwhile;
    flow.inner.onSend = [&] { meanwhile = session.budget.send(request()); };
    CHECK(flow.budget.send(request()).ok);
    CHECK(!meanwhile.ok && session.inner.sends == 0);
    CHECK(meanwhile.failure.code == "budget.cost");
    CHECK(meanwhile.failure.message.find("this counts a request that is still on its way") != std::string::npos);
    CHECK(meanwhile.failure.message.find("nothing was sent") != std::string::npos);
    flow.inner.onSend = nullptr;
    CHECK(session.budget.send(request()).ok);  // the answer cost less than its worst case: the rest is free again
    CHECK(count->totals().requestsSent == 2);

    BudgetLimits one;
    one.maxRequests = 1;
    auto count2 = std::make_shared<SpendCount>();
    Way a(one, count2), b(one, count2);
    a.inner.notSent = true;
    CHECK(!a.budget.send(request()).ok);
    CHECK(count2->totals().requestsSent == 0 && count2->totals().knownCost == 0);
    CHECK(b.budget.send(request()).ok);  // a request that never left the computer does not count
    const auto refusal = b.budget.send(request());
    CHECK(refusal.failure.code == "budget.requests");
    CHECK(refusal.failure.message.find("on its way") == std::string::npos);
    CHECK(refusal.failure.message.find("requests limit 1 (used 1") != std::string::npos);
    return 0;
}

int booked() {
    BudgetLimits l;
    l.maxCost = 1;
    auto count = std::make_shared<SpendCount>();
    Way flow(l, count), session(l, count);
    flow.inner.reports = false;
    CHECK(flow.budget.send(request()).ok);
    CHECK(std::fabs(count->totals().knownCost - worstCost()) < 1e-9);  // no reported use: the worst case

    // Without a cost limit an unpriced request is sent; the other page's cost limit then refuses.
    auto count2 = std::make_shared<SpendCount>();
    Way unlimited(BudgetLimits{}, count2), limited(l, count2);
    StructuredResponse meanwhile;
    unlimited.inner.onSend = [&] { meanwhile = limited.budget.send(request()); };
    CHECK(unlimited.budget.send(request("no-price")).ok);
    CHECK(!meanwhile.ok && meanwhile.failure.code == "budget.cost" && limited.inner.sends == 0);

    // Another count is another way.
    BudgetLimits one;
    one.maxRequests = 1;
    Way claude(one, std::make_shared<SpendCount>()), local(one, std::make_shared<SpendCount>());
    CHECK(claude.budget.send(request()).ok && local.budget.send(request()).ok);
    CHECK(!claude.budget.send(request()).ok);
    return 0;
}
}  // namespace

int main(int argc, char** argv) {
    const std::string part = argc > 1 ? argv[1] : "";
    const int rc = part == "threads" ? threads() : part == "held" ? held() : part == "booked" ? booked() : 2;
    if (rc == 0) std::printf("shared_spend_count_check: OK\n");
    return rc;
}
