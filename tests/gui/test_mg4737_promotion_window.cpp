// MG-4737: the four window actions that promote a draft show what changed in the song since the draft and the newer notes that would go,
// before the person decides: Promote draft (Run controls), Promote candidate, Accept part, and Accept in the A/B panel. Offscreen window on a
// song folder in a temporary directory; no provider.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QDockWidget>
#include <QInputDialog>
#include <QMessageBox>
#include <QPushButton>
#include <QStatusBar>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include <functional>
#include <memory>

#include "../core_standalone/changed_song_fixture.h"
#include "../core_standalone/session_mode_fixture.h"
#include "ab_audition_panel.h"
#include "candidate_decisions_panel.h"
#include "compare_dock.h"
#include "document.h"
#include "mainwindow.h"
#include "session_controls_bar.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using changed_song::Case;

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }

struct Studio {
    QTemporaryDir place;
    std::unique_ptr<MainWindow> window;
    orch::StoredCandidate draft;
    std::uint64_t version = 0;

    // `session`: the draft is the branch of an autonomous session; otherwise a stored candidate.
    Studio(Case which, bool session, int storeAfterMs = 0) {
        MainWindow::Options o;
        o.settingsFile = place.filePath("settings.ini");
        o.journalPath = place.filePath("recovery.mgj");
        o.libraryPath = place.filePath("library.sqlite");
        o.extensionDir = place.filePath("extensions");
        o.autosaveMs = 0;
        if (storeAfterMs) o.autosaveDebounceMs = storeAfterMs;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        o.workspaceDir = place.filePath("song.mgworkspace");
        window = std::make_unique<MainWindow>(o);
        window->show();
        auto& s = song();
        version = changed_song::before(s, which);
        if (session) {
            if (!s.createBranch("draft-auto", ws::BranchKind::Draft, "main", ws::Actor::user()).ok()) throw std::runtime_error("no draft branch");
            changed_song::save(s, "draft-auto", changed_song::draft(which), "the session's bass");
            orch::SessionService sessions(s.store());
            if (!mgtest::createModeSession(sessions, ws::SessionMode::Autonomous, "draft-auto").ok()) throw std::runtime_error("no session");
        } else {
            draft = candidate(which);
        }
        changed_song::after(s, which);
        if (QString why; !window->document()->followCommittedHead(&why)) throw std::runtime_error(why.toStdString());
    }
    ws::WorkspaceService& song() { return *window->document()->workspaceService(); }
    std::string head() { return song().snapshot("main").value().revision.id.str(); }

private:
    // The same draft as a candidate with its record, as an assistant's answer is stored.
    orch::StoredCandidate candidate(Case which) {
        const auto base = song().snapshot("main").value();
        orch::NotePatch patch;
        for (const Note& n : base.envelope.score.tracks[1].notes)
            if (const int bar = base.envelope.score.timeMap.tickToBar(n.start).bar; bar == 2 || bar == 3) patch.modify.push_back({n.id, n.pitch + 5, {}, {}, {}});
        if (changed_song::oldScore(which))
            for (const Note& n : base.envelope.score.tracks[0].notes)
                if (n.pitch >= 79) patch.remove.push_back(n.id);
        const auto checked = orch::checkNotePatch(base.envelope.score, orch::IngestScope::bars("bass_specialist", 3, 4, {"Lead", "Bass"}), patch);
        const auto stored = orch::storeIngestedCandidate(song(), ws::processIdGenerator(), ws::processIdGenerator().next<ws::IdKind::Task>().take(),
                                                         orch::CandidateProvenance{"bass_specialist", "offline", "scripted-fixture", true}, base, checked,
                                                         ws::UtcTime{1700000000000});
        if (!stored.ok()) throw std::runtime_error("candidate: " + stored.error().code + " " + stored.error().message);
        return stored.value();
    }
};

struct Seen {
    QString before, after;
};

// `use` promotes the draft and returns what the person read. One line or several: the words are the same.
void eachCase(bool session, const std::function<Seen(Studio&)>& use) {
    for (const Case which : {Case::Changed, Case::NewerNotes, Case::ChangedBack, Case::Undone, Case::Moved, Case::Unchanged}) {
        Studio studio(which, session);
        const std::string head = studio.head();
        const Seen seen = use(studio);
        QVERIFY2(!seen.before.isEmpty() && !seen.after.isEmpty(), qPrintable(seen.before + " | " + seen.after));
        QVERIFY2(studio.head() != head, qPrintable("not promoted: " + seen.after));
        for (const QString& raw : {seen.before, seen.after}) {
            const std::string text = raw.simplified().toStdString();
            const auto has = [&](const std::string& words) { return text.find(words) != std::string::npos; };
            if (which == Case::Changed) QVERIFY2(has(changed_song::kChords + " " + changed_song::kPlan), text.c_str());
            if (which == Case::Moved) QVERIFY2(has(changed_song::kMoved), text.c_str());  // MG-4967
            if (changed_song::oldScore(which)) QVERIFY2(has(changed_song::newerNotes(studio.version)), text.c_str());
            if (which == Case::Unchanged) QVERIFY2(changed_song::silent(text), text.c_str());
        }
    }
}
SessionControlsBar* runControls(Studio& studio) {
    auto* dock = studio.window->findChild<QDockWidget*>("dockComposer");
    dock->show();
    dock->raise();
    auto* tabs = dock->findChild<QTabWidget*>("composerTabs");
    for (int i = 0; i < tabs->count(); ++i)
        if (tabs->widget(i)->property("mgTab").toString() == "run_controls") tabs->setCurrentIndex(i);
    QCoreApplication::processEvents();
    return studio.window->findChild<SessionControlsBar*>("sessionControlsBar");
}
}  // namespace

class TestMg4737PromotionWindow : public QObject {
    Q_OBJECT
private slots:
    void promoteDraft() {
        eachCase(true, [](Studio& studio) {
            Seen seen;
            auto* bar = runControls(studio);
            if (!bar) return seen;
            // The draft's new bass also makes a place that may sound wrong, which is a question of its own (MG-4704).
            bar->setConfirmer([&](const QString& question) {
                seen.before += question + QLatin1Char('\n');
                return true;
            });
            bar->findChild<QPushButton*>("sessionPromote")->click();
            seen.after = bar->statusText();
            return seen;
        });
    }
    // The session writes to its draft, or the song changes, while the question is open: nothing that was not shown is promoted. A changed
    // draft is refused; a changed main is asked about in its turn (MG-5308), and No keeps it.
    void movedWhileAsked() {
        for (const std::string branch : {"draft-auto", "main"}) {
            Studio studio(Case::Unchanged, true);
            auto* bar = runControls(studio);
            QVERIFY(bar);
            std::string moved;
            QStringList asked;
            bar->setConfirmer([&](const QString& question) {
                asked << question;
                if (asked.size() > 1) return false;
                ws::RevisionEnvelope e = changed_song::head(studio.song(), branch);
                changed_song::addNote(e.score, 0, 6, 2, 84);
                changed_song::save(studio.song(), branch, e, "written meanwhile");
                moved = studio.head();
                return true;
            });
            QVERIFY(!bar->promote());
            QCOMPARE(studio.head(), moved);
            QVERIFY2(asked.size() == (branch == "main" ? 2 : 1), qPrintable(asked.join(QStringLiteral(" | "))));
            const QString words = branch == "main" ? QStringLiteral("because main changed") : QStringLiteral("the draft has changed since the question was shown");
            QVERIFY2(bar->statusText().contains(words), qPrintable(bar->statusText()));
            if (branch == "main") QVERIFY2(asked.last().contains(QStringLiteral("Lead")) && asked.last().contains(QStringLiteral("7")), qPrintable(asked.last()));
            QVERIFY(studio.window->document()->followCommittedHead());
            bar->setConfirmer([](const QString&) { return true; });  // asked again, with the new versions
            QVERIFY2(bar->promote(), qPrintable(bar->statusText()));
            QVERIFY(studio.head() != moved);
        }
    }
    // An edit made just before is stored before the question, so the question is about the song with it.
    void waitingEditIsStoredFirst() {
        Studio studio(Case::Unchanged, true, 2000);
        auto* bar = runControls(studio);
        QVERIFY(bar);
        QVERIFY(studio.window->document()->apply(QStringLiteral("softer"), [](Composition& c) {
            c.tracks[0].notes[0].velocity = 41;
            return okStatus();
        }));
        const auto loudness = [&] { return studio.song().snapshot("main").value().envelope.score.tracks[0].notes[0].velocity; };
        QVERIFY(loudness() != 41);
        int asked = 0;
        bar->setConfirmer([&](const QString&) {
            asked = loudness();
            return true;
        });
        QVERIFY2(bar->promote(), qPrintable(bar->statusText()));
        QCOMPARE(asked, 41);
        QCOMPARE(loudness(), 41);  // the merge keeps it
    }
    // MG-4931: No takes nothing from the draft; edits that were saved for the question stay, and both texts say so.
    void noKeepsTheSavedEdit_data() {
        QTest::addColumn<bool>("session");
        QTest::newRow("run controls") << true;
        QTest::newRow("A/B panel") << false;
    }
    void noKeepsTheSavedEdit() { answerNo(true); }
    void noWithoutWaitingEdits_data() { noKeepsTheSavedEdit_data(); }
    void noWithoutWaitingEdits() { answerNo(false); }
    // MG-4931: Yes, but the song or the draft moved while the question was open: the refusal says that the saved edits stay.
    void refusalAfterTheSaveSaysWhatStays_data() { noKeepsTheSavedEdit_data(); }
    void refusalAfterTheSaveSaysWhatStays() {
        QFETCH(bool, session);
        for (const bool edit : {true, false}) {
            Studio studio(Case::Unchanged, session, 2000);
            auto* bar = session ? runControls(studio) : nullptr;
            auto* dock = session ? nullptr : studio.window->studioShell()->compareDock();
            if (session) QVERIFY(bar);
            else QVERIFY(dock && dock->openCandidate(q(studio.draft.recordHash)));
            if (edit)
                QVERIFY(studio.window->document()->apply(QStringLiteral("softer"), [](Composition& c) {
                    c.tracks[0].notes[0].velocity = 41;
                    return okStatus();
                }));
            std::string moved;
            int asked = 0;
            const auto yes = [&](const QString&) {
                if (++asked > 1) return false;  // MG-5308, MG-5370: the changed song is asked about in its turn
                ws::RevisionEnvelope e = changed_song::head(studio.song());
                changed_song::addNote(e.score, 0, 6, 2, 84);
                changed_song::save(studio.song(), "main", e, "written meanwhile");
                moved = studio.head();
                return true;
            };
            QString answer;
            if (session) {
                bar->setConfirmer(yes);
                QVERIFY(!bar->promote());
                answer = bar->statusText();
            } else {
                dock->setConfirmer(yes);
                dock->abPanel()->requestAccept();
                answer = dock->abPanel()->outcomeText();
            }
            QVERIFY(!moved.empty());
            QCOMPARE(asked, 2);
            QCOMPARE(studio.head(), moved);
            if (edit) QCOMPARE(studio.song().snapshot("main").value().envelope.score.tracks[0].notes[0].velocity, 41);
            QVERIFY2(answer.startsWith("Not ") && answer.contains("Your latest edits stay saved as a version") == edit, qPrintable(answer));
            QVERIFY2(!edit || (!answer.contains("Nothing was changed") && !answer.contains("nothing else was changed")), qPrintable(answer));
        }
    }
    void promoteCandidate() {
        eachCase(false, [](Studio& studio) {
            Seen seen;
            // Two questions: how to promote (the second answer stages it), then whether to accept.
            QTimer answers;
            answers.setInterval(20);
            QObject::connect(&answers, &QTimer::timeout, &answers, [&] {
                auto* open = QApplication::activeModalWidget();
                if (auto* box = qobject_cast<QMessageBox*>(open)) {
                    seen.before = box->text();
                    box->button(QMessageBox::Yes)->click();
                } else if (auto* list = qobject_cast<QInputDialog*>(open)) {
                    list->setTextValue(list->comboBoxItems().last());
                    list->accept();
                } else if (open && open->objectName() == QStringLiteral("promoteDialog")) {  // MG-5379: how to promote is its own window
                    if (auto* stage = open->findChild<QAbstractButton*>(QStringLiteral("promoteIntoBranch"))) stage->click();
                }
            });
            answers.start();
            (void)studio.window->promoteCandidateInteractive(q(studio.draft.record.candidateRevision.str()));
            seen.after = studio.window->statusBar()->currentMessage();
            return seen;
        });
    }
    void acceptPart() {
        eachCase(false, [](Studio& studio) {
            Seen seen;
            auto* panel = studio.window->openCandidateDecisions();
            if (!panel || !panel->selectRow(0)) return seen;
            panel->setBars(3, 4);
            if (panel->previewSelected()) seen.before = panel->detailText();
            seen.after = panel->acceptPreviewed() ? panel->detailText() : panel->statusText();
            return seen;
        });
    }
    void acceptInAbPanel() {
        eachCase(false, [](Studio& studio) {
            Seen seen;
            auto* dock = studio.window->studioShell()->compareDock();
            if (!dock || !dock->openCandidate(q(studio.draft.recordHash))) return seen;
            dock->setConfirmer([&](const QString& question) {
                seen.before = question;
                return true;
            });
            dock->abPanel()->requestAccept();
            seen.after = dock->abPanel()->outcomeText();
            return seen;
        });
    }

private:
    static void answerNo(bool edit) {
        QFETCH(bool, session);
        Studio studio(Case::Unchanged, session, 2000);
        auto* bar = session ? runControls(studio) : nullptr;
        auto* dock = session ? nullptr : studio.window->studioShell()->compareDock();
        if (session) QVERIFY(bar);
        else QVERIFY(dock && dock->openCandidate(q(studio.draft.recordHash)));
        const std::string head = studio.head();
        const Composition song = studio.song().snapshot("main").value().envelope.score;
        const std::size_t versions = studio.song().history("main", 100).value().size();
        if (edit)
            QVERIFY(studio.window->document()->apply(QStringLiteral("softer"), [](Composition& c) {
                c.tracks[0].notes[0].velocity = 41;
                return okStatus();
            }));
        QString question, answer;
        const auto no = [&](const QString& text) {
            question = text;
            return false;
        };
        if (session) {
            bar->setConfirmer(no);
            QVERIFY(!bar->promote());
            answer = bar->statusText();
        } else {
            dock->setConfirmer(no);
            dock->abPanel()->requestAccept();
            answer = dock->abPanel()->outcomeText();
        }
        QVERIFY(!question.isEmpty());
        const Composition now = studio.song().snapshot("main").value().envelope.score;
        for (std::size_t i = 0; i < now.tracks[1].notes.size(); ++i) QCOMPARE(now.tracks[1].notes[i].pitch, song.tracks[1].notes[i].pitch);
        if (!edit) {
            QCOMPARE(studio.head(), head);
            QVERIFY2(!question.contains("Your latest edits"), qPrintable(question));
            QCOMPARE(answer, session ? QStringLiteral("Not promoted; main is unchanged.") : QStringLiteral("Nothing was changed."));
            return;
        }
        QCOMPARE(now.tracks[0].notes[0].velocity, 41);
        QCOMPARE(studio.song().history("main", 100).value().size(), versions + 1);
        QVERIFY2(question.endsWith("Your latest edits were saved in the song before this question. If you answer No, they stay there and "
                                   "nothing is taken from the draft."), qPrintable(question));
        QCOMPARE(answer, QString(session ? "Not promoted. " : "") + "Your latest edits stay saved as a version; nothing else was changed.");
    }
};

MG_QTEST_MAIN(test_mg4737_promotion_window, TestMg4737PromotionWindow)
#include "test_mg4737_promotion_window.moc"
