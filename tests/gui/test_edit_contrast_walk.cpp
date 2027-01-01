// MG-2560 (R8-287 AC-1): every text that the Edit page shows, measured as drawn (MG-2557's measure) in the light, dark and
// high-contrast themes at the default and the largest text size. Studio 2.0 window, Professional level, a song of two tracks,
// offscreen. Normal text needs 4.5:1, large text (18 pt, or 14 pt bold) 3:1; disabled text is exempt. The piano roll draws its own
// text and has its own measure (MG-2787). These are design targets; no conformance claim.
#include "mg_test_main.h"
#include <QAbstractItemView>
#include <QHeaderView>
#include <QTabBar>
#include <QTemporaryDir>
#include <QtTest>

#include "drawn_text_measure.h"
#include "mainwindow.h"
#include "midigenesis/shell/presentation.h"
#include "studio_pages.h"
#include "studio_shell.h"
#include "text_scale.h"

using namespace mg;
using namespace mg::gui;
using namespace mgtest;

namespace {
struct Walk {
    int measured = 0, disabled = 0, hidden = 0;
    QStringList failures;  // "theme scale object 'text' fg bg ratio target"
};

double targetFor(const QFont& f) {
    const double pt = f.pointSizeF() > 0 ? f.pointSizeF() : f.pixelSize() * 72.0 / 96.0;
    return pt >= 18.0 || (pt >= 14.0 && f.bold()) ? 3.0 : 4.5;
}

void measure(Walk& walk, const QString& where, QWidget* drawn, const QRect& area, const QString& object, const QString& text, const QFont& font, int inset) {
    const QRect seen = area.intersected(drawn->rect());
    if (text.trimmed().isEmpty()) return;
    if (seen.width() < 12 || seen.height() < 10 || !drawn->visibleRegion().contains(seen)) {  // partly covered: what shows need not be the text
        ++walk.hidden;
        return;
    }
    const roll::DrawnLabel m = roll::drawnLabelContrast(grabGrid(drawn, seen), inset);
    if (!m.measured) {
        ++walk.hidden;
        return;
    }
    ++walk.measured;
    const double target = targetFor(font);
    if (m.ratio < target)
        walk.failures << QStringLiteral("%1 %2 '%3' %4 %5 %6 %7").arg(where, object, text.left(40), hex(m.text), hex(m.face)).arg(m.ratio, 0, 'f', 2).arg(target);
}

Walk walkTexts(QWidget* root, const QString& where) {
    Walk walk;
    for (QWidget* w : root->findChildren<QWidget*>()) {
        auto* header = qobject_cast<QHeaderView*>(w);
        auto* view = qobject_cast<QAbstractItemView*>(w);
        auto* tabs = qobject_cast<QTabBar*>(w);
        const QString text = ownText(w).trimmed();
        if (!header && !view && !tabs && text.isEmpty()) continue;
        if (!w->isVisible() || w->visibleRegion().isEmpty()) {
            ++walk.hidden;
        } else if (!w->isEnabled()) {
            ++walk.disabled;
        } else if (header) {
            const bool across = header->orientation() == Qt::Horizontal;
            for (int i = 0; header->model() && i < header->count(); ++i) {
                if (header->isSectionHidden(i)) continue;
                const int at = header->sectionViewportPosition(i), size = header->sectionSize(i);
                const QRect r = across ? QRect(at, 0, size, header->viewport()->height()) : QRect(0, at, header->viewport()->width(), size);
                measure(walk, where, header->viewport(), r, name(w), header->model()->headerData(i, header->orientation()).toString(), header->font(), 3);
            }
        } else if (view) {
            if (!view->model()) continue;
            bool found = false;  // one sample: the cells of a view share their colours
            for (int row = 0; row < view->model()->rowCount(view->rootIndex()) && !found; ++row)
                for (int col = 0; col < view->model()->columnCount(view->rootIndex()) && !found; ++col) {
                    const QModelIndex i = view->model()->index(row, col, view->rootIndex());
                    if (i.data().toString().trimmed().isEmpty() || view->indexWidget(i) || !(i.flags() & Qt::ItemIsEnabled)) continue;
                    const int before = walk.measured;
                    measure(walk, where, view->viewport(), view->visualRect(i), name(w), i.data().toString(), view->font(), 2);
                    found = walk.measured > before;
                }
        } else if (tabs) {
            for (int i = 0; i < tabs->count(); ++i)
                if (tabs->isTabVisible(i) && tabs->isTabEnabled(i)) measure(walk, where, tabs, tabs->tabRect(i), name(w), tabs->tabText(i), tabs->font(), 3);
        } else {
            const QRect a = textArea(w).intersected(w->rect());
            measure(walk, where, w, a, name(w), text, w->font(), a != w->rect() ? 1 : 3);
        }
    }
    if (walk.measured == 0) walk.failures << where + ": no text measured";
    return walk;
}

void settle() {
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
}

struct EditPage {
    QTemporaryDir dir;
    std::unique_ptr<MainWindow> w;
    bool ready = false;
    EditPage() {
        MainWindow::Options o;
        o.settingsFile = dir.filePath("settings.ini");
        o.journalPath = dir.filePath("recovery.mgj");
        o.libraryPath = dir.filePath("library.sqlite");
        o.extensionDir = dir.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        w = std::make_unique<MainWindow>(o);
        w->resize(1600, 1000);
        w->show();
        if (!QTest::qWaitForWindowExposed(w.get())) return;
        Composition c;
        for (int t = 0; t < 2; ++t) {
            Track track;
            track.id = c.allocateId();
            track.name = t ? "Bass" : "Lead";
            track.notes.push_back({c.allocateId(), 0, 480, 60 - 20 * t, 90});
            c.tracks.push_back(track);
        }
        w->document()->setComposition(c, QStringLiteral("contrast"));
        ready = w->studioShell()->setLevel(shell::Level::Professional) && w->studioShell()->studioPages()->showPage(shell::StudioPage::Edit);
        settle();
    }
};
}  // namespace

class TestEditContrastWalk : public QObject {
    Q_OBJECT
private slots:
    void editTextContrast();
    void plantedLowContrastFails();
    void emptyWalkFails();
};

void TestEditContrastWalk::editTextContrast() {
    EditPage page;
    QVERIFY(page.ready);
    QStringList failures;
    for (int scale : {kMinTextScale, kMaxTextScale}) {
        page.w->textScale()->setPreference(scale);
        for (const char* theme : {"light", "dark", "high-contrast"}) {
            page.w->applyTheme(theme);
            settle();
            const Walk walk = walkTexts(page.w.get(), QStringLiteral("%1 %2%").arg(theme).arg(scale));
            qInfo("%s %d%%: %d texts measured, %d disabled (exempt), %d hidden or cut off", theme, scale, walk.measured, walk.disabled, walk.hidden);
            failures << walk.failures;
        }
    }
    QVERIFY2(failures.isEmpty(), qPrintable("\n" + failures.join('\n')));
}

// A label whose style sheet overrides the palette is measured with what it draws and named.
void TestEditContrastWalk::plantedLowContrastFails() {
    EditPage page;
    QVERIFY(page.ready);
    auto* grey = new QLabel(QStringLiteral("Grey on grey"), page.w->centralWidget());
    grey->setObjectName(QStringLiteral("plantedGrey"));
    grey->setStyleSheet(QStringLiteral("color:#777777; background:#888888"));
    grey->setGeometry(20, 20, 160, 30);
    grey->raise();
    grey->show();
    settle();
    const QStringList named = walkTexts(page.w.get(), QStringLiteral("planted")).failures.filter(QStringLiteral("plantedGrey"));
    QCOMPARE(named.size(), 1);
}

void TestEditContrastWalk::emptyWalkFails() {
    QWidget nothing;
    QCOMPARE(walkTexts(&nothing, QStringLiteral("empty")).failures, QStringList{QStringLiteral("empty: no text measured")});
}

MG_QTEST_MAIN(test_edit_contrast_walk, TestEditContrastWalk)
#include "test_edit_contrast_walk.moc"
