// MG-4379, first fault of the independent reading: a settings file that was cut off. What is missing in it was not "never set".
// Every cut is judged three ways: Claude Code (the stored mode still holds it back), the live check of the Claude key check, and
// a paid request behind the real budget layer in front of a MOCK model. Only functions that were there before the repair are
// used: on the code before it every slot marked (red before) fails. Both stores where they can be cut (see mg4379_stores.h).
// Cases:
//   cutAtEveryByte               (red before) a complete file ends after each of its bytes
//   zeroBytesFromEveryByte       (red before) a complete file holds zero bytes from each of its bytes on
//   wholeSectionGone             (red before) [network] or [studio] is gone, the rest is whole; in the registry the whole group
//   wholeFileGone                (red before) the settings file is gone or empty, the record beside it is there
//   recordHoldsNamesOnly         (red before) the record names what was stored and holds no value; an unreadable one is strict
//   undoneConnectionLeavesNoRecord was right before: a connection that is taken back leaves "never chosen" behind, not "lost"
#include "mg_test_main.h"
#include <QFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>
#include <functional>
#include <memory>

#include "../support/mg4379_stores.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/qt/claude_connect_service.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/netpolicy.h"
#include "midigenesis/qt/studioprefs.h"

using namespace mg;
using namespace mg::qt;
using mgtest::Store4379;
using Open = std::function<std::unique_ptr<QSettings>()>;

namespace {
struct CountingMock : ai::ModelProvider {
    int sends = 0;
    std::string name() const override { return "mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ++sends;
        ai::StructuredResponse r;
        r.ok = true;
        r.text = "ok";
        r.model = "test-model";
        r.usage.reported = true;
        r.usage.inputTokens = r.usage.outputTokens = 1;
        return r;
    }
};
struct NoKeys : CredentialStore {
    std::optional<QString> read(const QString&) const override { return std::nullopt; }
    Result<bool> write(const QString&, const QString&) override { return true; }
    Result<bool> remove(const QString&) override { return true; }
    QString backendName() const override { return "memory (test)"; }
};
Open textFile(const QString& file) {
    return [file] { return std::make_unique<QSettings>(file, QSettings::IniFormat); };
}
QString recordOf(const QString& file) { return file + ".stored"; }

NetworkSettings remoteSetup() {
    NetworkSettings n;
    n.mode = NetworkMode::ApprovedRemote;
    n.allowlist = knownProviderEntries();
    return n;
}

// One limit is so tight that it stops the second of two requests at the latest; the other two are wide.
enum class Tight { Requests, Tokens, Cost };
constexpr Tight kEveryLimit[] = {Tight::Requests, Tight::Tokens, Tight::Cost};
// The person chose Offline and set three limits.
void enter(const Open& open, Tight tight) {
    const auto s = open();
    NetworkSettings n = remoteSetup();
    n.mode = NetworkMode::Offline;
    saveNetworkSettings(*s, n);
    StudioProviderPrefs p;
    p.priceModel = "test-model";
    p.inputPerMTok = 3.0;
    p.outputPerMTok = 15.0;
    p.budgetMaxRequests = tight == Tight::Requests ? 1 : 9000;
    p.budgetMaxTotalTokens = tight == Tight::Tokens ? 1 : 900000000;
    p.budgetMaxCost = tight == Tight::Cost ? 0.000001 : 90000.5;
    saveStudioProviderPrefs(*s, p);
    s->setValue("ui/theme", "dark");
    s->sync();
}
// Of two paid requests, how many reach the model?
int paidRequests(const Open& open) {
    const StudioProviderPrefs p = loadStudioProviderPrefs(*open());
    CountingMock model;
    ai::BudgetedProvider budget(model, studioChainLimits(p), priceTableFor(p));
    ai::StructuredRequest r;
    r.model = "test-model";
    r.turns = {{"user", "hello", {}, {}}};
    r.maxTokens = 8;
    (void)budget.send(r);
    (void)budget.send(r);
    return model.sends;
}
// Empty when nothing goes out that the person's Offline and limits stop.
QString goesOut(const Open& open, Tight tight) {
    {
        const auto s = open();
        if (!networkModeStored(*s) || loadNetworkSettings(*s).mode != NetworkMode::Offline)
            return QStringLiteral("Claude Code goes online: the chosen Offline reads as 'never chosen'");
    }
    if (offlineStopsSource(open, remoteSetup())().value_or(NetworkSettings{}).mode != NetworkMode::Offline)
        return QStringLiteral("the key check goes online");
    const int sent = paidRequests(open), allowed = tight == Tight::Requests ? 1 : 0;
    if (sent > allowed) return QStringLiteral("%1 paid request(s) go out, the limit allows %2").arg(sent).arg(allowed);
    return {};
}
// The complete file, then the same file with `damage` done to it from each of its bytes on, each beside the same record.
void everyCut(const std::function<QByteArray(const QByteArray&, qsizetype)>& damage) {
    QTemporaryDir d;
    for (const Tight tight : kEveryLimit) {
        const QString whole = d.filePath(QStringLiteral("whole-%1.ini").arg(int(tight)));
        enter(textFile(whole), tight);
        QCOMPARE(goesOut(textFile(whole), tight), QString());  // precondition: whole settings hold everything back
        const QByteArray text = Store4379::read(whole), record = Store4379::read(recordOf(whole));
        QVERIFY(text.contains("mode=offline") && text.contains("budgetMaxCost") && text.endsWith('\n'));
        for (qsizetype at = 0; at < text.size(); ++at) {
            const QString file = d.filePath(QStringLiteral("cut-%1-%2.ini").arg(int(tight)).arg(at));
            Store4379::write(file, damage(text, at));
            if (!record.isEmpty()) Store4379::write(recordOf(file), record);
            const QString out = goesOut(textFile(file), tight);
            QVERIFY2(out.isEmpty(), qPrintable(QStringLiteral("from byte %1 of %2, after \"%3\": %4")
                                                   .arg(at).arg(text.size()).arg(QString::fromUtf8(text.left(at).right(24)).trimmed(), out)));
            (void)QFile::remove(file);
        }
    }
}
}  // namespace

class TestMg4379CutSettingsFile : public QObject {
    Q_OBJECT
private slots:
    void cutAtEveryByte() {
        everyCut([](const QByteArray& text, qsizetype at) { return text.left(at); });
    }
    void zeroBytesFromEveryByte() {
        everyCut([](const QByteArray& text, qsizetype at) { return text.left(at) + QByteArray(text.size() - at, '\0'); });
    }
    void wholeSectionGone_data() { Store4379::rows(); }
    void wholeSectionGone() {
        QFETCH(bool, registry);
        for (const char* section : {"network", "studio"})
            for (const Tight tight : kEveryLimit) {
                Store4379 store(registry);
                const Open open = [&store] { return store.open(); };
                enter(open, tight);
                {
                    const auto s = store.open();
                    s->remove(section);
                    s->sync();
                }
                QCOMPARE(store.open()->value("ui/theme").toString(), QString("dark"));
                const QString out = goesOut(open, tight);
                QVERIFY2(out.isEmpty(), qPrintable(QStringLiteral("%1 is gone: %2").arg(section, out)));
            }
    }
    void wholeFileGone() {
        for (const bool empty : {false, true}) {
            QTemporaryDir d;
            const QString file = d.filePath("settings.ini");
            enter(textFile(file), Tight::Cost);
            QVERIFY(QFile::remove(file));
            if (empty) Store4379::write(file, {});
            const QString out = goesOut(textFile(file), Tight::Cost);
            QVERIFY2(out.isEmpty(), qPrintable(out));
        }
    }
    void recordHoldsNamesOnly() {
        QTemporaryDir d;
        const QString hosts = d.filePath("hosts.ini"), file = d.filePath("settings.ini"), broken = d.filePath("broken.ini");
        {
            const auto s = textFile(hosts)();
            saveNetworkLists(*s, remoteSetup());  // hosts only: nothing was chosen, so nothing is recorded
            s->sync();
        }
        QVERIFY(!QFile::exists(recordOf(hosts)) && !networkModeStored(*textFile(hosts)()));
        enter(textFile(file), Tight::Cost);
        QCOMPARE(QString::fromUtf8(Store4379::read(recordOf(file))), QString("mode+limits+payload\n"));
        for (const QByteArray& text : {QByteArray("mo"), QByteArray(), QByteArray("mode"), QByteArray("mode+turbo\n"), QByteArray(20, '\0')}) {
            Store4379::write(recordOf(broken), text);
            const QString out = goesOut(textFile(broken), Tight::Cost);
            QVERIFY2(out.isEmpty(), qPrintable(QStringLiteral("record \"%1\": %2").arg(QString::fromLatin1(text), out)));
        }
    }
    void undoneConnectionLeavesNoRecord() {
        QTemporaryDir d;
        ai::ListedClaudeModel model;
        model.id = "claude-test-model";
        for (const bool chosenBefore : {false, true}) {
            const QString file = d.filePath(chosenBefore ? "chosen.ini" : "fresh.ini");
            const Open open = textFile(file);
            if (chosenBefore) enter(open, Tight::Cost);
            StudioConnectCommitPort port(std::make_shared<NoKeys>(), std::make_shared<ConsentStore>(d.filePath("consent.ini")), file);
            QVERIFY(port.storeKey("sk-ant-api03-" + std::string(40, 'F')).ok());  // invented
            const Status st = port.applyProfile(model);
            QVERIFY2(st.ok(), st.ok() ? "" : st.error().message.c_str());
            QVERIFY(loadNetworkSettings(*open()).mode == NetworkMode::ApprovedRemote);
            port.rollback();
            QCOMPARE(networkModeStored(*open()), chosenBefore);
            const auto live = offlineStopsSource(open, remoteSetup())();
            QVERIFY((live.value_or(NetworkSettings{}).mode == NetworkMode::Offline) == chosenBefore);
        }
    }
};

MG_QTEST_MAIN(test_mg4379_cut_settings_file, TestMg4379CutSettingsFile)
#include "test_mg4379_cut_settings_file.moc"
