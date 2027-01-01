// MG-4942: the Brief panel shows the brief of the branch and the song in front, so an edit never replaces a brief that the person did not
// see, and typed text is kept or named. Studio window, offscreen. Nothing is contacted.
#include "mg_test_main.h"

#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include "brief_panel.h"
#include "document.h"
#include "mainwindow.h"
#include "mgl_editor.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "quick_start_wizard.h"

using namespace mg;
using namespace mg::gui;

namespace {
const std::string kMain = "a slow song for the main branch", kIdea = "a fast song for the idea";
const QString kLong = QStringLiteral("MGL 1\n") + QStringLiteral("# a remark\n").repeated(300);  // over 3000 characters

const QString kKey = QStringLiteral("sk-ant-fake0123456789");  // made up

composer::SongBrief brief(const std::string& prompt) {
    composer::SongBrief b;
    b.prompt = prompt;
    return b;
}

struct Song {
    QTemporaryDir d;
    QString dir() const { return d.filePath("song.mgworkspace"); }

    // A stored song: the branch "idea" beside main, each with the brief given (empty: none).
    void make(const std::string& mainBrief, const std::string& ideaBrief) {
        QVERIFY(QDir().mkpath(dir()));
        auto store = ws::SqliteWorkspaceStore::open(QDir(dir()).filePath(QString::fromLatin1(ws::kDatabaseFileName)).toUtf8().toStdString());
        QVERIFY(store.ok());
        auto song = ws::WorkspaceService::create(*store.value(), "Briefs");
        QVERIFY(song.ok());
        QVERIFY(song->createBranch("idea", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
        for (const auto& [branch, text] : {std::pair<const char*, std::string>{"main", mainBrief}, {"idea", ideaBrief}})
            if (!text.empty()) QVERIFY(ws::saveDraft(song.value(), branch, composer::kBriefDraftKey, composer::canonicalBriefText(brief(text))).ok());
    }
    // Leaves so little room among the texts of a branch that the song refuses kLong and longBrief().
    void fill(const char* branch) {
        auto store = ws::SqliteWorkspaceStore::open(QDir(dir()).filePath(QString::fromLatin1(ws::kDatabaseFileName)).toUtf8().toStdString());
        QVERIFY(store.ok());
        auto song = ws::WorkspaceService::open(*store.value());
        QVERIFY(song.ok());
        for (const char* key : {"full.1", "full.2", "full.3", "full.4"}) {
            const std::size_t size = ws::kMaxDraftTextBytes - (std::string_view(key) == "full.4" ? 1500 : 0);
            QVERIFY(ws::saveDraft(song.value(), branch, key, std::string(size, 'x')).ok());
        }
    }
    // A window with this song open, or one that has no song yet. One that asks shows its questions, as the program does.
    std::unique_ptr<MainWindow> window(bool withSong = true, bool asks = false) const {
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        if (withSong) o.workspaceDir = dir();
        o.workspaceRecoveryPrompt = asks;
        return std::make_unique<MainWindow>(o);
    }
    QStringList files(const char* pattern) const { return QDir(dir()).entryList({QString::fromLatin1(pattern)}, QDir::Files); }
    QString textOf(const QString& name) const {
        QFile f(QDir(dir()).filePath(name));
        return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString();
    }
};

// The composer's panel; the New song window has one of its own.
BriefPanel* panel(MainWindow& w) {
    for (auto* p : w.findChildren<BriefPanel*>())
        if (!qobject_cast<QuickStartWizard*>(p->window())) return p;
    return nullptr;
}
std::string shown(MainWindow& w) { return panel(w)->brief().prompt; }
void type(MainWindow& w, const QString& text) {
    auto* field = panel(w)->findChild<QPlainTextEdit*>(QStringLiteral("briefPrompt"));
    field->moveCursor(QTextCursor::End);
    field->insertPlainText(text);
}
QString longBrief() { return QStringLiteral("a long wish ").repeated(300); }
void typePlan(MainWindow& w, const QString& text) { w.mglEditor()->textEdit()->setPlainText(text); }
// Presses the button that starts with `name` in the question about a text that only the window holds.
struct Answer {
    QString text, preset;
    int asked = 0;
    QTimer timer;
    explicit Answer(const QString& name) {
        QObject::connect(&timer, &QTimer::timeout, &timer, [this, name] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box || box->objectName() != QStringLiteral("textOnlyHereBox")) return;
            for (QAbstractButton* b : box->buttons())
                if (b->text().remove(QLatin1Char('&')).startsWith(name)) {
                    ++asked;
                    text = box->text();
                    preset = box->defaultButton() ? box->defaultButton()->text().remove(QLatin1Char('&')) : QString();
                    b->click();
                    return;
                }
        });
        timer.start(20);
    }
};
// The prompt that the song has stored on a branch; "-" when it has no brief there.
std::string stored(MainWindow& w, const char* branch) {
    auto drafts = ws::latestDrafts(*w.document()->workspaceService(), branch);
    const auto text = drafts.ok() ? drafts->get(composer::kBriefDraftKey) : std::nullopt;
    if (!text) return "-";
    auto b = composer::parseBrief(*text);
    return b.ok() ? b->prompt : "unreadable";
}
}  // namespace

class TestMg4942BriefFollowsBranch : public QObject {
    Q_OBJECT
private slots:
    // The fault as found: switch, type one word, save, switch back, compare both briefs.
    void eachBranchKeepsItsBrief() {
        Song s;
        s.make(kMain, kIdea);
        auto w = s.window();
        QCOMPARE(shown(*w), kMain);
        QVERIFY(w->switchBranchInteractive("idea"));
        type(*w, QStringLiteral(" softly"));
        QVERIFY(w->document()->checkpointStage().ok());
        QCOMPARE(stored(*w, "idea"), kIdea + " softly");
        QCOMPARE(shown(*w), kIdea + " softly");
        QVERIFY(w->switchBranchInteractive("main"));
        QCOMPARE(shown(*w), kMain);
        QCOMPARE(stored(*w, "main"), kMain);
    }

    void aBranchWithoutABriefShowsNone() {
        Song s;
        s.make(kMain, {});
        auto w = s.window();
        QVERIFY(w->switchBranchInteractive("idea"));
        QCOMPARE(shown(*w), std::string());
        QVERIFY(w->document()->checkpointStage().ok());
        QCOMPARE(stored(*w, "idea"), std::string("-"));  // looking stores nothing
        type(*w, QStringLiteral("new here"));
        QVERIFY(w->switchBranchInteractive("main"));
        QCOMPARE(shown(*w), kMain);
        QCOMPARE(stored(*w, "idea"), std::string("new here"));
        QCOMPARE(stored(*w, "main"), kMain);
    }

    // The panel has no field for a lyric, so an edit elsewhere must not drop it.
    void lyricsStayWithTheBrief() {
        Song s;
        s.make(kMain, kIdea);
        auto w = s.window();
        composer::SongBrief b = brief(kIdea);
        b.lyrics = "SUN-shine";
        QVERIFY(ws::saveDraft(*w->document()->workspaceService(), "idea", composer::kBriefDraftKey, composer::canonicalBriefText(b)).ok());
        QVERIFY(w->switchBranchInteractive("idea"));
        type(*w, QStringLiteral(" softly"));
        QCOMPARE(panel(*w)->brief().lyrics.value_or(""), std::string("SUN-shine"));
    }

    // Typed and not saved yet: stored on the branch that is left.
    void typedTextStaysOnItsBranch() {
        Song s;
        s.make(kMain, kIdea);
        auto w = s.window();
        type(*w, QStringLiteral(" with strings"));
        QVERIFY(w->switchBranchInteractive("idea"));
        QCOMPARE(shown(*w), kIdea);
        QCOMPARE(stored(*w, "main"), kMain + " with strings");
        QVERIFY(w->switchBranchInteractive("main"));
        QCOMPARE(shown(*w), kMain + " with strings");
    }

    // Plan song hands on the brief of the branch in front, and stores only that one.
    void planSongTakesTheBriefInFront() {
        Song s;
        s.make(kMain, kIdea);
        auto w = s.window();
        QVERIFY(w->switchBranchInteractive("idea"));
        std::vector<composer::BriefTicket> tickets;
        connect(panel(*w), &BriefPanel::planRequested, this, [&](const composer::BriefTicket& t) { tickets.push_back(t); });
        QVERIFY2(panel(*w)->planSong(), qPrintable(panel(*w)->statusText()));
        QCOMPARE(tickets.size(), std::size_t(1));
        QCOMPARE(tickets[0].text, composer::canonicalBriefText(brief(kIdea)));
        QCOMPARE(stored(*w, "main"), kMain);
    }

    // Another edit of the song doesn't fill the panel again: the cursor and the undo steps of the text stay.
    void typingGoesOnAfterAnotherEdit() {
        Song s;
        s.make(kMain, kIdea);
        auto w = s.window();
        auto* prompt = panel(*w)->findChild<QPlainTextEdit*>(QStringLiteral("briefPrompt"));
        QTextCursor at = prompt->textCursor();
        at.setPosition(6);  // after "a slow"
        prompt->setTextCursor(at);
        QTest::keyClicks(prompt, " and");
        QVERIFY(w->document()->apply("edit", [](Composition& c) {
            c.title = "Another title";
            return okStatus();
        }));
        QCOMPARE(prompt->textCursor().position(), 10);
        QVERIFY(prompt->document()->isUndoAvailable());
        QCOMPARE(shown(*w), std::string("a slow and song for the main branch"));
    }

    // The same fault at another door: a song opened in a window that runs already.
    void openedSongShowsItsBrief() {
        Song s;
        s.make(kMain, {});
        auto w = s.window(false);
        QCOMPARE(shown(*w), std::string());
        QVERIFY(w->openSongWorkspace(s.dir(), "Briefs").ok());
        QCOMPARE(shown(*w), kMain);
        type(*w, QStringLiteral(" softly"));
        QVERIFY(w->document()->checkpointStage().ok());
        QCOMPARE(stored(*w, "main"), kMain + " softly");
        QVERIFY(s.files("*-typed-before-opening-*").isEmpty());
    }

    // Typed before a song was open: the song shows its own texts, and the typed ones are in new files that the window names.
    void typedBeforeOpeningIsKept() {
        const QString plan = QStringLiteral("MGL 1\nCOMPOSITION \"of the song\"\n"), typedPlan = QStringLiteral("MGL 1\nCOMPOSITION \"typed before\"\n");
        Song s;
        s.make(kMain, {});
        {
            auto w = s.window();
            QVERIFY(w->document()->saveDraft(QStringLiteral("mgl.source"), plan).ok());
            QVERIFY(w->close());
        }
        auto w = s.window(false);
        type(*w, QStringLiteral("typed before the song was open"));
        const QString typedBrief = QString::fromStdString(composer::canonicalBriefText(panel(*w)->brief()));
        w->mglEditor()->textEdit()->setPlainText(typedPlan);
        QVERIFY(w->openSongWorkspace(s.dir(), "Briefs").ok());
        QCOMPARE(shown(*w), kMain);
        QCOMPARE(w->mglEditor()->planText(), plan);
        QTRY_VERIFY(w->statusBar()->currentMessage().count(QStringLiteral("typed-before-opening")) == 2);  // behind the texts of the opening
        const QString said = w->statusBar()->currentMessage();
        const QStringList briefs = s.files("song-brief-typed-before-opening-*.txt"), plans = s.files("plan-text-typed-before-opening-*.mgl");
        QVERIFY2(briefs.size() == 1 && plans.size() == 1, qPrintable(said));
        QCOMPARE(s.textOf(briefs.front()), typedBrief);
        QCOMPARE(s.textOf(plans.front()), typedPlan);
        QVERIFY2(said.contains(briefs.front()) && said.contains(plans.front()), qPrintable(said));
    }

    // MG-4469 with MG-4942: the text that gave way also waits beside the editor. Closing doesn't write it a second time, and the text
    // that it takes the place of is written, because only the window holds that one then.
    void aTextThatWaitsIsNotLostAtClosing() {
        const QString plan = QStringLiteral("MGL 1\nCOMPOSITION \"of the song\"\n"), typedPlan = QStringLiteral("MGL 1\nCOMPOSITION \"typed before\"\n");
        for (const bool taken : {false, true}) {
            Song s;
            s.make(kMain, {});
            {
                auto w = s.window();
                QVERIFY(w->document()->saveDraft(QStringLiteral("mgl.source"), plan).ok());
                QVERIFY(w->close());
            }
            auto w = s.window(false);
            w->mglEditor()->textEdit()->setPlainText(typedPlan);
            QVERIFY(w->openSongWorkspace(s.dir(), "Briefs").ok());
            QCOMPARE(w->mglEditor()->textAside(), typedPlan);
            if (taken) {
                w->mglEditor()->findChild<QPushButton*>(QStringLiteral("mglAsideUse"))->click();
                QCOMPARE(w->mglEditor()->planText(), typedPlan);
                QCOMPARE(w->document()->draft(QStringLiteral("mgl.source")), std::optional<QString>(typedPlan));  // as after typing
                QCOMPARE(w->mglEditor()->textAside(), plan);
            }
            QStringList shownAtClosing;  // every status line of the close: a later one (the saved layout) may follow it
            QObject::connect(w->statusBar(), &QStatusBar::messageChanged, w.get(), [&shownAtClosing](const QString& m) { shownAtClosing << m; });
            QVERIFY(w->close());
            QCOMPARE(s.files("plan-text-typed-before-opening-*.mgl").size(), 1);
            const QStringList atClosing = s.files("plan-text-not-stored-*.mgl");
            QCOMPARE(atClosing.size(), taken ? 1 : 0);
            if (!taken) continue;
            QCOMPARE(s.textOf(atClosing.front()), plan);
            // The song had stored that text before the person took the typed one: nothing failed, and nothing says so.
            const QString said = shownAtClosing.join(QLatin1Char('\n'));
            QVERIFY2(said.contains(QStringLiteral("You typed a different plan text before; it is kept in ") + atClosing.front()), qPrintable(said));
            QVERIFY2(!said.contains(QStringLiteral("could not be stored")), qPrintable(said));
        }
    }

    // The song has no texts of its own: the typed ones stay in the panels and become the song's.
    void typedBeforeOpeningBecomesTheSongs() {
        const QString typedPlan = QStringLiteral("MGL 1\nCOMPOSITION \"typed before\"\n");
        Song s;
        s.make({}, {});
        auto w = s.window(false);
        type(*w, QStringLiteral("typed before the song was open"));
        w->mglEditor()->textEdit()->setPlainText(typedPlan);
        QVERIFY(w->openSongWorkspace(s.dir(), "Briefs").ok());
        QCOMPARE(shown(*w), std::string("typed before the song was open"));
        QCOMPARE(w->mglEditor()->planText(), typedPlan);
        QVERIFY(w->document()->checkpointStage().ok());
        QCOMPARE(stored(*w, "main"), std::string("typed before the song was open"));
        QCOMPARE(w->document()->draft("mgl.source").value_or(QString()), typedPlan);
        QVERIFY(s.files("*-typed-before-opening-*").isEmpty());
    }

    // New song stores its brief after the folder was opened; the one typed in the Brief tab before is kept.
    void newSongShowsItsOwnBrief() {
        Song s;
        auto w = s.window(false);
        type(*w, QStringLiteral("typed in the Brief tab"));
        const QString typed = QString::fromStdString(composer::canonicalBriefText(panel(*w)->brief()));
        w->findChild<QAction*>("actionNewSong")->trigger();
        auto* wizard = w->findChild<QuickStartWizard*>();
        QVERIFY(wizard);
        wizard->findChild<QLineEdit*>("quickStartTitle")->setText("Morning song");
        wizard->briefPanel()->setBrief(brief("given in New song"));
        wizard->findChild<QLineEdit*>("quickStartParent")->setText(s.d.path());
        wizard->findChild<QCheckBox*>("quickStartPlanNow")->setChecked(false);
        auto* next = wizard->findChild<QPushButton*>("quickStartNext");
        for (int page = 0; page < 3 && next->isEnabled(); ++page) next->click();
        QVERIFY2(wizard->findChild<QPushButton*>("quickStartCreate")->isEnabled(), qPrintable(wizard->statusText()));
        wizard->findChild<QPushButton*>("quickStartCreate")->click();
        QVERIFY(w->document()->attached());
        QCOMPARE(shown(*w), std::string("given in New song"));
        QCOMPARE(stored(*w, "main"), std::string("given in New song"));
        const QDir folder(w->document()->workspaceFolder());
        const QStringList kept = folder.entryList({QStringLiteral("song-brief-typed-before-opening-*.txt")}, QDir::Files);
        QCOMPARE(kept.size(), 1);
        QFile f(folder.filePath(kept.front()));
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(QString::fromUtf8(f.readAll()), typed);
        QTRY_VERIFY2(w->statusBar()->currentMessage().contains(kept.front()), qPrintable(w->statusBar()->currentMessage()));
    }

    // The window closes: a text that the song refused goes into a file, or the window stays open.
    void closingKeepsWhatTheSongRefused() {
        Song s;
        s.make(kMain, kIdea);
        s.fill("main");
        auto w = s.window();
        typePlan(*w, kLong);
        type(*w, longBrief());
        const QString typed = QString::fromStdString(composer::canonicalBriefText(panel(*w)->brief()));
        QVERIFY(w->close());
        const QStringList plans = s.files("plan-text-not-stored-*.mgl"), briefs = s.files("song-brief-not-stored-*.txt");
        QVERIFY(plans.size() == 1 && briefs.size() == 1);
        QCOMPARE(s.textOf(plans.front()), kLong);
        QCOMPARE(s.textOf(briefs.front()), typed);
    }

    // As the program does it: the person reads where the text is, and decides when it can't be kept.
    void closingSaysWhereTheTextIs() {
        Song s;
        s.make(kMain, kIdea);
        s.fill("main");
        {  // a normal close after the texts were stored, so that opening asks no recovery question (the last record is a close)
            auto first = s.window();
            QVERIFY(first->close());
        }
        auto w = s.window(true, true);
        typePlan(*w, QStringLiteral("MGL 1\n# ") + kKey);  // goes into no file
        {
            Answer back(QStringLiteral("Go back"));
            QVERIFY(!w->close());
            QCOMPARE(back.asked, 1);
            QVERIFY2(back.text.contains(QStringLiteral("it is lost")), qPrintable(back.text));
        }
        QVERIFY(w->mglEditor()->planText().contains(kKey) && s.files("*-not-stored-*").isEmpty());
        typePlan(*w, kLong);
        Answer ok(QStringLiteral("OK"));
        QVERIFY(w->close());
        QCOMPARE(ok.asked, 1);
        const QStringList plans = s.files("plan-text-not-stored-*.mgl");
        QVERIFY2(plans.size() == 1 && ok.text.contains(plans.front()), qPrintable(ok.text));
    }

    void closingWithNothingLeftOverAsksNothing() {
        Song s;
        s.make(kMain, kIdea);
        {  // a normal close first, so that opening asks no recovery question (the last record is a close)
            auto first = s.window();
            QVERIFY(first->close());
        }
        auto w = s.window(true, true);
        typePlan(*w, QStringLiteral("MGL 1\n"));
        type(*w, QStringLiteral(" softly"));
        Answer answer(QStringLiteral("OK"));
        QVERIFY(w->close());
        QCOMPARE(answer.asked, 0);
        QVERIFY(s.files("*-not-stored-*").isEmpty());
    }

    // Tempo and duration are shown rounded, and the lists lack some values: what the person doesn't change stays as it was stored.
    void valuesTheFieldsCantShowStay() {
        composer::SongBrief b = brief(kMain);
        b.genre = "zydeco waltz";
        b.tuning = "open_g";
        b.tempo = 112.25;
        b.durationSeconds = 150.5;
        b.mood = "calm";
        const std::string text = composer::canonicalBriefText(b);
        QVERIFY(composer::parseBrief(text).ok());
        Song s;
        s.make(kMain, kIdea);
        auto w = s.window();
        QVERIFY(ws::saveDraft(*w->document()->workspaceService(), "idea", composer::kBriefDraftKey, text).ok());
        QVERIFY(w->switchBranchInteractive("idea"));
        auto* genre = panel(*w)->findChild<QComboBox*>("briefGenre");
        auto* tempo = panel(*w)->findChild<QDoubleSpinBox*>("briefTempo");
        const int genres = genre->count();
        QVERIFY2(genre->currentText().contains(QStringLiteral("zydeco waltz")), qPrintable(genre->currentText()));
        QTest::keyClicks(panel(*w)->findChild<QLineEdit*>("briefMood"), "er");
        b.mood = "calmer";
        const auto draft = [&] { return w->document()->draft(composer::kBriefDraftKey).value_or(QString()).toStdString(); };
        QCOMPARE(draft(), composer::canonicalBriefText(b));
        // A changed field is what the person sees, also when it is changed back.
        tempo->setValue(120);
        tempo->setValue(112.3);
        genre->setCurrentIndex(0);
        b.tempo = tempo->value();
        b.genre.reset();
        QCOMPARE(draft(), composer::canonicalBriefText(b));
        QVERIFY(w->switchBranchInteractive("main"));
        QCOMPARE(genre->count(), genres - 1);  // the added entry goes with its brief
        QCOMPARE(shown(*w), kMain);
    }

    void unreadableBriefIsKeptBeforeItIsReplaced() {
        Song s;
        s.make(kMain, kIdea);
        auto w = s.window();
        const std::string damaged = "{\"not\": \"a brief\"}";
        QVERIFY(ws::saveDraft(*w->document()->workspaceService(), "idea", composer::kBriefDraftKey, damaged).ok());
        QVERIFY(w->switchBranchInteractive("idea"));
        QCOMPARE(shown(*w), std::string());
        QVERIFY2(panel(*w)->statusText().contains(QStringLiteral("could not be read")), qPrintable(panel(*w)->statusText()));
        QVERIFY(w->document()->checkpointStage().ok());
        QCOMPARE(stored(*w, "idea"), std::string("unreadable"));  // looking changes nothing
        QVERIFY(s.files("song-brief-unreadable-*").isEmpty());
        type(*w, QStringLiteral("written anew"));
        const QStringList kept = s.files("song-brief-unreadable-*.txt");
        QCOMPARE(kept.size(), 1);
        QCOMPARE(s.textOf(kept.front()).toStdString(), damaged);
        QVERIFY2(panel(*w)->statusText().contains(kept.front()), qPrintable(panel(*w)->statusText()));
        QVERIFY(w->document()->checkpointStage().ok());
        QCOMPARE(stored(*w, "idea"), std::string("written anew"));
    }

    // MG-5019: without a song folder there is no place for a file, so the person is asked, and going back is preset.
    void withoutASongThePersonIsAsked_data() {
        QTest::addColumn<bool>("plan");
        QTest::newRow("plan text") << true;
        QTest::newRow("song brief") << false;
    }
    void withoutASongThePersonIsAsked() {
        QFETCH(bool, plan);
        Song s;
        auto w = s.window(false, true);
        if (plan) typePlan(*w, QStringLiteral("MGL 1\n# my own plan\n"));
        else type(*w, QStringLiteral("a song for the harbour"));
        {
            Answer back(QStringLiteral("Go back"));
            QVERIFY(!w->close());
            QCOMPARE(back.asked, 1);
            QCOMPARE(back.preset, QStringLiteral("Go back"));
            QCOMPARE(back.text, QStringLiteral("Your %1 isn't part of a song. If you close the studio now, it is lost.").arg(plan ? "plan text" : "song brief"));
        }
        if (plan) QCOMPARE(w->mglEditor()->planText(), QStringLiteral("MGL 1\n# my own plan\n"));
        else QCOMPARE(shown(*w), std::string("a song for the harbour"));
        Answer discard(QStringLiteral("Close anyway"));
        QVERIFY(w->close());
        QCOMPARE(discard.asked, 1);
    }

    // MG-5019: nothing typed, typed and deleted again, or a plan that the program put there: closing is as before.
    void withoutATypedTextNothingIsAsked() {
        Song s;
        auto w = s.window(false, true);
        typePlan(*w, QStringLiteral("MGL 1\n"));
        type(*w, QStringLiteral("x"));
        typePlan(*w, {});
        panel(*w)->findChild<QPlainTextEdit*>(QStringLiteral("briefPrompt"))->clear();
        w->mglEditor()->setPlanText(QStringLiteral("MGL 1\n# from the program\n"));
        Answer answer(QStringLiteral("Close anyway"));
        QVERIFY(w->close());
        QCOMPARE(answer.asked, 0);
    }
};

MG_QTEST_MAIN(test_mg4942_brief_follows_branch, TestMg4942BriefFollowsBranch)
#include "test_mg4942_brief_follows_branch.moc"
