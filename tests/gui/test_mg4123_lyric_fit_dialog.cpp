// MG-4123 test_mg4123_lyric_fit_dialog (offscreen): Edit > Fit words to melody. US2: Fit shows the stress share and the
// left-out syllables and changes nothing; Save makes the words part of the song as one undo step and no note changes; a
// part without notes says "This part has no melody to fit." and Save stays unavailable; the first lead part is chosen;
// every control has a name and Tab goes part, words, Fit, Save, Close; a changed text needs a new Fit. The window's Edit
// menu has the entry. The notes-unchanged check rejects a copy with a moved note (the planted fault of quickstart.md, the
// notes replaced inside fitLyricToTrack, fails it). Offline: no provider, no network.
#include "mg_test_main.h"

#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>

#include "document.h"
#include "lyric_fit_dialog.h"
#include "mainwindow.h"
#include "midigenesis/core/score.h"
#include "midigenesis/midi/lyric_marks.h"

using namespace mg;
using namespace mg::gui;

namespace {

// Bass first (so the lead is not simply the first part), then a lead of 8 quarter notes in 4/4, then a pad without notes.
Composition song() {
    Composition c;
    Track bass;
    bass.id = c.allocateId();
    bass.name = "Bass";
    bass.role = TrackRole::Bass;
    bass.channel = 1;
    Note b;
    b.id = c.allocateId();
    b.duration = 3840;
    b.pitch = 36;
    b.velocity = 80;
    bass.notes.push_back(b);
    c.tracks.push_back(bass);
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    for (int i = 0; i < 8; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 64 + i;
        n.velocity = 90;
        lead.notes.push_back(n);
    }
    c.tracks.push_back(lead);
    Track pad;
    pad.id = c.allocateId();
    pad.name = "Pad";
    pad.role = TrackRole::Pad;
    pad.channel = 2;
    c.tracks.push_back(pad);
    return c;
}

bool notesUnchanged(const Composition& a, const Composition& b) {
    if (a.tracks.size() != b.tracks.size()) return false;
    for (std::size_t i = 0; i < a.tracks.size(); ++i)
        if (!(a.tracks[i] == b.tracks[i])) return false;
    return true;
}

}  // namespace

class TestMg4123LyricFitDialog : public QObject {
    Q_OBJECT
private slots:
    void fitThenSave();
    void emptyPart();
    void labelsAndTabOrder();
    void menuEntry();
};

void TestMg4123LyricFitDialog::fitThenSave() {
    StudioDocument doc;
    doc.setComposition(song(), QStringLiteral("seed"));
    const Composition before = doc.comp();
    LyricFitDialog dlg(&doc);
    QCOMPARE(dlg.partBox()->currentData().toULongLong(), static_cast<qulonglong>(before.tracks[1].id));  // the first lead part
    QVERIFY(!dlg.saveButton()->isEnabled());
    dlg.wordsBox()->setPlainText(QStringLiteral("'ev-ery 'night I 'call"));
    QTest::mouseClick(dlg.fitButton(), Qt::LeftButton);
    const QString report = dlg.reportLabel()->text();
    QVERIFY2(report.contains(QStringLiteral("5 syllables set, 0 left out")), qPrintable(report));
    QVERIFY2(report.contains(QStringLiteral("stress: 3 of 3 stressed syllables on strong beats")), qPrintable(report));
    QVERIFY2(report.contains(QStringLiteral("  call bar 2 notes 4 (stressed)")), qPrintable(report));
    QVERIFY(dlg.saveButton()->isEnabled());
    QVERIFY2(doc.comp().metadata == before.metadata && notesUnchanged(before, doc.comp()), "US2 AC1: Fit changes nothing");
    // A changed text needs a new Fit before it can be saved.
    dlg.wordsBox()->setPlainText(QStringLiteral("'ev-ery 'night I 'call 'now"));
    QVERIFY(!dlg.saveButton()->isEnabled());
    QVERIFY(dlg.fit());
    QVERIFY2(dlg.reportLabel()->text().contains(QStringLiteral("6 syllables set")), qPrintable(dlg.reportLabel()->text()));
    dlg.wordsBox()->setPlainText(QStringLiteral("'ev-ery 'night I 'call"));
    QVERIFY(dlg.fit());
    QTest::mouseClick(dlg.saveButton(), Qt::LeftButton);
    QCOMPARE(dlg.result(), int(QDialog::Accepted));
    QVERIFY2(notesUnchanged(before, doc.comp()), "US2 AC2: no note changed");
    const auto entry = midi::lyricEntryOf(doc.comp(), before.tracks[1].id);
    QVERIFY2(entry && entry->words == "'ev-ery 'night I 'call" && entry->events.size() == 5, "US2 AC2: the words are in the song");
    QVERIFY(dlg.statusText().contains(QStringLiteral("No note changed")));
    // One step: a single Undo brings the song before the fit back.
    QVERIFY(doc.canUndo());
    doc.undo();
    QVERIFY2(!midi::lyricEntryOf(doc.comp(), before.tracks[1].id) && notesUnchanged(before, doc.comp()), "one undo step");
    // The same check rejects a copy in which one lead note moved (as the --lyrics route moves them).
    Composition planted = before;
    planted.tracks[1].notes[3].start += 120;
    QVERIFY(!notesUnchanged(before, planted));
}

void TestMg4123LyricFitDialog::emptyPart() {
    StudioDocument doc;
    doc.setComposition(song(), QStringLiteral("seed"));
    const Composition before = doc.comp();
    LyricFitDialog dlg(&doc);
    dlg.partBox()->setCurrentIndex(2);  // Pad, no notes
    dlg.wordsBox()->setPlainText(QStringLiteral("'la-la"));
    QVERIFY(!dlg.fit());
    QCOMPARE(dlg.reportLabel()->text(), QStringLiteral("This part has no melody to fit."));
    QVERIFY(!dlg.saveButton()->isEnabled());
    QVERIFY(!dlg.save());
    QVERIFY(doc.comp().metadata == before.metadata);
}

void TestMg4123LyricFitDialog::labelsAndTabOrder() {
    StudioDocument doc;
    doc.setComposition(song(), QStringLiteral("seed"));
    LyricFitDialog dlg(&doc);
    dlg.show();
    QVERIFY(QTest::qWaitForWindowExposed(&dlg));
    const QList<QWidget*> order{dlg.partBox(), dlg.wordsBox(), dlg.fitButton(), dlg.saveButton(), dlg.closeButton()};
    for (QWidget* w : order) QVERIFY2(!w->accessibleName().isEmpty() && !w->accessibleName().contains(QLatin1Char('&')), qPrintable(w->objectName()));
    QVERIFY(!dlg.reportLabel()->accessibleName().isEmpty());
    // Save is enabled for the walk, as it is after a Fit (a disabled button takes no focus).
    dlg.wordsBox()->setPlainText(QStringLiteral("'la-la"));
    QVERIFY(dlg.fit());
    dlg.partBox()->setFocus();
    QTRY_VERIFY(dlg.partBox()->hasFocus());
    for (int i = 1; i < order.size(); ++i) {
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
        QTRY_VERIFY2(order[i]->hasFocus(), qPrintable(QStringLiteral("Tab %1 reaches %2, focus is on %3")
                                                           .arg(i)
                                                           .arg(order[i]->objectName(), QApplication::focusWidget() ? QApplication::focusWidget()->objectName() : QStringLiteral("nothing"))));
    }
}

void TestMg4123LyricFitDialog::menuEntry() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    MainWindow::Options o;
    o.settingsFile = d.path() + "/settings.ini";
    o.journalPath = d.path() + "/recovery.mgj";
    o.libraryPath = d.path() + "/library.sqlite";
    o.extensionDir = d.path() + "/extensions";
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    MainWindow w(o);
    auto* a = w.findChild<QAction*>(QStringLiteral("actionFitLyric"));
    QVERIFY2(a, "Edit > Fit words to melody exists");
    QCOMPARE(a->text(), QStringLiteral("Fit &words to melody..."));
    QVERIFY(!a->statusTip().isEmpty());
}

MG_QTEST_MAIN(test_mg4123_lyric_fit_dialog, TestMg4123LyricFitDialog)
#include "test_mg4123_lyric_fit_dialog.moc"
