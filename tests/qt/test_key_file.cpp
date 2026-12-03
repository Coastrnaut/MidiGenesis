// MG-169/MG-172 amendment (owner decision 2026-11-30): key-file loading and saving, settings persistence (path and
// selected e-mail only, never a key), the account-aware credential source, redaction of loaded keys and the failover
// policy end to end over the Claude adapter. All traffic goes to 127.0.0.1 mock servers; every key is a fake
// fixture containing FAKE. Protocol evidence only, never a real model run.
#include "mg_test_main.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>
#include <map>

#include "../support/mock_http_server.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/keyfile.h"
#include "midigenesis/qt/claude.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/keyfile.h"
#include "midigenesis/qt/providersettings.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using mgtest::MockHttpServer;

namespace {
const QString kKeyA = "sk-ant-api03-FAKEFAKEFAKE-aaaaaaaaaaaaaaaaaaaa-QA11";
const QString kKeyB = "sk-ant-api03-FAKEFAKEFAKE-bbbbbbbbbbbbbbbbbbbb-QB22";
const QString kKeyC = "custom-FAKE-key-cccccccccccccccccccc-QC33";  // unfamiliar prefix
const QString kCmKey = "sk-ant-api03-FAKEFAKEFAKE-credentialmanager-QM44";

class MemoryStore : public CredentialStore {
public:
    std::map<QString, QString> items;
    std::optional<QString> read(const QString& t) const override {
        auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override {
        auto v = validateApiKey(s);
        if (!v) return v.error();
        items[t] = v.value();
        return true;
    }
    Result<bool> remove(const QString& t) override { return items.erase(t) > 0; }
    QString backendName() const override { return "memory"; }
};

void writeFile(const QString& path, const QByteArray& bytes) {
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(bytes);
}
QByteArray readFile(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
QByteArray threeAccountFile() {
    return ("# fake fixture\r\nalice@example.com\r\n" + kKeyA + "\r\n\r\nbob@example.com\r\n" + kKeyB + "\r\n\r\ncarol@example.com," + kKeyC + "\r\n").toUtf8();
}
QByteArray claudeError(int, const QString& type, const QString& message, const QString& detail = {}) {
    QJsonObject err{{"type", type}, {"message", message}};
    if (!detail.isEmpty()) err["details"] = QJsonObject{{"error_code", detail}};
    return QJsonDocument(QJsonObject{{"type", "error"}, {"error", err}, {"request_id", "req_x"}}).toJson(QJsonDocument::Compact);
}
const QByteArray kOk = R"({"id":"m","type":"message","role":"assistant","model":"claude-test-model","content":[{"type":"text","text":"ok"}],"stop_reason":"end_turn","usage":{"input_tokens":7,"output_tokens":3}})";

StructuredRequest req() {
    StructuredRequest r;
    r.turns = {{"user", "hello"}};
    r.maxTokens = 32;
    return r;
}
struct NoSleepClock : BudgetClock {
    std::int64_t now = 0;
    std::int64_t nowMs() override { return now; }
    bool sleepMs(std::int64_t ms, const std::atomic<bool>& cancel) override {
        now += ms;
        return !cancel.load();
    }
};
// Bearer token of every request the mock received, in order.
QStringList keysSeen(const MockHttpServer& s) {
    QStringList out;
    for (const auto& r : s.requests) {
        for (const auto& line : r.left(r.indexOf("\r\n\r\n")).split('\n'))
            if (line.toLower().startsWith("authorization:")) out << QString::fromUtf8(line.mid(14).trimmed()).remove("Bearer ");
    }
    return out;
}

struct Rig {
    MockHttpServer srv;
    std::shared_ptr<AccountPool> pool = std::make_shared<AccountPool>();
    std::shared_ptr<MemoryStore> store = std::make_shared<MemoryStore>();
    ClaudeConfig cfg;
    Rig() {
        pool->setAccounts(parseKeyFile(threeAccountFile().toStdString()).accounts);
        pool->selectIndex(0);
        cfg.baseUrl = QString("http://127.0.0.1:%1").arg(srv.port());
        cfg.model = "claude-test-model";
        cfg.timeoutMs = 5000;
        cfg.network.mode = NetworkMode::LocalOnly;
        cfg.consent = [] { return true; };
        cfg.credential = makeAccountCredentialSource(pool, store, {"MidiGenesis/test-keyfile-memory", false});
    }
};
}  // namespace

class TestKeyFile : public QObject {
    Q_OBJECT
private slots:
    void loadsTheFileAndReportsIssues();
    void loadErrors();
    void saveAccountCreatesAndUpdatesTheFile();
    void settingsPersistPathAndEmailOnly();
    void migrationKeepsTheKeyFileSettings();
    void credentialSourcePrecedence();
    void redactSecretsMasksLoadedKeys();
    void failoverOn401And403OverHttp();
    void noFailoverOnRateLimitSpendLimitOrOverload();
    void rateLimitRetriesStayOnTheSameAccount();
};

void TestKeyFile::loadsTheFileAndReportsIssues() {
    QTemporaryDir d;
    const QString path = d.filePath("claude-api.txt");
    writeFile(path, "\xEF\xBB\xBF" + threeAccountFile() + "\r\norphan@example.com\r\n\r\nsk-ant-FAKE\r\n");
    auto r = loadKeyFile(path);
    QVERIFY(r.ok());
    QCOMPARE(int(r.value().accounts.size()), 3);
    QCOMPARE(r.value().accounts[2].key, kKeyC.toStdString());
    QCOMPARE(int(r.value().issues.size()), 2);
    const QString issues = QString::fromStdString(describeIssues(r.value().issues));
    QVERIFY(issues.contains("line 12"));
    QVERIFY(!issues.contains("FAKE"));
}

void TestKeyFile::loadErrors() {
    QTemporaryDir d;
    QCOMPARE(loadKeyFile("").error().code, std::string("keyfile.path_empty"));
    QCOMPARE(loadKeyFile(d.filePath("missing.txt")).error().code, std::string("keyfile.not_found"));
    const QString big = d.filePath("big.txt");
    writeFile(big, QByteArray(int(kMaxKeyFileBytes) + 10, '#'));
    QCOMPARE(loadKeyFile(big).error().code, std::string("keyfile.too_large"));
}

void TestKeyFile::saveAccountCreatesAndUpdatesTheFile() {
    QTemporaryDir d;
    const QString path = d.filePath("accounts.keys.txt");
    QVERIFY(saveKeyFileAccount(path, "alice@example.com", kKeyA).ok());
    QVERIFY(saveKeyFileAccount(path, "bob@example.com", kKeyB).ok());
    QVERIFY(saveKeyFileAccount(path, "alice@example.com", kKeyC).ok());  // replaced in place
    const auto parsed = loadKeyFile(path);
    QCOMPARE(int(parsed.value().accounts.size()), 2);
    QCOMPARE(parsed.value().accounts[0].key, kKeyC.toStdString());
    QVERIFY(!readFile(path).contains(kKeyA.toUtf8()));
    const auto bad = saveKeyFileAccount(path, "x@example.com", "sk-ant-FAKE");
    QVERIFY(!bad.ok());
    QVERIFY(!QString::fromStdString(bad.error().message).contains("FAKE"));
    QCOMPARE(saveKeyFileAccount("", "x@example.com", kKeyA).error().code, std::string("keyfile.path_empty"));
}

void TestKeyFile::settingsPersistPathAndEmailOnly() {
    QTemporaryDir d;
    const QString ini = d.filePath("settings.ini");
    {
        QSettings s(ini, QSettings::IniFormat);
        ProviderSettings p;
        p.provider = ProviderChoice::Claude;
        p.keyFilePath = d.filePath("claude-api.txt");
        p.selectedAccount = "bob@example.com";
        saveProviderSettings(s, p);
    }
    {
        QSettings s(ini, QSettings::IniFormat);
        const auto p = loadProviderSettings(s);
        QCOMPARE(p.keyFilePath, d.filePath("claude-api.txt"));
        QCOMPARE(p.selectedAccount, QString("bob@example.com"));
    }
    {
        QSettings s(ini, QSettings::IniFormat);
        ProviderSettings p;
        p.selectedAccount = kKeyA;  // a key can never be stored as the selection
        p.keyFilePath = "C:/keys/" + kKeyB + ".txt";  // nor as part of the path
        saveProviderSettings(s, p);
    }
    const QByteArray bytes = readFile(ini);
    QVERIFY(!bytes.contains("FAKEFAKE"));
    QSettings s(ini, QSettings::IniFormat);
    QVERIFY(loadProviderSettings(s).selectedAccount.isEmpty());
    QCOMPARE(sanitizeAccountSelection(kCredentialManagerAccount), QString(kCredentialManagerAccount));
    QVERIFY(sanitizeAccountSelection("not an email").isEmpty());
}

void TestKeyFile::migrationKeepsTheKeyFileSettings() {
    QTemporaryDir d;
    QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
    ProviderSettings p;
    p.keyFilePath = d.filePath("claude-api.txt");
    p.selectedAccount = "alice@example.com";
    saveProviderSettings(s, p);
    MemoryStore store;
    const auto rep = migrateProviderSettings(s, &store, "MidiGenesis/test-keyfile-migration");
    QCOMPARE(rep.secretsErased, 0);  // "keyFile" is a known schema key, not a secret
    QCOMPARE(loadProviderSettings(s).keyFilePath, d.filePath("claude-api.txt"));
}

void TestKeyFile::credentialSourcePrecedence() {
    auto pool = std::make_shared<AccountPool>();
    auto store = std::make_shared<MemoryStore>();
    const QString target = "MidiGenesis/test-keyfile-precedence";
    store->items[target] = kCmKey;
    auto src = makeAccountCredentialSource(pool, store, {target, false});
    QCOMPARE(src().value(), kCmKey);  // no key file: Credential Manager
    pool->setAccounts(parseKeyFile(threeAccountFile().toStdString()).accounts);
    const auto sel = resolveKeySelection(parseKeyFile(threeAccountFile().toStdString()).accounts, "", true);
    pool->selectIndex(sel.index);
    QCOMPARE(src().value(), kKeyA);  // key file first account beats the Credential Manager
    QVERIFY(pool->selectEmail("bob@example.com"));
    QCOMPARE(src().value(), kKeyB);  // explicit selection beats both
    QVERIFY(pool->selectIndex(-1));
    QCOMPARE(src().value(), kCmKey);  // explicit Credential Manager selection
    pool->selectIndex(2);
    while (pool->failoverFromActive()) {}
    QVERIFY(pool->exhausted());
    QVERIFY(!src().has_value());  // all rejected: no silent switch to the Credential Manager key
}

void TestKeyFile::redactSecretsMasksLoadedKeys() {
    (void)parseKeyFile(threeAccountFile().toStdString());
    const QString diag = "x-y " + kKeyC + " and " + kKeyA + " end";
    const QString red = redactSecrets(diag);
    QVERIFY2(!red.contains(kKeyC) && !red.contains(kKeyA), qPrintable(red));
    QVERIFY(red.contains(kRedactionMarker));
}

void TestKeyFile::failoverOn401And403OverHttp() {
    for (int status : {401, 403}) {
        Rig rig;
        rig.srv.script = {{status, status == 401 ? "Unauthorized" : "Forbidden",
                           claudeError(status, status == 401 ? "authentication_error" : "permission_error", "invalid x-api-key"), {}},
                          {200, "OK", kOk, {}}};
        NoSleepClock clock;
        ClaudeMessagesProvider claude(rig.cfg);
        BudgetedProvider budget(claude, BudgetLimits{}, PriceTable{}, {}, &clock);
        budget.setAccountLabel([p = rig.pool] { return p->activeEmail(); });
        std::vector<AccountNotice> notices;
        AccountFailoverProvider p(budget, *rig.pool, [&](const AccountNotice& n) { notices.push_back(n); });
        const auto r = p.send(req());
        QVERIFY2(r.ok, r.failure.message.c_str());
        QCOMPARE(keysSeen(rig.srv), QStringList({kKeyA, kKeyB}));
        QCOMPARE(int(notices.size()), 1);
        QCOMPARE(notices[0].httpStatus, status);
        QVERIFY(QString::fromStdString(notices[0].text).contains("alice@example.com"));
        QVERIFY(QString::fromStdString(notices[0].text).contains("bob@example.com"));
        QVERIFY(!QString::fromStdString(notices[0].text).contains("FAKE"));
        const auto per = budget.ledger().perAccount();
        QCOMPARE(per.at("alice@example.com").failures, 1);
        QCOMPARE(per.at("bob@example.com").requestsSent, 1);
        QCOMPARE(per.at("bob@example.com").outputTokens, std::int64_t(3));
    }
}

void TestKeyFile::noFailoverOnRateLimitSpendLimitOrOverload() {
    struct Row {
        int status;
        QByteArray body;
        QByteArray headers;
        FailureKind kind;
        const char* retryText;  // nullptr: no retry time expected
    };
    const Row rows[] = {
        {429, claudeError(429, "rate_limit_error", "Number of request tokens has exceeded your rate limit"), "retry-after: 42\r\nx-should-retry: false\r\n",
         FailureKind::RateLimited, "42 s"},
        {429, claudeError(429, "rate_limit_error", "rate limited: please ramp up gradually"), "x-should-retry: false\r\n", FailureKind::RateLimited, nullptr},
        {429, claudeError(429, "rate_limit_error", "spend limit", "enforced_spend_limit_reached"), "retry-after: 60\r\n", FailureKind::SpendLimit, nullptr},
        {400, claudeError(400, "invalid_request_error", "You have reached your specified API usage limits."), {}, FailureKind::SpendLimit, nullptr},
        {529, claudeError(529, "overloaded_error", "Overloaded"), "retry-after: 7\r\nx-should-retry: false\r\n", FailureKind::Overloaded, "7 s"},
    };
    for (const auto& row : rows) {
        Rig rig;
        rig.srv.script = {{row.status, "Error", row.body, row.headers}, {200, "OK", kOk, {}}};
        ClaudeMessagesProvider claude(rig.cfg);
        std::vector<AccountNotice> notices;
        AccountFailoverProvider p(claude, *rig.pool, [&](const AccountNotice& n) { notices.push_back(n); });
        const auto r = p.send(req());
        QVERIFY(!r.ok);
        QCOMPARE(r.failure.kind, row.kind);
        QCOMPARE(keysSeen(rig.srv), QStringList({kKeyA}));  // one request, no other account tried
        QCOMPARE(rig.pool->activeEmail(), std::string("alice@example.com"));
        QCOMPARE(int(notices.size()), 1);
        QCOMPARE(notices[0].kind, AccountNoticeKind::LimitReached);
        const QString text = QString::fromStdString(notices[0].text);
        QVERIFY(text.contains("alice@example.com"));
        QVERIFY(text.contains("Switch account"));
        QCOMPARE(text.contains("retry after"), row.retryText != nullptr);
        if (row.retryText) QVERIFY2(text.contains(row.retryText), qPrintable(text));
        QVERIFY(!text.contains("FAKE"));
    }
}

void TestKeyFile::rateLimitRetriesStayOnTheSameAccount() {
    Rig rig;
    const QByteArray limited = claudeError(429, "rate_limit_error", "rate limited");
    rig.srv.script = {{429, "Too Many Requests", limited, "retry-after: 1\r\n"}, {429, "Too Many Requests", limited, "retry-after: 1\r\n"},
                      {429, "Too Many Requests", limited, "retry-after: 1\r\n"}, {200, "OK", kOk, {}}};
    NoSleepClock clock;
    ClaudeMessagesProvider claude(rig.cfg);
    BudgetLimits lim;
    lim.maxRateLimitRetries = 2;
    BudgetedProvider budget(claude, lim, PriceTable{}, {}, &clock);
    budget.setAccountLabel([p = rig.pool] { return p->activeEmail(); });
    AccountFailoverProvider p(budget, *rig.pool);
    const auto r = p.send(req());
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.kind, FailureKind::RateLimited);
    QCOMPARE(keysSeen(rig.srv), QStringList({kKeyA, kKeyA, kKeyA}));  // MG-176 retries, same account only
    QCOMPARE(budget.ledger().perAccount().at("alice@example.com").attempts, 3);
    QCOMPARE(int(p.notices().size()), 1);
    QCOMPARE(p.notices()[0].kind, AccountNoticeKind::LimitReached);
    QVERIFY(!rig.pool->isUnusable(0));
}

MG_QTEST_MAIN(test_key_file, TestKeyFile)
#include "test_key_file.moc"
