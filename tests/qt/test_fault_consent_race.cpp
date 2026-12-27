// MG-566: provider consent and privacy race. The real OpenAI-compatible adapter and the real guarded transport, built
// by the unified provider factory with the consent gate, privacy, budget and audit layers, talk to a scripted loopback
// HTTP server (tests/support/mock_http_server.h: protocol only, never a model) under the "require consent for local
// servers" policy, so consent is mandatory. The server counts every request that reaches it and keeps every body; the
// process-wide transport counters count every transport attempt. Interleavings are deterministic (single thread: the
// revocation is fired from a timer inside the transport's own wait, the moment the server holds the running request):
//   1. completed -> running -> queued: one request completes and its result is stored durably (request journal
//      receipt); the next one is held by the server and consent is revoked while it runs (cancelled); two queued
//      requests are then refused before the transport. Exactly 2 requests reach the server.
//   2. switch branch and restart: after the revocation the person switches branch and the song is closed and reopened
//      with a fresh consent store read from the same settings file; the persistent grant is gone, a new chain refuses,
//      reopening sends nothing, and the stored result is still there.
//   3. privacy: every body that reached the server equals the chain's payload preview byte for byte, carries only the
//      minimized request (no paths, e-mail addresses, key text or transcript text), and secrets typed into the prompt
//      are redacted before transmission.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/consent_policy.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/transport_counters.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/startup_recovery.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "../support/mock_http_server.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;

namespace {

const QByteArray kAnswer =
    R"({"id":"c1","object":"chat.completion","choices":[{"index":0,"message":{"role":"assistant","content":"bass line tightened"},"finish_reason":"stop"}],"usage":{"prompt_tokens":12,"completion_tokens":4,"total_tokens":16}})";
constexpr const char* kModel = "qwen-test-model";
constexpr const char* kFakeKey = "sk-ant-fake-0123456789abcdefghijklmnopqrstuvwxyz";

Composition song() {
    Composition c;
    c.title = "Consent";
    Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    for (int b = 0; b < 8; ++b) {
        Note n;
        n.id = c.allocateId();
        n.start = b * 1920;
        n.duration = 960;
        n.pitch = 40;
        n.velocity = 90;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

std::string digestOf(const std::string& s) {
    return QCryptographicHash::hash(QByteArray::fromStdString(s), QCryptographicHash::Sha256).toHex().toStdString();
}

StructuredRequest roleRequest(const std::string& prompt) {
    StructuredRequest r;
    r.content = mg::ai::SongContent::noSong();
    r.model = kModel;
    r.system = "You are the bass specialist.";
    r.turns = {{"user", prompt, {}, {}}};
    r.maxTokens = 256;
    return r;
}

struct Project {
    QTemporaryDir dir;
    std::string path;
    std::unique_ptr<ws::SqliteWorkspaceStore> store;
    ws::IdGenerator ids;
    ws::TaskId task;
    ws::SessionId session;
    Project() : path(dir.filePath(QStringLiteral("song.sqlite")).toUtf8().toStdString()) {}
    ws::WorkspaceStore& open() {
        if (!store) store = ws::SqliteWorkspaceStore::open(path).take();
        return *store;
    }
    void close() { store.reset(); }
    std::string setup() {
        auto svc = ws::WorkspaceService::create(open(), "consent race", ids);
        if (!svc.ok()) return "create";
        auto person = ws::DocumentBridge::attach(svc.value());
        if (!person.ok() || !person.value().edit(song(), "seed").ok()) return "seed";
        auto head = svc.value().snapshot("main").value();
        auto tx = std::move(open().write()).take();
        const ws::UtcTime t = ws::utcNow();
        ws::WorkspaceSessionRecord s{ids.next<ws::IdKind::Session>().value(), head.branch.id, ws::SessionMode::Guided, std::nullopt, "{}",
                                     ws::SessionStatus::Active, t, t};
        ws::TaskRecord tr;
        tr.id = ids.next<ws::IdKind::Task>().value();
        tr.session = s.id;
        tr.role = "bass_specialist";
        tr.baseRevision = head.revision.id;
        tr.providerProfile = "pp_0a3e000000000027";
        tr.createdAt = tr.updatedAt = t;
        if (!tx->insertSession(s).ok() || !tx->insertTask(tr).ok() || !tx->commit().ok()) return "task";
        session = s.id;
        task = tr.id;
        return {};
    }
};

struct Pipeline {
    mgtest::MockHttpServer server;
    QTemporaryDir consentDir;
    std::unique_ptr<ConsentStore> consent;
    ConsentRequest request;
    ProviderFactory factory;
    Pipeline() {
        consent = std::make_unique<ConsentStore>(consentDir.filePath(QStringLiteral("consent.ini")));  // never the user's settings
        request.providerName = QStringLiteral("local-compatible@127.0.0.1");
        request.destination = QStringLiteral("http://127.0.0.1:%1").arg(server.port());
        request.dataCategories = defaultDataCategories();
        request.model = QString::fromLatin1(kModel);
        request.maxOutputTokensPerRequest = 1024;
        server.body = kAnswer;
    }
    void reloadConsent() { consent = std::make_unique<ConsentStore>(consentDir.filePath(QStringLiteral("consent.ini"))); }
    Result<std::unique_ptr<ProviderChain>> chain() {
        ProviderChainOptions o;
        o.entry = ProviderEntryPoint::ComposerSession;
        LlmEndpointConfig c;
        c.baseUrl = server.url();
        c.model = QString::fromLatin1(kModel);
        c.maxTokens = 256;
        c.timeoutMs = 20000;
        c.network.mode = NetworkMode::LocalOnly;
        c.consentPolicy.loopback = LoopbackConsent::Require;  // consent is mandatory for this local server
        c.consent = consentCheckFor(*consent, request);      // the embedded check, as the studio builds it
        o.local = c;
        o.consentStore = consent.get();
        o.consentRequest = request;
        return factory.build(std::move(o));
    }
};

QByteArray bodyOf(const QByteArray& raw) {
    const int i = raw.indexOf("\r\n\r\n");
    return i < 0 ? QByteArray() : raw.mid(i + 4);
}

// One journaled request: intent, dispatch through the chain, then receipt (with a validated proposal) or failure.
struct Outcome {
    bool sent = false;
    StructuredResponse response;
};
Outcome journaled(ws::RequestJournal& journal, ws::WorkspaceService& svc, const ws::TaskId& task, ProviderChain& chain,
                  const StructuredRequest& req, bool storeResult) {
    Outcome out;
    ws::IntentInput in;
    in.task = task;
    in.requestDigest = digestOf(req.turns.front().text + "|" + std::to_string(ws::utcNow().ms));
    auto intent = journal.recordIntent(in);
    if (!intent.ok()) qFatal("intent: %s", intent.error().code.c_str());
    const ws::AttemptId attempt = intent.value().attempt;
    (void)journal.dispatch(attempt, [&](ws::DispatchPermit p) -> Status {
        if (auto c = p.consume(); !c.ok()) return c;
        out.response = chain.send(req);
        return okStatus();
    });
    if (out.response.ok && storeResult) {
        auto head = svc.snapshot("main").value();
        Composition changed = head.envelope.score;
        changed.tracks[0].notes[0].pitch = 38;
        ws::ReceiptInput receipt;
        receipt.attempt = attempt;
        receipt.proposed = ws::envelopeWithScore(head.envelope, changed, "bass tightened").value();
        receipt.provenance = R"({"role":"bass_specialist","profile":"pp_0a3e000000000027","model":"scripted-loopback"})";
        if (!journal.recordReceipt(receipt).ok()) qFatal("receipt");
    } else if (!out.response.ok) {
        (void)journal.recordFailure(attempt, out.response.failure.code, ws::Usage{});
    }
    return out;
}

}  // namespace

class TestFaultConsentRace : public QObject {
    Q_OBJECT
private slots:
    void completedRunningQueuedThenSwitchAndRestart();
    void payloadMinimizedAndRedacted();
    void sessionGrantEndsAtRestart();
};

// Edge case: a session-only grant does not survive a restart (a consent store reloaded from the same settings file).
void TestFaultConsentRace::sessionGrantEndsAtRestart() {
    Pipeline pipe;
    pipe.consent->grant(pipe.request, ConsentScope::Session);
    QCOMPARE(pipe.consent->grantFor(pipe.request), ConsentScope::Session);
    pipe.reloadConsent();  // restart
    QCOMPARE(pipe.consent->grantFor(pipe.request), ConsentScope::None);
    auto chain = pipe.chain();
    QVERIFY(chain.ok());
    const TransportCounters before = transportCounters();
    auto r = chain.value()->send(roleRequest("After restart."));
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.kind, FailureKind::ConsentRequired);
    QCOMPARE(pipe.server.requests.size(), 0);
    QCOMPARE(transportCounters().attempts, before.attempts);
}

void TestFaultConsentRace::completedRunningQueuedThenSwitchAndRestart() {
    Project proj;
    QVERIFY2(proj.setup().empty(), "setup");
    Pipeline pipe;
    pipe.consent->grant(pipe.request, ConsentScope::Persistent);
    auto chain = pipe.chain();
    QVERIFY2(chain.ok(), chain.ok() ? "" : chain.error().message.c_str());
    const TransportCounters start = transportCounters();
    auto svc = ws::WorkspaceService::open(proj.open(), proj.ids).take();
    ws::RequestJournal journal(proj.open(), proj.ids);

    // 1. Completed: answered and stored before anything shows it.
    const Outcome first = journaled(journal, svc, proj.task, *chain.value(), roleRequest("Tighten the bass of bar 1."), true);
    QVERIFY2(first.response.ok, first.response.failure.message.c_str());
    QCOMPARE(pipe.server.requests.size(), 1);
    QCOMPARE(journal.availableProposals(10).value().size(), std::size_t{1});

    // 2. Running: the server holds the request; consent is revoked while it is in flight.
    pipe.server.silent = true;
    bool revokedWhileRunning = false;
    QTimer watch;
    watch.setInterval(2);
    QObject::connect(&watch, &QTimer::timeout, [&] {
        if (pipe.server.requests.size() >= 2 && !revokedWhileRunning) {
            revokedWhileRunning = true;
            pipe.consent->revoke(pipe.request);  // the person withdraws consent
            watch.stop();
        }
    });
    watch.start();
    const Outcome running = journaled(journal, svc, proj.task, *chain.value(), roleRequest("Now bar 2."), true);
    QVERIFY(revokedWhileRunning);
    QVERIFY(!running.response.ok);
    QVERIFY2(running.response.failure.kind == FailureKind::Cancelled || running.response.failure.kind == FailureKind::ConsentRequired,
             running.response.failure.code.c_str());
    QCOMPARE(pipe.server.requests.size(), 2);
    const std::uint64_t attemptsAtRevocation = transportCounters().attempts;

    // 3. Queued: two more requests after the revocation never reach the transport.
    for (const char* prompt : {"Bar 3 please.", "Bar 4 please."}) {
        const Outcome queued = journaled(journal, svc, proj.task, *chain.value(), roleRequest(prompt), true);
        QVERIFY(!queued.response.ok);
        QCOMPARE(queued.response.failure.kind, FailureKind::ConsentRequired);
    }
    QCOMPARE(pipe.server.requests.size(), 2);
    QCOMPARE(transportCounters().attempts, attemptsAtRevocation);
    QCOMPARE(transportCounters().attempts - start.attempts, std::uint64_t{2});
    // The completed result is retained.
    QCOMPARE(journal.availableProposals(10).value().size(), std::size_t{1});

    // 4. Switch branch: nothing is sent.
    auto alt = svc.createBranch("alternative", ws::BranchKind::Alternative, "main", ws::Actor::user());
    QVERIFY(alt.ok());
    auto other = ws::DocumentBridge::attach(svc, "alternative");
    QVERIFY(other.ok());
    Composition edited = other.value().score();
    edited.tracks[0].notes[5].pitch = 45;
    QVERIFY(other.value().edit(edited, "edit on the alternative").ok());
    QCOMPARE(pipe.server.requests.size(), 2);

    // 5. Restart: close, reopen with a consent store read from the same settings file.
    const std::size_t proposalsBefore = journal.availableProposals(10).value().size();
    chain.value().reset();
    proj.close();
    pipe.reloadConsent();
    QCOMPARE(pipe.consent->grantFor(pipe.request), ConsentScope::None);  // the persistent grant was removed by the revocation
    auto svc2 = ws::WorkspaceService::open(proj.open(), proj.ids);
    QVERIFY(svc2.ok());
    auto scan = ws::scanRecovery(svc2.value());
    QVERIFY(scan.ok());
    ws::RequestJournal journal2(proj.open(), proj.ids);
    QCOMPARE(journal2.availableProposals(10).value().size(), proposalsBefore);  // completed result retained after restart
    QCOMPARE(pipe.server.requests.size(), 2);  // reopening sent nothing
    auto chain2 = pipe.chain();
    QVERIFY(chain2.ok());
    const Outcome afterRestart = journaled(journal2, svc2.value(), proj.task, *chain2.value(), roleRequest("Bar 5."), true);
    QVERIFY(!afterRestart.response.ok);
    QCOMPARE(afterRestart.response.failure.kind, FailureKind::ConsentRequired);
    QCOMPARE(pipe.server.requests.size(), 2);
    QCOMPARE(transportCounters().attempts - start.attempts, std::uint64_t{2});
    // A new explicit grant is required before anything is sent again; then exactly one request goes out.
    pipe.server.silent = false;
    pipe.consent->grant(pipe.request, ConsentScope::Session);
    auto chain3 = pipe.chain();
    QVERIFY(chain3.ok());
    const Outcome regranted = journaled(journal2, svc2.value(), proj.task, *chain3.value(), roleRequest("Bar 6."), false);
    QVERIFY2(regranted.response.ok, regranted.response.failure.message.c_str());
    QCOMPARE(pipe.server.requests.size(), 3);
    qInfo("MG-566 consent race (scripted loopback server, real adapter and guarded transport): 1 completed and stored, 1 ended "
          "while running by the revocation (%s), 2 queued refused before the transport, branch switch and restart sent nothing, "
          "the persistent grant was gone after restart, the stored result was retained; server requests 3 (the last after a new "
          "explicit grant), transport attempts after revocation 0 until the new grant",
          running.response.failure.code.c_str());
}

void TestFaultConsentRace::payloadMinimizedAndRedacted() {
    Pipeline pipe;
    pipe.consent->grant(pipe.request, ConsentScope::Session);
    auto chain = pipe.chain();
    QVERIFY(chain.ok());
    const std::string sensitive = std::string("Tighten the bass. My key is ") + kFakeKey +
                                  ", my file is D:\\Studio\\someone\\Music\\song.mgproj and mail me at someone@example.com.";
    const StructuredRequest req = roleRequest(sensitive);
    const PayloadPreview preview = chain.value()->previewPayload(req);
    auto r = chain.value()->send(req);
    QVERIFY2(r.ok, r.failure.message.c_str());
    QCOMPARE(pipe.server.requests.size(), 1);
    const QByteArray body = bodyOf(pipe.server.requests.front());
    QCOMPARE(body, preview.body);  // exactly what the preview showed
    QVERIFY(!body.contains("sk-ant"));
    QVERIFY(!body.contains(kFakeKey));
    QVERIFY(!body.contains("D:\\\\Studio"));
    QVERIFY(!body.contains("someone\\\\Music"));
    QVERIFY(!body.contains("someone@example.com"));
    QVERIFY(!body.contains("transcript"));
    QVERIFY(preview.report.secrets >= 1 && preview.report.paths >= 1 && preview.report.emails >= 1);
    // Only the request's own fields travel: model, messages (system + user), limits.
    auto j = Json::parse(body.toStdString());
    QVERIFY(j.ok());
    QVERIFY(j.value().contains("messages"));
    QCOMPARE(j.value()["messages"].size(), std::size_t{2});
    // Revoked: nothing more is transmitted, even for the same request.
    pipe.consent->revoke(pipe.request);
    QVERIFY(!chain.value()->send(req).ok);
    QCOMPARE(pipe.server.requests.size(), 1);
    qInfo("MG-566 privacy: transmitted body equals the payload preview; key, path and e-mail redacted (%d secrets, %d paths, %d "
          "e-mails); 2 messages only; nothing sent after revocation",
          preview.report.secrets, preview.report.paths, preview.report.emails);
}

MG_QTEST_MAIN(test_fault_consent_race, TestFaultConsentRace)
#include "test_fault_consent_race.moc"
