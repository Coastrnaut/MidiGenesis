// MG-1367 AC-3 (backlog.cap_0081.ac03): every key check leaves one entry with the time, the provider kind, the code and the
// HTTP status, and never the key. The tester is scripted and the key store is in memory: nothing is sent, no real provider.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>
#include <map>

#include "midigenesis/qt/ai_account.h"
#include "midigenesis/qt/auditstore.h"

using namespace mg;
using namespace mg::qt;

namespace {
const QString kKey = QStringLiteral("sk-ant-api03-fake-key-check-0000000000000");

class MemoryStore : public CredentialStore {
public:
    std::map<QString, QString> items;
    std::optional<QString> read(const QString& t) const override {
        const auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override { return items[t] = s, true; }
    Result<bool> remove(const QString& t) override { return items.erase(t) > 0; }
    QString backendName() const override { return "memory (test)"; }
};

KeyTestResult refused(const QString& key) { return {false, "key.invalid", "Claude refused the key " + key, 401}; }
KeyTestResult accepted(const QString&) { return {true, "key.valid", "The key works.", 0}; }

QByteArray everyByteIn(const QString& folder) {
    QByteArray all;
    for (const QString& name : QDir(folder).entryList(QDir::Files)) {
        QFile f(QDir(folder).filePath(name));
        if (f.open(QIODevice::ReadOnly)) all += name.toUtf8() + f.readAll();
    }
    return all;
}
bool holdsKey(const std::vector<KeyCheckEntry>& entries) {
    for (const auto& e : entries)
        if (e.code.contains(kKey) || e.utc.contains(kKey) || e.providerKind.contains(kKey)) return true;
    return false;
}
}  // namespace

class TestMg1367KeyCheckAudit : public QObject {
    Q_OBJECT
private slots:
    // Refused, accepted, and the three checks that send nothing: one entry each.
    void everyCheckLeavesOneEntry() {
        auto store = std::make_shared<MemoryStore>();
        AiAccountService svc(store, "t");
        (void)svc.testKey(refused);  // no key stored: the tester is not called
        store->items["t"] = "not a key";
        (void)svc.testKey(refused);
        store->items["t"] = kKey;
        (void)svc.testKey({});
        (void)svc.testKey(refused);
        (void)svc.testKey(accepted);
        const auto entries = svc.keyCheckEntries();
        const std::vector<std::pair<QString, int>> expected{
            {"key.missing", 0}, {"key.invalid_format", 0}, {"key.no_tester", 0}, {"key.invalid", 401}, {"key.valid", 0}};
        QCOMPARE(entries.size(), expected.size());
        for (std::size_t i = 0; i < expected.size(); ++i) {
            QCOMPARE(entries[i].code, expected[i].first);
            QCOMPARE(entries[i].httpStatus, expected[i].second);
            QCOMPARE(entries[i].providerKind, QString("claude"));
            QVERIFY(QDateTime::fromString(entries[i].utc, Qt::ISODateWithMs).isValid());
            QVERIFY(!entries[i].saved);  // no audit store: kept in memory only
        }
        QVERIFY(!holdsKey(entries));
    }

    void savedUnderTheRetention() {
        QTemporaryDir dir;
        auto store = std::make_shared<MemoryStore>();
        store->items["t"] = kKey;
        AiAccountService svc(store, "t");
        auto audits = std::make_shared<AuditStore>(dir.filePath("audits"), 30);
        svc.setKeyCheckAudit(audits, false);
        (void)svc.testKey(refused);
        QCOMPARE(svc.keyCheckEntries().size(), std::size_t(1));
        QVERIFY(svc.keyCheckEntries().front().saved);
        const QStringList sessions = audits->sessions();
        QCOMPARE(sessions.size(), 1);
        QVERIFY(sessions.front().startsWith("key-check-"));
        const auto saved = audits->load(sessions.front());
        QVERIFY(saved.ok());
        QCOMPARE(saved.value().records.size(), std::size_t(1));
        QCOMPARE(saved.value().records.front().failureCode, std::string("key.invalid"));
        QCOMPARE(saved.value().records.front().failureStatus, 401);
        QVERIFY(!everyByteIn(dir.filePath("audits")).contains(kKey.toUtf8()));
    }

    void retentionOffWritesNothing() {
        QTemporaryDir dir;
        auto store = std::make_shared<MemoryStore>();
        store->items["t"] = kKey;
        AiAccountService svc(store, "t");
        svc.setKeyCheckAudit(std::make_shared<AuditStore>(dir.filePath("audits"), 0), false);
        (void)svc.testKey(refused);
        QCOMPARE(svc.keyCheckEntries().size(), std::size_t(1));
        QVERIFY(!svc.keyCheckEntries().front().saved);
        QVERIFY(!QDir(dir.filePath("audits")).exists());
    }

    void theNewestHundredAreKept() {
        auto store = std::make_shared<MemoryStore>();
        store->items["t"] = kKey;
        AiAccountService svc(store, "t");
        (void)svc.testKey(refused);
        for (std::size_t i = 0; i < kMaxKeyCheckEntries; ++i) (void)svc.testKey(accepted);
        const auto entries = svc.keyCheckEntries();
        QCOMPARE(entries.size(), kMaxKeyCheckEntries);
        QCOMPARE(entries.front().code, QString("key.valid"));
    }
};

MG_QTEST_MAIN(test_mg1367_key_check_audit, TestMg1367KeyCheckAudit)
#include "test_mg1367_key_check_audit.moc"
