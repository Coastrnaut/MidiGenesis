// MG-587: one-step Claude connect through the service layer. Every exchange is with a scripted MOCK transport (or, in one
// case, a 127.0.0.1 mock server through the real guarded transport); bodies are hand-written in the shapes documented by
// the official List Models and errors references (read 2026-12-01, register S1030/S1031). No real network call, no real
// key: every key-shaped text below contains "fake". A real connect is MG-606 and is not claimed here.
#include "mg_test_main.h"
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>
#include <deque>
#include <filesystem>
#include <fstream>

#include "../support/mock_http_server.h"
#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/qt/claude_connect_service.h"
#include "midigenesis/qt/provider_profiles.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/workspace/consent_store.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;

namespace {
// Takes the key and the permission as the studio does; `afterConsent` runs behind the permission step, and `profileFails` ends the connection.
struct StepsPort final : ClaudeConnectCommitPort {
    StudioConnectCommitPort& real;
    std::function<void()> afterConsent;
    bool profileFails = false;
    explicit StepsPort(StudioConnectCommitPort& r) : real(r) {}
    Status storeKey(const std::string& k) override { return real.storeKey(k); }
    Status recordConsent(const ListedClaudeModel& m) override {
        const Status s = real.recordConsent(m);
        if (afterConsent) afterConsent();
        return s;
    }
    Status applyProfile(const ListedClaudeModel& m) override {
        return profileFails ? Status::fail("connect.settings_write", "simulated settings failure") : real.applyProfile(m);
    }
    Status rollback() override { return real.rollback(); }
};
ConsentRequest consentForModel(const QString& id) {
    ProviderSettings p;
    p.provider = ProviderChoice::Claude;
    p.claudeModel = id;
    return consentRequestFor(p);
}
const QString kFakeKey = QStringLiteral("sk-ant-api03-fake-connect-service-0000000000");

class MemoryStore : public CredentialStore {
public:
    std::map<QString, QString> items;
    bool failWrites = false, failRemove = false;
    int goodWrites = -1;       // MG-4855: after this many the store refuses; -1: no limit
    bool unreadable = false;   // the store is there but answers no question
    bool noValue = false;      // something is stored, and its value can't be read
    bool lateAnswer = false;   // the next write is done, and reported as failed
    bool unsupported = false;  // this computer has no key store
    bool lostAfter = false;    // after the late answer the store can't be read any more
    std::function<void()> onWrite;  // MG-5303: runs when a value was just written
    int writes = 0, removes = 0;
    Result<bool> holds(const QString& t) const override {
        if (unsupported) return Result<bool>::fail("cred.unsupported", "no key store (simulated)");
        if (unreadable) return Result<bool>::fail("cred.read_failed", "simulated Credential Manager failure (read)");
        return items.count(t) > 0;
    }
    std::optional<QString> read(const QString& t) const override {
        if (unreadable || noValue) return std::nullopt;
        auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override {
        if (unsupported) return Result<bool>::fail("cred.unsupported", "no key store (simulated)");
        if (failWrites || goodWrites == 0) return Result<bool>::fail("cred.write_failed", "simulated Credential Manager failure");
        if (goodWrites > 0) --goodWrites;
        ++writes;
        items[t] = s;
        if (onWrite) onWrite();
        if (lateAnswer) {
            lateAnswer = false;
            if (lostAfter) unreadable = true, goodWrites = 0;
            return Result<bool>::fail("cred.write_failed", "the store's answer came too late (simulated)");
        }
        return true;
    }
    Result<bool> remove(const QString& t) override {
        if (unsupported) return Result<bool>::fail("cred.unsupported", "no key store (simulated)");
        if (failRemove) return Result<bool>::fail("cred.delete_failed", "simulated Credential Manager failure (delete)");
        ++removes;
        return items.erase(t) > 0;
    }
    QString backendName() const override { return "memory (test)"; }
};

QByteArray modelJson(const QString& id, const QString& name, const QString& created, const QString& line, const QString& lifecycle = "active") {
    QJsonObject o{{"type", "model"}, {"id", id}, {"display_name", name}, {"created_at", created}, {"lifecycle", lifecycle},
                  {"max_input_tokens", 200000}, {"max_tokens", 64000}};
    o["line"] = line.isEmpty() ? QJsonValue(QJsonValue::Null) : QJsonValue(line);
    return QJsonDocument(o).toJson(QJsonDocument::Compact);
}
QByteArray pageJson(const QList<QByteArray>& models, bool hasMore, const QString& lastId) {
    QJsonArray data;
    for (const auto& m : models) data.append(QJsonDocument::fromJson(m).object());
    QJsonObject o{{"data", data}, {"has_more", hasMore}};
    o["last_id"] = lastId.isEmpty() ? QJsonValue(QJsonValue::Null) : QJsonValue(lastId);
    o["first_id"] = QJsonValue(QJsonValue::Null);
    return QJsonDocument(o).toJson(QJsonDocument::Compact);
}
QByteArray errorBody(const QString& type, const QString& msg) {
    return QJsonDocument(QJsonObject{{"type", "error"}, {"error", QJsonObject{{"type", type}, {"message", msg}}}, {"request_id", "req_fake_1"}})
        .toJson(QJsonDocument::Compact);
}

const QByteArray kPage1 = pageJson({modelJson("claude-sonnet-x", "Claude Sonnet X", "2026-10-01T00:00:00Z", "sonnet"),
                                    modelJson("claude-opus-old", "Claude Opus Old", "2026-03-01T00:00:00Z", "opus")},
                                   true, "claude-opus-old");
const QByteArray kPage2 = pageJson({modelJson("claude-opus-new", "Claude Opus New", "2026-09-21T00:00:00Z", "opus"),
                                    modelJson("claude-haiku-y", "Claude Haiku Y", "2026-08-01T00:00:00Z", "haiku")},
                                   false, "claude-haiku-y");

// Scripted MOCK transport: records every request it is handed and answers from the script.
struct ScriptedTransport {
    struct Reply {
        int status = 200;
        QByteArray body;
        bool networkError = false;
        bool policyRefused = false;
    };
    std::deque<Reply> script;
    std::vector<GuardedHttpRequest> seen;
    std::vector<PolicyDecision> decisions;
    std::function<void()> onRequest;  // MG-5303: what happens elsewhere while the list is fetched
    ModelsTransport fn() {
        return [this](const GuardedHttpRequest& r, const std::atomic<bool>&) {
            seen.push_back(r);
            if (onRequest) onRequest();
            GuardedHttpResult res;
            res.decision = evaluateEndpoint(r.url, r.network);  // the same policy the real transport applies first
            decisions.push_back(res.decision);
            if (!res.decision.allowed) return res;
            Reply rep;
            if (!script.empty()) {
                rep = script.front();
                script.pop_front();
            } else {
                rep.networkError = true;
            }
            if (rep.policyRefused) {
                res.decision.allowed = false;
                res.decision.code = "net.not_allowlisted";
                res.decision.reason = "refused (mock)";
                return res;
            }
            if (rep.networkError) {
                res.networkError = true;
                res.errorString = "connection refused (mock) " + kFakeKey;  // a transport text that echoes the key
                return res;
            }
            res.status = rep.status;
            res.body = rep.body;
            return res;
        };
    }
};

struct Fixture {
    QTemporaryDir dir;
    QString settingsFile, consentFile, workspaceDir;
    std::shared_ptr<MemoryStore> store = std::make_shared<MemoryStore>();
    std::shared_ptr<ConsentStore> consent;
    ScriptedTransport transport;
    std::unique_ptr<HttpClaudeModelsPort> models;
    std::unique_ptr<StudioConnectCommitPort> commit;
    Fixture() {
        settingsFile = dir.filePath("studio.ini");
        consentFile = dir.filePath("consent.ini");
        workspaceDir = dir.filePath("workspace");
        QDir().mkpath(workspaceDir);
        consent = std::make_shared<ConsentStore>(consentFile);
        ClaudeModelsHttpConfig cfg;  // official base URL; transport is the scripted mock
        cfg.transport = transport.fn();
        cfg.transportIsMock = true;
        models = std::make_unique<HttpClaudeModelsPort>(cfg);
        commit = std::make_unique<StudioConnectCommitPort>(store, consent, settingsFile);
    }
    ClaudeConnector connector() { return ClaudeConnector(*models, *commit); }
};

// The real port, with a last step that fails after `before` has run.
struct LaterStepFails final : ClaudeConnectCommitPort {
    StudioConnectCommitPort& real;
    std::function<void()> before;
    bool profileFirst = false;
    explicit LaterStepFails(StudioConnectCommitPort& r) : real(r) {}
    Status storeKey(const std::string& k) override { return real.storeKey(k); }
    Status recordConsent(const ListedClaudeModel& m) override { return real.recordConsent(m); }
    Status applyProfile(const ListedClaudeModel& m) override {
        if (profileFirst && !real.applyProfile(m).ok()) return Status::fail("test.profile", "the profile was not applied");
        before();
        return Status::fail("connect.settings_write", "simulated settings failure");
    }
    Status rollback() override { return real.rollback(); }
};

const QByteArray kOpusZ = pageJson({modelJson("claude-opus-z", "Claude Opus Z", "2026-11-30T00:00:00Z", "opus")}, false, "");

QStringList g_log;  // every Qt message emitted while the tests run
void captureMessages(QtMsgType, const QMessageLogContext&, const QString& msg) { g_log << msg; }

// Every byte of every file under `root` and every captured log line, checked for the key (raw and UTF-16).
int keyOccurrences(const QString& root) {
    int n = 0;
    QDirIterator it(root, QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        QFile f(it.next());
        if (!f.open(QIODevice::ReadOnly)) continue;
        const QByteArray all = f.readAll();
        n += all.count(kFakeKey.toUtf8());
        QByteArray utf16(reinterpret_cast<const char*>(kFakeKey.utf16()), kFakeKey.size() * 2);
        n += all.count(utf16);
    }
    for (const auto& l : g_log) n += l.count(kFakeKey);
    return n;
}
std::atomic<bool> g_noCancel{false};
}  // namespace

class TestClaudeConnect : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { qInstallMessageHandler(captureMessages); }
    void cleanupTestCase() { qInstallMessageHandler(nullptr); }
    void requestScopedNetworkAdmitsOnlyTheOfficialOrigin();
    void connectsNewestOpusAcrossPages();
    void updatesAnExistingConnection();
    void typedFailuresStoreNothing();
    void refusalsSendNothing();
    void storeFailureRollsBack();
    void aRollbackThatFailsIsNamed();
    void aPermissionThatCannotBeSavedOrWithdrawnIsNamed();
    void aPermissionThatWasSavedButReportedAsFailedIsTakenBack();
    void anEarlierPermissionOutlivesAFailedConnection();
    void aSavedPermissionBelowASessionOneIsKept();
    void aPermissionWithdrawnElsewhereIsSavedAgain();
    void aWithdrawalAfterTheYesWins();
    void aWithdrawalBetweenLookAndSavingWins();
    void aWithdrawalThatCouldNotBeStoredHoldsToo();
    void inDoubtNothingIsSaved();
    void onlyALaterWithdrawalOfThisPermissionStopsIt();
    void usingTheOfferedModelIsANewYes();
    void whatAnotherProgramDidToTheKeyMeanwhileStays();
    void anUnreadableStoreLosesNoKey();
    void aStoreThatTakesTheKeyAndReportsAFailureLosesNoKey();
    void noOpusOffersBestAvailable();
    void realGuardedTransportOnLoopback();
    void keyNeverLeaksAnywhere();
};

void TestClaudeConnect::requestScopedNetworkAdmitsOnlyTheOfficialOrigin() {
    const auto n = connectCheckNetwork(kAnthropicApiBase);
    QCOMPARE(int(n.mode), int(NetworkMode::ApprovedRemote));
    QCOMPARE(int(n.allowlist.size()), 1);
    QVERIFY(evaluateEndpoint("https://api.anthropic.com/v1/models?limit=1000", n).allowed);
    QVERIFY(!evaluateEndpoint("https://example.com/v1/models", n).allowed);
    QVERIFY(!evaluateEndpoint("http://api.anthropic.com/v1/models", n).allowed);  // TLS only
    const auto other = connectCheckNetwork("https://example.com");
    QVERIFY(other.allowlist.empty());
    QVERIFY(!evaluateEndpoint("https://example.com/v1/models", other).allowed);
    QCOMPARE(int(connectCheckNetwork("http://127.0.0.1:9").mode), int(NetworkMode::LocalOnly));
}

void TestClaudeConnect::connectsNewestOpusAcrossPages() {
    Fixture fx;
    {  // pre-existing unrelated allowlist entry and a local profile must survive
        QSettings s(fx.settingsFile, QSettings::IniFormat);
        NetworkSettings n;
        n.allowlist.push_back({"llm.example.org", 443, "my host", false});
        saveNetworkSettings(s, n);
        s.setValue("studio/unrelated", "kept");
    }
    fx.transport.script = {{200, kPage1}, {200, kPage2}};
    auto conn = fx.connector();
    const auto r = conn.connect(kFakeKey.toStdString(), true, g_noCancel);
    QVERIFY2(r.connected, r.statusText.c_str());
    QVERIFY(r.mockTransport);  // labelled mock: never a real connection
    QCOMPARE(QString::fromStdString(r.model.id), QString("claude-opus-new"));
    QCOMPARE(QString::fromStdString(r.statusText), QString("Connected: Claude Opus New"));
    // Two GET requests with the documented query, pinned version and bearer key, through the scoped policy.
    QCOMPARE(int(fx.transport.seen.size()), 2);
    QCOMPARE(fx.transport.seen[0].url, QString("https://api.anthropic.com/v1/models?limit=1000"));
    QCOMPARE(fx.transport.seen[1].url, QString("https://api.anthropic.com/v1/models?limit=1000&after_id=claude-opus-old"));
    QCOMPARE(fx.transport.seen[0].method, QByteArray("GET"));
    QVERIFY(fx.transport.seen[0].body.isEmpty());
    QCOMPARE(fx.transport.seen[0].maxResponseBytes, kConnectModelsMaxBytes);
    bool version = false, bearer = false;
    for (const auto& [k, v] : fx.transport.seen[0].headers) {
        version = version || (k == "anthropic-version" && v == kAnthropicApiVersion);
        bearer = bearer || (k == "authorization" && v == "Bearer " + kFakeKey.toUtf8());
    }
    QVERIFY(version && bearer);
    QVERIFY(fx.transport.decisions[0].allowed);
    QCOMPARE(fx.transport.decisions[0].code, QString("net.ok_allowlisted"));
    // The key is in the credential store only.
    QCOMPARE(fx.store->read(kClaudeCredentialTarget).value_or(""), kFakeKey);
    // Settings: provider claude, model, official endpoint; network allowlist gained the official origin; old entry kept.
    QSettings s(fx.settingsFile, QSettings::IniFormat);
    const auto p = loadProviderSettings(s);
    QCOMPARE(int(p.provider), int(ProviderChoice::Claude));
    QCOMPARE(p.claudeModel, QString("claude-opus-new"));
    QVERIFY(p.claudeEndpoint.isEmpty());
    const auto n = loadNetworkSettings(s);
    QCOMPARE(int(n.mode), int(NetworkMode::ApprovedRemote));
    QStringList hosts;
    for (const auto& e : n.allowlist) hosts << e.host;
    QVERIFY(hosts.contains("api.anthropic.com") && hosts.contains("llm.example.org"));
    QCOMPARE(s.value("studio/unrelated").toString(), QString("kept"));
    // Provider profile and persistent consent for exactly this destination and model.
    const auto reg = loadProviderProfiles(s);
    const auto prof = profileFromSettings(p);
    QVERIFY(prof.ok() && reg.find(prof.value().id) != nullptr);
    QCOMPARE(int(fx.consent->grantFor(consentRequestFor(p))), int(ConsentScope::Persistent));
    // The adapter configuration the studio builds from these settings is ready to send (consent check passes).
    const auto cc = claudeConfigFrom(p, n, makeCredentialSource(fx.store, {}), consentCheckFor(*fx.consent, consentRequestFor(p)));
    QVERIFY(cc.consent && cc.consent());
    QCOMPARE(cc.model, QString("claude-opus-new"));
}

void TestClaudeConnect::updatesAnExistingConnection() {
    Fixture fx;
    fx.transport.script = {{200, kPage1}, {200, kPage2}};
    QVERIFY(fx.connector().connect(kFakeKey.toStdString(), true, g_noCancel).connected);
    const QString newKey = QStringLiteral("sk-ant-api03-fake-second-key-11111111111");
    fx.transport.script = {{200, pageJson({modelJson("claude-opus-next", "Claude Opus Next", "2026-11-30T00:00:00Z", "opus")}, false, "")}};
    const auto r = fx.connector().connect(newKey.toStdString(), true, g_noCancel);
    QVERIFY(r.connected);
    QCOMPARE(fx.store->read(kClaudeCredentialTarget).value_or(""), newKey);
    QSettings s(fx.settingsFile, QSettings::IniFormat);
    QCOMPARE(loadProviderSettings(s).claudeModel, QString("claude-opus-next"));
}

void TestClaudeConnect::typedFailuresStoreNothing() {
    struct Case {
        ScriptedTransport::Reply reply;
        ConnectErrorKind expect;
    };
    const QList<Case> cases = {
        {{401, errorBody("authentication_error", "invalid x-api-key " + kFakeKey)}, ConnectErrorKind::InvalidKey},
        {{403, errorBody("permission_error", "no permission")}, ConnectErrorKind::NoAccess},
        {{429, errorBody("rate_limit_error", "slow down")}, ConnectErrorKind::RateLimited},
        {{529, errorBody("overloaded_error", "overloaded")}, ConnectErrorKind::RateLimited},
        {{500, errorBody("api_error", "internal")}, ConnectErrorKind::ProviderError},
        {{402, errorBody("billing_error", "billing")}, ConnectErrorKind::ProviderError},
        {{0, {}, true}, ConnectErrorKind::Network},
        {{0, {}, false, true}, ConnectErrorKind::Network},
        {{200, "not json"}, ConnectErrorKind::Malformed},
        {{200, pageJson({}, false, "")}, ConnectErrorKind::NoModels},
    };
    for (const auto& c : cases) {
        Fixture fx;
        fx.transport.script = {c.reply};
        const auto r = fx.connector().connect(kFakeKey.toStdString(), true, g_noCancel);
        QVERIFY(!r.connected);
        QCOMPARE(int(r.error.kind), int(c.expect));
        QVERIFY(!QString::fromStdString(r.statusText).contains(kFakeKey));
        QVERIFY(fx.store->items.empty());
        QSettings s(fx.settingsFile, QSettings::IniFormat);
        QVERIFY(s.allKeys().isEmpty());
        QCOMPARE(int(fx.transport.seen.size()), 1);  // no automatic retry
    }
    // Endless pagination stops at the bound.
    Fixture fx;
    for (int i = 0; i < kMaxModelsPages + 3; ++i)
        fx.transport.script.push_back({200, pageJson({modelJson(QString("m%1").arg(i), "M", "2026-01-01T00:00:00Z", "opus")}, true, QString("m%1").arg(i))});
    const auto r = fx.connector().connect(kFakeKey.toStdString(), true, g_noCancel);
    QCOMPARE(int(r.error.kind), int(ConnectErrorKind::Malformed));
    QCOMPARE(int(fx.transport.seen.size()), kMaxModelsPages);
    QVERIFY(fx.store->items.empty());
}

void TestClaudeConnect::refusalsSendNothing() {
    Fixture fx;
    auto conn = fx.connector();
    QCOMPARE(int(conn.connect("fake", true, g_noCancel).error.kind), int(ConnectErrorKind::KeyFormat));
    QCOMPARE(int(conn.connect(kFakeKey.toStdString() + " x", true, g_noCancel).error.kind), int(ConnectErrorKind::KeyFormat));
    QCOMPARE(int(conn.connect(kFakeKey.toStdString(), false, g_noCancel).error.kind), int(ConnectErrorKind::ConsentMissing));
    std::atomic<bool> cancelled{true};
    QCOMPARE(int(conn.connect(kFakeKey.toStdString(), true, cancelled).error.kind), int(ConnectErrorKind::Cancelled));
    QVERIFY(fx.transport.seen.empty());
    QVERIFY(fx.store->items.empty());
}

void TestClaudeConnect::storeFailureRollsBack() {
    // A previous connection exists; the Credential Manager write fails: everything stays as it was.
    Fixture fx;
    fx.transport.script = {{200, kPage1}, {200, kPage2}};
    QVERIFY(fx.connector().connect(kFakeKey.toStdString(), true, g_noCancel).connected);
    QSettings before(fx.settingsFile, QSettings::IniFormat);
    QMap<QString, QVariant> snapshot;
    for (const auto& k : before.allKeys()) snapshot[k] = before.value(k);
    fx.store->failWrites = true;
    fx.transport.script = {{200, pageJson({modelJson("claude-opus-z", "Claude Opus Z", "2026-11-30T00:00:00Z", "opus")}, false, "")}};
    const auto r = fx.connector().connect("sk-ant-api03-fake-other-key-22222222222", true, g_noCancel);
    QVERIFY(!r.connected);
    QCOMPARE(int(r.error.kind), int(ConnectErrorKind::StoreFailed));
    QCOMPARE(fx.store->read(kClaudeCredentialTarget).value_or(""), kFakeKey);
    QSettings after(fx.settingsFile, QSettings::IniFormat);
    QMap<QString, QVariant> now;
    for (const auto& k : after.allKeys()) now[k] = after.value(k);
    QCOMPARE(now, snapshot);

    // Settings step fails (invalid model id from the server): the new key is removed again and consent revoked.
    Fixture fx2;
    fx2.transport.script = {{200, pageJson({modelJson("claude opus bad id", "Claude Opus Bad", "2026-11-30T00:00:00Z", "opus")}, false, "")}};
    const auto r2 = fx2.connector().connect(kFakeKey.toStdString(), true, g_noCancel);
    QCOMPARE(int(r2.error.kind), int(ConnectErrorKind::StoreFailed));
    QVERIFY(fx2.store->items.empty());
    QSettings s2(fx2.settingsFile, QSettings::IniFormat);
    QVERIFY(s2.allKeys().isEmpty());
}

// MG-4855 (X-6): a later step fails and the earlier state can't be put back: the message names it and never says "Nothing was changed".
void TestClaudeConnect::aRollbackThatFailsIsNamed() {
    const QString earlier = "sk-ant-api03-fake-earlier-key-3333333333";
    const auto badModel = pageJson({modelJson("claude opus bad id", "Claude Opus Bad", "2026-11-30T00:00:00Z", "opus")}, false, "");
    const auto attempt = [&](Fixture& fx) {
        fx.transport.script = {{200, badModel}};  // a later step refuses this model id
        const auto r = fx.connector().connect(kFakeKey.toStdString(), true, g_noCancel);
        const QString text = QString::fromStdString(r.error.message);
        if (r.connected || r.error.kind != ConnectErrorKind::StoreFailed || r.statusText != r.error.message || text.contains(kFakeKey) || text.contains(earlier))
            return QStringLiteral("unexpected: ") + text;
        return text;
    };
    {   // the earlier key can't be written back
        Fixture fx;
        fx.store->items[kClaudeCredentialTarget] = earlier;
        fx.store->goodWrites = 1;
        const QString text = attempt(fx);
        QVERIFY2(text.contains("your earlier Claude key could not be put back; the key you just entered is still stored; enter the key you want to use again"), qPrintable(text));
        QVERIFY2(!text.contains("another key") && !text.contains("Nothing was changed"), qPrintable(text));
        QCOMPARE(fx.store->items[kClaudeCredentialTarget], kFakeKey);
    }
    {   // another program stores its own key right after the earlier one was written back
        Fixture fx;
        const QString others = "sk-ant-api03-fake-others-key-4444444444";
        fx.store->items[kClaudeCredentialTarget] = earlier;
        fx.store->onWrite = [&] { if (fx.store->writes == 2) fx.store->items[kClaudeCredentialTarget] = others; };
        const QString text = attempt(fx);
        QVERIFY2(text.contains("could not be put back, and another key is stored instead") && !text.contains("just entered") && !text.contains(others), qPrintable(text));
        QCOMPARE(fx.store->items[kClaudeCredentialTarget], others);
    }
    {   // there was no key, and the new one can't be deleted
        Fixture fx;
        fx.store->failRemove = true;
        const QString text = attempt(fx);
        QVERIFY2(text.contains("the key you just entered could not be deleted") && !text.contains("Nothing was changed"), qPrintable(text));
    }
    {   // everything is put back
        Fixture fx;
        fx.store->items[kClaudeCredentialTarget] = earlier;
        const QString text = attempt(fx);
        QVERIFY2(text.contains("Nothing was changed"), qPrintable(text));
        QCOMPARE(fx.store->items[kClaudeCredentialTarget], earlier);
    }
}

// MG-4855: the consent file is damaged before the consent step, or after it (then a later step fails).
void TestClaudeConnect::aPermissionThatCannotBeSavedOrWithdrawnIsNamed() {
    const auto damage = [](const QString& file) {
        QFile f(file);
        return f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write("{ damaged") > 0;
    };
    const auto newest = pageJson({modelJson("claude-opus-z", "Claude Opus Z", "2026-11-30T00:00:00Z", "opus")}, false, "");
    {
        Fixture fx;
        QVERIFY(damage(fx.consent->storePath()));
        fx.transport.script = {{200, newest}};
        const auto r = fx.connector().connect(kFakeKey.toStdString(), true, g_noCancel);
        const QString text = QString::fromStdString(r.error.message);
        QVERIFY(!r.connected && r.error.kind == ConnectErrorKind::StoreFailed);
        QVERIFY2(text.contains("saving the permission to contact Claude failed") && text.contains("Nothing was changed"), qPrintable(text));
        QVERIFY(fx.store->items.empty());
    }
    Fixture fx;
    LaterStepFails port(*fx.commit);
    bool damaged = false;
    port.before = [&] { damaged = damage(fx.consent->storePath()); };
    fx.transport.script = {{200, newest}};
    const auto r = ClaudeConnector(*fx.models, port).connect(kFakeKey.toStdString(), true, g_noCancel);
    const QString text = QString::fromStdString(r.error.message);
    QVERIFY(damaged && !r.connected);
    QVERIFY2(text.contains("permission to contact Claude may have been saved") && text.contains("press Revoke all") && !text.contains("Nothing was changed"), qPrintable(text));
    QVERIFY(fx.store->items.empty());  // the key itself was taken back

    // The settings were written and can't be written back: the file is read-only by then.
    Fixture fx2;
    LaterStepFails port2(*fx2.commit);
    port2.profileFirst = true;
    bool locked = false;
    port2.before = [&] { locked = QFile::setPermissions(fx2.settingsFile, QFile::ReadOwner | QFile::ReadUser); };
    fx2.transport.script = {{200, newest}};
    const auto r2 = ClaudeConnector(*fx2.models, port2).connect(kFakeKey.toStdString(), true, g_noCancel);
    const QString text2 = QString::fromStdString(r2.error.message);
    QVERIFY(QFile::setPermissions(fx2.settingsFile, QFile::ReadOwner | QFile::WriteOwner | QFile::ReadUser | QFile::WriteUser));
    QVERIFY(locked && !r2.connected);
    QVERIFY2(text2.contains("the earlier AI settings could not be written back") && !text2.contains("Nothing was changed"), qPrintable(text2));
    QVERIFY(fx2.store->items.empty());
}

// MG-4855 (ruling 490): the permission is in the file although its saving was reported as failed. It is taken back, and only it.
void TestClaudeConnect::aPermissionThatWasSavedButReportedAsFailedIsTakenBack() {
    const auto off = qScopeGuard([] { mg::ws::setConsentSavedForTest({}); });
    const auto newest = pageJson({modelJson("claude-opus-z", "Claude Opus Z", "2026-11-30T00:00:00Z", "opus")}, false, "");
    const auto cr = consentForModel("claude-opus-z"), other = consentForModel("claude-opus-old");
    for (const bool lost : {false, true}) {  // lost: after that the file can't be read any more, so it can't be taken back
        Fixture fx;
        fx.consent->grant(other, ConsentScope::Persistent);
        int asked = 0;
        ConsentScope between = ConsentScope::None;
        mg::ws::setConsentSavedForTest([&] { return ++asked == 1 ? Status::fail("ws.consent.store_io", "simulated: saved, and reported as failed") : okStatus(); });
        StepsPort port(*fx.commit);
        port.afterConsent = [&] {
            between = fx.consent->grantFor(cr);
            QFile f(fx.consent->storePath());
            if (lost) QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write("{ damaged") > 0);
        };
        fx.transport.script = {{200, newest}};
        const auto r = ClaudeConnector(*fx.models, port).connect(kFakeKey.toStdString(), true, g_noCancel);
        mg::ws::setConsentSavedForTest({});
        const QString text = QString::fromStdString(r.error.message);
        QVERIFY(!r.connected && r.error.kind == ConnectErrorKind::StoreFailed);
        QCOMPARE(between, ConsentScope::Persistent);  // it was in the file
        QVERIFY(fx.store->items.empty());
        if (!lost) {
            ConsentStore restarted(fx.consentFile);
            QCOMPARE(restarted.grantFor(cr), ConsentScope::None);
            QCOMPARE(restarted.grantFor(other), ConsentScope::Persistent);
        }
        QVERIFY2(text.contains("saving the permission to contact Claude failed; try to connect again"), qPrintable(text));
        QCOMPARE(text.contains("may have been saved") && text.contains("press Revoke all"), lost);
        QCOMPARE(text.contains("Nothing was changed"), !lost);
    }
}

// The person had allowed Claude before, for this session or for good. A connection that fails takes back its own permission, not
// that one, and no running AI job hears of a withdrawal. A real withdrawal is still heard.
void TestClaudeConnect::anEarlierPermissionOutlivesAFailedConnection() {
    const auto newest = pageJson({modelJson("claude-opus-z", "Claude Opus Z", "2026-11-30T00:00:00Z", "opus")}, false, "");
    const auto cr = consentForModel("claude-opus-z");
    for (const ConsentScope given : {ConsentScope::Session, ConsentScope::Persistent}) {
        for (const bool withdrawn : {false, true}) {  // the person withdraws it while the program connects
            Fixture fx;
            fx.consent->grant(cr, given);
            QStringList heard;
            fx.consent->addRevocationListener([&heard](const QString& key) { heard << key; });
            StepsPort port(*fx.commit);
            port.profileFails = true;
            if (withdrawn) port.afterConsent = [&] { (void)fx.consent->revokeAll(); };
            fx.transport.script = {{200, newest}};
            const auto r = ClaudeConnector(*fx.models, port).connect(kFakeKey.toStdString(), true, g_noCancel);
            QVERIFY(!r.connected);
            QCOMPARE(fx.consent->grantFor(cr), withdrawn ? ConsentScope::None : given);
            QCOMPARE(ConsentStore(fx.consentFile).grantFor(cr), withdrawn || given == ConsentScope::Session ? ConsentScope::None : given);
            QCOMPARE(heard.contains(consentKey(cr)), withdrawn);
            if (!withdrawn) QVERIFY2(heard.isEmpty(), qPrintable(heard.join(' ')));
        }
    }
}

// The person allowed Claude for good, and later for one session with imported material as well. A connection needs no new permission
// then: the saved one stays as it was, with its date, whether the connection fails or not, and so does the one for the session.
void TestClaudeConnect::aSavedPermissionBelowASessionOneIsKept() {
    const auto newest = pageJson({modelJson("claude-opus-z", "Claude Opus Z", "2026-11-30T00:00:00Z", "opus")}, false, "");
    const auto cr = consentForModel("claude-opus-z");
    auto imported = cr;
    imported.importedOrigin = "smf-import";
    imported.rightsConfirmed = true;
    for (const bool fails : {true, false}) {
        Fixture fx;
        fx.consent->grant(cr, ConsentScope::Persistent);
        fx.consent->grant(imported, ConsentScope::Session);
        const auto saved = [&] {
            QFile f(fx.consent->storePath());
            return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
        };
        const QByteArray before = saved();
        QVERIFY(!before.isEmpty());
        StepsPort port(*fx.commit);
        port.profileFails = fails;
        fx.transport.script = {{200, newest}};
        const auto r = ClaudeConnector(*fx.models, port).connect(kFakeKey.toStdString(), true, g_noCancel);
        QCOMPARE(r.connected, !fails);
        QCOMPARE(ConsentStore(fx.consentFile).grantFor(cr), ConsentScope::Persistent);  // after a restart
        QCOMPARE(saved(), before);
        QCOMPARE(fx.consent->grantFor(imported), ConsentScope::Session);
    }
}

// Another window or program took the saved permission back; then the person connects here. That is a new yes, and it is saved.
void TestClaudeConnect::aPermissionWithdrawnElsewhereIsSavedAgain() {
    const auto cr = consentForModel("claude-opus-z");
    Fixture fx;
    fx.consent->grant(cr, ConsentScope::Persistent);
    ConsentStore other(fx.consentFile);
    QVERIFY(!other.revoke(cr).notStored);
    QCOMPARE(fx.consent->grantFor(cr), ConsentScope::None);
    fx.transport.script = {{200, pageJson({modelJson("claude-opus-z", "Claude Opus Z", "2026-11-30T00:00:00Z", "opus")}, false, "")}};
    const auto r = fx.connector().connect(kFakeKey.toStdString(), true, g_noCancel);
    QVERIFY2(r.connected, r.statusText.c_str());
    for (const ConsentStore* store : {fx.consent.get(), &other}) QCOMPARE(store->grantFor(cr), ConsentScope::Persistent);
    QCOMPARE(ConsentStore(fx.consentFile).grantFor(cr), ConsentScope::Persistent);  // after a restart
}

// MG-5303: the press on Connect is the yes. Whoever withdraws while the model list is fetched has the last word: nothing of the
// connection stays, an earlier one keeps its key and settings, and the next press is a new yes.
void TestClaudeConnect::aWithdrawalAfterTheYesWins() {
    const auto cr = consentForModel("claude-opus-z");
    const QString said = "Connecting was cancelled. Nothing was stored. (the consent was withdrawn)";
    enum Way { AllElsewhere, ThisOneElsewhere, AllHere };
    for (const Way way : {AllElsewhere, ThisOneElsewhere, AllHere}) {
        for (const bool connectedBefore : {false, true}) {
            Fixture fx;
            ConsentStore other(fx.consentFile);
            if (connectedBefore) {
                fx.transport.script = {{200, kOpusZ}};
                QVERIFY(fx.connector().connect("sk-ant-api03-fake-earlier-key-4444444444", true, g_noCancel).connected);
                QCOMPARE(other.grantFor(cr), ConsentScope::Persistent);
            }
            const auto settings = [&fx] {
                QSettings s(fx.settingsFile, QSettings::IniFormat);
                QMap<QString, QVariant> all;
                for (const auto& k : s.allKeys()) all[k] = s.value(k);
                return all;
            };
            const auto settingsBefore = settings();
            const auto keysBefore = fx.store->items;
            fx.transport.onRequest = [&] {
                if (way == AllElsewhere) (void)other.revokeAll();
                if (way == ThisOneElsewhere) (void)other.revoke(cr);
                if (way == AllHere) (void)fx.consent->revokeAll();
            };
            fx.transport.script = {{200, kOpusZ}};
            const auto r = fx.connector().connect(kFakeKey.toStdString(), true, g_noCancel);
            QVERIFY2(!r.connected, r.statusText.c_str());
            QCOMPARE(int(r.error.kind), int(ConnectErrorKind::Cancelled));
            QCOMPARE(QString::fromStdString(r.statusText), said);
            QVERIFY(fx.store->items == keysBefore);
            QVERIFY(settings() == settingsBefore);
            for (const ConsentStore* store : {fx.consent.get(), &other}) QCOMPARE(store->grantFor(cr), ConsentScope::None);
            QCOMPARE(ConsentStore(fx.consentFile).grantFor(cr), ConsentScope::None);  // after a restart

            fx.transport.onRequest = {};
            fx.transport.script = {{200, kOpusZ}};
            const auto again = fx.connector().connect(kFakeKey.toStdString(), true, g_noCancel);
            QVERIFY2(again.connected, again.statusText.c_str());
            for (const ConsentStore* store : {fx.consent.get(), &other}) QCOMPARE(store->grantFor(cr), ConsentScope::Persistent);
        }
    }
}

// The withdrawal comes after the program looked, while it stores the key. The permission doesn't count, and the key is put back;
// when the key store refuses that, the window says so instead of "Nothing was stored".
void TestClaudeConnect::aWithdrawalBetweenLookAndSavingWins() {
    const auto cr = consentForModel("claude-opus-z");
    const QString earlier = "sk-ant-api03-fake-earlier-key-4444444444";
    for (const bool refused : {false, true}) {
        Fixture fx;
        ConsentStore other(fx.consentFile);
        fx.store->items[kClaudeCredentialTarget] = earlier;
        int written = 0;
        fx.store->onWrite = [&] {
            if (++written > 1) return;  // the second one puts the earlier key back
            (void)other.revokeAll();
            if (refused) fx.store->goodWrites = 0;
        };
        fx.transport.script = {{200, kOpusZ}};
        const auto r = fx.connector().connect(kFakeKey.toStdString(), true, g_noCancel);
        const QString text = QString::fromStdString(r.statusText);
        QVERIFY2(!r.connected, qPrintable(text));
        for (const ConsentStore* store : {fx.consent.get(), &other}) QCOMPARE(store->grantFor(cr), ConsentScope::None);
        QCOMPARE(ConsentStore(fx.consentFile).grantFor(cr), ConsentScope::None);
        QVERIFY(!QSettings(fx.settingsFile, QSettings::IniFormat).contains("providers/claude/model"));
        QCOMPARE(int(r.error.kind), int(refused ? ConnectErrorKind::StoreFailed : ConnectErrorKind::Cancelled));
        if (refused) {
            QCOMPARE(QString::fromStdString(r.error.reason), QString("not_put_back"));
            QVERIFY2(text.contains("your earlier Claude key could not be put back") && text.contains("the consent was withdrawn") && !text.contains("Nothing was"), qPrintable(text));
        } else {
            QCOMPARE(text, QString("Connecting was cancelled. Nothing was stored. (the consent was withdrawn)"));
            QCOMPARE(fx.store->items[kClaudeCredentialTarget], earlier);
        }
    }
}

// A withdrawal that couldn't be stored holds in this program: made after the yes it stops the connection, made before it doesn't.
void TestClaudeConnect::aWithdrawalThatCouldNotBeStoredHoldsToo() {
    const auto cr = consentForModel("claude-opus-z");
    for (const bool afterTheYes : {false, true}) {
        Fixture fx;
        QFile inTheWay(QFileInfo(fx.consent->storePath()).dir().filePath(mg::ws::kWithdrawalsFolderName));  // a file where the folder should be
        QVERIFY(inTheWay.open(QIODevice::WriteOnly) && inTheWay.write("x") == 1);
        inTheWay.close();
        bool notStored = false;
        const auto withdraw = [&] { notStored = fx.consent->revokeAll().notStored.has_value(); };
        if (afterTheYes) fx.transport.onRequest = withdraw;
        else withdraw();
        fx.transport.script = {{200, kOpusZ}};
        const auto r = fx.connector().connect(kFakeKey.toStdString(), true, g_noCancel);
        QVERIFY(notStored);
        QVERIFY2(r.connected != afterTheYes, r.statusText.c_str());
        QCOMPARE(fx.consent->grantFor(cr), afterTheYes ? ConsentScope::None : ConsentScope::Persistent);
        QCOMPARE(fx.store->items.empty(), afterTheYes);
        if (afterTheYes) QCOMPARE(int(r.error.kind), int(ConnectErrorKind::Cancelled));
    }
}

// Whether something was withdrawn after the yes can't be known: nothing is saved, with the words for a permission that can't be
// saved. A permission that is stored and counts leaves no doubt.
void TestClaudeConnect::inDoubtNothingIsSaved() {
    const auto cr = consentForModel("claude-opus-z"), another = consentForModel("claude-opus-old");
    struct Case {
        const char* name;
        std::function<void(ConsentStore&, mg::ws::ConsentWithdrawals&)> before, meanwhile;
    };
    const auto cannotList = [](bool yes) {
        return [yes](ConsentStore&, mg::ws::ConsentWithdrawals& record) {
            mg::ws::ConsentWithdrawals::TestSwitches t;
            t.cannotList = yes;
            record.setTestSwitches(t);
        };
    };
    const auto entry = [](mg::ws::ConsentWithdrawals& record, const char* name) { return record.folder() / name; };
    const std::vector<Case> cases = {
        {"the record can't be read at the yes", cannotList(true), cannotList(false)},
        {"an entry after the yes is damaged", {},
         [&](ConsentStore& other, mg::ws::ConsentWithdrawals& record) {
             (void)other.revoke(another);
             std::ofstream(entry(record, "000001.json"), std::ios::binary | std::ios::trunc) << "{ damaged";
         }},
        {"an entry after the yes is missing", {},
         [&](ConsentStore& other, mg::ws::ConsentWithdrawals& record) {
             (void)other.revoke(another);
             (void)other.revoke(another);
             std::filesystem::remove(entry(record, "000001.json"));
         }},
        {"the entries from before the yes are gone", [&](ConsentStore& other, mg::ws::ConsentWithdrawals&) { (void)other.revoke(another); },
         [](ConsentStore&, mg::ws::ConsentWithdrawals& record) { std::filesystem::remove_all(record.folder()); }},
    };
    for (const auto& c : cases) {
        Fixture fx;
        ConsentStore other(fx.consentFile);
        const auto record = mg::ws::ConsentWithdrawals::at(mg::ws::resolveConsentStorePath(fx.consentFile.toStdString()));
        if (c.before) c.before(other, *record);
        fx.transport.onRequest = [&] { c.meanwhile(other, *record); };
        fx.transport.script = {{200, kOpusZ}};
        const auto r = fx.connector().connect(kFakeKey.toStdString(), true, g_noCancel);
        const QString text = QString::fromStdString(r.statusText);
        QVERIFY2(!r.connected && r.error.kind == ConnectErrorKind::StoreFailed, c.name);
        QVERIFY2(text.contains("saving the permission to contact Claude failed; try to connect again") && text.contains("Nothing was changed"), qPrintable(text));
        QVERIFY2(fx.store->items.empty() && fx.consent->grantFor(cr) == ConsentScope::None, c.name);

        fx.transport.onRequest = {};
        fx.transport.script = {{200, kOpusZ}};
        QVERIFY2(fx.connector().connect(kFakeKey.toStdString(), true, g_noCancel).connected, c.name);
        QVERIFY2(other.grantFor(cr) == ConsentScope::Persistent, c.name);
    }
    Fixture fx;
    fx.consent->grant(cr, ConsentScope::Persistent);
    const auto record = mg::ws::ConsentWithdrawals::at(mg::ws::resolveConsentStorePath(fx.consentFile.toStdString()));
    cannotList(true)(*fx.consent, *record);
    fx.transport.onRequest = [&] { cannotList(false)(*fx.consent, *record); };
    fx.transport.script = {{200, kOpusZ}};
    const auto r = fx.connector().connect(kFakeKey.toStdString(), true, g_noCancel);
    QVERIFY2(r.connected, r.statusText.c_str());

    // The same, but the stored permission is withdrawn elsewhere while the key is written. This press can't renew it: when it was
    // isn't known.
    const QString earlier = "sk-ant-api03-fake-earlier-key-4444444444";
    Fixture late;
    ConsentStore other(late.consentFile);
    late.consent->grant(cr, ConsentScope::Persistent);
    late.store->items[kClaudeCredentialTarget] = earlier;
    const auto lateRecord = mg::ws::ConsentWithdrawals::at(mg::ws::resolveConsentStorePath(late.consentFile.toStdString()));
    cannotList(true)(other, *lateRecord);
    late.transport.onRequest = [&] { cannotList(false)(other, *lateRecord); };
    int written = 0;
    late.store->onWrite = [&] {
        if (++written == 1) (void)other.revokeAll();
    };
    late.transport.script = {{200, kOpusZ}};
    const auto refused = late.connector().connect(kFakeKey.toStdString(), true, g_noCancel);
    const QString text = QString::fromStdString(refused.statusText);
    QVERIFY2(!refused.connected && refused.error.kind == ConnectErrorKind::StoreFailed, qPrintable(text));
    QVERIFY2(text.contains("saving the permission to contact Claude failed; try to connect again") && text.contains("Nothing was changed"), qPrintable(text));
    for (const ConsentStore* store : {late.consent.get(), &other}) QCOMPARE(store->grantFor(cr), ConsentScope::None);
    QCOMPARE(ConsentStore(late.consentFile).grantFor(cr), ConsentScope::None);  // after a restart
    QCOMPARE(late.store->items[kClaudeCredentialTarget], earlier);
}

// What doesn't take this yes back doesn't stop the connection, and the permission counts afterwards.
void TestClaudeConnect::onlyALaterWithdrawalOfThisPermissionStopsIt() {
    const auto cr = consentForModel("claude-opus-z"), another = consentForModel("claude-opus-old");
    struct Case {
        const char* name;
        std::function<void(ConsentStore&, mg::ws::ConsentWithdrawals&)> before, meanwhile;
    };
    const std::vector<Case> cases = {
        {"withdrawn before the yes", [](ConsentStore& other, mg::ws::ConsentWithdrawals&) { (void)other.revokeAll(); }, {}},
        {"another model", {}, [&](ConsentStore& other, mg::ws::ConsentWithdrawals&) { (void)other.revoke(another); }},
        {"Claude Code only", {}, [](ConsentStore&, mg::ws::ConsentWithdrawals& record) { (void)record.withdraw(mg::ws::Withdrawal::claudeCode("studio")); }},
        {"a newer yes in another window", {},
         [&](ConsentStore& other, mg::ws::ConsentWithdrawals&) {
             (void)other.revokeAll();
             other.grant(cr, ConsentScope::Persistent);
         }},
        {"entries gone before the yes",  // a permission shows that there were two; the gap is closed first
         [&](ConsentStore& other, mg::ws::ConsentWithdrawals& record) {
             (void)other.revokeAll();
             (void)other.revokeAll();
             other.grant(another, ConsentScope::Persistent);
             std::filesystem::remove_all(record.folder());
         },
         {}},
    };
    for (const auto& c : cases) {
        Fixture fx;
        ConsentStore other(fx.consentFile);
        const auto record = mg::ws::ConsentWithdrawals::at(mg::ws::resolveConsentStorePath(fx.consentFile.toStdString()));
        if (c.before) c.before(other, *record);
        if (c.meanwhile) fx.transport.onRequest = [&] { c.meanwhile(other, *record); };
        fx.transport.script = {{200, kOpusZ}};
        const auto r = fx.connector().connect(kFakeKey.toStdString(), true, g_noCancel);
        QVERIFY2(r.connected, qPrintable(QString(c.name) + ": " + QString::fromStdString(r.statusText)));
        QVERIFY2(fx.consent->grantFor(cr) == ConsentScope::Persistent && other.grantFor(cr) == ConsentScope::Persistent, c.name);
    }
}

// A key without an Opus model: everything is withdrawn while the other model is offered. "Use <model>" is a new yes and connects;
// without a new press the first yes is over.
void TestClaudeConnect::usingTheOfferedModelIsANewYes() {
    const auto cr = consentForModel("claude-sonnet-x");
    for (const bool pressed : {true, false}) {
        Fixture fx;
        ConsentStore other(fx.consentFile);
        fx.transport.script = {{200, pageJson({modelJson("claude-sonnet-x", "Claude Sonnet X", "2026-10-01T00:00:00Z", "sonnet")}, false, "")}};
        auto connector = fx.connector();
        fx.commit->noteYes();
        const auto offer = connector.validate(kFakeKey.toStdString(), true, g_noCancel);
        QCOMPARE(int(offer.error.kind), int(ConnectErrorKind::NoOpus));
        (void)other.revokeAll();
        if (pressed) fx.commit->noteYes();
        const auto r = connector.commit(kFakeKey.toStdString(), offer, true);
        QVERIFY2(r.connected == pressed, r.statusText.c_str());
        QCOMPARE(int(r.error.kind), int(pressed ? ConnectErrorKind::None : ConnectErrorKind::Cancelled));
        for (const ConsentStore* store : {fx.consent.get(), &other}) QCOMPARE(store->grantFor(cr), pressed ? ConsentScope::Persistent : ConsentScope::None);
        QCOMPARE(fx.store->items.empty(), !pressed);
    }
}

// MG-4855 FR-007: while this window connects, another one stores its own key or removes the key. Undoing touches neither, and says so.
void TestClaudeConnect::whatAnotherProgramDidToTheKeyMeanwhileStays() {
    const QString earlier = "sk-ant-api03-fake-earlier-key-3333333333", others = "sk-ant-api03-fake-others-key-4444444444";
    enum class Meanwhile { Stored, Removed, EarlierBack, Unreadable };
    for (const bool had : {false, true})
        for (const auto what : {Meanwhile::Stored, Meanwhile::Removed, Meanwhile::EarlierBack, Meanwhile::Unreadable}) {
            if (what == Meanwhile::EarlierBack && !had) continue;
            Fixture fx;
            auto& items = fx.store->items;
            if (had) items[kClaudeCredentialTarget] = earlier;
            LaterStepFails port(*fx.commit);
            port.before = [&] {
                if (what == Meanwhile::Stored) items[kClaudeCredentialTarget] = others;
                if (what == Meanwhile::Removed) items.clear();
                if (what == Meanwhile::EarlierBack) items[kClaudeCredentialTarget] = earlier;
                if (what == Meanwhile::Unreadable) fx.store->unreadable = true;  // nobody can say whose key it is
            };
            fx.transport.script = {{200, kOpusZ}};
            const auto r = ClaudeConnector(*fx.models, port).connect(kFakeKey.toStdString(), true, g_noCancel);
            const QString text = QString::fromStdString(r.error.message);
            QVERIFY2(!r.connected && !text.contains(others) && !text.contains(earlier) && !text.contains(kFakeKey), qPrintable(text));
            QCOMPARE(fx.store->writes, 1);  // only the connection's own
            QCOMPARE(fx.store->removes, 0);
            const QString stays = what == Meanwhile::Stored ? others : what == Meanwhile::EarlierBack ? earlier : what == Meanwhile::Unreadable ? kFakeKey : QString();
            QCOMPARE(items.count(kClaudeCredentialTarget) ? items[kClaudeCredentialTarget] : QString(), stays);
            const QString said = what == Meanwhile::Stored                 ? "a different Claude key is stored now, probably by another window or program, and it was left in place"
                                 : what == Meanwhile::Removed && had       ? "no Claude key is stored any more (another window or program may have removed it), so your earlier key was not put back"
                                 : what == Meanwhile::Unreadable && had    ? "it is not known which Claude key is stored now"
                                 : what == Meanwhile::Unreadable           ? "may still be stored"
                                                                           : "Nothing was changed";
            QVERIFY2(text.contains(said) && text.contains("Nothing was changed") == (said == "Nothing was changed"), qPrintable(text));
        }
}

// MG-4855: a store that can't be read may hold a key. It is neither replaced nor deleted.
void TestClaudeConnect::anUnreadableStoreLosesNoKey() {
    const QString earlier = "sk-ant-api03-fake-earlier-key-3333333333";
    for (const bool silent : {true, false}) {
        Fixture fx;
        fx.store->items[kClaudeCredentialTarget] = earlier;
        (silent ? fx.store->unreadable : fx.store->noValue) = true;
        fx.transport.script = {{200, kPage1}, {200, kPage2}};
        const auto r = fx.connector().connect(kFakeKey.toStdString(), true, g_noCancel);
        QVERIFY(!r.connected && r.error.kind == ConnectErrorKind::StoreFailed);
        const QString text = QString::fromStdString(r.error.message);
        QVERIFY2(text.contains("Nothing was changed") && text.contains(silent ? "an earlier key could be lost; unlock the key store if it is locked, and try to connect again (" : "Remove the stored key first."), qPrintable(text));
        QCOMPARE(fx.store->items[kClaudeCredentialTarget], earlier);
        QCOMPARE(fx.store->writes + fx.store->removes, 0);
        QVERIFY(QSettings(fx.settingsFile, QSettings::IniFormat).allKeys().isEmpty());
    }
}

// MG-4855: the store did take the new key, although it said that it failed. The earlier state is put back all the same, or named.
void TestClaudeConnect::aStoreThatTakesTheKeyAndReportsAFailureLosesNoKey() {
    const QString earlier = "sk-ant-api03-fake-earlier-key-3333333333";
    const auto attempt = [](Fixture& fx) {
        fx.transport.script = {{200, kPage1}, {200, kPage2}};
        const auto r = fx.connector().connect(kFakeKey.toStdString(), true, g_noCancel);
        return r.connected || r.error.kind != ConnectErrorKind::StoreFailed ? QStringLiteral("unexpected") : QString::fromStdString(r.error.message);
    };
    {   // with an earlier key
        Fixture fx;
        fx.store->items[kClaudeCredentialTarget] = earlier;
        fx.store->lateAnswer = true;
        const QString text = attempt(fx);
        QCOMPARE(fx.store->items[kClaudeCredentialTarget], earlier);
        QVERIFY2(text.contains("Nothing was changed"), qPrintable(text));
    }
    {   // without one
        Fixture fx;
        fx.store->lateAnswer = true;
        const QString text = attempt(fx);
        QVERIFY(fx.store->items.empty());
        QVERIFY2(text.contains("Nothing was changed"), qPrintable(text));
    }
    {   // the earlier key can't be written back either
        Fixture fx;
        fx.store->items[kClaudeCredentialTarget] = earlier;
        fx.store->lateAnswer = true;
        fx.store->goodWrites = 1;
        const QString text = attempt(fx);
        QVERIFY2(text.contains("could not be put back; the key you just entered is still stored") && !text.contains("Nothing was changed"), qPrintable(text));
    }
    for (const bool had : {true, false}) {   // after that the store can't be read: it is not known what is stored
        Fixture fx;
        if (had) fx.store->items[kClaudeCredentialTarget] = earlier;
        fx.store->lateAnswer = fx.store->lostAfter = fx.store->failRemove = true;
        const QString text = attempt(fx);
        QVERIFY2(text.contains(had ? "it is not known which Claude key is stored now" : "may still be stored") && !text.contains("Nothing was changed"), qPrintable(text));
    }
    {   // a computer without a key store: nothing can have been stored
        Fixture fx;
        fx.store->unsupported = true;
        const QString text = attempt(fx);
        QVERIFY2(text.contains("Nothing was changed"), qPrintable(text));
    }
}

void TestClaudeConnect::noOpusOffersBestAvailable() {
    Fixture fx;
    fx.transport.script = {{200, pageJson({modelJson("claude-haiku-n", "Claude Haiku N", "2026-11-01T00:00:00Z", "haiku"),
                                           modelJson("claude-sonnet-a", "Claude Sonnet A", "2026-05-01T00:00:00Z", "sonnet")},
                                          false, "")}};
    auto conn = fx.connector();
    const auto v = conn.validate(kFakeKey.toStdString(), true, g_noCancel);
    QCOMPARE(int(v.error.kind), int(ConnectErrorKind::NoOpus));
    QCOMPARE(QString::fromStdString(v.selection.model.id), QString("claude-sonnet-a"));
    QVERIFY(QString::fromStdString(v.error.message).contains("Claude Sonnet A"));
    QVERIFY(fx.store->items.empty());
    const auto declined = conn.commit(kFakeKey.toStdString(), v, false);
    QVERIFY(!declined.connected && fx.store->items.empty());
    const auto accepted = conn.commit(kFakeKey.toStdString(), v, true);
    QVERIFY(accepted.connected && !accepted.isOpus);
    QCOMPARE(int(fx.transport.seen.size()), 1);  // accepting does not ask again
    QSettings s(fx.settingsFile, QSettings::IniFormat);
    QCOMPARE(loadProviderSettings(s).claudeModel, QString("claude-sonnet-a"));
}

void TestClaudeConnect::realGuardedTransportOnLoopback() {
    // The real guarded transport against a 127.0.0.1 MOCK server (protocol only; never a real model).
    mgtest::MockHttpServer server;
    server.script = {{200, "OK", kPage1, {}}, {200, "OK", kPage2, {}}};
    ClaudeModelsHttpConfig cfg;
    cfg.baseUrl = QString("http://127.0.0.1:%1").arg(server.port());
    cfg.timeoutMs = 5000;
    HttpClaudeModelsPort models(cfg);
    QVERIFY(!models.isMock());  // the transport is real; the server is the mock
    auto store = std::make_shared<MemoryStore>();
    QTemporaryDir dir;
    auto consent = std::make_shared<ConsentStore>(dir.filePath("consent.ini"));
    StudioConnectCommitPort commit(store, consent, dir.filePath("studio.ini"));
    ClaudeConnector conn(models, commit);
    const auto v = conn.validate(kFakeKey.toStdString(), true, g_noCancel);
    QVERIFY2(v.ok, v.error.message.c_str());
    QCOMPARE(QString::fromStdString(v.selection.model.id), QString("claude-opus-new"));
    QCOMPARE(server.requests.size(), 2);
    QVERIFY(server.requests[0].startsWith("GET /v1/models?limit=1000 "));
    QVERIFY(server.requests[1].startsWith("GET /v1/models?limit=1000&after_id=claude-opus-old "));
    QVERIFY(server.requests[0].toLower().contains("anthropic-version: " + QByteArray(kAnthropicApiVersion)));
    // A 401 through the real transport is typed and redacted.
    mgtest::MockHttpServer bad;
    bad.status = 401;
    bad.reason = "Unauthorized";
    bad.body = errorBody("authentication_error", "bad key " + kFakeKey);
    cfg.baseUrl = QString("http://127.0.0.1:%1").arg(bad.port());
    HttpClaudeModelsPort badModels(cfg);
    ClaudeConnector badConn(badModels, commit);
    const auto r = badConn.connect(kFakeKey.toStdString(), true, g_noCancel);
    QCOMPARE(int(r.error.kind), int(ConnectErrorKind::InvalidKey));
    QVERIFY(!QString::fromStdString(r.statusText).contains(kFakeKey));
    QVERIFY(store->items.empty());
}

void TestClaudeConnect::keyNeverLeaksAnywhere() {
    // Success and every failure path with error bodies that echo the key; then scan logs, settings, consent file,
    // provider profile JSON and the (untouched) workspace directory. The credential store is the only holder.
    Fixture fx;
    QFile wsFile(fx.workspaceDir + "/song.mgws");
    QVERIFY(wsFile.open(QIODevice::WriteOnly));
    wsFile.write("workspace placeholder");
    wsFile.close();
    const QList<QList<ScriptedTransport::Reply>> scripts = {
        {{401, errorBody("authentication_error", "invalid key " + kFakeKey)}},
        {{403, errorBody("permission_error", kFakeKey)}},
        {{429, errorBody("rate_limit_error", kFakeKey)}},
        {{500, "Bearer " + kFakeKey.toUtf8()}},
        {{0, {}, true}},
        {{200, "{" + kFakeKey.toUtf8()}},
        {{200, kPage1}, {200, kPage2}},
    };
    std::vector<std::string> texts;
    for (const auto& sc : scripts) {
        fx.transport.script.assign(sc.begin(), sc.end());
        const auto r = fx.connector().connect(kFakeKey.toStdString(), true, g_noCancel);
        texts.push_back(r.statusText);
        texts.push_back(r.error.message);
        texts.push_back(r.error.code);
    }
    fx.store->failWrites = true;  // and a store failure
    fx.transport.script = {{200, kPage1}, {200, kPage2}};
    const auto failed = fx.connector().connect(kFakeKey.toStdString(), true, g_noCancel);
    texts.push_back(failed.statusText);
    for (const auto& t : texts) QVERIFY(!QString::fromStdString(t).contains(kFakeKey));
    QSettings s(fx.settingsFile, QSettings::IniFormat);
    QVERIFY(!s.allKeys().isEmpty());  // the success path wrote settings
    QVERIFY(!QString::fromStdString(loadProviderProfiles(s).toJson().dump()).contains(kFakeKey));
    s.sync();
    QCOMPARE(keyOccurrences(fx.dir.path()), 0);
    QCOMPARE(fx.store->read(kClaudeCredentialTarget).value_or(""), kFakeKey);
}

MG_QTEST_GUILESS_MAIN(test_claude_connect, TestClaudeConnect)
#include "test_claude_connect.moc"
