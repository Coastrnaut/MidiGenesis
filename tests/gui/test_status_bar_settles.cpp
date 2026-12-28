// MG-5287: the status bar settles when it is narrow (specs/5287-mg-5287-status-bar-settles; offscreen, no provider).
// A bar left alone is laid out at most 5 times in one second, counted from 200 ms after it was shown or changed, and it
// shows the texts of the MG-536 rule (contracts/status-bar-fit.md rules 1-5), checked here against probes of the same type
// and font, apart from the bar.
#include "mg_test_main.h"

#include <QLabel>
#include <QSizeGrip>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QToolButton>
#include <QtTest>
#include <algorithm>
#include <memory>

#include "mainwindow.h"
#include "status_bar_fit.h"

using namespace mg::gui;

namespace {

constexpr int kMaxLayouts = 5;  // FR-001

// A failed check in a helper ends the slot there, so the first message is the one that counts.
#define CHECK(call)                                  \
    do {                                             \
        call;                                        \
        if (QTest::currentTestFailed()) return;      \
    } while (false)

class LayoutCounter final : public QObject {
public:
    explicit LayoutCounter(QWidget* w) : QObject(w) { w->installEventFilter(this); }
    int count = 0;

protected:
    bool eventFilter(QObject*, QEvent* e) override {
        if (e->type() == QEvent::LayoutRequest) ++count;
        return false;
    }
};

// The first chance to settle (200 ms), then one counted second with the event loop running.
int layoutsInASecond(LayoutCounter& counter) {
    QTest::qWait(200);
    counter.count = 0;
    QTest::qWait(1000);
    return counter.count;
}

struct Control {
    QWidget* w = nullptr;
    QString full;
    QString compact;
    int rank = 0;
    bool spoken = false;
};

QString shownText(QWidget* w) {
    if (auto* l = qobject_cast<QLabel*>(w)) return l->text();
    if (auto* b = qobject_cast<QAbstractButton*>(w)) return b->text();
    return {};
}

// The width the fit counts for a control showing `text`, measured on a probe of the same type and font.
int probeWidth(QWidget* w, const QString& text) {
    std::unique_ptr<QWidget> probe;
    if (auto* l = qobject_cast<QLabel*>(w)) {
        auto* p = new QLabel(text);
        p->setTextFormat(l->textFormat());
        p->setMargin(l->margin());
        p->setIndent(l->indent());
        probe.reset(p);
    } else if (auto* b = qobject_cast<QToolButton*>(w)) {
        auto* p = new QToolButton;
        p->setText(text);
        p->setToolButtonStyle(b->toolButtonStyle());
        p->setAutoRaise(b->autoRaise());
        probe.reset(p);
    } else {
        return std::max(w->sizeHint().width(), w->minimumSizeHint().width());
    }
    probe->setFont(w->font());
    probe->setContentsMargins(w->contentsMargins());
    probe->ensurePolished();
    return std::max(probe->sizeHint().width(), probe->minimumSizeHint().width());
}

// contracts/status-bar-fit.md rule 2: from all full texts, shorten in rank order (then creation order) while the need is
// wider than the bar's content width.
QList<QWidget*> expectedShort(QStatusBar* bar, const QList<Control>& controls) {
    QList<Control> order = controls;
    std::stable_sort(order.begin(), order.end(), [](const Control& a, const Control& b) { return a.rank < b.rank; });
    QList<QWidget*> shortened;
    auto need = [&] {
        int n = 0;
        for (QObject* o : bar->children()) {
            auto* w = qobject_cast<QWidget*>(o);
            if (!w || qobject_cast<QSizeGrip*>(w) || !w->isVisibleTo(bar) || w->isWindow()) continue;
            const auto c = std::find_if(controls.begin(), controls.end(), [w](const Control& x) { return x.w == w; });
            n += (c == controls.end() ? std::max(w->sizeHint().width(), w->minimumSizeHint().width())
                                      : probeWidth(w, shortened.contains(w) ? c->compact : c->full)) +
                 6;
        }
        return n;
    };
    const int room = bar->contentsRect().width();
    for (const Control& c : order) {
        if (need() <= room) break;
        shortened << c.w;
    }
    return shortened;
}

// Rules 1, 3, 4 and 5 for every control.
void checkTexts(QStatusBar* bar, const QList<Control>& controls, const char* where) {
    const QList<QWidget*> shortened = expectedShort(bar, controls);
    for (const Control& c : controls) {
        const bool isShort = shortened.contains(c.w);
        const QString want = isShort ? c.compact : c.full;
        QVERIFY2(shownText(c.w) == want,
                 qPrintable(QStringLiteral("%1: shows \"%2\", the rule gives \"%3\"").arg(QLatin1String(where), shownText(c.w), want)));
        if (c.spoken) {
            QCOMPARE(c.w->accessibleName(), isShort && c.compact != c.full ? c.full : QString());
        } else {
            QCOMPARE(c.w->toolTip(), c.full);
            QCOMPARE(c.w->accessibleDescription(), c.full);
        }
    }
    QVERIFY2(statusBarCompact(bar) == !shortened.isEmpty(), where);
}

void checkSettled(LayoutCounter& counter, const char* where) {
    const int n = layoutsInASecond(counter);
    QVERIFY2(n <= kMaxLayouts,
             qPrintable(QStringLiteral("%1: laid out %2 times in one second left alone (at most %3)").arg(QLatin1String(where)).arg(n).arg(kMaxLayouts)));
}

// A test bar: a plain label without short text, three ranked labels (two of equal rank), a tool button and a spoken label.
struct TestBar {
    std::unique_ptr<QStatusBar> bar = std::make_unique<QStatusBar>();
    QLabel* plain = nullptr;
    QList<Control> controls;
    LayoutCounter* counter = nullptr;

    TestBar() {
        bar->setSizeGripEnabled(false);
        plain = new QLabel(QStringLiteral("Ready"), bar.get());
        bar->addWidget(plain);
        addLabel(QStringLiteral("Connection: offline, no provider chosen"), QStringLiteral("Offline"), 0);
        addLabel(QStringLiteral("Free space 120 GB, saved at 12:00"), QStringLiteral("120 GB"), 1);
        addButton(QStringLiteral("Show the batch (12 songs)"), QStringLiteral("Batch 12"), 1);
        addSpoken(QStringLiteral("Playing, bar 12 of 64"), QStringLiteral("Playing"), 2);
        addLabel(QStringLiteral("AI: idle, nothing is running"), QStringLiteral("AI"), 3);
        counter = new LayoutCounter(bar.get());
    }
    void addLabel(const QString& full, const QString& compact, int rank) {
        auto* l = new QLabel(bar.get());
        bar->addPermanentWidget(l);
        setStatusBarCompactRank(l, rank);
        setStatusBarTexts(l, full, compact);
        controls << Control{l, full, compact, rank, false};
    }
    void addButton(const QString& full, const QString& compact, int rank) {
        auto* b = new QToolButton(bar.get());
        b->setToolButtonStyle(Qt::ToolButtonTextOnly);
        b->setAutoRaise(true);
        bar->addPermanentWidget(b);
        setStatusBarCompactRank(b, rank);
        setStatusBarTexts(b, full, compact);
        controls << Control{b, full, compact, rank, false};
    }
    void addSpoken(const QString& full, const QString& compact, int rank) {
        auto* l = new QLabel(bar.get());
        bar->addPermanentWidget(l);
        setStatusBarCompactRank(l, rank);
        setStatusBarSpokenTexts(l, full, compact);
        controls << Control{l, full, compact, rank, true};
    }
    void setTexts(int i, const QString& full, const QString& compact) {
        Control& c = controls[i];
        c.full = full;
        c.compact = compact;
        if (c.spoken) setStatusBarSpokenTexts(c.w, full, compact);
        else setStatusBarTexts(c.w, full, compact);
    }
    // The bar's width for a given content width.
    int widthFor(int room) const { return room + bar->contentsMargins().left() + bar->contentsMargins().right(); }
    int needAllFull() const {
        int n = 0;
        for (QObject* o : bar->children()) {
            auto* w = qobject_cast<QWidget*>(o);
            if (!w || qobject_cast<QSizeGrip*>(w) || !w->isVisibleTo(bar.get()) || w->isWindow()) continue;
            const auto c = std::find_if(controls.begin(), controls.end(), [w](const Control& x) { return x.w == w; });
            n += (c == controls.end() ? std::max(w->sizeHint().width(), w->minimumSizeHint().width()) : probeWidth(w, c->full)) + 6;
        }
        return n;
    }
    bool show(int width) {
        bar->setFixedWidth(width);
        bar->show();
        return QTest::qWaitForWindowExposed(bar.get());
    }
    void resize(int width) { bar->setFixedWidth(width); }
};

MainWindow::Options windowOptions(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = d.filePath("settles.mgworkspace");
    return o;
}

}  // namespace

class TestStatusBarSettles : public QObject {
    Q_OBJECT
private slots:
    // SC-001, SC-003: the full texts fit; a little too narrow; much too narrow; 420 px.
    void settlesAtSeveralWidths() {
        TestBar t;
        QVERIFY(t.show(1600));
        CHECK(checkSettled(*t.counter, "1600 px"));
        CHECK(checkTexts(t.bar.get(), t.controls, "1600 px"));
        QVERIFY(expectedShort(t.bar.get(), t.controls).isEmpty());

        const int full = t.needAllFull();
        t.resize(t.widthFor(full + 40));
        CHECK(checkSettled(*t.counter, "the full texts fit"));
        CHECK(checkTexts(t.bar.get(), t.controls, "the full texts fit"));
        QVERIFY(!statusBarCompact(t.bar.get()));

        t.resize(t.widthFor(full - 1));
        CHECK(checkSettled(*t.counter, "a little too narrow"));
        CHECK(checkTexts(t.bar.get(), t.controls, "a little too narrow"));
        const auto few = expectedShort(t.bar.get(), t.controls);
        QVERIFY2(!few.isEmpty() && few.size() < t.controls.size(), "a little too narrow shortens some controls, not all");

        t.resize(120);
        CHECK(checkSettled(*t.counter, "much too narrow"));
        CHECK(checkTexts(t.bar.get(), t.controls, "much too narrow"));
        QCOMPARE(expectedShort(t.bar.get(), t.controls).size(), t.controls.size());

        t.resize(420);
        CHECK(checkSettled(*t.counter, "420 px"));
        CHECK(checkTexts(t.bar.get(), t.controls, "420 px"));
        QVERIFY(statusBarCompact(t.bar.get()));
    }

    // Scenario 3: a control's text changes on a settled narrow bar.
    void settlesAfterATextChange() {
        TestBar t;
        QVERIFY(t.show(420));
        CHECK(checkSettled(*t.counter, "420 px before the change"));
        t.setTexts(1, QStringLiteral("Free space 7 GB (needs attention), saved at 12:04"), QStringLiteral("7 GB"));
        CHECK(checkSettled(*t.counter, "after a text change"));
        CHECK(checkTexts(t.bar.get(), t.controls, "after a text change"));
    }

    // Scenario 4: the texts get longer, as a language with longer words gives them.
    void settlesWithLongerWords() {
        TestBar t;
        QVERIFY(t.show(t.widthFor(t.needAllFull() + 40)));
        CHECK(checkSettled(*t.counter, "wide before the longer words"));
        QVERIFY(!statusBarCompact(t.bar.get()));
        t.setTexts(0, QStringLiteral("Verbindungsstatus: Anbieterauswahl ausstehend"), QStringLiteral("Getrennt"));
        t.setTexts(1, QStringLiteral("Speicherplatzanzeige 120 GB, Sicherungszeitpunkt 12:00"), QStringLiteral("120 GB"));
        t.setTexts(2, QStringLiteral("Stapelverarbeitungsfenster anzeigen (12 Lieder)"), QStringLiteral("Stapel 12"));
        t.setTexts(3, QStringLiteral("Wiedergabe laeuft, Takt 12 von 64"), QStringLiteral("Wiedergabe"));
        t.setTexts(4, QStringLiteral("Kuenstliche Intelligenz: untaetig"), QStringLiteral("KI"));
        CHECK(checkSettled(*t.counter, "after the longer words"));
        CHECK(checkTexts(t.bar.get(), t.controls, "after the longer words"));
        QVERIFY2(statusBarCompact(t.bar.get()), "the longer words don't fit where the shorter ones did");
    }

    // Scenario 5: a settled narrow bar made wide again shows every full text.
    void settlesBackToWide() {
        TestBar t;
        QVERIFY(t.show(420));
        CHECK(checkSettled(*t.counter, "420 px"));
        QVERIFY(statusBarCompact(t.bar.get()));
        t.resize(1600);
        CHECK(checkSettled(*t.counter, "back to 1600 px"));
        CHECK(checkTexts(t.bar.get(), t.controls, "back to 1600 px"));
        for (const Control& c : t.controls) QCOMPARE(shownText(c.w), c.full);
        QVERIFY(!statusBarCompact(t.bar.get()));
    }

    // FR-003 and the edge cases: each change that must still lead to a fit does, and the bar settles after it.
    void refitsOnEachTrigger() {
        TestBar t;
        const int full = t.needAllFull();
        QVERIFY(t.show(t.widthFor(full - 1)));
        CHECK(checkSettled(*t.counter, "a little too narrow"));
        CHECK(checkTexts(t.bar.get(), t.controls, "a little too narrow"));

        QFont larger = t.bar->font();
        larger.setPointSizeF(larger.pointSizeF() * 1.5);
        t.bar->setFont(larger);
        CHECK(checkSettled(*t.counter, "after a larger font"));
        CHECK(checkTexts(t.bar.get(), t.controls, "after a larger font"));

        t.controls[1].w->hide();
        CHECK(checkSettled(*t.counter, "after a control is hidden"));
        CHECK(checkTexts(t.bar.get(), t.controls, "after a control is hidden"));
        t.controls[1].w->show();
        CHECK(checkSettled(*t.counter, "after it is shown again"));
        CHECK(checkTexts(t.bar.get(), t.controls, "after it is shown again"));

        // A rank change alone asks for no fit (as today); the next fit, whatever starts it, uses it.
        t.controls[4].rank = -1;
        setStatusBarCompactRank(t.controls[4].w, -1);
        QCoreApplication::postEvent(t.bar.get(), new QEvent(QEvent::LayoutRequest));
        CHECK(checkSettled(*t.counter, "after a rank change"));
        CHECK(checkTexts(t.bar.get(), t.controls, "after a rank change"));

        qobject_cast<QLabel*>(t.controls[0].w)->setText(QStringLiteral("Some other text"));
        CHECK(checkSettled(*t.counter, "after a text set straight on a control"));
        CHECK(checkTexts(t.bar.get(), t.controls, "after a text set straight on a control"));

        t.plain->setText(QStringLiteral("Ready to record a new take in this window"));
        CHECK(checkSettled(*t.counter, "after a plain widget's text grew"));
        CHECK(checkTexts(t.bar.get(), t.controls, "after a plain widget's text grew"));
    }

    // SC-001: the studio window 420 px wide (the Mac's measurement), its bar showing short texts.
    void studioWindowSettles() {
        QTemporaryDir d;
        QVERIFY(d.isValid());
        MainWindow w(windowOptions(d));
        w.resize(420, 700);
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        QStatusBar* bar = w.statusBar();
        QVERIFY(bar);
        auto* counter = new LayoutCounter(bar);
        QTest::qWait(500);  // the window's own start-up work
        QVERIFY2(statusBarCompact(bar), qPrintable(QStringLiteral("the bar is %1 px wide and shows every full text").arg(bar->width())));
        CHECK(checkSettled(*counter, "studio window 420 px"));
    }
};

MG_QTEST_MAIN(test_status_bar_settles, TestStatusBarSettles)
#include "test_status_bar_settles.moc"
