// MG-4430: an output limit that does not fit the local model's context length changes the limit and nothing else.
// The person's way through the studio window offscreen (tests/support/studio_accounts.h) with a local server chosen. A second
// studio program stores the limit 9000 against a context length of 8192 (played by writing the settings file with the program's
// own load and save). The stored settings are compared key by key. No save sends a request; a stand-in server counts them.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QLabel>
#include <QLineEdit>
#include <QSettings>
#include <QSpinBox>
#include <QtTest>
#include <functional>
#include <map>

#include "../support/studio_accounts.h"
#include "ai_connection_wiring.h"
#include "ai_settings_page.h"
#include "midigenesis/ai/model_parameters.h"
#include "midigenesis/qt/provider_parameters.h"

using namespace mg;
using namespace mg::gui;
using namespace mgtest;

namespace {
using Stored = std::map<QString, QString>;

Stored snapshot(const StudioWindow& s) {  // every stored provider setting
    QSettings file(s.ini(), QSettings::IniFormat);
    Stored out;
    for (const QString& k : file.allKeys())
        if (k.startsWith("providers/")) out[k] = file.value(k).toString();
    return out;
}
QStringList changed(const Stored& before, const Stored& after) {  // the names of the settings that differ, sorted
    QStringList out;
    for (const auto& [k, v] : after)
        if (auto it = before.find(k); it == before.end() || it->second != v) out << k;
    for (const auto& [k, v] : before)
        if (!after.count(k)) out << k;
    out.sort();
    return out;
}
void elsewhere(StudioWindow& s, const std::function<void(qt::ProviderSettings&)>& change) {
    QSettings file(s.ini(), QSettings::IniFormat);
    auto p = qt::loadProviderSettings(file);
    change(p);
    qt::saveProviderSettings(file, p);
    file.sync();
}
void storeLimit(StudioWindow& s, int limit) {
    elsewhere(s, [limit](qt::ProviderSettings& p) { p.limits.maxOutputTokens = limit; });
}

template <class W>
W* in(QWidget* page, const char* name) {
    auto* w = page ? page->findChild<W*>(QLatin1String(name)) : nullptr;
    if (!w) qFatal("no control %s", name);
    return w;
}
QString status(StudioWindow& s) { return in<QLabel>(s.w->models(), "providerStatus")->text(); }

// The window with the local server chosen; the person has set its context length, timeout and both switches.
void openLocal(StudioWindow& s) {
    Start how;
    how.way = Way::Local;
    how.workspace = false;
    s.open(how);
    if (QTest::currentTestFailed()) return;
    elsewhere(s, [](qt::ProviderSettings& p) { p.local = {8192, 300, false, false}; });
    s.w->models()->reloadProviderSettings();
}
void valuesAsSet(const qt::ProviderSettings& p) {
    QCOMPARE(p.local.contextTokens, 8192);
    QCOMPARE(p.local.timeoutSeconds, 300);
    QVERIFY(!p.local.supportsTools);
    QVERIFY(!p.local.supportsStructuredOutput);
}
void nothingSent(StudioWindow& s) {
    QCOMPARE(s.requests.count(), 0);
    QCOMPARE(int(s.server.requests.size()), 0);
}
}  // namespace

class TestMg4430LimitKeepsConnection : public QObject {
    Q_OBJECT
private slots:
    void limitKeepsValues();
    void panelNamesBoth();
    void otherFieldsSaved();
    void applyKeepsLimit();
};

void TestMg4430LimitKeepsConnection::limitKeepsValues() {
    StudioWindow s;
    openLocal(s);
    if (QTest::currentTestFailed()) return;
    const Stored before = snapshot(s);
    storeLimit(s, 9000);
    QCOMPARE(changed(before, snapshot(s)), QStringList{"providers/limits/maxOutputTokens"});
    valuesAsSet(s.stored());
    // A press in the window that was open all the time.
    const Stored misfit = snapshot(s);
    in<QSpinBox>(s.w->models(), "providerMaxRequests")->setValue(7);
    QCOMPARE(changed(misfit, snapshot(s)), QStringList{"providers/limits/maxRequestsPerSession"});
    // The limit is lowered again: the connection is the one the person set up.
    in<QSpinBox>(s.w->models(), "providerMaxTokens")->setValue(1200);
    QCOMPARE(s.stored().limits.maxOutputTokens, 1200);
    valuesAsSet(s.stored());
    nothingSent(s);
}

void TestMg4430LimitKeepsConnection::panelNamesBoth() {
    StudioWindow s;
    openLocal(s);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(status(s).startsWith("Ready"), qPrintable(status(s)));
    storeLimit(s, 9000);
    s.w->models()->reloadProviderSettings();
    QVERIFY2(status(s).contains("9000") && status(s).contains("8192") && status(s).contains("lower limit"), qPrintable(status(s)));
    in<QSpinBox>(s.w->models(), "providerMaxTokens")->setValue(8192);  // nothing left for the input
    QVERIFY2(status(s).contains("does not fit"), qPrintable(status(s)));
    in<QSpinBox>(s.w->models(), "providerMaxTokens")->setValue(8191);
    QVERIFY2(status(s).startsWith("Ready"), qPrintable(status(s)));
    // An unknown context length, and Claude: nothing to compare.
    storeLimit(s, 9000);
    elsewhere(s, [](qt::ProviderSettings& p) { p.local.contextTokens = 0; });
    s.w->models()->reloadProviderSettings();
    QVERIFY2(status(s).startsWith("Ready"), qPrintable(status(s)));
    elsewhere(s, [](qt::ProviderSettings& p) {
        p.local.contextTokens = 8192;
        p.provider = qt::ProviderChoice::Claude;
    });
    s.w->models()->reloadProviderSettings();
    QVERIFY2(!status(s).contains("8192"), qPrintable(status(s)));
    nothingSent(s);
}

void TestMg4430LimitKeepsConnection::otherFieldsSaved() {
    StudioWindow s;
    openLocal(s);
    if (QTest::currentTestFailed()) return;
    storeLimit(s, 9000);
    auto* wiring = s.w->findChild<AiConnectionWiring*>("aiConnectionWiring");
    QVERIFY(wiring);
    auto* page = wiring->openAiSettings();
    QVERIFY(page);
    const Stored before = snapshot(s);
    in<QLineEdit>(page, "aiLocalEndpoint")->setText("http://127.0.0.1:5678/v1");
    in<QAbstractButton>(page, "aiLocalSave")->click();
    QVERIFY2(page->localStatus().startsWith("Local connection saved"), qPrintable(page->localStatus()));
    QCOMPARE(changed(before, snapshot(s)), QStringList{"providers/local/endpoint"});
    // A context length that the person sets is still checked.
    const Stored saved = snapshot(s);
    in<QSpinBox>(page, "aiLocalContext")->setValue(4096);
    in<QAbstractButton>(page, "aiLocalSave")->click();
    QVERIFY2(page->localStatus().startsWith("Not saved"), qPrintable(page->localStatus()));
    QCOMPARE(changed(saved, snapshot(s)), QStringList());
    nothingSent(s);
}

// What Apply of the provider parameters stores (the page calls the same function). MG-4354 FR-013: a limit that the person set
// does not give way to a smaller context; an automatic one follows it, as before.
void TestMg4430LimitKeepsConnection::applyKeepsLimit() {
    StudioWindow s;
    openLocal(s);
    if (QTest::currentTestFailed()) return;
    qt::ProviderParameterStore parameters(s.ini());
    QVERIFY(parameters.deriveAndApply(ai::metadataFromLocalModel(kStudioModel, 32768)).ok());
    QCOMPARE(s.stored().local.contextTokens, 32768);
    const int derived = s.stored().limits.maxOutputTokens;
    QVERIFY(derived < 16384);
    storeLimit(s, 40000);
    ai::ParameterOverrides timeout;
    timeout.timeoutSeconds = 333;
    const auto first = parameters.applyChanges(ai::ProviderKind::LocalCompatible, timeout);
    QVERIFY2(first.ok(), first.ok() ? "" : first.error().message.c_str());
    QCOMPARE(s.stored().local.timeoutSeconds, 333);
    QCOMPARE(s.stored().local.contextTokens, 32768);
    QCOMPARE(s.stored().limits.maxOutputTokens, 40000);
    ai::ParameterOverrides context;
    context.contextTokens = 16384;
    const auto refused = parameters.applyChanges(ai::ProviderKind::LocalCompatible, context);
    QVERIFY(!refused.ok());
    QCOMPARE(s.stored().local.contextTokens, 32768);
    QCOMPARE(s.stored().limits.maxOutputTokens, 40000);
    storeLimit(s, derived);
    const auto second = parameters.applyChanges(ai::ProviderKind::LocalCompatible, context);
    QVERIFY2(second.ok(), second.ok() ? "" : second.error().message.c_str());
    QCOMPARE(s.stored().local.contextTokens, 16384);
    QCOMPARE(s.stored().limits.maxOutputTokens, derived);
    nothingSent(s);
}

MG_QTEST_MAIN(test_mg4430_limit_keeps_connection, TestMg4430LimitKeepsConnection)
#include "test_mg4430_limit_keeps_connection.moc"
