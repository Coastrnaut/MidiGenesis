// MG-535 resizable text (offscreen): the studio follows the Windows text size by default (registry value replaced by
// a test value), View > Text size offers fixed sizes; the preference is stored at once and restored by a new window;
// at 100 %, 150 % and 200 % (also 225 %) the prompt, the save status and a notice stay legible: no clipped text in the
// status bar, the save status or the composition wizard, the prompt shows at least 3 lines, and notices longer than
// the status bar are available in full as its tooltip and accessible description. Fonts are checked, not screens.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QLabel>
#include <QMenu>
#include <QPlainTextEdit>
#include <QSizeGrip>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>
#include <algorithm>

#include "mainwindow.h"
#include "panels.h"
#include "text_scale.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.midiInputPortFactory = [] { return std::unique_ptr<qt::MidiInputPort>(new qt::MockMidiInputPort()); };
    o.midiOutputPortFactory = [] { return std::unique_ptr<qt::MidiOutputPort>(new qt::MockMidiOutputPort()); };
    return o;
}
void settle() {
    for (int i = 0; i < 4; ++i) {  // font change -> geometry updates -> layout requests up the tree
        QApplication::sendPostedEvents(nullptr, QEvent::LayoutRequest);
        QApplication::processEvents();
    }
}
QStringList legibility(MainWindow& w) {
    settle();
    QStringList bad;
    bad << clippedText(w.statusBar());
    return bad;
}
}  // namespace

class TestTextScale : public QObject {
    Q_OBJECT
private slots:
    void clampAndRange();
    void followsSystemAndPersists();
    void legibleAtLargeText();
    void detectsClippedText();
};

void TestTextScale::clampAndRange() {
    static_assert(kMinTextScale == 100 && kMaxTextScale == 225, "Windows text size range");
    QCOMPARE(clampTextScale(0), 0);
    QCOMPARE(clampTextScale(50), 100);
    QCOMPARE(clampTextScale(300), 225);
    QCOMPARE(clampTextScale(150), 150);
    const int sys = systemTextScalePercent();
    QVERIFY(sys >= 100 && sys <= 225);
}

void TestTextScale::followsSystemAndPersists() {
    QTemporaryDir d;
    const QFont original = QApplication::font();
    {
        MainWindow w(opts(d));
        TextScaleController* ts = w.textScale();
        QVERIFY(ts);
        QCOMPARE(ts->preference(), kTextScaleFollowSystem);  // default: follow Windows
        ts->setSystemPercentForTest(150);
        QCOMPARE(ts->effectivePercent(), 150);
        QCOMPARE(QApplication::font().pointSizeF(), ts->baseFont().pointSizeF() * 1.5);
        auto* follow = w.findChild<QAction*>("actionTextSizeFollowSystem");
        QVERIFY(follow && follow->isChecked());
        QVERIFY(follow->text().contains(QStringLiteral("150 %")));
        auto* big = w.findChild<QAction*>("actionTextSize200");
        QVERIFY(big);
        big->trigger();  // menu path, no Save layout
        QCOMPARE(ts->effectivePercent(), 200);
        QVERIFY(big->isChecked() && !follow->isChecked());
    }
    {
        MainWindow w(opts(d));  // a new window reads the stored preference
        QCOMPARE(w.textScale()->preference(), 200);
        QCOMPARE(w.textScale()->effectivePercent(), 200);
        w.findChild<QAction*>("actionTextSizeFollowSystem")->trigger();
        QCOMPARE(w.textScale()->preference(), kTextScaleFollowSystem);
    }
    QApplication::setFont(original);
}

void TestTextScale::legibleAtLargeText() {
    QTemporaryDir d;
    const QFont original = QApplication::font();
    MainWindow w(opts(d));
    w.resize(1280, 800);
    w.show();
    QStringList cutOff;  // sizes at which the short notice is not whole; judged after all four
    for (int p : {100, 150, 200, 225}) {
        w.textScale()->setPreference(p);
        w.statusBar()->showMessage(QStringLiteral("Saved version 12."));
        QStringList bad = legibility(w);
        QVERIFY2(bad.isEmpty(), qPrintable(QStringLiteral("%1 % (window %2 px): ").arg(p).arg(w.width()) + bad.join(QStringLiteral("; "))));
        // The short notice is painted from the left edge up to the first permanent field; it needs its whole width there.
        int fields = 0, firstField = w.statusBar()->width();
        for (QObject* o : w.statusBar()->children()) {
            auto* field = qobject_cast<QWidget*>(o);
            if (!field || qobject_cast<QSizeGrip*>(field) || !field->isVisibleTo(w.statusBar())) continue;
            ++fields;
            firstField = std::min(firstField, field->x());
        }
        const int needed = w.statusBar()->fontMetrics().horizontalAdvance(w.statusBar()->currentMessage());
        const QString room = QStringLiteral("%1 %: the notice needs %2 px, %3 px are free before the first of %4 fields").arg(p).arg(needed).arg(firstField - 8).arg(fields);
        qInfo("%s", qPrintable(room));
        if (needed > firstField - 8) cutOff << room;  // Qt keeps 6 px on the left and 2 px before the field
        // Save status: its whole text fits at every size.
        auto* badge = w.findChild<QLabel*>("saveBadge");
        QVERIFY(badge);
        QVERIFY(badge->fontMetrics().horizontalAdvance(badge->text()) <= badge->contentsRect().width());
        QVERIFY(badge->fontMetrics().height() <= badge->contentsRect().height());
        // A notice longer than the bar: full text in the tooltip and the accessible description.
        const QString longNotice = QStringLiteral("The workspace journal is large: another reader keeps it from being folded back. "
                                                  "Close other windows or tools reading this song, or reopen it. Saved versions are not affected.");
        w.statusBar()->showMessage(longNotice);
        QCOMPARE(w.statusBar()->toolTip(), longNotice);
        QCOMPARE(w.statusBar()->accessibleDescription(), longNotice);
        // Prompt: wraps and shows at least 3 lines; wizard labels are not clipped.
        CompositionWizard wiz;
        wiz.resize(wiz.sizeHint());
        wiz.show();
        settle();
        auto* prompt = wiz.findChild<QPlainTextEdit*>("wizardPrompt");
        QVERIFY(prompt);
        QCOMPARE(prompt->lineWrapMode(), QPlainTextEdit::WidgetWidth);
        QVERIFY2(prompt->viewport()->height() >= 3 * prompt->fontMetrics().lineSpacing(),
                 qPrintable(QStringLiteral("%1 %: prompt viewport %2 px").arg(p).arg(prompt->viewport()->height())));
        const QStringList wizBad = clippedText(&wiz);
        QVERIFY2(wizBad.isEmpty(), qPrintable(QStringLiteral("%1 %: ").arg(p) + wizBad.join(QStringLiteral("; "))));
    }
    w.textScale()->setPreference(kTextScaleFollowSystem);
    QApplication::setFont(original);
    QVERIFY2(cutOff.isEmpty(), qPrintable(cutOff.join(QStringLiteral("; "))));
}

void TestTextScale::detectsClippedText() {
    QWidget root;
    auto* l = new QLabel(QStringLiteral("A long status text that cannot fit"), &root);
    l->setObjectName("planted");
    l->setGeometry(0, 0, 20, 30);
    root.show();
    const QStringList bad = clippedText(&root);
    QCOMPARE(bad.size(), 1);
    QVERIFY(bad.front().startsWith(QStringLiteral("planted:")));
}

MG_QTEST_MAIN(test_text_scale, TestTextScale)
#include "test_text_scale.moc"
