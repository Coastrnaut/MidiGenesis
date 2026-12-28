// MG-4362 US7: region locks that cannot be read are never answered with "unlock it". Each message says what works instead, and
// it does work: the entry in the Region locks panel can be removed. Offscreen, real window over a song folder; the AI is scripted.
#include "mg_test_main.h"
#include <QDockWidget>
#include <QListWidget>
#include <QPushButton>
#include <QScopeGuard>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QThread>
#include <QtTest>
#include <atomic>
#include <memory>

#include "ai_song_flow.h"
#include "brief_panel.h"
#include "composer_session.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/qt/credentials.h"
#include "region_lock_panel.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {
const QString kWhy = QStringLiteral("the region locks of this song cannot be read, so nobody can tell what is protected");
const QString kOut = QStringLiteral("Remove them in the Region locks panel, or go back to a version whose locks can be read, then ");
const QString kNotAsked = QStringLiteral("Not asked: the song's region locks can't be read, so nobody can tell what is protected. Nothing was sent. Remove "
                                         "those locks in the Region locks panel, or go back to a version whose locks can be read, then ask again.");
const std::string kNoPlan = "MGL 1\nthis is not a plan\n";

class NoKeys : public qt::CredentialStore {
public:
    std::optional<QString> read(const QString&) const override { return std::nullopt; }
    Result<bool> write(const QString&, const QString&) override { return true; }
    Result<bool> remove(const QString&) override { return false; }
    QString backendName() const override { return "the test store"; }
};

std::string examplePlan() {
    for (const auto& e : mgl::modelExamples())
        if (e.id == "minimal_form") return e.text;
    return {};
}

ai::StructuredResponse answer(const std::string& text) {
    ai::StructuredResponse r;
    r.text = text;
    r.stopReason = ai::StopReason::EndTurn;
    r.usage.inputTokens = 800;
    r.usage.outputTokens = 100;
    r.usage.reported = true;
    return r;
}

// Holds request number `holdAt` back as a full queue does, and asks the last question before it lets it go. kFirstAnswer: the first
// request has left, and its answer comes late.
constexpr int kFirstAnswer = -1;
class Mock : public ai::ScriptedModelProvider {
public:
    Mock(int holdAt, std::vector<ai::StructuredResponse> script)
        : ScriptedModelProvider("scripted-flow-mock", ai::localCompatibleCapabilities(false), std::move(script)), holdAt_(holdAt) {}
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        if (++number_ == holdAt_) hold();
        if (auto f = ai::refusedAtLast(r)) return ai::failedResponse(*this, std::move(*f));
        if (number_ == 1 && holdAt_ == kFirstAnswer) hold();
        return ScriptedModelProvider::send(r);
    }
    std::atomic<bool> waiting{false}, go{false};

private:
    void hold() {
        waiting = true;
        for (int i = 0; i < 2000 && !go; ++i) QThread::msleep(5);
    }
    int holdAt_, number_ = 0;
};

struct Page {
    QTemporaryDir dir;
    std::unique_ptr<MainWindow> w;
    std::shared_ptr<Mock> mock;
    AiSongFlow* flow = nullptr;

    explicit Page(std::shared_ptr<Mock> m) : mock(std::move(m)) {
        MainWindow::Options o;
        o.settingsFile = dir.filePath("settings.ini");
        o.journalPath = dir.filePath("recovery.mgj");
        o.libraryPath = dir.filePath("library.sqlite");
        o.extensionDir = dir.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        o.workspaceDir = dir.filePath("locks.mgworkspace");
        o.credentialStore = std::make_shared<NoKeys>();
        w = std::make_unique<MainWindow>(o);
        w->show();
        const auto song = mgl::compile(*mgl::parseText(examplePlan()).document).composition;
        if (!song || !w->document()->loadSong(*song, "load").ok()) qFatal("the song did not load");
        flow = w->studioShell()->aiSongFlow();
        flow->setProviderSource([this] { return AiSongFlow::Connection{mock, {}, {}}; });
        w->composeWithAi();
        settle();
        composer::SongBrief b;
        b.prompt = "A warm evening song.";
        b.tempo = 96;
        auto* tabs = w->findChild<QDockWidget*>("dockComposer")->findChild<QTabWidget*>("composerTabs");
        for (int i = 0; i < tabs->count(); ++i)
            if (tabs->widget(i)->property("mgTab").toString() == "brief") qobject_cast<BriefPanel*>(tabs->widget(i))->setBrief(b);
    }
    static void settle() {
        for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
    }
    void finish() {
        flow->waitForIdle();
        settle();
    }
    bool change(const std::function<void(Composition&)>& f) {
        return w->document()->apply("locks", [&](Composition& c) { f(c); return okStatus(); });
    }
    bool breakLocks() {
        return change([](Composition& c) { c.metadata[kRegionLocksKey] = "{"; });
    }
    std::size_t events() {
        auto rd = std::move(w->document()->workspaceService()->store().read()).take();
        return rd->events(100000).value().size();
    }
};
}  // namespace

class TestMg4362UnreadableLocks : public QObject {
    Q_OBJECT
private slots:
    void notAsked();
    void notApproved();
    void notStarted();
    void notAskedAgain();
    void aReadableLockIsAsBefore();
};

// Planted fault: 4362-locks-question-says-unlock.
void TestMg4362UnreadableLocks::notAsked() {
    Page p(std::make_shared<Mock>(0, std::vector<ai::StructuredResponse>{answer(examplePlan())}));
    QVERIFY(p.breakLocks());
    QVERIFY(!p.flow->askForPlan());
    QCOMPARE(p.flow->statusText(), kNotAsked);
    QCOMPARE(p.mock->calls(), 0);

    // The way out works.
    auto* panel = p.w->findChild<RegionLockPanel*>();
    QVERIFY(panel);
    auto* list = panel->findChild<QListWidget*>("regionLockList");
    QCOMPARE(list->count(), 1);
    list->setCurrentRow(0);
    panel->findChild<QPushButton*>("regionLockRemove")->click();
    QVERIFY2(regionLocksOf(p.w->document()->comp()).ok(), qPrintable(panel->statusText()));
    QVERIFY2(p.flow->askForPlan(), qPrintable(p.flow->statusText()));
    p.finish();
    QCOMPARE(p.mock->calls(), 1);
}

// Planted fault: 4362-locks-approval-says-unlock.
void TestMg4362UnreadableLocks::notApproved() {
    Page p(std::make_shared<Mock>(0, std::vector<ai::StructuredResponse>{answer(examplePlan())}));
    QVERIFY(p.flow->askForPlan());
    p.finish();
    QCOMPARE(p.flow->step(), composer::AiFlowStep::Review);
    QVERIFY(p.breakLocks());
    QVERIFY(p.w->document()->flushAutosave());
    const auto stored = p.events();
    QVERIFY(!p.flow->approvePlan());
    QCOMPARE(p.flow->statusText(), "Not approved: " + kWhy + ". Nothing was started or sent, and the plan is kept. " + kOut + "approve again.");
    QCOMPARE(p.events(), stored);
    QCOMPARE(p.flow->step(), composer::AiFlowStep::Review);
    QCOMPARE(p.mock->calls(), 1);
}

// Planted fault: 4362-locks-start-says-unlock.
void TestMg4362UnreadableLocks::notStarted() {
    Composition song = *mgl::compile(*mgl::parseText(examplePlan()).document).composition;
    song.metadata[kRegionLocksKey] = "{";
    StudioDocument doc;
    QVERIFY(doc.loadSong(song, "load").ok());
    ComposerSessionService session(&doc);
    const QString refused = "Not started: " + kWhy + ". Nothing was sent. " + kOut + "start again.";
    QVERIFY(!session.startFromBrief({}));
    QCOMPARE(session.statusText(), refused);
    QVERIFY(!session.startFromPlanText(QString::fromStdString(examplePlan()), {}));
    QCOMPARE(session.statusText(), refused);
}

// The first answer is no plan. The locks become unreadable while the answer is under way or while the repair waits for its
// turn (held 2). Planted faults: 4362-locks-repair-says-unlock, 4362-locks-cause-lost.
void TestMg4362UnreadableLocks::notAskedAgain() {
    for (const int held : {kFirstAnswer, 2}) {
        Page p(std::make_shared<Mock>(held, std::vector<ai::StructuredResponse>{answer(kNoPlan), answer(examplePlan())}));
        const auto end = qScopeGuard([&] { p.mock->go = true; });
        QVERIFY(p.flow->askForPlan());
        QTRY_VERIFY_WITH_TIMEOUT(p.mock->waiting.load(), 20000);
        QVERIFY(p.breakLocks());
        p.mock->go = true;
        p.finish();
        const QString text = p.flow->statusText();
        const QString expected = "The model's plan was not valid, and it was not asked again: " + kWhy + ". " + kOut + "ask again. ";
        QVERIFY2(text.startsWith(expected) && text.contains("Show refused plan"), qPrintable(text));
        QVERIFY2(!text.contains("unlock", Qt::CaseInsensitive), qPrintable(text));
        QCOMPARE(p.mock->calls(), 1);
        QVERIFY(p.flow->hasRefusedPlan() && !p.flow->continueOffline());
    }
    // The first request waits, and nothing at all is sent.
    Page p(std::make_shared<Mock>(1, std::vector<ai::StructuredResponse>{answer(examplePlan())}));
    const auto end = qScopeGuard([&] { p.mock->go = true; });
    QVERIFY(p.flow->askForPlan());
    QTRY_VERIFY_WITH_TIMEOUT(p.mock->waiting.load(), 20000);
    QVERIFY(p.breakLocks());
    p.mock->go = true;
    p.finish();
    QCOMPARE(p.flow->statusText(), kNotAsked);
    QCOMPARE(p.mock->calls(), 0);
}

void TestMg4362UnreadableLocks::aReadableLockIsAsBefore() {
    Page p(std::make_shared<Mock>(0, std::vector<ai::StructuredResponse>{answer(examplePlan())}));
    QVERIFY(p.change([](Composition& c) {
        c.tracks[0].name = "SOLO";
        for (auto& n : c.tracks[0].notes) n.velocity = 61;
    }));
    QVERIFY(p.change([](Composition& c) { c.tracks[0].locked = true; }));
    QVERIFY(!p.flow->askForPlan());
    const QString text = p.flow->statusText();
    QVERIFY2(text.startsWith("Not asked: a plan from this brief cannot keep what is locked in this song: ") && text.contains("SOLO") &&
                 text.endsWith("Nothing was sent. Unlock it and ask again, or make the new song in a song folder of its own."),
             qPrintable(text));
}

MG_QTEST_MAIN(test_mg4362_unreadable_locks, TestMg4362UnreadableLocks)
#include "test_mg4362_unreadable_locks.moc"
