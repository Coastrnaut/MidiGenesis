// MG-4692: a half-typed session limit is never stored as "no limit". A "0 = no limit" field takes only a finished number; an
// unfinished text ("0.", "", "-", ...) is put back to the stored value with the notice N1, and a Provider studio button that would
// use the limits does not go ahead. The studio window offscreen (tests/support/studio_accounts.h), invented keys, a MOCK adapter
// behind the window's real provider chain, settings in a temporary folder; no provider call and no network.
// Cases:
//   halfTypedNeverStored          (red before) each unfinished text in Max cost, ended by Enter, Tab and a click; the page hidden
//   onlyPlainZeroIsNoLimit        (red before) exactly "0" stores no limit; "0.0", "00", ".0" store nothing
//   buttonRefusedWhileUnfinished  (red before) "Use these limits", "Check status" and the batch buttons with "0." typed
//   refusalIsNamed                (red before) N1 names the field, the text and the value in force; focus stays; N1 clears
//   everyNoLimitFieldRefuses      (red before) the four fields, four ways to end the typing; a step starts from the stored value
//   ownDisplayIsNotTyped          the field's own display ("0.0000") is not a typed text
//   panelButtonClick              (red before) the provider panel: a click that takes the focus refuses, one that does not stores nothing
//   refusedTextLeavesNoTrace      (red before) the settings hold no trace of a refused text
//   commaLanguage                 (red before) "0," in a comma language is refused like "0."
#include "mg_test_main.h"
#include <QAbstractSpinBox>
#include <QApplication>
#include <QDoubleSpinBox>
#include <QFocusEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QtTest>
#include <functional>
#include <map>

#include "../support/studio_accounts.h"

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
std::map<QString, QString> stored(const StudioWindow& s) {
    QSettings file(s.ini(), QSettings::IniFormat);
    std::map<QString, QString> out;
    for (const QString& k : file.allKeys()) out[k] = file.value(k).toString();
    return out;
}
double storedCost(const StudioWindow& s) {
    QSettings file(s.ini(), QSettings::IniFormat);
    return qt::loadStudioProviderPrefs(file).budgetMaxCost;
}
void focus(QWidget* field, QEvent::Type what, Qt::FocusReason why) {
    QFocusEvent e(what, why);
    QCoreApplication::sendEvent(field, &e);
}
QLineEdit* lineOf(QAbstractSpinBox* field) { return field->findChild<QLineEdit*>(); }
double valueOf(QAbstractSpinBox* field) {
    if (auto* d = qobject_cast<QDoubleSpinBox*>(field)) return d->value();
    if (auto* i = qobject_cast<QSpinBox*>(field)) return i->value();
    return -1;
}
// A text in the field as the person left it (pasted or typed; the field's own key check is not the subject here).
void put(QAbstractSpinBox* field, const QString& text) {
    lineOf(field)->setText(text);
}
enum class End { Enter, Tab, Click };
void end(QAbstractSpinBox* field, End how) {
    if (how == End::Enter) QTest::keyClick(field, Qt::Key_Return);
    else focus(field, QEvent::FocusOut, how == End::Tab ? Qt::TabFocusReason : Qt::MouseFocusReason);
    QCoreApplication::processEvents();
}
// The unfinished texts of the spec (Clarifications), "%" standing for the field's decimal point, plus the zero texts.
QStringList unfinished(const QAbstractSpinBox* field) {
    const QString p = field->locale().decimalPoint();
    // above the field's own range (the token field takes up to 1000000000, so a fixed "99999999" would be a finished number)
    const auto* d = qobject_cast<const QDoubleSpinBox*>(field);
    const auto* n = qobject_cast<const QSpinBox*>(field);
    const QString over = QString::number(static_cast<qint64>(d ? d->maximum() : n ? n->maximum() : 0) + 1);
    QStringList out{"", "-", "+", ".", ",", "0" + p, "0,", "1e", "1e3", "0x1", "  ", "12a", over, "0" + p + "0", "00", p + "0"};
    out.removeDuplicates();
    return out;
}
QLabel* note(QWidget* page, const char* name) { return page->findChild<QLabel*>(name); }
QString studioNote(StudioWindow& s) {
    auto* l = note(s.w->providerStudio(), "studioLimitsRefused");
    return l && !l->isHidden() ? l->text() : QString();
}
QString panelNote(StudioWindow& s) {
    auto* l = note(s.w->models(), "providerLimitsRefused");
    return l && !l->isHidden() ? l->text() : QString();
}
struct Field {
    const char* name;
    QString label;
    bool panel;
};
const Field kFields[] = {{"studioMaxRequests", "Max requests", false},
                         {"studioMaxTokens", "Max tokens", false},
                         {"studioMaxCost", "Max cost", false},
                         {"providerMaxRequests", "Requests/session", true}};
QAbstractSpinBox* find(StudioWindow& s, const Field& f) {
    return (f.panel ? static_cast<QWidget*>(s.w->models()) : static_cast<QWidget*>(s.w->providerStudio()))->findChild<QAbstractSpinBox*>(f.name);
}
QString n1(const QString& text, const QString& label, const QString& value) {
    return QStringLiteral("Not taken: \"%1\" is not a finished number for %2. The limit stays %3. Type 0 for no limit.").arg(text, label, value);
}
}  // namespace

class TestMg4692HalfTypedLimit : public QObject {
    Q_OBJECT
private slots:
    void halfTypedNeverStored() {
        StudioWindow s;
        s.open(limited());
        if (QTest::currentTestFailed()) return;
        auto* field = qobject_cast<QDoubleSpinBox*>(find(s, kFields[2]));
        QVERIFY(field);
        const QString p = field->locale().decimalPoint();
        QStringList texts = unfinished(field);
        texts << "0" + p + "25001" << p + "5";
        for (const End how : {End::Enter, End::Tab, End::Click}) {
            for (const QString& text : texts) {
                const auto before = stored(s);
                put(field, text);
                end(field, how);
                QVERIFY2(stored(s) == before, qPrintable(QStringLiteral("\"%1\" ended by %2 changed the settings; stored cost %3")
                                                             .arg(text).arg(int(how)).arg(storedCost(s))));
                QCOMPARE(field->value(), kOld);
                QCOMPARE(lineOf(field)->text(), field->locale().toString(kOld, 'f', 4));
            }
        }
        QCOMPARE(s.requests.count(), 0);
        // the page closes while "0." is typed: nothing is stored, nothing is asked
        auto* page = s.w->providerStudio();
        const auto before = stored(s);
        const int prompts = page->consentPrompts();
        put(field, "0" + p);
        page->hide();
        QCoreApplication::processEvents();
        QVERIFY2(stored(s) == before, "hiding the page with \"0.\" typed changed the settings");
        QCOMPARE(page->consentPrompts(), prompts);
        page->show();
        QCOMPARE(field->value(), kOld);
    }
    void onlyPlainZeroIsNoLimit() {
        StudioWindow s;
        s.open(limited());
        if (QTest::currentTestFailed()) return;
        auto* field = find(s, kFields[2]);
        const QString p = field->locale().decimalPoint();
        for (const QString& zero : {"0" + p + "0", QStringLiteral("00"), p + "0", "0" + p + "0000 x"}) {
            put(field, zero);
            end(field, End::Tab);
            QVERIFY2(storedCost(s) == kOld, qPrintable(QStringLiteral("\"%1\" was stored as %2").arg(zero).arg(storedCost(s))));
        }
        put(field, " 0 ");
        end(field, End::Enter);
        QCOMPARE(storedCost(s), 0.0);
        QCOMPARE(studioNote(s), QString());
    }
    void buttonRefusedWhileUnfinished() {
        for (const double old : {kOld, 0.0}) {
            for (const char* button : {"studioConfirmLimits", "check", "studioBatchOffer", "studioBatchSend", "studioBatchCollect", "afterClick"}) {
                StudioWindow s;
                Start how = limited(old);
                how.lostLine = "studio/budgetMaxCost";
                s.open(how);
                if (QTest::currentTestFailed()) return;
                // the lost limit reads as 0 until it is confirmed; store the old one beside it without confirming
                auto* page = s.w->providerStudio();
                auto* field = find(s, kFields[2]);
                const auto before = stored(s);
                const double shown = valueOf(field);
                put(field, "0" + QString(field->locale().decimalPoint()));
                const QString which = button;
                // a disabled button (Send before an offer) cannot be pressed: nothing goes ahead and there is nothing to name
                auto* pressed = which == "check" || which == "afterClick" ? nullptr : page->findChild<QPushButton*>(button);
                const bool pressable = !pressed || pressed->isEnabled();
                // the batch route's note is the evidence that nothing was offered, sent or collected (plant P3)
                auto* batchNote = page->findChild<QLabel*>("studioBatchNote");
                const QString batchBefore = batchNote ? batchNote->text() : QString();
                if (which == "check") (void)page->checkStatus();
                else if (which == "afterClick") {
                    end(field, End::Click);  // the button took the focus first, as on Windows
                    page->findChild<QPushButton*>("studioBatchSend")->click();
                } else page->findChild<QPushButton*>(button)->click();
                QCoreApplication::processEvents();
                QVERIFY2(s.requests.count() == 0, qPrintable(which + ": a request went out"));
                QVERIFY2(stored(s) == before, qPrintable(which + ": the settings changed"));
                // the lost line stays lost (the window keeps the unconfirmed mark in memory until a save, so the file is the evidence)
                QVERIFY2(stored(s).count("studio/budgetMaxCost") == 0, qPrintable(which + ": the lost limit was confirmed"));
                QCOMPARE(valueOf(field), shown);
                QVERIFY2(!batchNote || batchNote->text() == batchBefore, qPrintable(which + ": the batch route went ahead: " + batchNote->text()));
                if (pressable) QVERIFY2(!studioNote(s).isEmpty(), qPrintable(which + ": no notice"));
            }
        }
        // Send after a real offer: the button is enabled, and the batch would go to the stand-in server on this computer
        for (const bool halfTyped : {true, false}) {
            StudioWindow s;
            Start how = limited();
            how.paidAddress = false;
            s.open(how);
            if (QTest::currentTestFailed()) return;
            auto* page = s.w->providerStudio();
            page->setBatchSave([](const ai::BatchRecord&) { return okStatus(); });
            page->findChild<QPushButton*>("studioBatchOffer")->click();
            auto* send = page->findChild<QPushButton*>("studioBatchSend");
            auto* batchNote = page->findChild<QLabel*>("studioBatchNote");
            QVERIFY2(send->isEnabled(), qPrintable("no offer: " + batchNote->text()));
            const QString offer = batchNote->text();
            const auto before = stored(s);
            auto* field = find(s, kFields[2]);
            const QString half = "0" + QString(field->locale().decimalPoint());
            if (halfTyped) put(field, half);
            send->click();
            QCoreApplication::processEvents();
            QCOMPARE(s.server.requests.size(), qsizetype(halfTyped ? 0 : 1));  // the finished limit is the control: it goes out once
            if (!halfTyped) continue;
            QCOMPARE(batchNote->text(), offer);
            QCOMPARE(studioNote(s), n1(half, "Max cost", "5"));
            QVERIFY(stored(s) == before);
            QCOMPARE(valueOf(field), kOld);
        }
        // two unfinished fields at one press: one line each, nothing goes ahead
        StudioWindow s;
        s.open(limited());
        if (QTest::currentTestFailed()) return;
        put(find(s, kFields[0]), "-");
        put(find(s, kFields[2]), "0.");
        (void)s.w->providerStudio()->checkStatus();
        QCOMPARE(s.requests.count(), 0);
        QCOMPARE(studioNote(s).split('\n').size(), 2);
    }
    void refusalIsNamed() {
        for (const double old : {kOld, 0.25, 0.0}) {
            StudioWindow s;
            s.open(limited(old));
            if (QTest::currentTestFailed()) return;
            auto* page = s.w->providerStudio();
            QCOMPARE(note(s.w->models(), "providerLimitsRefused")->accessibleName(), note(page, "studioLimitsRefused")->accessibleName());
            auto* field = find(s, kFields[2]);
            field->setFocus();
            put(field, "-");
            end(field, End::Tab);
            const QString value = old == 0 ? QStringLiteral("no limit") : old == kOld ? QStringLiteral("5") : "0" + QString(field->locale().decimalPoint()) + "25";
            QCOMPARE(studioNote(s), n1("-", "Max cost", value));
            QCOMPARE(note(page, "studioLimitsRefused")->accessibleDescription(), n1("-", "Max cost", value));
            QCOMPARE(s.w->focusWidget(), static_cast<QWidget*>(field));
            QTest::keyClicks(field, "");
            put(field, QStringLiteral("0") + field->locale().decimalPoint() + "25");
            end(field, End::Enter);
            QCOMPARE(storedCost(s), 0.25);
            QCOMPARE(studioNote(s), QString());
        }
    }
    void everyNoLimitFieldRefuses() {
        for (const Field& f : kFields) {
            for (const End how : {End::Enter, End::Tab, End::Click}) {
                StudioWindow s;
                s.open(limited());
                if (QTest::currentTestFailed()) return;
                auto* field = find(s, f);
                QVERIFY2(field, f.name);
                for (const QString& text : unfinished(field)) {
                    const auto before = stored(s);
                    put(field, text);
                    end(field, how);
                    QVERIFY2(stored(s) == before, qPrintable(QStringLiteral("%1: \"%2\" ended by %3 changed the settings").arg(f.name, text).arg(int(how))));
                    QVERIFY2(!(f.panel ? panelNote(s) : studioNote(s)).isEmpty(), qPrintable(QStringLiteral("%1: \"%2\" refused silently").arg(f.name, text)));
                }
                put(field, "0");
                end(field, how);
                QVERIFY2(!stored(s).empty(), f.name);
                QVERIFY2(qFuzzyIsNull(qobject_cast<QSpinBox*>(field) ? qobject_cast<QSpinBox*>(field)->value() : qobject_cast<QDoubleSpinBox*>(field)->value()), f.name);
            }
            // a button press (the batch offer, or a panel click that takes the focus) is the fourth way
            StudioWindow s;
            s.open(limited());
            if (QTest::currentTestFailed()) return;
            auto* field = find(s, f);
            for (const QString& text : unfinished(field)) {
                const auto before = stored(s);
                put(field, text);
                if (f.panel) end(field, End::Click);
                else s.w->providerStudio()->findChild<QPushButton*>("studioBatchOffer")->click();
                QCoreApplication::processEvents();
                QVERIFY2(stored(s) == before, qPrintable(QStringLiteral("%1: \"%2\" and a button changed the settings").arg(f.name, text)));
            }
            QCOMPARE(s.requests.count(), 0);
        }
        // a step while "0." is typed starts from the stored value
        StudioWindow s;
        s.open(limited());
        if (QTest::currentTestFailed()) return;
        auto* field = find(s, kFields[2]);
        put(field, "0" + QString(field->locale().decimalPoint()));
        QTest::keyClick(field, Qt::Key_Up);
        QCOMPARE(storedCost(s), kOld + 1);
    }
    void ownDisplayIsNotTyped() {
        for (const double old : {0.0, kOld}) {
            StudioWindow s;
            s.open(limited(old));
            if (QTest::currentTestFailed()) return;
            auto* field = find(s, kFields[2]);
            const QString display = field->locale().toString(old, 'f', 4);
            QCOMPARE(lineOf(field)->text(), display);
            for (const End how : {End::Enter, End::Tab, End::Click, End::Tab}) {
                const auto before = stored(s);
                end(field, how);
                QVERIFY2(stored(s) == before, "the field's own display was stored");
                QCOMPARE(studioNote(s), QString());
            }
            put(field, display);  // typed over itself
            end(field, End::Tab);
            QCOMPARE(studioNote(s), QString());
            QCOMPARE(storedCost(s), old);
            // a button with the own display goes ahead
            const QString note = s.w->providerStudio()->findChild<QLabel*>("studioBatchNote")->text();
            s.w->providerStudio()->findChild<QPushButton*>("studioBatchOffer")->click();
            QCOMPARE(studioNote(s), QString());
            QVERIFY2(s.w->providerStudio()->findChild<QLabel*>("studioBatchNote")->text() != QString() || note.isEmpty(), "the batch offer did not run");
        }
    }
    void panelButtonClick() {
        StudioWindow s;
        s.open(limited());
        if (QTest::currentTestFailed()) return;
        auto* field = find(s, kFields[3]);
        QVERIFY(field);
        const auto before = stored(s);
        const QString shown = lineOf(field)->text();
        // a click on a panel button that does not take the focus: the text stays unfinished, nothing is stored
        put(field, "0.");
        QPushButton* any = nullptr;
        for (auto* b : s.w->models()->findChildren<QPushButton*>())
            if (b->text() == "Remove selected host") any = b;
        QVERIFY(any);
        any->setFocusPolicy(Qt::NoFocus);  // as on macOS: the click leaves the keyboard in the field
        any->click();
        QCoreApplication::processEvents();
        QCOMPARE(stored(s).at("providers/limits/maxRequestsPerSession"), before.at("providers/limits/maxRequestsPerSession"));
        QCOMPARE(lineOf(field)->text(), QStringLiteral("0."));
        // a click that takes the focus ends the typing: refused with N1, the stored value shown again
        end(field, End::Click);
        QCOMPARE(stored(s).at("providers/limits/maxRequestsPerSession"), before.at("providers/limits/maxRequestsPerSession"));
        QCOMPARE(lineOf(field)->text(), shown);
        QCOMPARE(panelNote(s), n1("0.", "Requests/session", shown == "0" ? QStringLiteral("no limit") : shown));
    }
    void refusedTextLeavesNoTrace() {
        StudioWindow s;
        s.open(limited());
        if (QTest::currentTestFailed()) return;
        for (const Field& f : kFields) {
            auto* field = find(s, f);
            for (const QString& text : {QStringLiteral("-"), QStringLiteral("0."), QStringLiteral("12a")}) {
                const auto before = stored(s);
                put(field, text);
                end(field, End::Tab);
                QVERIFY2(stored(s) == before, qPrintable(QStringLiteral("%1: \"%2\" left a trace").arg(f.name, text)));
                for (const auto& [key, value] : stored(s))
                    QVERIFY2(text != "12a" || !value.contains(text), qPrintable(key + " holds " + text));
            }
        }
    }
    void commaLanguage() {
        QLocale::setDefault(QLocale(QLocale::German, QLocale::Germany));
        const auto back = qScopeGuard([] { QLocale::setDefault(QLocale::c()); });
        StudioWindow s;
        s.open(limited());
        if (QTest::currentTestFailed()) return;
        auto* field = find(s, kFields[2]);
        QCOMPARE(QString(field->locale().decimalPoint()), QStringLiteral(","));
        put(field, "0,");
        end(field, End::Tab);
        QCOMPARE(storedCost(s), kOld);
        QVERIFY(!studioNote(s).isEmpty());
        put(field, "0,25");
        end(field, End::Tab);
        QCOMPARE(storedCost(s), 0.25);
    }
};

MG_QTEST_MAIN(test_mg4692_half_typed_limit, TestMg4692HalfTypedLimit)
#include "test_mg4692_half_typed_limit.moc"
