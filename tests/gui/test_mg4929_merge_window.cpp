// MG-4929: the merge window names the newer notes that the merge takes out, after Prepare and after Merge; the text follows the answers.
// Real window, real song folder in a temporary directory, offscreen; no provider.
#include "mg_test_main.h"
#include <QComboBox>
#include <QLabel>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QtTest>

#include "../core_standalone/changed_song_fixture.h"
#include "document.h"
#include "merge_dialog.h"
#include "promotion_notice.h"

using namespace mg;
using namespace mg::gui;

namespace {
struct Studio {
    QTemporaryDir dir;
    StudioDocument doc;
    std::uint64_t version = 0;
    explicit Studio(bool old, bool otherLast = false) {
        if (!doc.attachWorkspace(dir.filePath("ws")).ok()) throw std::runtime_error("no song folder");
        auto& s = *doc.workspaceService();
        version = changed_song::beforeMerge(s, old);
        if (otherLast) {  // the song changes its newest note after the idea was made
            auto e = changed_song::head(s);
            e.score.tracks[0].notes.back().pitch = 84;
            changed_song::save(s, "main", e, "another last note");
        }
        if (QString why; !doc.followCommittedHead(&why)) throw std::runtime_error(why.toStdString());
    }
    QString words(const char* parts) const { return QString::fromStdString(changed_song::newerNotesOfMerge(version, parts)); }
};
QLabel* notes(MergeDialog& w) { return w.findChild<QLabel*>("mergeNewerNotes"); }
}  // namespace

class TestMg4929MergeWindow : public QObject {
    Q_OBJECT
private slots:
    // MG-4930: the window says in the same words that a version could not be read.
    void anUnreadVersionIsNamed() {
        using Numbers = std::vector<std::uint64_t>;
        for (const Numbers& unread : {Numbers{}, Numbers{3}, Numbers{3, 5}}) {
            for (const bool unnumbered : {true, false}) {
                ws::ChangedSinceDraft changed;
                changed.incomplete = true;
                changed.unread = unread;
                changed.unnumbered = unnumbered;
                QCOMPARE(changedSinceDraftText(changed), QString::fromStdString(ws::changedSinceDraftSentences(changed).front()));
            }
        }
    }
    void namedBeforeAndAfter() {
        Studio s(true);
        MergeDialog window(&s.doc, 0);
        QVERIFY(notes(window)->isHidden());
        window.sourceBox()->setCurrentText("idea");
        QVERIFY2(window.prepare(), qPrintable(window.statusText()));
        QCOMPARE(notes(window)->text(), s.words("Lead, bars 3-4 (2 notes)"));
        QVERIFY(!notes(window)->isHidden());
        QCOMPARE(s.doc.comp().tracks[0].notes.size(), std::size_t(10));  // nothing is written yet
        QVERIFY2(window.mergeNow(), qPrintable(window.statusText()));
        QVERIFY2(window.statusText().startsWith("Merged into main.") && window.statusText().endsWith(s.words("Lead, bars 3-4 (2 notes)")),
                 qPrintable(window.statusText()));
        QCOMPARE(s.doc.comp().tracks[0].notes.size(), std::size_t(8));
    }
    void anotherTrackTakesNothingOut() {
        Studio s(true);
        MergeDialog window(&s.doc, s.doc.comp().tracks[1].id);
        window.sourceBox()->setCurrentText("idea");
        window.scopeBox()->setCurrentIndex(1);
        QVERIFY2(window.prepare(), qPrintable(window.statusText()));
        QVERIFY(notes(window)->isHidden() && notes(window)->text().isEmpty());
        window.scopeBox()->setCurrentIndex(0);
        QVERIFY(window.prepare());
        QVERIFY(!notes(window)->isHidden());
    }
    void theAnswersChangeIt() {
        Studio s(true, true);
        MergeDialog window(&s.doc, 0);
        window.sourceBox()->setCurrentText("idea");
        QVERIFY2(window.prepare(), qPrintable(window.statusText()));
        QCOMPARE(window.table()->rowCount(), 1);  // the changed note, which the idea does not have
        QCOMPARE(notes(window)->text(), s.words("Lead, bar 3 (1 note)"));
        QVERIFY(window.setChoice(0, ws::ConflictChoice::TakeIncoming));
        QCOMPARE(notes(window)->text(), s.words("Lead, bars 3-4 (2 notes)"));
        QVERIFY(window.setChoice(0, ws::ConflictChoice::KeepCurrent));
        QCOMPARE(notes(window)->text(), s.words("Lead, bar 3 (1 note)"));
    }
    void aDraftOfTheNewestSongIsSilent() {
        Studio s(false);
        MergeDialog window(&s.doc, 0);
        window.sourceBox()->setCurrentText("idea");
        QVERIFY2(window.prepare(), qPrintable(window.statusText()));
        QVERIFY(notes(window)->isHidden());
        QVERIFY(window.mergeNow());
        QCOMPARE(window.statusText(), QStringLiteral("Merged into main."));
    }
};

MG_QTEST_MAIN(test_mg4929_merge_window, TestMg4929MergeWindow)
#include "test_mg4929_merge_window.moc"
