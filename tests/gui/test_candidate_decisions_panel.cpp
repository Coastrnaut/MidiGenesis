// MG-507..MG-510 candidate decisions panel (offscreen): spoken names without naming defects; rows read as text (branch,
// role, source, status, content) without relying on colour; MG-507 Alt+K keeps the selected candidate as an alternative
// under the suggested name, main's token is unchanged, the origin is shown and a second panel over the same store reads
// the candidate as kept. MG-1073: a candidate with the same notes as an earlier candidate of the same task and base
// version names it in its row ("same notes as candidate <content hash>"); a different candidate does not.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QLineEdit>
#include <QTemporaryDir>
#include <QPushButton>
#include <QTreeWidget>
#include <QtTest>

#include "accessible_naming.h"
#include "candidate_decisions_panel.h"
#include "midigenesis/orchestration/candidate_branch.h"
#include "midigenesis/orchestration/candidate_rejection.h"
#include "midigenesis/workspace/document_bridge.h"

using namespace mg;
using namespace mg::gui;

namespace {
constexpr Tick kBar = 1920;
Composition song() {
    Composition c;
    c.sections = {{"a", "verse", 0, 8, 0.5, 0.5, false}};
    Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    for (int b = 0; b < 8; ++b) {
        Note n;
        n.id = c.allocateId();
        n.start = b * kBar;
        n.duration = 480;
        n.pitch = 40;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}
orch::StoredCandidate storeOne(ws::WorkspaceService& s, int pitch) {
    const auto base = s.snapshot("main").value();
    orch::NotePatch p;
    p.add = {orch::NoteAdd{"Bass", pitch, 2 * kBar + 960, 240, 90}};
    const auto r = orch::checkNotePatch(base.envelope.score, orch::IngestScope::bars("bass_specialist", 3, 6, {"Bass"}), p);
    const auto task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
    return orch::storeIngestedCandidate(s, ws::processIdGenerator(), task,
                                        orch::CandidateProvenance{"bass_specialist", "pp_fake0123456789", "qwen-label", true}, base, r,
                                        ws::UtcTime{1700000000000})
        .take();
}
// MG-1073: a candidate of `task` adding `adds` (input order kept, so the same notes in another order are another
// patch and another record).
orch::StoredCandidate storeFor(ws::WorkspaceService& s, const ws::TaskId& task, std::vector<orch::NoteAdd> adds) {
    const auto base = s.snapshot("main").value();
    orch::NotePatch p;
    p.add = std::move(adds);
    const auto r = orch::checkNotePatch(base.envelope.score, orch::IngestScope::bars("bass_specialist", 3, 6, {"Bass"}), p);
    return orch::storeIngestedCandidate(s, ws::processIdGenerator(), task,
                                        orch::CandidateProvenance{"bass_specialist", "pp_fake0123456789", "qwen-label", true}, base, r,
                                        ws::UtcTime{1700000000000})
        .take();
}
}  // namespace

class TestCandidateDecisionsPanel : public QObject {
    Q_OBJECT
private slots:
    void keepAsAlternativeByKeyboard() {
        ws::MemoryWorkspaceStore store;
        auto s = ws::WorkspaceService::create(store, "panel").take();
        auto person = ws::DocumentBridge::attach(s).take();
        QVERIFY(person.edit(song(), "seed").ok());
        const auto c1 = storeOne(s, 43);
        const std::string mainToken = s.snapshot("main")->token.str();

        CandidateDecisionsPanel panel(s);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        panel.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&panel));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        QCOMPARE(panel.candidateCount(), 1);
        QVERIFY(panel.rowTexts().front().contains("bass_specialist"));
        QVERIFY(panel.rowTexts().front().contains("open"));
        QCOMPARE(panel.alternativeName(), QStringLiteral("bass_specialist alternative"));

        panel.findChild<QTreeWidget*>("candidateDecisionsList")->setFocus();
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_K, Qt::AltModifier);
        QVERIFY2(panel.statusText().contains("Kept as alternative"), qPrintable(panel.statusText()));
        QVERIFY(panel.detailText().contains(QString::fromStdString(c1.record.candidateHash)));
        QVERIFY(panel.detailText().contains("unchanged: yes"));
        QCOMPARE(s.snapshot("main")->token.str(), mainToken);
        auto origin = orch::alternativeOrigin(s, "bass_specialist alternative");
        QVERIFY(origin.ok() && origin->has_value() && origin.value()->verified);

        CandidateDecisionsPanel again(s);  // durable: a new panel reads the candidate as kept
        QVERIFY(again.rowTexts().front().contains("kept as 1 alternative"));
        QCOMPARE(again.alternativeName(), QStringLiteral("bass_specialist alternative 2"));
    }

    // MG-508: choose Bass bars 1-2 (no candidate change there): the preview is unsafe and Accept part stays disabled;
    // bars 3-3 preview safely (Alt+P) and Alt+A accepts exactly the previewed version through the person's bridge.
    void acceptPartByKeyboard() {
        ws::MemoryWorkspaceStore store;
        auto s = ws::WorkspaceService::create(store, "part").take();
        auto person = ws::DocumentBridge::attach(s).take();
        QVERIFY(person.edit(song(), "seed").ok());
        (void)storeOne(s, 43);
        CandidateDecisionsPanel panel(s);
        panel.setPersonBridge([&person] { return &person; });
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        panel.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&panel));
        QVERIFY(namingDefects(&panel).isEmpty());
        auto* accept = panel.findChild<QPushButton*>("candidateDecisionsAccept");
        QVERIFY(accept && !accept->isEnabled());
        QVERIFY(panel.setTrackChecked("Bass", true));
        panel.setBars(1, 2);
        panel.findChild<QTreeWidget*>("candidateDecisionsList")->setFocus();
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_P, Qt::AltModifier);
        QVERIFY2(!panel.previewSafe() && panel.detailText().contains("Not safe"), qPrintable(panel.detailText()));
        QVERIFY(!accept->isEnabled());
        const std::string before = s.snapshot("main")->token.str();
        panel.setBars(3, 3);
        QVERIFY(!accept->isEnabled());  // a changed selection invalidates the preview
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_P, Qt::AltModifier);
        QVERIFY2(panel.previewSafe(), qPrintable(panel.detailText()));
        QCOMPARE(s.snapshot("main")->token.str(), before);  // preview writes nothing
        QVERIFY(accept->isEnabled());
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_A, Qt::AltModifier);
        QVERIFY2(panel.statusText().contains("Part accepted"), qPrintable(panel.statusText()));
        QVERIFY(s.snapshot("main")->token.str() != before);
        QCOMPARE(static_cast<int>(s.snapshot("main")->envelope.score.tracks.front().notes.size()), 9);
    }

    // MG-509: Alt+R rejects with the reason (music kept, row reads "rejected", options shown), Alt+Z restores (MG-4866).
    void rejectAndRestoreByKeyboard() {
        ws::MemoryWorkspaceStore store;
        auto s = ws::WorkspaceService::create(store, "reject").take();
        auto person = ws::DocumentBridge::attach(s).take();
        QVERIFY(person.edit(song(), "seed").ok());
        const auto c = storeOne(s, 43);
        CandidateDecisionsPanel panel(s);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        panel.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&panel));
        QVERIFY(namingDefects(&panel).isEmpty());
        auto* restore = panel.findChild<QPushButton*>("candidateDecisionsRestore");
        QVERIFY(restore && !restore->isEnabled());
        panel.setReason("too busy");
        panel.findChild<QTreeWidget*>("candidateDecisionsList")->setFocus();
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_R, Qt::AltModifier);
        QVERIFY2(panel.statusText().contains("Rejected"), qPrintable(panel.statusText()));
        QVERIFY(panel.rowTexts().front().contains("rejected"));
        QVERIFY(panel.detailText().contains("Options"));
        QVERIFY(s.snapshotAt(c.record.candidateRevision.str()).ok());  // the music is kept
        auto d = orch::candidateDisposition(s, c.record.candidateRevision);
        QVERIFY(d.ok() && d->rejected && d->history.front().rationale == "too busy");
        QVERIFY(restore->isEnabled());
        panel.findChild<QTreeWidget*>("candidateDecisionsList")->setFocus();
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Z, Qt::AltModifier);
        QVERIFY2(panel.statusText().contains("withdrawn"), qPrintable(panel.statusText()));
        QVERIFY(panel.rowTexts().front().contains("open"));
        QVERIFY(!orch::candidateDisposition(s, c.record.candidateRevision)->rejected);
    }

    // MG-1073: duplicates are named in the row text (same task, same base, equal MG-1072 key).
    void sameNotesPhrase() {
        ws::MemoryWorkspaceStore store;
        auto s = ws::WorkspaceService::create(store, "dups").take();
        auto person = ws::DocumentBridge::attach(s).take();
        QVERIFY(person.edit(song(), "seed").ok());
        const auto task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
        const orch::NoteAdd x{"Bass", 43, 2 * kBar + 960, 240, 90}, y{"Bass", 47, 2 * kBar + 960, 240, 90}, z{"Bass", 50, 3 * kBar, 240, 90};
        const auto c1 = storeFor(s, task, {x, y});
        const auto c2 = storeFor(s, task, {y, x});
        const auto c3 = storeFor(s, task, {z});
        QVERIFY(c1.record.candidateHash != c2.record.candidateHash);
        CandidateDecisionsPanel panel(s);
        QCOMPARE(panel.candidateCount(), 3);
        const QString phrase1 = "same notes as candidate " + QString::fromStdString(c1.record.candidateHash.substr(0, 12));
        int withPhrase = 0;
        for (int i = 0; i < panel.candidateCount(); ++i) {
            const auto& c = panel.candidates()[static_cast<std::size_t>(i)];
            const QString row = panel.rowTexts()[i];
            if (c.revision == c2.record.candidateRevision) {
                QVERIFY2(row.contains(phrase1), qPrintable(row));
                ++withPhrase;
            } else {
                QVERIFY2(!row.contains("same notes"), qPrintable(row));
            }
        }
        QCOMPARE(withPhrase, 1);
        qInfo().noquote() << "MG-1073 [LOGICAL] decisions rows:" << panel.rowTexts().join(" | ");
    }

    // MG-510: Alt+X exports MIDI and a WAV preview with a manifest into a temporary folder; the song is unchanged; a second
    // export suggests a free name and never overwrites.
    void exportByKeyboard() {
        ws::MemoryWorkspaceStore store;
        auto s = ws::WorkspaceService::create(store, "export").take();
        auto person = ws::DocumentBridge::attach(s).take();
        QVERIFY(person.edit(song(), "seed").ok());
        (void)storeOne(s, 43);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        CandidateDecisionsPanel panel(s);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        panel.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&panel));
        QVERIFY(namingDefects(&panel).isEmpty());
        panel.setExportFormats(true, true, false);
        panel.setExportFolder(dir.path());
        const auto name = panel.findChild<QLineEdit*>("candidateDecisionsExportName")->text();
        const std::string token = s.snapshot("main")->token.str();
        panel.findChild<QTreeWidget*>("candidateDecisionsList")->setFocus();
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_X, Qt::AltModifier);
        QVERIFY2(panel.statusText().contains("Exported 3"), qPrintable(panel.statusText()));
        QVERIFY(QFile::exists(QDir(dir.path()).filePath(name + ".mid")) && QFile::exists(QDir(dir.path()).filePath(name + ".wav")));
        QVERIFY(QFile::exists(QDir(dir.path()).filePath(name + ".manifest.json")));
        QVERIFY(!panel.detailText().contains(dir.path()));  // file names only
        QCOMPARE(s.snapshot("main")->token.str(), token);
        const auto next = panel.findChild<QLineEdit*>("candidateDecisionsExportName")->text();
        QCOMPARE(next, name + "-2");  // the free name for the next export
        panel.findChild<QLineEdit*>("candidateDecisionsExportName")->setText(name);  // force a collision
        QVERIFY(!panel.exportSelected());
        QVERIFY(panel.statusText().contains("cand.export.exists"));
    }
};

MG_QTEST_MAIN(test_candidate_decisions_panel, TestCandidateDecisionsPanel)
#include "test_candidate_decisions_panel.moc"
