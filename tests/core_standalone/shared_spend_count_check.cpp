// MG-4735: several providers (the AI song flow and the Composer session) draw on one SpendCount. Each looks at the limit and
// holds its worst case in one step, so that together they never pass a request, token or cost limit, also at the same time.
// Parts: threads (N of many simultaneous sends), held (a request on its way and what frees it), booked (no reported use, an
// unknown price, a lost answer, an HTTP error, separate counts), batch (a batch held in the same count), said (the sentence of
// a refusal). Scripted provider only: no network, no spend. Qt-free.
#include "mg_test_main.h"
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>
#include <memory>
#include <optional>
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
    StructuredResponse send(const StructuredRequest& req) override {
        ++sends;
        if (onSend) onSend();
        StructuredResponse r;
        r.model = req.model;  // a model without a price costs an unknown amount
        r.providerName = name();
        if (failure) {
            r.failure = *failure;
            return r;
        }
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
    std::optional<ProviderFailure> failure;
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
    l.costPlace = "page C";
    auto count = std::make_shared<SpendCount>();
    Way flow(l, count), session(l, count);
    StructuredResponse meanwhile;
    flow.inner.onSend = [&] { meanwhile = session.budget.send(request()); };
    CHECK(flow.budget.send(request()).ok);
    CHECK(!meanwhile.ok && session.inner.sends == 0);
    CHECK(meanwhile.failure.code == "budget.cost");
    CHECK(meanwhile.failure.message.find("with a request that is still on its way") != std::string::npos);
    CHECK(meanwhile.failure.message.find("nothing was sent") != std::string::npos);
    flow.inner.onSend = nullptr;
    CHECK(session.budget.send(request()).ok);  // the answer cost less than its worst case: the rest is free again
    CHECK(count->totals().requestsSent == 2);

    BudgetLimits one;
    one.maxRequests = 1;
    one.requestsPlace = "page R";
    auto count2 = std::make_shared<SpendCount>();
    Way a(one, count2), b(one, count2);
    a.inner.notSent = true;
    CHECK(!a.budget.send(request()).ok);
    CHECK(count2->totals().requestsSent == 0 && count2->totals().knownCost == 0);
    CHECK(b.budget.send(request()).ok);  // a request that never left the computer does not count
    const auto refusal = b.budget.send(request());
    CHECK(refusal.failure.code == "budget.requests");
    CHECK(refusal.failure.message.find("on its way") == std::string::npos);
    CHECK(refusal.failure.message.find("your request limit of 1 (used 1 since this window opened or since its newest new count, this request up to 1); nothing was sent. The limit is set in page R") != std::string::npos);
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

    // Nobody knows what became of the first request: it counts at its worst case, and so does a server error; a rate limit costs nothing
    // (MG-5240).
    for (const int status : {0, 500, 429}) {
        auto count3 = std::make_shared<SpendCount>();
        Way way(l, count3);
        way.inner.failure = status == 0 ? makeFailure(FailureKind::Network, "test.lost", "the connection broke")
                                        : makeFailure(failureKindForHttpStatus(status), "test.http", "an error", status);
        way.inner.failure->retryable = false;
        CHECK(!way.budget.send(request()).ok);
        CHECK(count3->totals().requestsSent == 1);
        CHECK(std::fabs(count3->totals().knownCost - (status == 429 ? 0 : worstCost())) < 1e-9);
    }

    // Another count is another way.
    BudgetLimits one;
    one.maxRequests = 1;
    Way claude(one, std::make_shared<SpendCount>()), local(one, std::make_shared<SpendCount>());
    CHECK(claude.budget.send(request()).ok && local.budget.send(request()).ok);
    CHECK(!claude.budget.send(request()).ok);
    return 0;
}

int batch() {
    BudgetLimits l;
    l.maxRequests = 3;
    l.maxTotalTokens = 100000;
    l.maxCost = 1;
    BudgetTotals two;
    two.requestsSent = 2;
    two.inputTokens = 1000;
    two.knownCost = 0.4;
    auto count = std::make_shared<SpendCount>();
    Way page(l, count);
    std::optional<OverCapRequest> meanwhile;
    page.inner.onSend = [&] { meanwhile = count->holdBatch([&] { auto x = l; x.maxRequests = 2; return x; }(), two); };
    CHECK(page.budget.send(request()).ok);
    CHECK(meanwhile && meanwhile->dimension == BudgetDimension::Requests && meanwhile->used == 1);  // the request on its way counts
    CHECK(count->totals().requestsSent == 1);  // a refused batch holds nothing
    page.inner.onSend = nullptr;
    CHECK(!count->holdBatch(l, two));
    CHECK(count->totals().requestsSent == 3 && count->totalsWithoutBatches().requestsSent == 1);
    CHECK(!page.budget.send(request()).ok && page.inner.sends == 1);  // the batch counts for the page
    count->setBatches({}, {});  // it was refused by the provider: free again
    CHECK(page.budget.send(request()).ok);

    auto other = std::make_shared<SpendCount>();
    BudgetTotals big = two;
    big.outputTokens = 100000;
    CHECK(other->holdBatch(l, big)->dimension == BudgetDimension::TotalTokens);
    big = two;
    big.knownCost = 1.1;
    CHECK(other->holdBatch(l, big)->dimension == BudgetDimension::Cost);
    big = two;
    big.unknownCostAttempts = 1;
    CHECK(other->holdBatch(l, big)->dimension == BudgetDimension::Cost);
    CHECK(other->totals().requestsSent == 0);
    return 0;
}

int said() {
    BudgetLimits l;
    l.requestsPlace = l.totalTokensPlace = "AI settings (Provider parameters)";
    l.costPlace = "the Provider studio (Cost and budget)";
    using D = BudgetDimension;
    CHECK(limitReachedText(l, {D::TotalTokens, 2000000, 1999000, 5000, 0, {}}, "a request that is still on its way") ==
          "it could go past your token limit of 2,000,000 (used 1,999,000 since this window opened or since its newest new count, this request up to 5,000, with a request that is "
          "still on its way); nothing was sent. The limit is set in AI settings (Provider parameters)");
    CHECK(limitReachedText(l, {D::Cost, 5, 4.99, 0.0204, 0, {}}, {}, "USD") ==
          "it could go past your cost limit of 5 USD (used 4.99 since this window opened or since its newest new count, this request up to 0.0204); nothing was sent. The limit is set in the Provider "
          "studio (Cost and budget)");
    CHECK(limitReachedText(l, {D::InputTokens, 5, 5, 1, 0, {}}).empty());  // no page sets it
    CHECK(limitReachedText(BudgetLimits{}, {D::Requests, 5, 5, 1, 0, {}}).empty());  // the command line keeps its own text

    // The two sentences about a cost that cannot be checked, as the budget layer says them.
    l.maxCost = 1;
    auto count = std::make_shared<SpendCount>();
    Way page(l, count), unlimited(BudgetLimits{}, count);
    std::string text = page.budget.send(request("no-price")).failure.message;
    CHECK(text == "your cost limit of 1 cannot be checked: this model has no price; nothing was sent. The limit is set in the Provider studio (Cost and budget)");
    CHECK(unlimited.budget.send(request("no-price")).ok);
    text = page.budget.send(request()).failure.message;
    // MG-4650 (FR-012): no sentence advises opening the studio again to start a new count.
    CHECK(text == "your cost limit of 1 USD cannot be checked: an earlier request has no known price; nothing was sent. Remove the limit in the "
                  "Provider studio (Cost and budget)");
    // An open batch without a price: opening the studio again would load it again, so the way out is its results.
    BudgetTotals open;
    open.requestsSent = open.unknownCostAttempts = 1;
    count->setBatches({}, open);
    const std::string batch = page.budget.send(request()).failure.message;
    CHECK(batch == "your cost limit of 1 USD cannot be checked: an open batch has no known price; nothing was sent. Get its results in the Provider studio, or "
                   "remove the limit in the Provider studio (Cost and budget)");
    BudgetLimits one;
    one.maxRequests = 1;
    one.requestsPlace = l.costPlace;
    auto held = std::make_shared<SpendCount>();
    open.unknownCostAttempts = 0;
    held->setBatches({}, open);
    Way after(one, held);
    CHECK(after.budget.send(request()).failure.message.find("this request up to 1, with a batch that is still open); nothing was sent") != std::string::npos);
    // The longest of them: a billable model without a price, with a long name.
    Scripted real;
    BudgetedProvider billed(real, l, prices());
    billed.setUnpricedAdmission({true, false});
    const std::string unpriced = billed.send(request("claude-some-long-model-name-20260101-extended-thinking-preview")).failure.message;
    CHECK(unpriced.find("nothing was sent") != std::string::npos && real.sends == 0);
    CHECK(("budget: tool loop failed: budget.price_missing after 10 call(s): " + unpriced + "; stop_reason max_tokens").size() <= 300);
    CHECK(("budget: provider failed: limit_exceeded (budget.cost): " + batch).size() <= 300);
    CHECK(limitsUnconfirmedText(kParametersUnreadable) == "the limits in AI settings (Provider parameters) cannot be read; connect the model again there; nothing was sent");
    CHECK(("budget: provider failed: limit_exceeded (budget.cost): " + text).size() <= 300);  // one line of the session's log
    return 0;
}
// MG-4650, outside reading of 12-28, finding 1 (ruling 483): a song open read-only in a window is never sent to a model paid per
// request; the budget layer refuses before anything is held, with the sentence that names why and the way out. Finding 8: the path
// of the count file (which holds the person's user name) is taken out of every text that is kept with the song.
int readOnly() {
    BudgetLimits l;
    l.maxRequests = 5;
    l.songReadOnly = songReadOnlyText();
    auto count = std::make_shared<SpendCount>();
    Way w(l, count);
    const auto r = w.budget.send(request());
    CHECK(!r.ok && r.failure.code == kSongReadOnlyCode && w.inner.sends == 0);
    CHECK(r.failure.message == songReadOnlyText());
    CHECK(r.failure.message == "this song is open read-only in this window, so what a paid request uses could not be counted for it; nothing was sent. "
                               "If another window or program has the song open, send from that window, or close the window or "
                               "program. Then close this window too, start the studio again and open the song");
    CHECK(count->totals().requestsSent == 0);  // nothing held
    CHECK(w.budget.readOnlyRefusal() && w.budget.readOnlyRefusal()->code == kSongReadOnlyCode);
    CHECK(stricterLimits(BudgetLimits{}, l).songReadOnly == l.songReadOnly && stricterLimits(l, BudgetLimits{}).songReadOnly == l.songReadOnly);
    Way free(BudgetLimits{}, count);
    CHECK(!free.budget.readOnlyRefusal() && free.budget.send(request()).ok);
    CHECK(withoutCountFilePath("your limits cannot be checked: the start of their count cannot be written to C:\\Users\\Jane Doe\\AppData\\Roaming\\"
                               "MidiGenesis\\song-limit-count.txt (Access is denied); nothing was sent. Make sure that MidiGenesis can write to that folder") ==
          "your limits cannot be checked: the start of their count cannot be written to song-limit-count.txt beside the studio settings (Access is "
          "denied); nothing was sent. Make sure that MidiGenesis can write to that folder");
    CHECK(withoutCountFilePath("the start of their count in /home/" "jane/.config/MidiGenesis/song-limit-count.txt is damaged") ==
          "the start of their count in song-limit-count.txt beside the studio settings is damaged");
    CHECK(withoutCountFilePath("it could go past your request limit of 3") == "it could go past your request limit of 3");
    // T029 (FR-018): the attempt the song keeps holds the sentence without the folder of the count file.
    BudgetLimits withPath;
    withPath.songReadOnly = "your limits cannot be checked: the start of their count in C:\\Users\\Jane Doe\\AppData\\Roaming\\MidiGenesis\\"
                            "song-limit-count.txt is damaged; nothing was sent";
    Way kept(withPath, std::make_shared<SpendCount>());
    CHECK(!kept.budget.send(request()).ok && kept.inner.sends == 0);
    const auto& attempts = kept.budget.ledger().attempts();
    CHECK(!attempts.empty());
    if (!attempts.empty()) {
        const std::string& said = attempts.back().limitText;
        CHECK(said == "your limits cannot be checked: the start of their count in song-limit-count.txt beside the studio settings is damaged; "
                      "nothing was sent");
        CHECK(said.find("Jane Doe") == std::string::npos && said.find("AppData") == std::string::npos);
    }
    return 0;
}

// MG-4650, finding 3 (ruling 485): Start a new count starts this window's whole count again, finished test batches included; a batch
// that is still open keeps counting, as a request on its way does.
int newCountBatches() {
    BudgetLimits l;
    l.maxRequests = 2;
    auto count = std::make_shared<SpendCount>();
    BudgetTotals used;
    used.requestsSent = 2;
    count->setBatches(used, {});
    Way w(l, count);
    CHECK(!w.budget.send(request()).ok);  // the finished batches fill the window's limit
    count->startNewCount();
    CHECK(count->totals().requestsSent == 0);
    CHECK(w.budget.send(request()).ok);  // room again
    used.requestsSent = 3;  // the Provider studio sets its books again: one more batch request finished after the press
    count->setBatches(used, {});
    CHECK(count->totals().requestsSent == 2);  // the request above and the batch request after the press
    BudgetTotals open;
    open.requestsSent = 1;
    count->setBatches(used, open);
    count->startNewCount();
    CHECK(count->totals().requestsSent == 1);  // the open batch is still held
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(shared_spend_count_check, int argc, char** argv) {
    const std::string part = argc > 1 ? argv[1] : "";
    const int rc = part == "threads" ? threads() : part == "held" ? held() : part == "booked" ? booked() : part == "batch" ? batch() : part == "said" ? said() : part == "read_only" ? readOnly() : part == "new_count_batches" ? newCountBatches() : 2;
    if (rc == 0) std::printf("shared_spend_count_check: OK\n");
    return rc;
}
