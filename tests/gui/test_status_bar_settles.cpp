// MG-5287: the status bar settles when it is narrow (specs/5287-mg-5287-status-bar-settles; offscreen, no provider).
// A bar left alone is laid out at most 5 times in one second, counted from 200 ms after it was shown or changed, and it
// shows the texts of the MG-536 rule (contracts/status-bar-fit.md rules 1-5), checked here against probes of the same type
// and font, apart from the bar. Each step counts first, then checks the texts, and the counts are judged at the end of the
// slot, so a run on code that never settles still compares every text with the rule (reader's finding 3).
#include "mg_test_main.h"

#include <QHash>
#include <QLabel>
#include <QPointer>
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

constexpr int kMaxLayouts = 5;     // FR-001, for the studio window's bar
constexpr int kTestBarLayouts = 1; // the test bar has nothing else running: a settled bar has none (reader's finding 7)
constexpr int kWindowLayouts = 10; // every widget of the studio window in the counted second (finding 4): the green run of 12-28 had 0, room left for timers

// A failed check in a helper ends the slot there.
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

// Layout requests of every object of the application, by receiver (finding 4).
class AppLayoutCounter final : public QObject {
public:
    AppLayoutCounter() { qApp->installEventFilter(this); }
    ~AppLayoutCounter() override { qApp->removeEventFilter(this); }
    void reset() {
        total = 0;
        byReceiver.clear();
        names.clear();
    }
    QString busiest() const {
        QObject* top = nullptr;
        for (auto it = byReceiver.cbegin(); it != byReceiver.cend(); ++it)
            if (!top || it.value() > byReceiver.value(top)) top = it.key();
        return top ? QStringLiteral("%1 (%2 times)").arg(names.value(top)).arg(byReceiver.value(top)) : QStringLiteral("none");
    }
    int total = 0;

protected:
    bool eventFilter(QObject* o, QEvent* e) override {
        if (e->type() == QEvent::LayoutRequest) {
            ++total;
            if (!byReceiver.contains(o))
                names.insert(o, QStringLiteral("%1 \"%2\"").arg(QLatin1String(o->metaObject()->className()), o->objectName()));
            ++byReceiver[o];
        }
        return false;
    }

private:
    QHash<QObject*, int> byReceiver;
    QHash<QObject*, QString> names;
};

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
void checkTexts(QStatusBar* bar, const QList<Control>& controls, const QString& where) {
    const QList<QWidget*> shortened = expectedShort(bar, controls);
    for (const Control& c : controls) {
        const bool isShort = shortened.contains(c.w);
        const QString want = isShort ? c.compact : c.full;
        QVERIFY2(shownText(c.w) == want, qPrintable(QStringLiteral("%1: shows \"%2\", the rule gives \"%3\"").arg(where, shownText(c.w), want)));
        if (c.spoken) {
            QCOMPARE(c.w->accessibleName(), isShort && c.compact != c.full ? c.full : QString());
        } else {
            QCOMPARE(c.w->toolTip(), c.full);
            QCOMPARE(c.w->accessibleDescription(), c.full);
        }
    }
    QVERIFY2(statusBarCompact(bar) == !shortened.isEmpty(), qPrintable(where));
}

// A test bar: a plain label without short text, three ranked labels (two of equal rank), a tool button and a spoken label.
struct TestBar {
    std::unique_ptr<QStatusBar> bar = std::make_unique<QStatusBar>();
    QLabel* plain = nullptr;
    QList<Control> controls;
    LayoutCounter* counter = nullptr;
    QStringList overBound;  // steps whose count was above the bound, judged at the end of the slot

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

    // The first chance to settle (200 ms), one counted second, then the texts; the count is judged by verdict().
    void settle(const QString& where) {
        QTest::qWait(200);
        counter->count = 0;
        QTest::qWait(1000);
        const int n = counter->count;
        qInfo("%s: %d layouts in the counted second, bar %d px", qPrintable(where), n, bar->width());
        checkTexts(bar.get(), controls, where);
        if (n > kTestBarLayouts)
            overBound << QStringLiteral("%1: laid out %2 times in one second left alone (at most %3)").arg(where).arg(n).arg(kTestBarLayouts);
    }
    void verdict() const { QVERIFY2(overBound.isEmpty(), qPrintable(overBound.join(QStringLiteral("; ")))); }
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
    // SC-001, SC-003: wide; the full texts just fit; a little too narrow; much too narrow; 420 px. "Wide" is measured,
    // because the test font is large (the red run of 12-28 found the full texts wider than 1600 px).
    void settlesAtSeveralWidths() {
        TestBar t;
        const int full = t.needAllFull();
        QVERIFY(t.show(t.widthFor(full + 400)));
        CHECK(t.settle(QStringLiteral("wide")));
        QVERIFY(expectedShort(t.bar.get(), t.controls).isEmpty());

        t.resize(t.widthFor(full + 40));
        CHECK(t.settle(QStringLiteral("the full texts fit")));
        QVERIFY(!statusBarCompact(t.bar.get()));

        t.resize(t.widthFor(full - 1));
        CHECK(t.settle(QStringLiteral("a little too narrow")));
        const auto few = expectedShort(t.bar.get(), t.controls);
        QVERIFY2(!few.isEmpty() && few.size() < t.controls.size(), "a little too narrow shortens some controls, not all");

        t.resize(120);
        CHECK(t.settle(QStringLiteral("much too narrow")));
        QCOMPARE(expectedShort(t.bar.get(), t.controls).size(), t.controls.size());

        t.resize(420);
        CHECK(t.settle(QStringLiteral("420 px")));
        QVERIFY(statusBarCompact(t.bar.get()));
        t.verdict();
    }

    // Scenario 3: a control's text changes on a settled narrow bar.
    void settlesAfterATextChange() {
        TestBar t;
        QVERIFY(t.show(420));
        CHECK(t.settle(QStringLiteral("420 px before the change")));
        t.setTexts(1, QStringLiteral("Free space 7 GB (needs attention), saved at 12:04"), QStringLiteral("7 GB"));
        CHECK(t.settle(QStringLiteral("after a text change")));
        t.verdict();
    }

    // Scenario 4: the texts get longer, as a language with longer words gives them.
    void settlesWithLongerWords() {
        TestBar t;
        QVERIFY(t.show(t.widthFor(t.needAllFull() + 40)));
        CHECK(t.settle(QStringLiteral("wide before the longer words")));
        QVERIFY(!statusBarCompact(t.bar.get()));
        t.setTexts(0, QStringLiteral("Verbindungsstatus: Anbieterauswahl ausstehend"), QStringLiteral("Getrennt"));
        t.setTexts(1, QStringLiteral("Speicherplatzanzeige 120 GB, Sicherungszeitpunkt 12:00"), QStringLiteral("120 GB"));
        t.setTexts(2, QStringLiteral("Stapelverarbeitungsfenster anzeigen (12 Lieder)"), QStringLiteral("Stapel 12"));
        t.setTexts(3, QStringLiteral("Wiedergabe laeuft, Takt 12 von 64"), QStringLiteral("Wiedergabe"));
        t.setTexts(4, QStringLiteral("Kuenstliche Intelligenz: untaetig"), QStringLiteral("KI"));
        CHECK(t.settle(QStringLiteral("after the longer words")));
        QVERIFY2(statusBarCompact(t.bar.get()), "the longer words don't fit where the shorter ones did");
        t.verdict();
    }

    // Scenario 5: a settled narrow bar made wide again shows every full text.
    void settlesBackToWide() {
        TestBar t;
        QVERIFY(t.show(420));
        CHECK(t.settle(QStringLiteral("420 px")));
        QVERIFY(statusBarCompact(t.bar.get()));
        t.resize(t.widthFor(t.needAllFull() + 400));
        CHECK(t.settle(QStringLiteral("back to wide")));
        for (const Control& c : t.controls) QCOMPARE(shownText(c.w), c.full);
        QVERIFY(!statusBarCompact(t.bar.get()));
        t.verdict();
    }

    // FR-003 and the edge cases: each change that must still lead to a fit does, and the bar settles after it. Each step
    // changes which controls the rule shortens, so a missed fit would show (finding 6); the text set straight on a control
    // is put back instead.
    void refitsOnEachTrigger() {
        TestBar t;
        const int full = t.needAllFull();
        QVERIFY(t.show(t.widthFor(full - 1)));
        CHECK(t.settle(QStringLiteral("a little too narrow")));
        auto changes = [&t](const QList<QWidget*>& before, const char* step) {
            QVERIFY2(expectedShort(t.bar.get(), t.controls) != before,
                     qPrintable(QStringLiteral("%1: the rule shortens the same controls as before, so this step proves nothing here").arg(QLatin1String(step))));
        };

        auto before = expectedShort(t.bar.get(), t.controls);
        QFont larger = t.bar->font();
        if (larger.pointSizeF() > 0) larger.setPointSizeF(larger.pointSizeF() * 1.5);
        else larger.setPixelSize(larger.pixelSize() * 3 / 2);  // the test font may be set in pixels
        const int needBefore = t.needAllFull();
        t.bar->setFont(larger);
        qInfo("font %s -> %s; a control's font %s; the full texts need %d -> %d px", qPrintable(t.bar->font().toString()),
              qPrintable(larger.toString()), qPrintable(t.controls[0].w->font().toString()), needBefore, t.needAllFull());
        CHECK(t.settle(QStringLiteral("after a larger font")));
        CHECK(changes(before, "a larger font"));

        before = expectedShort(t.bar.get(), t.controls);
        t.controls[1].w->hide();
        CHECK(t.settle(QStringLiteral("after a control is hidden")));
        CHECK(changes(before, "a control hidden"));
        before = expectedShort(t.bar.get(), t.controls);
        t.controls[1].w->show();
        CHECK(t.settle(QStringLiteral("after it is shown again")));
        CHECK(changes(before, "a control shown again"));

        // A rank change alone asks for no fit (as today); the next fit, whatever starts it, uses it.
        before = expectedShort(t.bar.get(), t.controls);
        t.controls[4].rank = -1;
        setStatusBarCompactRank(t.controls[4].w, -1);
        QCoreApplication::postEvent(t.bar.get(), new QEvent(QEvent::LayoutRequest));
        CHECK(t.settle(QStringLiteral("after a rank change")));
        CHECK(changes(before, "a rank change"));

        auto* first = qobject_cast<QLabel*>(t.controls[0].w);
        first->setText(QStringLiteral("Some other text"));
        CHECK(t.settle(QStringLiteral("after a text set straight on a control")));
        QVERIFY(first->text() != QStringLiteral("Some other text"));

        before = expectedShort(t.bar.get(), t.controls);
        t.plain->setText(QStringLiteral("Ready to record a new take in this window, with the metronome on"));
        CHECK(t.settle(QStringLiteral("after a plain widget's text grew")));
        CHECK(changes(before, "a plain widget's text grew"));
        t.verdict();
    }

    // SC-001: the studio window asked for 420 px (the Mac's measurement), its bar showing short texts. Counts the bar and
    // every widget of the application in the same second (finding 4), then checks the real width (finding 5): the window
    // can't be narrower than its contents allow, which at the test font is wider than 420 px (870 px in the red run of 12-28),
    // so the check is that it is as narrow as it can be.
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
        AppLayoutCounter all;
        QTest::qWait(500);  // the window's own start-up work
        counter->count = 0;
        all.reset();
        QTest::qWait(1000);
        const int n = counter->count;
        qInfo("studio window: window %d px (least %d px), bar %d px, compact %d; bar laid out %d times, every widget %d times, busiest %s",
              w.width(), w.minimumSizeHint().width(), bar->width(), int(statusBarCompact(bar)), n, all.total, qPrintable(all.busiest()));
        QVERIFY2(statusBarCompact(bar), qPrintable(QStringLiteral("the bar is %1 px wide and shows every full text").arg(bar->width())));
        const int narrowest = std::max(420, w.minimumSizeHint().width());
        QVERIFY2(w.width() <= narrowest,
                 qPrintable(QStringLiteral("the window asked for 420 px is %1 px wide; it could be %2 px").arg(w.width()).arg(narrowest)));
        QVERIFY2(n <= kMaxLayouts, qPrintable(QStringLiteral("studio window, bar %1 px: laid out %2 times in one second left alone (at most %3)")
                                                  .arg(bar->width()).arg(n).arg(kMaxLayouts)));
        QVERIFY2(all.total <= kWindowLayouts,
                 qPrintable(QStringLiteral("studio window: %1 layouts of all widgets in one second (at most %2); busiest %3")
                                .arg(all.total).arg(kWindowLayouts).arg(all.busiest())));
    }
};

MG_QTEST_MAIN(test_status_bar_settles, TestStatusBarSettles)
#include "test_status_bar_settles.moc"
