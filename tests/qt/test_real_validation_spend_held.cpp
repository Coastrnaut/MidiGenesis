// MG-1338 (CAP-0052 AC-4): `spend-total` lists every request that is still held, share by share, with its id, date and next step, and the
// amounts of the key ring apart from them. Planted files in a temporary folder, in process with --mock yes; nothing is sent.
// A view that prints only the aggregate held amount has no `held` list and fails heldRequestsOneByOne.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <filesystem>
#include <string>
#include <vector>

#include "../tools/real_validation.h"
#include "midigenesis/ai/budget_journal.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/core/json.h"

using namespace mg;

namespace {
bool writeText(const QString& path, const QByteArray& text) {
    QFile f(path);
    return f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write(text) == text.size();
}
QByteArray readAll(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
// Every file of the folder with its hash.
QString prints(const QDir& dir) {
    QString out;
    for (const QString& n : dir.entryList(QDir::Files, QDir::Name)) out += n + "=" + QCryptographicHash::hash(readAll(dir.filePath(n)), QCryptographicHash::Sha256).toHex() + "\n";
    return out;
}

// The journal of a share: requests by name, some with a result.
struct Planted {
    const char* request;
    std::int64_t worst;
    std::optional<ai::SettleOutcome> outcome;
    std::int64_t cost = 0;
};
bool plantJournal(const QString& path, const std::vector<Planted>& rows) {
    ai::JournalHeader h;
    h.globalCapMicros = 1'000'000'000;
    h.pots["share"] = 1'000'000'000;
    auto j = ai::BudgetJournal::create(std::filesystem::path(path.toStdWString()), h);
    if (!j.ok()) return false;
    ai::PriceStamp stamp;
    stamp.tableDate = "2026-12-01";
    stamp.tableSha256 = std::string(64, 'a');
    for (const auto& r : rows) {
        const auto id = j.value().reserveAndDispatch("share", r.worst, stamp, std::nullopt, r.request);
        if (!id.ok()) return false;
        if (r.outcome && !j.value().settle(id.value(), *r.outcome, r.cost).ok()) return false;
    }
    return true;
}
ai::RingKey key(const char* label, std::int64_t reserved) {
    ai::RingKey k;
    k.label = label;
    k.spentMicros = 1'000'000;
    k.reservedMicros = reserved;
    return k;
}

struct View {
    int code = -1;
    Json out;
    QString text;  // the lines, as printed
};
View spendTotal(const QString& ledger, const QString& outFile) {
    View v;
    v.code = mgrv::run({"real_validation", "spend-total", "--mock", "yes", "--key-ring-ledger", ledger, "--out", outFile});
    if (auto j = Json::parse(readAll(outFile).toStdString()); j.ok()) v.out = j.value();
    for (const auto& l : v.out["lines"].asArray()) v.text += QString::fromStdString(l.asString()) + "\n";
    return v;
}
}  // namespace

class TestRealValidationSpendHeld : public QObject {
    Q_OBJECT
private slots:
    void heldRequestsOneByOne() {
        QTemporaryDir folder, outs;
        const QDir dir(folder.path());
        const QString ledger = dir.filePath("ring.json"), spend = dir.filePath("r6-share-research.jsonl");
        QVERIFY(writeText(spend,
                          R"({"event":"dispatch","id":"planted#1","provider":"claude","role":"bass_specialist","worst_usd":0.5,"utc":"2026-12-10T01:02:03.000Z","key":"k1","key_worst_usd":0.6})" "\n"
                          R"({"event":"dispatch","id":"planted#2","provider":"claude","worst_usd":0.2,"utc":"2026-12-10T01:03:03.000Z","key":"k1","key_worst_usd":0.2})" "\n"
                          R"({"event":"result","id":"planted#2","charged_usd":0.1})" "\n"
                          "{\"event\":\"dispatch\",\"id\":\"cut\n"
                          R"({"event":"dispatch","id":"planted#3","provider":"claude","role":"sk-planted-role-text","worst_usd":0.0000015,"key":"k2","key_worst_usd":0.3})" "\n"
                          R"({"event":"dispatch","id":"planted#4","provider":"claude","worst_usd":0.25,"utc":"2026-12-10T01:05:03.000Z"})" "\n"
                          R"({"event":"dispatch","id":"planted#5","provider":"local","worst_usd":0.01,"utc":"2026-12-10T01:06:03.000Z"})" "\n"));
        QVERIFY(plantJournal(spend + ".journal", {{"planted#1", 500'000, std::nullopt},
                                                  {"planted#2", 200'000, ai::SettleOutcome::Charged, 100'000},
                                                  {"planted#3", 2, ai::SettleOutcome::SpendRefused},
                                                  {"planted#4", 250'000, ai::SettleOutcome::Charged, 50'000}}));
        ai::KeyRingLedger ring;
        ring.keys = {key("k1", 1'000'000), key("k2", 100'000)};
        ring.active = "k2";
        ring.carryovers.push_back({"co-1", std::string(64, 'b'), "k1", "k2", "2026-12-10T02:00:00.000Z", 5, "open"});
        QVERIFY(writeText(ledger, QByteArray::fromStdString(ai::ledgerToJson(ring).dump())));
        const QString before = prints(dir);

        const View v = spendTotal(ledger, QDir(outs.path()).filePath("out.json"));
        QCOMPARE(v.code, 0);
        const Json& share = v.out["shares"]["research"];
        const Json& held = share["held"];
        QVERIFY2(held.isArray() && held.size() == 4, held.dump().c_str());
        struct Want {
            const char *id, *utc;
            std::int64_t micros;
            const char *role, *provider, *resolution, *step;
        };
        const Want want[] = {
            {"planted#1", "2026-12-10T01:02:03.000Z", 500'000, "bass_specialist", "claude", "awaiting_result", "It is never sent again"},
            {"planted#3", "missing", 2, "(not shown)", "claude", "journal_settled", "needs no correction"},
            {"planted#4", "2026-12-10T01:05:03.000Z", 250'000, "", "claude", "journal_settled", "--reconcile-spend \"planted#4\""},
            {"planted#5", "2026-12-10T01:06:03.000Z", 10'000, "", "local", "journal_missing", "doesn't name this request"},
        };
        for (std::size_t i = 0; i < std::size(want); ++i) {
            const Json& h = held.asArray()[i];
            QCOMPARE(QString::fromStdString(h["id"].asString()), QString(want[i].id));
            QCOMPARE(QString::fromStdString(h["utc"].asString()), QString(want[i].utc));
            QCOMPARE(h["held_micros"].asInt(), want[i].micros);
            QCOMPARE(QString::fromStdString(h["role"].asString()), QString(want[i].role));
            QCOMPARE(QString::fromStdString(h["provider"].asString()), QString(want[i].provider));
            QCOMPARE(QString::fromStdString(h["resolution"].asString()), QString(want[i].resolution));
            QVERIFY2(QString::fromStdString(h["next_step"].asString()).contains(want[i].step), h["next_step"].asString().c_str());
        }
        QCOMPARE(QString::fromStdString(share["unreadable_lines"].dump()), QString("[4]"));
        QVERIFY(v.out["shares"]["engineering"]["held"].isArray() && v.out["shares"]["engineering"]["held"].size() == 0);

        // The ring apart. k1 holds 1.0, of which planted#1 explains 0.6. k2 holds 0.1 and planted#3 names 0.3 on it. planted#4 is a line
        // without a key (0.25): it takes that much of what k1 has left (0.4). Neither remainder hides the other.
        const Json& kr = v.out["key_ring"];
        QCOMPARE(QString::fromStdString(kr["reserved_by_key"].dump()),
                 QString(R"([{"attributed_micros":600000,"label":"k1","reserved_micros":1000000},{"attributed_micros":300000,"label":"k2","reserved_micros":100000}])"));
        QCOMPARE(kr["held_attributed_micros"].asInt(), 1'150'000);
        QCOMPARE(kr["unattributed_micros"].asInt(), 150'000);
        QCOMPARE(kr["overattributed_micros"].asInt(), 200'000);
        QVERIFY(kr["open_carryovers"].size() == 1 && kr["open_carryovers"].asArray()[0]["id"].asString() == "co-1" && !kr["open_carryovers"].asArray()[0].contains("request_sha256"));

        QVERIFY2(v.text.contains("share research held: planted#1, 2026-12-10T01:02:03.000Z, 0.500000 USD, role bass_specialist, awaiting_result: "), qPrintable(v.text));
        QVERIFY2(v.text.contains("share research held: planted#4, 2026-12-10T01:05:03.000Z, 0.250000 USD, journal_settled: "), qPrintable(v.text));
        QVERIFY2(v.text.contains("share research: line 4 of the spend file can't be read"), qPrintable(v.text));
        QVERIFY2(v.text.contains("key ring held: 1.150000 USD belongs to the requests listed above, 0.150000 USD to none of them, 0.200000 USD more is listed above than the key ring holds"),
                 qPrintable(v.text));
        // No path and nothing that looks like a key, in the text or in the file.
        const QString all = QString::fromStdString(v.out.dump());
        QVERIFY(!all.contains("planted-role-text") && !all.contains(QFileInfo(folder.path()).fileName()));
        QCOMPARE(prints(dir), before);  // spend file, journal and ring unchanged, and no new file
    }

    void withoutAJournalOrARing() {
        QTemporaryDir folder, outs;
        const QDir dir(folder.path());
        const QString ledger = dir.filePath("ring.json"), spend = dir.filePath("r6-share-engineering.jsonl");
        QVERIFY(writeText(spend, R"({"event":"dispatch","id":"planted#1","provider":"claude","worst_usd":0.5,"utc":"2026-12-10T01:02:03.000Z"})" "\n"));
        QVERIFY(writeText(ledger, "no ledger"));
        const View v = spendTotal(ledger, QDir(outs.path()).filePath("out.json"));
        QCOMPARE(v.code, 3);  // an unreadable ring as today; the share's list is there all the same
        QVERIFY(v.text.contains("key ring: unreadable"));
        const Json& held = v.out["shares"]["engineering"]["held"];
        QCOMPARE(held.size(), std::size_t(1));
        QCOMPARE(QString::fromStdString(held.asArray()[0]["resolution"].asString()), QString("journal_missing"));
        QVERIFY(!v.text.contains("key ring held"));
    }

    void nothingHeldAddsNoLine() {
        QTemporaryDir folder, outs;
        const View v = spendTotal(QDir(folder.path()).filePath("absent.json"), QDir(outs.path()).filePath("out.json"));
        QCOMPARE(v.code, 0);
        QVERIFY2(!v.text.contains("held"), qPrintable(v.text));
        QVERIFY(v.out["shares"]["research"]["held"].isArray() && v.out["shares"]["research"]["held"].size() == 0);
        QCOMPARE(v.out["key_ring"]["unattributed_micros"].asInt(), 0);
        QVERIFY(QDir(folder.path()).entryList(QDir::Files).isEmpty());
    }
};

MG_QTEST_MAIN(test_real_validation_spend_held, TestRealValidationSpendHeld)
#include "test_real_validation_spend_held.moc"
