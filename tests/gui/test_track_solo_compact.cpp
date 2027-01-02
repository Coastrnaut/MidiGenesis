// MG-2432 AC-1 (backlog.r8_159.ac01): at MG-311's laptop size (1280x720) and at 1920x1080 every row of the Tracks dock shows
// its whole Solo box without scrolling sideways, and it solos the track by pointer and by keyboard. Studio window, offscreen.
#include "mg_test_main.h"
#include <QApplication>
#include <QCheckBox>
#include <QDockWidget>
#include <QScrollBar>
#include <QStringList>
#include <QTemporaryDir>
#include <QtTest>

#include "document.h"
#include "editors.h"
#include "mainwindow.h"
#include "midigenesis/core/project.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {

constexpr int kTracks = 13;

Composition thirteenTracks() {
    Composition c;
    c.title = "Thirteen tracks";
    for (int i = 0; i < kTracks; ++i) {
        Track t;
        t.id = c.allocateId();
        t.name = i % 2 ? "Second violins divided in three" : "Track " + std::to_string(i + 1);
        t.role = TrackRole::Percussion;  // a long role name
        t.channel = i % 9;
        Note n;
        n.id = c.allocateId();
        n.duration = 480;
        t.notes.push_back(n);
        c.tracks.push_back(t);
    }
    return c;
}

// Empty when the whole width of `box` can be seen: no widget around it, up to the dock, cuts it off.
QString cutOff(const QWidget* box, const QWidget* dock) {
    if (!box) return QStringLiteral("there is no Solo box");
    if (!box->isVisible() || !box->isEnabled()) return QStringLiteral("the Solo box is hidden or disabled");
    for (const QWidget* p = box->parentWidget(); p; p = p->parentWidget()) {
        const int left = box->mapTo(p, QPoint(0, 0)).x();
        if (left < 0 || left + box->width() > p->width())
            return QStringLiteral("Solo box at x %1 to %2, %3 is %4 wide").arg(left).arg(left + box->width())
                .arg(p->objectName().isEmpty() ? QString::fromLatin1(p->metaObject()->className()) : p->objectName()).arg(p->width());
        if (p == dock) return {};
    }
    return QStringLiteral("the box is not in the dock");
}

}  // namespace

class TestTrackSoloCompact : public QObject {
    Q_OBJECT
private slots:
    void soloAtHand_data() {
        QTest::addColumn<QSize>("size");
        QTest::newRow("1280x720") << QSize(1280, 720);
        QTest::newRow("1920x1080") << QSize(1920, 1080);
    }
    void soloAtHand();
};

void TestTrackSoloCompact::soloAtHand() {
    QFETCH(QSize, size);
    QTemporaryDir d;
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    MainWindow w(o);
    w.resize(size);
    w.show();
    QVERIFY(QTest::qWaitForWindowActive(&w));
    w.document()->loadSong(thirteenTracks(), QStringLiteral("fixture"));
    QVERIFY(w.studioShell()->setLevel(shell::Level::Professional));
    QVERIFY(w.studioShell()->switchTo(shell::Workspace::Edit));
    w.showPanel(QStringLiteral("dockTracks"));
    for (int i = 0; i < 20 && w.studioShell()->fitPending(); ++i) QTest::qWait(25);
    QTest::qWait(50);
    QCOMPARE(w.size(), size);

    TrackPanel* tracks = w.trackPanel();
    auto* dock = w.findChild<QDockWidget*>(QStringLiteral("dockTracks"));
    QVERIFY(tracks && dock && dock->isVisible());
    QCOMPARE(tracks->rowCount(), kTracks);
    // The panel makes its boxes anew after every change, so each is looked up when it is needed.
    const auto solo = [&](int row) { return qobject_cast<QCheckBox*>(tracks->cellWidget(row, TrackPanel::Solo)); };
    const auto toStart = [&] {  // up and down may be scrolled, sideways not
        for (QScrollBar* bar : dock->findChildren<QScrollBar*>())
            if (bar->orientation() == Qt::Horizontal) bar->setValue(bar->minimum());
    };
    QStringList cut;
    for (int row = 0; row < kTracks; ++row) {
        tracks->scrollToItem(tracks->item(row, TrackPanel::Name));
        toStart();
        if (const QString why = cutOff(solo(row), dock); !why.isEmpty()) cut << QStringLiteral("row %1: %2").arg(row + 1).arg(why);
    }
    QVERIFY2(cut.isEmpty(), qPrintable(cut.join(QStringLiteral("; "))));

    const std::string before = toJson(w.document()->comp()).dump();
    const auto soloed = [&](int row) { return w.document()->comp().tracks[static_cast<std::size_t>(row)].solo; };
    QSignalSpy changed(w.document(), &StudioDocument::changed);
    for (int row = 0; row < kTracks; ++row) {
        const QByteArray where = "row " + QByteArray::number(row + 1);
        for (const bool keyboard : {false, true}) {
            tracks->scrollToItem(tracks->item(row, TrackPanel::Name));
            toStart();
            changed.clear();
            if (keyboard) {
                tracks->setFocus();
                tracks->setCurrentCell(row, TrackPanel::Role);
                for (int i = 0; i < 2; ++i) QTest::keyClick(QApplication::focusWidget(), Qt::Key_Right);  // Mute, Solo
                QVERIFY2(QApplication::focusWidget() == solo(row), where + ": the arrow keys do not reach the Solo box");
                QTest::keyClick(QApplication::focusWidget(), Qt::Key_Space);
            } else {
                QTest::mouseClick(solo(row), Qt::LeftButton, {}, QPoint(8, solo(row)->height() / 2));
            }
            QVERIFY2(soloed(row), where + (keyboard ? ": not soloed by keyboard" : ": not soloed by pointer"));
            QCOMPARE(changed.count(), 1);
            w.document()->undo();  // it was one step
            QCOMPARE(toJson(w.document()->comp()).dump(), before);
            QTest::qWait(1);  // the panel refreshes after the change
        }
    }
}

MG_QTEST_MAIN(test_track_solo_compact, TestTrackSoloCompact)
#include "test_track_solo_compact.moc"
