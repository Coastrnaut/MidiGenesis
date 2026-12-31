// MG-5308: Promote draft in the real window with a main that another writer changed after the window last showed it. The changed
// places are named and asked first (No is the default); a yes counts only for that version of main. The other writer is a second
// bridge on the same song. Offscreen, songs of the test; no model, no network.
#include "mg_test_main.h"
#include <QApplication>
#include <QMessageBox>
#include <QPointer>
#include <QPushButton>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QDockWidget>
#include <QtTest>
#include <algorithm>
#include <functional>
#include <memory>

#include "../core_standalone/session_mode_fixture.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/selective_merge.h"
#include "session_controls_bar.h"

using namespace mg;
using namespace mg::gui;

namespace {

const QString kChanged = QStringLiteral("Main changed since this window last showed it");

// The other writer (or the session) stores a version of `branch`.
bool stores(ws::WorkspaceService& song, const char* branch, const std::function<void(Composition&)>& change) {
    auto b = ws::DocumentBridge::attach(song, branch);
    if (!b.ok()) return false;
    Composition c = b->score();
    change(c);
    return b->edit(c, "another writer").ok();
}
bool setPitch(ws::WorkspaceService& song, const char* branch, int note, int pitch) {
    return stores(song, branch, [&](Composition& c) { c.tracks[0].notes[note].pitch = pitch; });
}
int pitchIn(ws::WorkspaceService& song, const char* branch, int note) { return song.snapshot(branch)->envelope.score.tracks[0].notes[note].pitch; }
std::string tokenOf(ws::WorkspaceService& song, const char* branch) { return song.snapshot(branch)->token.str(); }

// The window with a song (one bass note a bar, 20 bars) and a session's draft that changed the note of bar 3.
struct Studio {
    QTemporaryDir d;
    std::unique_ptr<MainWindow> w;
    ws::WorkspaceService* song = nullptr;
    SessionControlsBar* bar = nullptr;
    QPushButton* promote = nullptr;
    QStringList asked;  // every question of Promote draft, when `answer` is used

    bool start() {
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.autosaveDebounceMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        o.workspaceDir = d.filePath("song.mgworkspace");
        w = std::make_unique<MainWindow>(o);
        w->show();
        if (!QTest::qWaitForWindowExposed(w.get())) return false;
        w->document()->setComposition(mgtest::modeSong(), QStringLiteral("song"));
        if (!w->document()->flushAutosave()) return false;
        song = w->document()->workspaceService();
        if (!song || !song->createBranch("draft-auto", ws::BranchKind::Draft, "main", ws::Actor::user()).ok()) return false;
        orch::SessionService sessions(song->store());
        if (!mgtest::createModeSession(sessions, ws::SessionMode::Autonomous, "draft-auto").ok()) return false;
        if (!setPitch(*song, "draft-auto", 2, 50)) return false;
        auto* dock = w->findChild<QDockWidget*>("dockComposer");
        if (!dock) return false;
        dock->show();
        dock->raise();
        auto* tabs = dock->findChild<QTabWidget*>("composerTabs");
        for (int i = 0; tabs && i < tabs->count(); ++i)
            if (tabs->widget(i)->property("mgTab").toString() == QLatin1String("run_controls")) tabs->setCurrentIndex(i);
        QCoreApplication::processEvents();
        bar = w->findChild<SessionControlsBar*>("sessionControlsBar");
        promote = bar ? bar->findChild<QPushButton*>("sessionPromote") : nullptr;
        return promote && promote->isEnabled();
    }
    // Answers yes to all but the changed main, which `answer` decides.
    void answer(std::function<bool(const QString&)> answer) {
        bar->setConfirmer([this, answer = std::move(answer)](const QString& q) {
            asked << q;
            return q.startsWith(kChanged) ? answer(q) : true;
        });
    }
    QStringList aboutMain() const { return asked.filter(kChanged); }
};

ws::RevisionEnvelope envelopeOf(const Composition& c) { return ws::envelopeFromScore(c).take(); }

}  // namespace

class TestMg5308ChangedMain : public QObject {
    Q_OBJECT
private slots:
    // Story 1: the place is named before anything is stored; a yes keeps both changes.
    void namesTheChangeAndMerges() {
        Studio s;
        QVERIFY(s.start());
        QVERIFY(setPitch(*s.song, "main", 7, 47));
        const std::string theirs = tokenOf(*s.song, "main");
        std::string whenAsked;
        s.answer([&](const QString&) {
            whenAsked = tokenOf(*s.song, "main");
            return true;
        });
        s.promote->click();
        QCOMPARE(s.aboutMain().size(), 1);
        QVERIFY2(s.aboutMain()[0].contains("(Bass) bar 8, 1 change"), qPrintable(s.aboutMain()[0]));
        QCOMPARE(whenAsked, theirs);
        QVERIFY2(s.bar->statusText().startsWith("Promoted: "), qPrintable(s.bar->statusText()));
        QCOMPARE(pitchIn(*s.song, "main", 7), 47);
        QCOMPARE(pitchIn(*s.song, "main", 2), 50);
        QCOMPARE(s.w->document()->comp().tracks[0].notes[7].pitch, 47);
    }

    // Story 1 with the studio's own box: No is the default and Escape; nothing is stored, and the window shows the new main, so the
    // next press doesn't ask about it.
    void noKeepsMain() {
        Studio s;
        QVERIFY(s.start());
        QVERIFY(setPitch(*s.song, "main", 7, 47));
        const std::string mainWas = tokenOf(*s.song, "main"), draftWas = tokenOf(*s.song, "draft-auto");
        const auto versions = s.song->history("main", 1000)->size();
        QStringList texts;
        QList<bool> noIsDefault;
        QTimer t;
        QPointer<QMessageBox> pressed;  // Escape once: on macOS QMessageBox answers it with animateClick, which a second press restarts
        connect(&t, &QTimer::timeout, this, [&] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box || box == pressed) return;
            texts << box->text();
            noIsDefault << (box->defaultButton() == box->button(QMessageBox::No));
            if (texts.size() == 1) {
                box->button(QMessageBox::Yes)->click();
            } else {
                pressed = box;
                QTest::keyClick(box, Qt::Key_Escape);
            }
        });
        t.start(50);
        s.promote->click();
        t.stop();
        QCOMPARE(texts.size(), 2);
        QVERIFY2(texts[1].startsWith(kChanged) && texts[1].contains("(Bass) bar 8, 1 change"), qPrintable(texts[1]));
        QVERIFY(noIsDefault[1]);
        QCOMPARE(tokenOf(*s.song, "main"), mainWas);
        QCOMPARE(tokenOf(*s.song, "draft-auto"), draftWas);
        QCOMPARE(s.song->history("main", 1000)->size(), versions);
        QCOMPARE(s.bar->statusText(), QStringLiteral("Not promoted: you said no because main changed. Nothing was promoted. The window shows the new main now."));
        QCOMPARE(s.w->document()->comp().tracks[0].notes[7].pitch, 47);
        s.answer([](const QString&) { return false; });
        s.promote->click();
        QCOMPARE(s.aboutMain().size(), 0);
        QVERIFY2(s.bar->statusText().startsWith("Promoted: "), qPrintable(s.bar->statusText()));
    }

    // The window shows the draft: the main it showed before counts, and after a promotion the main that this one made.
    void windowOnTheDraft() {
        Studio s;
        QVERIFY(s.start());
        QVERIFY(s.w->document()->switchBranch(QStringLiteral("draft-auto")));
        QVERIFY(setPitch(*s.song, "main", 7, 47));
        bool yes = false;
        s.answer([&](const QString&) { return yes; });
        const std::string mainWas = tokenOf(*s.song, "main");
        s.promote->click();
        QCOMPARE(s.aboutMain().size(), 1);
        QCOMPARE(tokenOf(*s.song, "main"), mainWas);
        QCOMPARE(s.bar->statusText(), QStringLiteral("Not promoted: you said no because main changed. Nothing was promoted."));  // the new main isn't shown
        yes = true;
        s.promote->click();
        QCOMPARE(s.aboutMain().size(), 2);
        QVERIFY2(s.bar->statusText().startsWith("Promoted: "), qPrintable(s.bar->statusText()));
        QVERIFY(setPitch(*s.song, "draft-auto", 10, 51));
        s.promote->click();
        QCOMPARE(s.aboutMain().size(), 2);
        QCOMPARE(pitchIn(*s.song, "main", 10), 51);
        QCOMPARE(pitchIn(*s.song, "main", 7), 47);
    }

    // Story 2: main changes again while the question is open. The yes doesn't count for it: asked again, with the newer place only.
    void mainChangesWhileAsked() {
        Studio s;
        QVERIFY(s.start());
        QVERIFY(setPitch(*s.song, "main", 7, 47));
        std::string theirs, whenAsked;
        bool stored = false;
        s.answer([&](const QString&) {
            if (s.aboutMain().size() == 1) {
                stored = setPitch(*s.song, "main", 9, 48);
                theirs = tokenOf(*s.song, "main");
            } else {
                whenAsked = tokenOf(*s.song, "main");
            }
            return true;
        });
        s.promote->click();
        QVERIFY(stored);
        QCOMPARE(s.aboutMain().size(), 2);
        QCOMPARE(whenAsked, theirs);  // nothing was stored in between
        QVERIFY2(s.aboutMain()[1].contains("(Bass) bar 10, 1 change") && !s.aboutMain()[1].contains("bar 8"), qPrintable(s.aboutMain()[1]));
        QVERIFY2(s.bar->statusText().startsWith("Promoted: "), qPrintable(s.bar->statusText()));
        QCOMPARE(pitchIn(*s.song, "main", 7), 47);
        QCOMPARE(pitchIn(*s.song, "main", 9), 48);
        QCOMPARE(pitchIn(*s.song, "main", 2), 50);
    }

    // Story 2: main changes while the places that may sound wrong are asked. The change is asked, then the places again.
    void mainChangesDuringThePlaces() {
        Studio s;
        QVERIFY(s.start());
        QVERIFY(stores(*s.song, "draft-auto", [](Composition& c) {  // parallel fifths over the bass
            Track t;
            t.id = c.allocateId();
            t.name = "Fifths";
            t.channel = 1;
            for (Note n : c.tracks[0].notes) {
                n.id = c.allocateId();
                n.pitch += 7;
                t.notes.push_back(n);
            }
            c.tracks.push_back(t);
        }));
        QStringList order;
        bool stored = false;
        s.bar->setConfirmer([&](const QString& q) {
            order << (q.startsWith(kChanged) ? "main" : q.contains("may sound wrong") ? "places" : "first");
            if (order.size() == 2) stored = stores(*s.song, "main", [](Composition& c) { c.title = "Another title"; });
            if (order.size() == 3 && !q.contains("the title")) order << "without the title";
            return true;
        });
        s.promote->click();
        QVERIFY(stored);
        QCOMPARE(order, (QStringList{"first", "places", "main", "places"}));
        QVERIFY2(s.bar->statusText().startsWith("Promoted: "), qPrintable(s.bar->statusText()));
        const auto main = s.song->snapshot("main");
        QCOMPARE(main->envelope.score.title, std::string("Another title"));
        QCOMPARE(main->envelope.score.tracks.size(), std::size_t{2});
    }

    // Story 3: main has new versions, but its content is as the window shows it: no question.
    void sameContentAsksNothing() {
        Studio s;
        QVERIFY(s.start());
        const int was = pitchIn(*s.song, "main", 7);
        QVERIFY(setPitch(*s.song, "main", 7, was + 3));
        QVERIFY(setPitch(*s.song, "main", 7, was));
        s.answer([](const QString&) { return false; });
        s.promote->click();
        QCOMPARE(s.aboutMain().size(), 0);
        QVERIFY2(s.bar->statusText().startsWith("Promoted: "), qPrintable(s.bar->statusText()));
    }

    // The question itself: at most 12 places and the number of the others; a change that can't be named.
    void longListAndNoName() {
        Studio s;
        QVERIFY(s.start());
        s.answer([](const QString&) { return true; });
        QStringList places;
        for (int i = 1; i <= 14; ++i) places << QStringLiteral("place %1.").arg(i);
        QVERIFY(s.bar->askMainChanged(places));
        QVERIFY2(s.asked[0].contains("place 12.") && !s.asked[0].contains("place 13.") && s.asked[0].contains("and 2 more"), qPrintable(s.asked[0]));
        QVERIFY(s.bar->askMainChanged({}));
        QVERIFY2(s.asked[1].contains("What changed can't be named"), qPrintable(s.asked[1]));
    }

    // The list of the changed places, in plain words.
    void placesInWords() {
        Composition a = mgtest::modeSong();
        a.chords.push_back({0, mgtest::kModeBar, "Em", "i", 4, {4, 7, 11}});
        QCOMPARE(ws::changedPlaces(envelopeOf(a), envelopeOf(a)).size(), std::size_t{0});
        Composition b = a;
        b.tracks[0].notes[2].pitch = 60;
        b.tracks[0].notes[4].pitch = 60;
        b.tracks[0].locked = true;
        b.tracks[0].program = 38;
        Track pad;
        pad.id = b.allocateId();
        pad.name = "Pad";
        pad.channel = 2;
        b.tracks.push_back(pad);
        b.chords[0].symbol = "Em7";
        b.sections[1].energy = 0.9;
        b.title = "Other";
        b.timeMap.setTempo(0, 97.0);
        const std::string bass = "track " + std::to_string(b.tracks[0].id) + " (Bass)";
        const std::vector<std::string> expected{bass + " bars 3-5, 2 changes",
                                                bass + ": its settings",
                                                "track " + std::to_string(pad.id) + " (Pad): added",
                                                "the chord in bar 1",
                                                "the section at bar 5",
                                                "the lock of " + bass,
                                                "the tempo",
                                                "the title"};
        const auto got = ws::changedPlaces(envelopeOf(a), envelopeOf(b));
        QString all;
        for (const auto& t : got) all += QString::fromStdString(t) + "\n";
        QVERIFY2(got == expected, qPrintable(all));
        const auto back = ws::changedPlaces(envelopeOf(b), envelopeOf(a));
        QVERIFY(std::find(back.begin(), back.end(), "track " + std::to_string(pad.id) + " (Pad): removed") != back.end());
        Composition c = a;  // the same note with another number: nothing a person would know by a name
        c.tracks[0].notes[2].id = c.allocateId();
        QCOMPARE(ws::changedPlaces(envelopeOf(a), envelopeOf(c)), (std::vector<std::string>{"other details of the song"}));
    }
};

MG_QTEST_MAIN(test_mg5308_changed_main, TestMg5308ChangedMain)
#include "test_mg5308_changed_main.moc"
