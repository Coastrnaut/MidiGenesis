// MG-497 candidate browser panel (offscreen): spoken names on every control; an empty song says so; stored candidates
// of two tasks appear with their status in words; the section and status filters narrow the rows exactly like the
// Qt-free filter; Enter on a row emits the record hash; browsing stores nothing. Scripted fixtures only.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QApplication>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QPushButton>
#include <QShortcut>
#include <QSignalSpy>
#include <QTableWidget>
#include <QtTest>

#include "../core_standalone/candidate_archive_fixture.h"
#include "../core_standalone/session_mode_fixture.h"
#include "midigenesis/orchestration/candidate_archive.h"
#include "accessible_naming.h"
#include "candidate_browser_panel.h"
#include "midigenesis/orchestration/candidate_annotations.h"

#include <string>
#include <utility>
#include <vector>

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;

class TestCandidateBrowserPanel : public QObject {
    Q_OBJECT
private slots:
    void browseAndFilter() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "browser", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();

        CandidateBrowserPanel panel(song, sessions);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        QCOMPARE(panel.rowCount(), 0);
        QVERIFY(panel.statusText().contains("No candidates are stored"));

        auto a = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43).take();
        auto b = mgtest::produceCandidate(song, sessions, sid, "bass@s02", "main", 47).take();
        const std::size_t before = store.read().value()->events(100000).value().size();
        QVERIFY(panel.refresh());
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        QCOMPARE(panel.rowCount(), 2);
        QCOMPARE(panel.recordHashAt(0), QString::fromStdString(a.recordHash));
        QVERIFY(panel.rowText(0).contains("undecided") && panel.rowText(0).contains("intro"));
        auto* table = panel.findChild<QTableWidget*>("candidateBrowserTable");
        QCOMPARE(table->item(0, 0)->text(), QString("undecided"));

        auto* section = panel.findChild<QComboBox*>("candidateBrowserSection");
        section->setCurrentIndex(section->findData("verse"));
        QCOMPARE(panel.rowCount(), 1);
        QCOMPARE(panel.recordHashAt(0), QString::fromStdString(b.recordHash));
        QCOMPARE(panel.shown().rows, filterCandidates(panel.all(), panel.filter()).rows);
        auto* status = panel.findChild<QComboBox*>("candidateBrowserStatus");
        QVERIFY(status->findData("approved") < 0);  // values come from the stored candidates only

        CandidateFilter none;
        none.section = "verse";              // only values the stored candidates offer can be chosen;
        none.task = a.record.task.str();     // this combination matches nothing (the intro task has no verse)
        panel.setFilter(none);
        QCOMPARE(panel.rowCount(), 0);
        QVERIFY(panel.statusText().contains("No candidate matches"));
        panel.setFilter(CandidateFilter{});
        QCOMPARE(panel.rowCount(), 2);

        QSignalSpy chosen(&panel, &CandidateBrowserPanel::candidateChosen);
        table->setFocus();
        table->selectRow(1);
        QTest::keyClick(table, Qt::Key_Return);
        QCOMPARE(chosen.count(), 1);
        QCOMPARE(chosen.at(0).at(0).toString(), QString::fromStdString(b.recordHash));
        QCOMPARE(store.read().value()->events(100000).value().size(), before);
    }

    // MG-2542: the tag filter offers the tags of the candidates' latest notes, shows only the candidates that carry the
    // chosen tag, combines with the other filters and forgets a tag nobody uses any more. Browsing stores nothing.
    void filterByTag() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "tags", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        const auto a = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43).take();
        const auto b = mgtest::produceCandidate(song, sessions, sid, "bass@s02", "main", 47).take();
        CandidateBrowserPanel panel(song, sessions);
        auto* tag = panel.findChild<QComboBox*>("candidateBrowserTag");
        QVERIFY(tag);
        QCOMPARE(tag->accessibleName(), QString("Filter by tag"));
        QCOMPARE(tag->count(), 1);  // nobody tagged anything: only "Any"
        const auto me = TaskActor::user();
        QVERIFY(saveCandidateAnnotation(song, ids, a.recordHash, AnnotationContent{"", false, {"Keep", "dark"}}, me, ws::UtcTime{1700000001000}).ok());
        QVERIFY(saveCandidateAnnotation(song, ids, b.recordHash, AnnotationContent{"", false, {"dark"}}, me, ws::UtcTime{1700000002000}).ok());
        const std::size_t before = store.read().value()->events(100000).value().size();
        QVERIFY(panel.refresh());
        QStringList offered;
        for (int i = 0; i < tag->count(); ++i) offered << tag->itemText(i);
        QCOMPARE(offered, QStringList({"Any", "dark", "keep"}));
        QVERIFY(panel.rowText(0).contains("Tags: dark, keep."));
        tag->setCurrentIndex(tag->findData("keep"));
        QCOMPARE(panel.rowCount(), 1);
        QCOMPARE(panel.recordHashAt(0), QString::fromStdString(a.recordHash));
        tag->setCurrentIndex(tag->findData("dark"));
        QCOMPARE(panel.rowCount(), 2);
        auto* section = panel.findChild<QComboBox*>("candidateBrowserSection");
        section->setCurrentIndex(section->findData("verse"));
        QCOMPARE(panel.rowCount(), 1);
        QCOMPARE(panel.recordHashAt(0), QString::fromStdString(b.recordHash));
        QVERIFY(namingDefects(&panel).isEmpty());
        QCOMPARE(store.read().value()->events(100000).value().size(), before);
        // the tag is removed: it is no longer offered and the filter falls back to "Any"
        CandidateFilter keep;
        keep.tag = "keep";
        panel.setFilter(keep);
        QCOMPARE(panel.rowCount(), 1);
        QVERIFY(clearCandidateAnnotation(song, ids, a.recordHash, me, ws::UtcTime{1700000003000}).ok());
        QVERIFY(panel.refresh());
        QVERIFY(tag->findData("keep") < 0);
        QCOMPARE(tag->currentText(), QString("Any"));
        QCOMPARE(panel.rowCount(), 2);
    }

    // MG-1456 (CAP-0135) gui.candidate_browser.archive_order: the diverse archive is listed in the report's own order
    // (not by time), each row says how it was kept; Audition (Alt+L) emits the version and writes nothing; an unreadable
    // version is listed with its reason and refused.
    void archiveOrder() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "archive", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        std::vector<std::string> revs;
        for (int k = 0; k < 3; ++k) {
            auto c = mgtest::modeSong();
            for (auto& t : c.tracks)
                for (auto& n : t.notes) n.pitch = n.pitch + k;
            auto r = person.edit(c, "take " + std::to_string(k));
            QVERIFY(r.ok());
            revs.push_back(r.value().revision.str());
        }
        SessionService sessions(store, ids, mgtest::StepClock{});
        CandidateBrowserPanel panel(song, sessions);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        panel.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&panel));

        ArchiveReport report;  // best = the second take, then the third, then the first; then an unknown version
        const std::vector<std::pair<std::string, std::string>> order = {{revs[1], "best"}, {revs[2], "mmr"}, {revs[0], "mmr"}, {"rev_unknown", "mmr"}};
        for (std::size_t i = 0; i < order.size(); ++i) {
            ArchiveEntry e;
            e.index = i;
            e.revision = order[i].first;
            e.admitted = order[i].second;
            e.maxSimilarity = order[i].second == "best" ? 0.0 : 0.25 * static_cast<double>(i);
            report.entries.push_back(e);
        }
        panel.setArchive(report);
        QCOMPARE(panel.archiveRowCount(), 4);
        for (int r = 0; r < 4; ++r) QVERIFY2(panel.archiveRowText(r).contains(QString::fromStdString(order[static_cast<std::size_t>(r)].first)), qPrintable(panel.archiveRowText(r)));
        QVERIFY(panel.archiveRowText(0).startsWith("1. best"));
        QVERIFY(panel.archiveRowText(1).startsWith("2. kept for difference"));
        QVERIFY(panel.archiveRowText(3).contains("cannot be read"));

        const auto heads = song.branches().value();
        const std::size_t before = store.read().value()->events(100000).value().size();
        QSignalSpy spy(&panel, &CandidateBrowserPanel::auditionRequested);
        for (int r = 0; r < 3; ++r) {
            QVERIFY(panel.selectArchiveRow(r));
            QTest::keyClick(panel.findChild<QTableWidget*>("candidateBrowserArchive"), Qt::Key_L, Qt::AltModifier);
        }
        QCOMPARE(spy.count(), 3);
        for (int r = 0; r < 3; ++r) QCOMPARE(spy.at(r).at(0).toString(), QString::fromStdString(order[static_cast<std::size_t>(r)].first));
        QVERIFY(!panel.auditionArchive(3));
        QVERIFY(panel.statusText().startsWith("Not auditioned"));
        QCOMPARE(spy.count(), 3);
        QCOMPARE(store.read().value()->events(100000).value().size(), before);
        const auto after = song.branches().value();
        QCOMPARE(after.size(), heads.size());
        for (std::size_t i = 0; i < after.size(); ++i) QVERIFY(after[i].head == heads[i].head);
    }

    // MG-3853 gui.candidate_browser.unlike_archive: "Choose unlike candidates" over the six MG-2012 lines plus the shared
    // not_draft record keeps 4 and lists 3 left out with their codes; the highest similarity is shown; limit 1.0 leaves
    // out only the exact copy and the not_draft record; Open as draft (Alt+W) emits each member's own branch; a left-out
    // row disables it; a moved branch is refused with archive.moved; a refused choice keeps the table; the keys and
    // names; nothing is written.
    void unlikeArchive() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "unlike", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::archiveSong(), "seed").ok());
        std::vector<std::string> h;
        int at = 0;
        for (const auto& l : mgtest::archiveLines()) {
            auto r = mgtest::storeArchiveLine(song, ids, l, at++);
            QVERIFY(r.ok());
            h.push_back(r.value());
        }
        auto nd = mgtest::storeNotDraftRecord(song, ids, h[0]);
        QVERIFY(nd.ok());
        h.push_back(nd.value());
        SessionService sessions(store, ids, mgtest::StepClock{});
        CandidateBrowserPanel panel(song, sessions);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        panel.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&panel));
        QCOMPARE(panel.rowCount(), 7);
        // The shown order (the browser's own) is the order chosen from; the oracle is the library over that order.
        std::vector<std::string> shown;
        for (int r = 0; r < panel.rowCount(); ++r) shown.push_back(panel.recordHashAt(r).toStdString());
        auto lib = chooseDiverseArchive(song, shown);
        QVERIFY(lib.ok());
        QCOMPARE(lib.value().members.size(), std::size_t(4));
        const std::size_t before = store.read().value()->events(100000).value().size();

        auto* choose = panel.findChild<QPushButton*>("candidateBrowserChooseUnlike");
        auto* limit = panel.findChild<QDoubleSpinBox*>("candidateBrowserUnlikeLimit");
        auto* table = panel.findChild<QTableWidget*>("candidateBrowserUnlike");
        auto* open = panel.findChild<QPushButton*>("candidateBrowserOpenDraft");
        QVERIFY(choose && limit && table && open);
        for (QWidget* w : {static_cast<QWidget*>(choose), static_cast<QWidget*>(limit), static_cast<QWidget*>(table), static_cast<QWidget*>(open)}) {
            QVERIFY2(!w->accessibleName().isEmpty() && !w->accessibleDescription().isEmpty(), qPrintable(w->objectName()));
            QVERIFY2(w->focusPolicy() & Qt::TabFocus, qPrintable(w->objectName()));
        }
        QCOMPARE(limit->value(), 0.80);
        // Mnemonics unique in the panel; none of the menu letters F E G N V H.
        QStringList letters;
        for (auto* l : panel.findChildren<QLabel*>())
            if (const int i = l->text().indexOf('&'); i >= 0 && i + 1 < l->text().size()) letters << l->text().mid(i + 1, 1).toLower();
        for (auto* b : panel.findChildren<QAbstractButton*>())
            if (const int i = b->text().indexOf('&'); i >= 0 && i + 1 < b->text().size()) letters << b->text().mid(i + 1, 1).toLower();
        for (const QString& x : letters) QVERIFY2(letters.count(x) == 1, qPrintable("mnemonic used twice: " + x));
        for (auto* sc : panel.findChildren<QShortcut*>())
            if (sc->key().count() == 1 && sc->key()[0].keyboardModifiers() == Qt::AltModifier)
                letters << QKeySequence(sc->key()[0].key()).toString().toLower();
        for (const QString& x : letters) QVERIFY2(letters.count(x) == 1, qPrintable("key used twice: " + x));
        QVERIFY(letters.contains("i") && letters.contains("y") && letters.contains("w"));
        for (const char* menu : {"f", "e", "g", "n", "v", "h", "u"}) QVERIFY2(!letters.contains(menu), menu);

        // Keyboard: Alt+I chooses.
        panel.findChild<QTableWidget*>("candidateBrowserTable")->setFocus();
        QTRY_VERIFY(QApplication::focusWidget() != nullptr);
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_I, Qt::AltModifier);
        QCOMPARE(panel.unlikeRowCount(), 7);
        QVERIFY2(panel.statusText().startsWith("Chose 4 unlike of 7 shown (limit 0.80); 3 left out."), qPrintable(panel.statusText()));
        int kept = 0, similar = 0, notDraft = 0;
        for (int r = 0; r < 7; ++r) {
            const QString text = panel.unlikeRowText(r);
            qInfo().noquote() << "row" << r << text;
            QVERIFY(text.contains(QString::fromStdString(shown[static_cast<std::size_t>(r)])));
            bool member = false;
            for (const auto& m : lib.value().members) member = member || m.recordHash == shown[static_cast<std::size_t>(r)];
            QCOMPARE(panel.unlikeCell(r, 4) == "kept", member);  // planted-fault oracle: a left-out row shown as kept fails
            if (member) {
                ++kept;
                QVERIFY(text.contains("highest similarity to another member 0."));
                QVERIFY(!panel.unlikeCell(r, 2).isEmpty() && panel.unlikeCell(r, 2) != "main");
            }
            if (panel.unlikeCell(r, 4).contains("(similar)")) ++similar;
            if (panel.unlikeCell(r, 4).contains("(not_draft)")) {
                ++notDraft;
                QVERIFY(text.contains("left out (not_draft): not a draft branch"));
                QCOMPARE(shown[static_cast<std::size_t>(r)], h[6]);
            }
        }
        QCOMPARE(kept, 4);
        QCOMPARE(similar, 2);
        QCOMPARE(notDraft, 1);

        // Open as draft: each member's own branch (Alt+W); a left-out row disables the action.
        QSignalSpy spy(&panel, &CandidateBrowserPanel::draftOpenRequested);
        for (int r = 0; r < 7; ++r) {
            QVERIFY(panel.selectUnlikeRow(r));
            const bool member = panel.unlikeCell(r, 4) == "kept";
            QCOMPARE(open->isEnabled(), member);
            if (!member) {
                QCOMPARE(open->toolTip(), QString("Only kept members open as a draft"));
                QVERIFY(!panel.openUnlikeAsDraft(r));
                continue;
            }
            const int n = spy.count();
            QTest::keyClick(table, Qt::Key_W, Qt::AltModifier);
            QCOMPARE(spy.count(), n + 1);
            QCOMPARE(spy.last().at(0).toString(), panel.unlikeCell(r, 2));
            QVERIFY(panel.statusText().startsWith("Opening draft " + panel.unlikeCell(r, 2)));
        }
        QCOMPARE(spy.count(), 4);
        QCOMPARE(store.read().value()->events(100000).value().size(), before);

        // A refused choice shows its code and keeps the table.
        QVERIFY(!panel.chooseUnlike(1.5));
        QVERIFY2(panel.statusText().contains("(archive.options)"), qPrintable(panel.statusText()));
        QCOMPARE(panel.unlikeRowCount(), 7);

        // Limit 1.0: only the exact copy (A up a fourth) and the not_draft record are left out.
        limit->setValue(1.0);
        QVERIFY(panel.chooseUnlike());
        QVERIFY2(panel.statusText().startsWith("Chose 5 unlike of 7 shown (limit 1.00); 2 left out."), qPrintable(panel.statusText()));

        // A member whose branch moved after the choice is refused with archive.moved.
        int first = -1;
        for (int r = 0; r < 7 && first < 0; ++r)
            if (panel.unlikeCell(r, 4) == "kept") first = r;
        QVERIFY(first >= 0);
        {
            auto moved = ws::DocumentBridge::attach(song, panel.unlikeCell(first, 2).toStdString());
            QVERIFY(moved.ok());
            Composition edited = mgtest::archiveSong();
            edited.title = "moved";
            QVERIFY(moved.value().edit(edited, "moved on").ok());
        }
        const int n = spy.count();
        QVERIFY(!panel.openUnlikeAsDraft(first));
        QVERIFY2(panel.statusText().contains("(archive.moved)"), qPrintable(panel.statusText()));
        QCOMPARE(spy.count(), n);
    }

    // MG-1456 (CAP-0135) gui.candidate_browser.empty_starts_generation: with no stored candidates the panel offers
    // "Generate candidates for the selection"; Alt+D asks for exactly the current selection (the whole song without
    // one); once a candidate is stored the action is not offered.
    void emptyStartsGeneration() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "empty", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        CandidateBrowserPanel panel(song, sessions);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        panel.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&panel));
        auto* gen = panel.findChild<QPushButton*>("candidateBrowserGenerate");
        QVERIFY(gen && gen->isVisible() && gen->isEnabled());
        QVERIFY(gen->text().contains("Generate candidates for the selection"));
        QVERIFY(panel.statusText().contains("the whole song"));
        QSignalSpy spy(&panel, &CandidateBrowserPanel::generationRequested);
        const std::size_t before = store.read().value()->events(100000).value().size();
        QTest::keyClick(panel.findChild<QTableWidget*>("candidateBrowserTable"), Qt::Key_D, Qt::AltModifier);
        QCOMPARE(spy.count(), 1);
        QVERIFY(spy.at(0).at(0).toStringList().isEmpty());
        QCOMPARE(spy.at(0).at(1).toInt(), 0);
        QCOMPARE(spy.at(0).at(2).toInt(), 0);
        panel.setSelection({"Bass"}, 5, 8);
        QVERIFY(panel.statusText().contains("Bass") && panel.statusText().contains("bars 5-8"));
        QVERIFY(panel.generateForSelection());
        QCOMPARE(spy.count(), 2);
        QCOMPARE(spy.at(1).at(0).toStringList(), QStringList{"Bass"});
        QCOMPARE(spy.at(1).at(1).toInt(), 5);
        QCOMPARE(spy.at(1).at(2).toInt(), 8);
        QCOMPARE(store.read().value()->events(100000).value().size(), before);  // asking stores nothing

        QVERIFY(mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43).ok());
        QVERIFY(panel.refresh());
        QVERIFY(!gen->isVisible() && !gen->isEnabled());
        QVERIFY(!panel.generateForSelection());
        QCOMPARE(spy.count(), 2);
    }
};

MG_QTEST_MAIN(test_candidate_browser_panel, TestCandidateBrowserPanel)
#include "test_candidate_browser_panel.moc"
