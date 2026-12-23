// MG-171 consent dialog: shows destination, data categories, model, limits and cost; nothing is granted without
// an explicit "Allow"; "Do not allow" is the default; every control is named for assistive technology.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QApplication>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include "consentdialog.h"
#include "midigenesis/orchestration/role_tools.h"
#include "midigenesis/qt/providersettings.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::qt;

namespace {
ConsentRequest sample() {
    ConsentRequest r;
    r.providerName = "claude@api.anthropic.com";
    r.destination = "https://api.anthropic.com:443";
    r.dataCategories = defaultDataCategories();
    r.model = "user-selected-model";
    r.maxOutputTokensPerRequest = 2048;
    r.maxRequestsPerSession = 20;
    r.costNote = "Billed per token by the provider to your account";
    return r;
}
}  // namespace

class TestConsentDialog : public QObject {
    Q_OBJECT
private slots:
    void showsEverythingAndDefaultsToDeny();
    void showsThePartsAndToolsOfARequest();
    void allowSessionAndPersistent();
    void denyGrantsNothing();
    void requestConsentRecordsOnlyAffirmativeChoice();
    void accessibleNames();
};

void TestConsentDialog::showsEverythingAndDefaultsToDeny() {
    ConsentDialog d(sample());
    const QString s = d.summaryText();
    for (const QString& part : {QString("https://api.anthropic.com:443"), QString("claude@api.anthropic.com"), QString("user-selected-model"),
                                QString("2048"), QString("20 requests"), QString("Billed per token")})
        QVERIFY2(s.contains(part), qPrintable(part));
    for (const auto& c : defaultDataCategories()) QVERIFY(s.contains(c));
    QCOMPARE(d.chosenScope(), ConsentScope::None);
    auto* deny = d.findChild<QPushButton*>("consentDeny");
    auto* allow = d.findChild<QPushButton*>("consentAllow");
    QVERIFY(deny && allow);
    QVERIFY(deny->isDefault());
    QVERIFY(!allow->isDefault());
    QVERIFY(d.findChild<QRadioButton*>("consentSession")->isChecked());
}

// MG-2528 AC-1: the dialog of a real provider configuration names the parts and every tool a request can offer.
void TestConsentDialog::showsThePartsAndToolsOfARequest() {
    ProviderSettings ps;
    ps.provider = ProviderChoice::Claude;
    ps.claudeModel = "claude-test-model";
    ConsentRequest r = consentRequestFor(ps);
    const auto tools = mg::orch::everyRoleToolName();
    QVERIFY(tools.size() > 10);
    ConsentDialog d(r);
    for (const char* part : {"instructions for the model", "what the tools answer about the song", "limit of output tokens"})
        QVERIFY2(d.summaryText().contains(part), part);
    for (const auto& t : tools) QVERIFY2(d.summaryText().contains(QString::fromStdString(t)), t.c_str());
    r.outboundFields.clear();  // planted: the dialog before MG-2528
    QVERIFY(!ConsentDialog(r).summaryText().contains(QString::fromStdString(tools.front())));
}

void TestConsentDialog::allowSessionAndPersistent() {
    ConsentDialog a(sample());
    a.findChild<QPushButton*>("consentAllow")->click();
    QCOMPARE(a.chosenScope(), ConsentScope::Session);
    QCOMPARE(a.result(), int(QDialog::Accepted));
    ConsentDialog b(sample());
    b.findChild<QRadioButton*>("consentPersistent")->setChecked(true);
    b.findChild<QPushButton*>("consentAllow")->click();
    QCOMPARE(b.chosenScope(), ConsentScope::Persistent);
}

void TestConsentDialog::denyGrantsNothing() {
    ConsentDialog d(sample());
    d.findChild<QRadioButton*>("consentPersistent")->setChecked(true);
    d.findChild<QPushButton*>("consentDeny")->click();
    QCOMPARE(d.chosenScope(), ConsentScope::None);
    QCOMPARE(d.result(), int(QDialog::Rejected));
    ConsentDialog e(sample());
    e.reject();  // closing the window (Esc) is a refusal
    QCOMPARE(e.chosenScope(), ConsentScope::None);
}

void TestConsentDialog::requestConsentRecordsOnlyAffirmativeChoice() {
    QTemporaryDir dir;
    ConsentStore store(dir.filePath("c.ini"));
    const auto req = sample();
    QTimer::singleShot(0, [] {
        for (QWidget* w : QApplication::topLevelWidgets())
            if (auto* d = qobject_cast<ConsentDialog*>(w)) d->deny();
    });
    QCOMPARE(requestConsent(store, req), ConsentScope::None);
    QCOMPARE(store.grantFor(req), ConsentScope::None);
    QTimer::singleShot(0, [] {
        for (QWidget* w : QApplication::topLevelWidgets())
            if (auto* d = qobject_cast<ConsentDialog*>(w)) d->allow();
    });
    QCOMPARE(requestConsent(store, req), ConsentScope::Session);
    QCOMPARE(store.grantFor(req), ConsentScope::Session);
    QCOMPARE(requestConsent(store, req), ConsentScope::Session);  // existing grant: no second prompt
}

void TestConsentDialog::accessibleNames() {
    ConsentDialog d(sample());
    int named = 0;
    for (auto* b : d.findChildren<QAbstractButton*>()) {
        QVERIFY2(!b->accessibleName().isEmpty(), qPrintable(b->objectName()));
        ++named;
    }
    QCOMPARE(named, 4);
    // MG-529: the summary is spoken with its content; its caption is the accessible description.
    auto* summary = d.findChild<QLabel*>("consentSummary");
    QVERIFY(!summary->accessibleDescription().isEmpty());
    QVERIFY(summary->accessibleName().isEmpty() && !summary->text().isEmpty());
}

MG_QTEST_MAIN(test_consent_dialog, TestConsentDialog)
#include "test_consent_dialog.moc"
