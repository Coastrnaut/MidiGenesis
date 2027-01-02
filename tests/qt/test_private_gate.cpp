// MG-4338: the check on private marks in the shared provider chain, with the real factory and stand-in adapters that only count. The
// marks are read again for each attempt: also for a retry, a second account and a request that waited. No network, no spend.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>
#include <functional>
#include <memory>
#include <vector>

#include "../core_standalone/batch_send_cases.h"
#include "../core_standalone/private_canary.h"
#include "../core_standalone/private_closed_copy.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/keyfile.h"
#include "midigenesis/ai/private_gate.h"
#include "midigenesis/ai/structured.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/workspace/private_present.h"
#include "midigenesis/workspace/service.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
namespace pc = private_canary;

namespace {

StructuredResponse ok(const std::string& text = "ok") {
    StructuredResponse r;
    r.ok = true;
    r.text = text;
    r.stopReason = StopReason::EndTurn;
    r.model = "mock-model";
    return r;
}
StructuredResponse failed(FailureKind k, int status) {
    StructuredResponse r;
    r.failure = makeFailure(k, "http." + std::to_string(status), "scripted failure", status);
    return r;
}

struct Counter {
    int calls = 0;
    std::vector<StructuredResponse> script;   // one per call; "ok" after the last one
    std::function<void(int)> after;           // runs after each call
    ProviderCapabilities caps = localCompatibleCapabilities(false);
};
class Adapter : public ModelProvider {
public:
    explicit Adapter(std::shared_ptr<Counter> c) : c_(std::move(c)) {}
    std::string name() const override { return "counting-mock"; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override { return c_->caps; }
    StructuredResponse send(const StructuredRequest&) override {
        const auto n = static_cast<std::size_t>(c_->calls++);
        auto r = n < c_->script.size() ? c_->script[n] : ok();
        r.isMock = true;
        if (c_->after) c_->after(c_->calls);
        return r;
    }

private:
    std::shared_ptr<Counter> c_;
};

struct Chain {
    std::shared_ptr<Counter> counter = std::make_shared<Counter>();
    ProviderFactory factory;
    ProviderChainOptions options;
    std::unique_ptr<ProviderChain> chain;
    Chain() {
        factory.setAdapterBuilder([c = counter](const AdapterSpec&) -> std::unique_ptr<ModelProvider> { return std::make_unique<Adapter>(c); });
        LlmEndpointConfig local;
        local.baseUrl = "http://127.0.0.1:9/v1";
        local.model = "mock-model";
        local.maxTokens = 64;
        options.local = local;
    }
    QString build() {
        auto made = factory.build(options);
        if (!made.ok()) return QString::fromStdString(made.error().code + ": " + made.error().message);
        chain = std::move(made.value());
        return {};
    }
};

StructuredRequest request(SongContent content) {
    StructuredRequest r;
    r.model = "mock-model";
    r.system = "system";
    r.turns = {{"user", "hello", {}, {}}};
    r.maxTokens = 16;
    r.content = std::move(content);
    return r;
}

// A song in a store, as the studio holds it.
struct Song {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    explicit Song(const Composition& c = pc::song()) {
        svc.emplace(ws::WorkspaceService::create(store, "yard").take());
        ws::ChangeRequest req{"main", svc->snapshot("main").value().token.str(), ws::envelopeFromScore(c).value(), ws::ChangeKind::ManualEdit, "song", "song", {}};
        if (!svc->commit(req, ws::Actor::user()).ok()) qFatal("the song wasn't stored");
    }
    Composition score() { return svc->snapshot("main").value().envelope.score; }
    SongContent content() { return SongContent::of(score(), svc->privateMarksSource()); }
    bool mark(std::size_t track = 2) {
        ws::PrivateMarksChange change;
        change.branch = "main";
        change.add = pc::trackMark(score(), track);
        return svc->changePrivateMarks(change, ws::Actor::user()).ok();
    }
};

}  // namespace

class TestPrivateGate : public QObject {
    Q_OBJECT
private slots:
    // Every kind of connection the factory builds refuses a request that says nothing, and sends one that says "no song".
    void unknown() {
        int built = 0;
        for (int e = 0; e <= static_cast<int>(ProviderEntryPoint::StudioVerbApi); ++e) {
            const auto entry = static_cast<ProviderEntryPoint>(e);
            Chain c;
            c.options.entry = entry;
            QString why = c.build();
            if (!why.isEmpty()) {
                c.options.local.reset();
                c.options.claude = ClaudeConfig{};
                why = c.build();
            }
            const QByteArray name = QByteArray::fromStdString(entryPointName(entry));
            if (!why.isEmpty()) continue;  // the Claude Code entry takes only its own program: private.route.r2_cli
            ++built;
            const auto silent = c.chain->send(request(SongContent()));
            QVERIFY2(!silent.ok && silent.failure.code == "private.no_statement" && c.counter->calls == 0, name);
            const auto marked = c.chain->send(request(SongContent::of(pc::withParts(), [] { return privateMarksOf(pc::withParts()); })));
            QVERIFY2(!marked.ok && marked.failure.code == "private.part" && c.counter->calls == 0, name);
            QVERIFY2(c.chain->send(request(SongContent::noSong())).failure.code != "private.no_statement", name);
            const auto& layers = c.chain->layers();
            QVERIFY2(std::count(layers.begin(), layers.end(), std::string("private_gate")) == 1 &&
                         std::count(layers.begin(), layers.end(), std::string("private_check")) == 1, name);
        }
        QVERIFY2(built >= 10, qPrintable(QString::number(built)));
        // The second check sits directly around the adapter: a guard put in between by a tool gets the check, not the adapter.
        Chain c;
        ModelProvider* given = nullptr;
        c.options.innerGuard = [&given](ModelProvider& inner) -> std::unique_ptr<ModelProvider> {
            given = &inner;
            return std::make_unique<PrivateGateProvider>(inner);
        };
        QCOMPARE(c.build(), QString());
        auto* check = dynamic_cast<PrivateGateProvider*>(given);
        QVERIFY(check);
        QVERIFY(&check->inner() == &c.chain->adapter());
    }

    // A test of the connection holds no song, so it works while a marked song is open; a request without a statement doesn't.
    void r11_check() {
        Chain c;
        QCOMPARE(c.build(), QString());
        const auto silent = c.chain->complete("system", "user");
        QVERIFY(!silent.ok);
        QCOMPARE(c.counter->calls, 0);
        c.chain->stateContent(SongContent::noSong());
        QVERIFY(c.chain->complete("system", "user").ok);
        QCOMPARE(c.counter->calls, 1);
        c.chain->stateContent(SongContent::askedIn([] { return privateMarksOf(pc::whole()); }));
        QVERIFY(!c.chain->complete("system", "user").ok);
        QCOMPARE(c.counter->calls, 1);
    }

    // Many requests at once: one of a marked song holds back the whole batch, at the offer and again at the send.
    void r10_batch() {
        namespace batch = mg::test::batch;
        batch::MockRoute route;
        BudgetLedger ledger;
        BatchSender sender(route, [](const std::string&) { return batch::ready(); }, batch::prices(), PrivacyPolicy{}, [](const BatchRecord&) { return okStatus(); }, ledger);
        Song song;
        std::vector<BatchItem> items{batch::item("a", "first"), batch::item("b", "second")};
        auto open = sender.offer(items);
        QVERIFY2(open.allowed, open.message.c_str());
        QVERIFY(sender.accept(open.id));
        QVERIFY(sender.send(open.id, items).ok);
        QCOMPARE(route.submissions, 1);
        items[1].request.content = SongContent();
        QCOMPARE(QString::fromStdString(sender.offer(items).code), QString("private.no_statement"));
        items[1].request.content = song.content();
        auto later = sender.offer(items);
        QVERIFY2(later.allowed, later.message.c_str());
        QVERIFY(sender.accept(later.id));
        QVERIFY(song.mark());
        const auto sent = sender.send(later.id, items);
        QVERIFY(!sent.ok);
        QCOMPARE(QString::fromStdString(sent.code), QString("private.part"));
        QCOMPARE(route.submissions, 1);
        QCOMPARE(QString::fromStdString(sender.offer(items).code), QString("private.part"));
    }

    // A mark that was stored after the request was written counts, also when it is stored through a second connection to the song.
    void saved() {
        Song song;
        Chain c;
        QCOMPARE(c.build(), QString());
        const auto waiting = request(song.content());
        QVERIFY(c.chain->send(waiting).ok);
        auto second = ws::WorkspaceService::open(song.store);
        QVERIFY(second.ok());
        ws::PrivateMarksChange change;
        change.branch = "main";
        change.add = pc::trackMark(song.score(), 1);
        QVERIFY(second.value().changePrivateMarks(change, ws::Actor::user()).ok());
        const auto r = c.chain->send(waiting);
        QVERIFY(!r.ok);
        QCOMPARE(QString::fromStdString(r.failure.code), QString("private.part"));
        QCOMPARE(c.counter->calls, 1);
        // The mark goes again: the same request may leave.
        ws::PrivateMarksChange undo;
        undo.remove = {song.svc->presentPrivateMarks().marks.marks.front().id};
        QVERIFY(song.svc->changePrivateMarks(undo, ws::Actor::user()).ok());
        QVERIFY(c.chain->send(waiting).ok);
        QCOMPARE(c.counter->calls, 2);
    }

    // A restored copy that nobody compared with its original: every kind of connection and a batch refuse it, though the song has no mark.
    void closed_copy() {
        namespace batch = mg::test::batch;
        Song song;
        const auto waiting = request(song.content());
        QVERIFY(pc::closeAsRestoredCopy(song.store));
        int built = 0;
        for (int e = 0; e <= static_cast<int>(ProviderEntryPoint::StudioVerbApi); ++e) {
            Chain c;
            c.options.entry = static_cast<ProviderEntryPoint>(e);
            if (!c.build().isEmpty()) {
                c.options.local.reset();
                c.options.claude = ClaudeConfig{};
                if (!c.build().isEmpty()) continue;  // the Claude Code entry takes only its own program: private.route.r2_cli
            }
            ++built;
            const auto r = c.chain->send(waiting);
            QVERIFY2(!r.ok && r.failure.code == "private.unreadable" && c.counter->calls == 0, entryPointName(c.options.entry).data());
            QVERIFY2(r.failure.message.find(pc::kClosedCopyWords) != std::string::npos, r.failure.message.c_str());
        }
        QVERIFY2(built >= 10, qPrintable(QString::number(built)));
        batch::MockRoute route;
        BudgetLedger ledger;
        BatchSender sender(route, [](const std::string&) { return batch::ready(); }, batch::prices(), PrivacyPolicy{}, [](const BatchRecord&) { return okStatus(); }, ledger);
        std::vector<BatchItem> items{batch::item("a", "first"), batch::item("b", "second")};
        items[1].request.content = song.content();
        QCOMPARE(QString::fromStdString(sender.offer(items).code), QString("private.unreadable"));
        QCOMPARE(route.submissions, 0);
        // Compared with its original, the same request may leave.
        QVERIFY(song.svc->openRestoredCopy().ok());
        Chain c;
        QCOMPARE(c.build(), QString());
        QVERIFY(c.chain->send(waiting).ok);
        QCOMPARE(c.counter->calls, 1);
    }

    // A mark set while an answer is being repaired: the repair isn't sent.
    void running() {
        Song song;
        Chain c;
        c.counter->script = {ok("this is no plan"), ok("this is no plan"), ok("this is no plan")};
        QCOMPARE(c.build(), QString());
        StructuredOptions options;
        options.content = song.content();
        FallbackReport open;
        (void)planWithStructuredFallback(c.chain.get(), "a calm song", 1, &open, options);
        QVERIFY2(c.counter->calls >= 2, "the unmarked song is asked again after an unusable answer");
        const int before = c.counter->calls;
        c.counter->script.clear();
        c.counter->script.resize(static_cast<std::size_t>(before), ok());
        c.counter->script.insert(c.counter->script.end(), 3, ok("this is no plan"));
        c.counter->after = [&song](int) { (void)song.mark(); };
        FallbackReport report;
        const auto plan = planWithStructuredFallback(c.chain.get(), "a calm song", 1, &report, options);
        QCOMPARE(c.counter->calls, before + 1);
        QVERIFY(!plan.ok());
        QCOMPARE(QString::fromStdString(plan.error().code), QString("private.part"));
    }

    // The retry after "too many requests" and the change to a second account happen below the first check.
    void retry() {
        Song song;
        Chain c;
        BudgetLimits limits;
        limits.maxRateLimitRetries = 2;
        limits.maxRetryWaitMs = 1000;
        c.options.budget = limits;
        c.counter->script = {failed(FailureKind::RateLimited, 429), ok()};
        for (auto& r : c.counter->script) r.failure.retryAfterMs = 1;
        QCOMPARE(c.build(), QString());
        QVERIFY(c.chain->send(request(song.content())).ok);
        QCOMPARE(c.counter->calls, 2);
        c.counter->script = {ok(), ok(), c.counter->script[0]};
        c.counter->after = [&song](int) { (void)song.mark(); };
        const auto r = c.chain->send(request(song.content()));
        QVERIFY(!r.ok);
        QCOMPARE(QString::fromStdString(r.failure.code), QString("private.part"));
        QCOMPARE(c.counter->calls, 3);
    }

    // The request belongs to the song it was written from, whatever song is open now.
    void other_song() {
        Song a, b;
        Chain c;
        QCOMPARE(c.build(), QString());
        const auto fromA = request(a.content()), fromB = request(b.content());
        QVERIFY(a.mark());
        QVERIFY(!c.chain->send(fromA).ok);
        QCOMPARE(c.counter->calls, 0);
        QVERIFY(c.chain->send(fromB).ok);
        QCOMPARE(c.counter->calls, 1);
        // The song's service has gone: its marks are still read, and with the store's content as it is now.
        auto away = std::make_unique<Song>();
        const auto fromAway = request(away->content());
        away->svc.reset();
        const auto r = c.chain->send(fromAway);
        QVERIFY(r.ok || isPrivateRefusal(r.failure.code));  // never sent on a guess
    }

    // A refusal asks no question about consent, books nothing and tries nobody else.
    void no_fallback() {
        QTemporaryDir dir;
        ConsentStore store(dir.filePath("consent.ini"));
        ConsentRequest ask;
        ask.providerName = "claude@api.anthropic.com";
        ask.destination = "https://api.anthropic.com:443";
        ask.model = "mock-model";
        Chain c;
        c.counter->caps = claudeCapabilities();
        c.options.local.reset();
        c.options.claude = ClaudeConfig{};
        c.options.consentStore = &store;  // no consent is stored
        c.options.consentRequest = ask;
        auto pool = std::make_shared<AccountPool>();
        pool->setAccounts({{"account-a", "sk-ant-api03-FAKEFAKEFAKE-aaaaaaaaaaaaaaaaaaaa-QA11", 1, 2},
                           {"account-b", "sk-ant-api03-FAKEFAKEFAKE-bbbbbbbbbbbbbbbbbbbb-QA12", 3, 4}});
        c.options.accounts = pool;
        int notices = 0;
        c.options.accountNotices = [&notices](const auto&) { ++notices; };
        QCOMPARE(c.build(), QString());
        const auto marked = SongContent::of(pc::withParts(), [] { return privateMarksOf(pc::withParts()); });
        const auto r = c.chain->send(request(marked));
        QVERIFY(!r.ok);
        QCOMPARE(QString::fromStdString(r.failure.code), QString("private.part"));  // not "consent is missing"
        QVERIFY(r.failure.kind == FailureKind::PolicyRefused && failedBeforeSending(r.failure));
        QCOMPARE(c.counter->calls, 0);
        QCOMPARE(notices, 0);
        QCOMPARE(c.chain->budgetLedger().totals().requestsSent, 0);
        store.grant(ask, ConsentScope::Session);
        QVERIFY(!c.chain->send(request(marked)).ok);
        QCOMPARE(c.counter->calls, 0);
        QVERIFY(c.chain->send(request(SongContent::noSong())).ok);
        QCOMPARE(c.counter->calls, 1);
        QCOMPARE(c.chain->budgetLedger().totals().requestsSent, 1);
    }
};

MG_QTEST_MAIN(test_private_gate, TestPrivateGate)
#include "test_private_gate.moc"
