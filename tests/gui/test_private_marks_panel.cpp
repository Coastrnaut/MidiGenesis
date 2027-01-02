// MG-4341, the window: Edit > Private parts. The person opens it over a real song folder with the keyboard, marks a track, bars, a
// section and the whole song, reads the marks in words in the dialog, the track list, the section list and the note view, and is asked
// before a mark goes. Earlier sends come from the records in the song's folder, also those of an earlier program start. Offscreen,
// original music, no provider, no network.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include "../core_standalone/private_canary.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/utc_time.h"
#include "pianoroll_accessible.h"
#include "pianoroll_raster.h"
#include "private_marks_panel.h"
#include "section_edit_panel.h"
#include "track_manager_panel.h"

using namespace mg;
using namespace mg::gui;
namespace pc = private_canary;

namespace {

bool put(StudioDocument& doc, const Composition& song) {
    return doc.apply(QStringLiteral("song"), [&](Composition& c) -> Status {
        c = song;
        return okStatus();
    });
}

ws::ProviderAuditRecord request(const std::string& model, const std::string& at, bool mock, ws::AuditOutcome outcome) {
    ws::ProviderAuditRecord r;
    r.sessionLabel = "s";
    r.role = "melody";
    r.providerProfile = "claude";
    r.providerName = "Claude";
    r.providerKind = "claude";
    r.mock = mock;
    r.model = model;
    r.schemaHash = r.requestHash = std::string(64, 'a');
    r.outcome = outcome;
    if (outcome == ws::AuditOutcome::Completed) r.responseHash = std::string(64, 'b');
    else r.failureKind = r.failureCode = "refused";
    r.createdAt = ws::parseUtc(at).value();
    return r;
}

// What the question at removal shows, and the answer it gets.
struct Question {
    QString text, preset;
    int asked = 0;
    bool yes = false;
    QTimer timer;
    Question() {
        QObject::connect(&timer, &QTimer::timeout, &timer, [this] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box) return;
            ++asked;
            text = box->text() + QLatin1Char(' ') + box->informativeText();
            preset = box->defaultButton() ? box->defaultButton()->objectName() : QString();
            if (yes) box->findChild<QPushButton*>(QStringLiteral("privateRemoveYes"))->click();
            else QTest::keyClick(box, Qt::Key_Return);  // the preset answer
        });
        timer.start(20);
    }
};

}  // namespace

class TestPrivateMarksPanel : public QObject {
    Q_OBJECT
private slots:
    void marks();
    void sent_before();
};

void TestPrivateMarksPanel::marks() {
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
    auto* doc = w.document();
    QVERIFY(doc->attachWorkspace(d.filePath("song")).ok());
    const Composition song = pc::song();
    QVERIFY(put(*doc, song));
    w.show();

    // Step 1: the menu entry, by its keys Alt+E, I.
    auto* action = w.findChild<QAction*>(QStringLiteral("actionPrivateParts"));
    QVERIFY(action);
    QVERIFY(action->text().contains(QStringLiteral("&i")));
    // Steps 2 and 3: choose the track, press Mark. The dialog is modal, so the person's keys are pressed from a timer.
    bool worked = false;
    QTimer::singleShot(50, &w, [&] {
        auto* dlg = qobject_cast<PrivateMarksDialog*>(QApplication::activeModalWidget());
        if (!dlg) return;
        dlg->tracksBox()->setFocus();
        for (int i = 0; i < 2; ++i) QTest::keyClick(dlg->tracksBox(), Qt::Key_Down);
        dlg->tracksBox()->setCurrentRow(2);
        dlg->markButton()->setFocus();
        QTest::keyClick(dlg->markButton(), Qt::Key_Space);
        worked = doc->presentPrivateMarks().marks.size() == 1;
        dlg->close();
    });
    action->trigger();
    QVERIFY(worked);
    auto marks = doc->presentPrivateMarks();
    QCOMPARE(marks.marks.size(), std::size_t(1));
    QCOMPARE(int(marks.marks[0].kind), int(PrivateMarkKind::Track));
    QCOMPARE(marks.marks[0].tracks, std::vector<StableId>{song.tracks[2].id});

    PrivateMarksDialog dlg(doc, song.tracks[0].id, 2, 4);
    dlg.show();
    QCOMPARE(dlg.marksList()->count(), 1);
    QVERIFY(dlg.marksList()->item(0)->text().contains(QString::fromUtf8(pc::kTrackName)));
    QVERIFY(dlg.stateLabel()->text().startsWith(QStringLiteral("Not sent: ")));
    // What a mark doesn't do is there before the first click.
    QVERIFY(dlg.noticeLabel()->text().contains(QStringLiteral("isn't encrypted")));
    QVERIFY(dlg.noticeLabel()->text().contains(QStringLiteral("No earlier send of this song is recorded.")));

    // Bars of one track: the dialog starts with the bars chosen in the window. A mouse click this time.
    dlg.kindBox()->setCurrentIndex(dlg.kindBox()->findData(int(PrivateMarkKind::Bars)));
    QCOMPARE(dlg.firstBarBox()->value(), 3);
    QCOMPARE(dlg.lastBarBox()->value(), 4);
    QTest::mouseClick(dlg.markButton(), Qt::LeftButton);
    marks = doc->presentPrivateMarks();
    QCOMPARE(marks.marks.size(), std::size_t(2));
    QCOMPARE(QString::fromStdString(describePrivateMark(marks.marks[1], doc->comp())), QStringLiteral("bars 3-4 on 'Lead'"));
    // Bars of every track.
    for (int i = 0; i < dlg.tracksBox()->count(); ++i) dlg.tracksBox()->item(i)->setCheckState(Qt::Checked);
    dlg.firstBarBox()->setValue(6);
    dlg.lastBarBox()->setValue(6);
    dlg.markButton()->click();
    QCOMPARE(QString::fromStdString(describePrivateMark(doc->presentPrivateMarks().marks.at(2), doc->comp())), QStringLiteral("bar 6 on all tracks"));
    // A section.
    dlg.kindBox()->setCurrentIndex(dlg.kindBox()->findData(int(PrivateMarkKind::Section)));
    dlg.sectionBox()->setCurrentIndex(2);
    dlg.markButton()->click();
    QCOMPARE(doc->presentPrivateMarks().marks.size(), std::size_t(4));
    QCOMPARE(dlg.marksList()->count(), 4);

    // The signs, in words: track list, section list, note view.
    TrackManagerPanel tracks(doc, nullptr);
    auto* list = tracks.findChild<QListWidget*>();
    QVERIFY(list);
    QVERIFY(list->item(2)->text().contains(QStringLiteral(", private")));
    QVERIFY(list->item(1)->text().contains(QStringLiteral(", partly private")));
    SectionEditPanel sections(doc);
    QStringList sectionWords;
    for (auto* box : sections.findChildren<QComboBox*>())
        for (int i = 0; i < box->count(); ++i) sectionWords << box->itemText(i);
    QVERIFY2(sectionWords.join(QLatin1Char('|')).contains(QStringLiteral("Chorus (bars 17-24), private")), qPrintable(sectionWords.join(QLatin1Char('|'))));
    const Composition shown = doc->comp();
    auto scene = roll::Scene::build(shown);
    QVERIFY(scene.ok());
    LayeredRollWidget roll;
    roll.setScene(std::make_shared<const mg::roll::Scene>(std::move(scene).take()), &shown.timeMap);
    roll.setSong(&shown);
    QVERIFY(describeRollNote(roll, shown.tracks[2].notes[0].id).contains(QStringLiteral("private")));
    QVERIFY(!describeRollNote(roll, shown.tracks[0].notes[0].id).contains(QStringLiteral("private")));

    // Removing asks and names the part; Enter keeps the mark.
    Question q;
    dlg.marksList()->setCurrentRow(0);
    dlg.removeButton()->click();
    QCOMPARE(q.asked, 1);
    QVERIFY2(q.text.contains(QString::fromUtf8(pc::kTrackName)), qPrintable(q.text));
    QCOMPARE(q.preset, QStringLiteral("privateRemoveNo"));
    QCOMPARE(doc->presentPrivateMarks().marks.size(), std::size_t(4));
    q.yes = true;
    dlg.removeButton()->click();
    QCOMPARE(q.asked, 2);
    QCOMPARE(doc->presentPrivateMarks().marks.size(), std::size_t(3));
    QCOMPARE(dlg.marksList()->count(), 3);

    // The whole song.
    dlg.kindBox()->setCurrentIndex(dlg.kindBox()->findData(int(PrivateMarkKind::Song)));
    dlg.markButton()->click();
    QCOMPARE(int(doc->presentPrivateMarks().state), int(PrivateState::Whole));
    tracks.refresh();
    QVERIFY(list->item(1)->text().contains(QStringLiteral(", private")));

    // Marks that can't be read: the dialog says so and offers to settle them.
    StudioDocument damaged;
    QVERIFY(put(damaged, pc::unreadable()));
    PrivateMarksDialog fix(&damaged, 0, 0, 0);
    QVERIFY(fix.stateLabel()->text().contains(QStringLiteral("can't be read")));
    QVERIFY(fix.settleButton()->isEnabled());
    QVERIFY(fix.openCopyButton()->isHidden());  // only for a restored copy
    fix.settleButton()->click();
    QCOMPARE(int(damaged.presentPrivateMarks().state), int(PrivateState::Whole));
    QVERIFY(!fix.settleButton()->isEnabled());
}

void TestPrivateMarksPanel::sent_before() {
    QTemporaryDir d;
    {  // an earlier start of the program
        StudioDocument first;
        QVERIFY(first.attachWorkspace(d.path()).ok());
        QVERIFY(put(first, pc::song()));
        ws::ProviderAuditLog log(first.workspaceService()->store());
        QVERIFY(log.append(request("model-a", "2026-11-03T10:00:00.000Z", false, ws::AuditOutcome::Completed)).ok());
        QVERIFY(log.append(request("model-b", "2026-11-04T10:00:00.000Z", true, ws::AuditOutcome::Completed)).ok());   // a stand-in
        QVERIFY(log.append(request("model-c", "2026-11-05T10:00:00.000Z", false, ws::AuditOutcome::Refused)).ok());  // never left
        QVERIFY(log.append(request("model-d", "2026-11-06T10:00:00.000Z", false, ws::AuditOutcome::Failed)).ok());   // may have left
    }
    QVERIFY(QDir(d.path()).mkpath(QStringLiteral("provider/claude-cli")));
    QFile calls(d.filePath(QStringLiteral("provider/claude-cli/calls.jsonl")));
    QVERIFY(calls.open(QIODevice::WriteOnly));
    calls.write("{\"schema\":\"mg.studio_cli_call/1\",\"model\":\"model-e\",\"started_at\":\"2026-11-07T10:00:00Z\",\"mock\":false}\n");
    calls.close();

    StudioDocument doc;
    doc.setStudioDataFolder(d.filePath(QStringLiteral("studio-data")));  // MG-5354: never the person's own folder
    QVERIFY(doc.attachWorkspace(d.path()).ok());
    PrivateMarksDialog dlg(&doc, 0, 0, 0);
    const QString text = dlg.noticeLabel()->text();
    QVERIFY2(text.contains(QStringLiteral("2026-11-03T10:00:00Z to Claude model-a")), qPrintable(text));
    QVERIFY2(text.contains(QStringLiteral("2026-11-06T10:00:00Z to Claude model-d")), qPrintable(text));
    QVERIFY2(text.contains(QStringLiteral("2026-11-07T10:00:00Z to Claude Code model-e")), qPrintable(text));
    QVERIFY(!text.contains(QStringLiteral("model-b")) && !text.contains(QStringLiteral("model-c")));
    QVERIFY(!text.contains(QStringLiteral("No earlier send")));

    QVERIFY(calls.open(QIODevice::WriteOnly | QIODevice::Append));
    calls.write("{\"schema\":\"mg.stud");  // a record that can't be read is never passed off as "nothing was sent"
    calls.close();
    PrivateMarksDialog again(&doc, 0, 0, 0);
    const QString damaged = again.noticeLabel()->text();
    QVERIFY2(damaged.contains(QStringLiteral("1 line of the record of earlier sends can't be read, so sends may be missing here.")), qPrintable(damaged));
    QVERIFY2(damaged.contains(QStringLiteral("2026-11-07T10:00:00Z to Claude Code model-e")), qPrintable(damaged));  // MG-4774: the others stay

    // A line that was added after the cut-off one is shown too; the damaged one alone never reads as "nothing was sent".
    QVERIFY(calls.open(QIODevice::WriteOnly | QIODevice::Append));
    calls.write("\n{\"schema\":\"mg.studio_cli_call/1\",\"model\":\"model-f\",\"started_at\":\"2026-11-08T10:00:00Z\",\"mock\":false}\n");
    calls.close();
    PrivateMarksDialog later(&doc, 0, 0, 0);
    QVERIFY(later.noticeLabel()->text().contains(QStringLiteral("2026-11-08T10:00:00Z to Claude Code model-f")));
    QVERIFY(later.noticeLabel()->text().contains(QStringLiteral("1 line of the record")));
    const QString only = QString::fromStdString(ws::privateMarkNotice(ws::EarlierSends{{}, 2}));
    QVERIFY2(only.contains(QStringLiteral("2 lines of the record of earlier sends can't be read, so sends may be missing here.")) &&
                 !only.contains(QStringLiteral("No earlier send")), qPrintable(only));
}

MG_QTEST_MAIN(test_private_marks_panel, TestPrivateMarksPanel)
#include "test_private_marks_panel.moc"
