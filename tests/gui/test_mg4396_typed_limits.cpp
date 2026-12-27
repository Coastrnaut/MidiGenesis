// MG-4396: a limit that is typed is stored when the typing is finished, never key by key ("0.25" would pass through 0, which
// means "no limit"). The studio window offscreen (tests/support/studio_accounts.h) with real key presses into the fields;
// invented keys, a MOCK adapter behind the window's real provider chain, settings in a temporary folder.
// Cases:
//   costTypedKeyByKey                (red before) the stored cost limit after each key of 0.25, then Enter, Tab and a click elsewhere
//   otherWindowDoesNotEndCost        (red before) another program or an opened list in front of "0.": still the old limit
//   requestWhileTypingUsesStoredCost (red before) a paid request while "0." is typed is judged by the stored limit
//   everyFieldWaits                  (red before) each number field of the Provider studio, the Models page and the parameters
//   buttonTakesTypedLimit            (red before) "Use these limits", "Check status" and the batch use the number in the field
//   emptyFieldKeepsLimit             was right before: an emptied field is not "no limit"
//   stepIsStoredAtOnce               was right before: a step by an arrow key is stored at once
#include "mg_test_main.h"
#include <QAbstractSpinBox>
#include <QDoubleSpinBox>
#include <QFocusEvent>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QtTest>
#include <map>

#include "../support/studio_accounts.h"
#include "provider_parameters_panel.h"

using namespace mg;
using namespace mg::gui;
using namespace mgtest;

namespace {
constexpr double kOld = 5.0;

Start limited(double cost = kOld) {
    Start s;
    s.paidAddress = true;
    s.maxRequests = 50;
    s.maxTokens = 1000000;
    s.maxCost = cost;
    return s;
}
QDoubleSpinBox* costField(StudioWindow& s) { return s.w->providerStudio()->findChild<QDoubleSpinBox*>("studioMaxCost"); }
double storedCost(const StudioWindow& s) {
    QSettings file(s.ini(), QSettings::IniFormat);
    return qt::loadStudioProviderPrefs(file).budgetMaxCost;
}
std::map<QString, QString> stored(const StudioWindow& s) {
    QSettings file(s.ini(), QSettings::IniFormat);
    std::map<QString, QString> out;
    for (const QString& k : file.allKeys())
        if (k.startsWith("providers/") || k.startsWith("network/") || k.startsWith("studio/")) out[k] = file.value(k).toString();
    return out;
}
void focus(QWidget* field, QEvent::Type what, Qt::FocusReason why) {
    QFocusEvent e(what, why);
    QCoreApplication::sendEvent(field, &e);
}
// "0.25" in the language of the field, or its first characters.
QString typed(const QAbstractSpinBox* field, int characters = 4) {
    return (QStringLiteral("0") + field->locale().decimalPoint() + QStringLiteral("25")).left(characters);
}
void type(QAbstractSpinBox* field, const QString& text) {
    field->selectAll();
    QTest::keyClicks(field, text);
}
}  // namespace

class TestMg4396TypedLimits : public QObject {
    Q_OBJECT
private slots:
    void costTypedKeyByKey() {
        enum class End { Enter, Tab, Click };
        for (const End end : {End::Enter, End::Tab, End::Click}) {
            StudioWindow s;
            s.open(limited());
            if (QTest::currentTestFailed()) return;
            auto* field = costField(s);
            QVERIFY(field);
            QCOMPARE(storedCost(s), kOld);
            field->selectAll();
            const QString text = typed(field);
            for (int n = 1; n <= text.size(); ++n) {
                QTest::keyClicks(field, text.mid(n - 1, 1));
                QVERIFY2(storedCost(s) == kOld, qPrintable(QStringLiteral("after \"%1\" the stored cost limit is %2").arg(text.left(n)).arg(storedCost(s))));
                QCOMPARE(field->findChild<QLineEdit*>()->text(), text.left(n));
            }
            if (end == End::Enter) QTest::keyClick(field, Qt::Key_Return);
            else focus(field, QEvent::FocusOut, end == End::Tab ? Qt::TabFocusReason : Qt::MouseFocusReason);
            QCOMPARE(storedCost(s), 0.25);
            QCOMPARE(field->value(), 0.25);
        }
    }
    void otherWindowDoesNotEndCost() {
        for (const Qt::FocusReason why : {Qt::ActiveWindowFocusReason, Qt::PopupFocusReason}) {
            StudioWindow s;
            s.open(limited());
            if (QTest::currentTestFailed()) return;
            auto* field = costField(s);
            type(field, typed(field, 2));
            focus(field, QEvent::FocusOut, why);
            QVERIFY2(storedCost(s) == kOld, qPrintable(QStringLiteral("another window came to the front: the stored cost limit is %1").arg(storedCost(s))));
            focus(field, QEvent::FocusIn, why);
            QTest::keyClicks(field, "25");
            QTest::keyClick(field, Qt::Key_Return);
            QCOMPARE(storedCost(s), 0.25);
        }
    }
    void requestWhileTypingUsesStoredCost() {
        {
            StudioWindow s;
            s.open(limited());
            if (QTest::currentTestFailed()) return;
            (void)s.compose();
            QVERIFY(s.requests.count() > 0);  // control: the limit of 5 lets the request through
        }
        StudioWindow s;
        s.open(limited(0.0001));
        if (QTest::currentTestFailed()) return;
        auto* field = costField(s);
        type(field, typed(field, 2));
        (void)s.compose();
        QVERIFY2(s.requests.count() == 0, "a paid request went out while a cost limit was being typed");
    }
    void everyFieldWaits() {
        StudioWindow s;
        s.open(limited());
        if (QTest::currentTestFailed()) return;
        QList<QAbstractSpinBox*> fields = s.w->providerStudio()->findChildren<QAbstractSpinBox*>() + s.w->models()->findChildren<QAbstractSpinBox*>();
        for (auto* page : s.w->findChildren<ProviderParametersPanel*>()) fields += page->findChildren<QAbstractSpinBox*>();
        const QStringList repaired{"studioMaxRequests", "studioMaxTokens", "studioMaxCost", "providerMaxTokens", "providerTimeout", "providerMaxRequests"};
        QStringList finished;
        for (auto* field : fields) {
            const auto before = stored(s);
            field->selectAll();
            for (const char* key : {"1", "2"}) {
                QTest::keyClicks(field, key);
                QVERIFY2(stored(s) == before, qPrintable(field->objectName() + " stores at a key press"));
            }
            if (!repaired.contains(field->objectName())) continue;
            QTest::keyClick(field, Qt::Key_Return);
            int changed = 0;
            for (const auto& [key, value] : stored(s)) {
                const auto it = before.find(key);
                changed += it == before.end() || it->second != value;
            }
            QVERIFY2(changed == 1, qPrintable(QStringLiteral("%1: %2 settings changed").arg(field->objectName()).arg(changed)));
            finished << field->objectName();
        }
        QCOMPARE(finished.size(), repaired.size());
    }
    void buttonTakesTypedLimit() {
        StudioWindow s;
        Start how = limited();
        how.lostLine = "studio/budgetMaxCost";
        s.open(how);
        if (QTest::currentTestFailed()) return;
        auto* page = s.w->providerStudio();
        auto* field = costField(s);
        type(field, typed(field));
        auto* use = page->findChild<QPushButton*>("studioConfirmLimits");
        QVERIFY(use);
        use->click();  // the keyboard stays in the field, as on macOS
        QCOMPARE(storedCost(s), 0.25);
        QCOMPARE(stored(s).count("studio/unconfirmed"), std::size_t(0));
        type(field, "3");
        (void)page->checkStatus();
        QCOMPARE(storedCost(s), 3.0);
        type(field, "4");
        page->findChild<QPushButton*>("studioBatchOffer")->click();
        QCOMPARE(storedCost(s), 4.0);
    }
    void emptyFieldKeepsLimit() {
        StudioWindow s;
        s.open(limited());
        if (QTest::currentTestFailed()) return;
        auto* field = costField(s);
        field->selectAll();
        QTest::keyClick(field, Qt::Key_Delete);
        QCOMPARE(storedCost(s), kOld);
        focus(field, QEvent::FocusOut, Qt::TabFocusReason);
        QCOMPARE(storedCost(s), kOld);
        QCOMPARE(field->value(), kOld);
    }
    void stepIsStoredAtOnce() {
        StudioWindow s;
        s.open(limited());
        if (QTest::currentTestFailed()) return;
        QTest::keyClick(costField(s), Qt::Key_Up);
        QCOMPARE(storedCost(s), kOld + 1);
    }
};

MG_QTEST_MAIN(test_mg4396_typed_limits, TestMg4396TypedLimits)
#include "test_mg4396_typed_limits.moc"
