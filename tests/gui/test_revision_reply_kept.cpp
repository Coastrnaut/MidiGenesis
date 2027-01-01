// MG-4956: the answer to a revision request is stored in the song whether or not its panel, its window or the open song
// still exists; a request whose answer is still awaited isn't sent again from another panel; closing the variant panel
// doesn't wait for the offline generator, but does for a provider's. Stand-ins only: no provider is contacted. Songs are
// made in temporary folders.
#include "mg_test_main.h"
#include <QElapsedTimer>
#include <QSemaphore>
#include <QSignalSpy>
#include <QSpinBox>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QThreadPool>
#include <QtTest>
#include <atomic>
#include <chrono>
#include <map>
#include <memory>
#include <optional>
#include <thread>

#include "../core_standalone/session_mode_fixture.h"
#include "compare_dock.h"
#include "composer_tabs.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/orchestration/revision_request.h"
#include "midigenesis/orchestration/variant_jobs.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "revision_request_panel.h"
#include "studio_shell.h"
#include "variant_generation_panel.h"

using namespace mg;
using namespace mg::gui;

namespace {

constexpr int kLimitMs = 20000;  // a broken build fails instead of hanging

enum class Answer { Good, OutsideTheRegion, Failure };

// A provider's stand-in: it waits until the test lets it answer. It outlives every panel (shared).
struct StandIn {
    QSemaphore entered, go;
    std::atomic<int> sends{0};
};
RevisionRequestPanel::Sender sender(const std::shared_ptr<StandIn>& in, Answer answer) {
    return [in, answer](const orch::RevisionDispatch&) -> Result<orch::RevisionReply> {
        ++in->sends;
        in->entered.release();
        (void)in->go.tryAcquire(1, kLimitMs);
        if (answer == Answer::Failure) return Error{"test.sender", "the stand-in failed"};
        orch::NotePatch p;
        const int bar = answer == Answer::Good ? 0 : 9;  // the request is about bar 1
        p.add = {orch::NoteAdd{"Bass", 47, bar * mgtest::kModeBar + 240, 240, 80}};
        return orch::RevisionReply{orch::roleResultDocument("stand-in", {}, p), 1, std::nullopt};
    };
}

// A song with one candidate; returns the candidate's record hash and its task.
struct Seed {
    QString candidate;
    ws::TaskId task;
};
std::optional<Seed> seed(ws::WorkspaceService& song) {
    auto person = ws::DocumentBridge::attach(song);
    if (!person.ok()) return std::nullopt;
    auto bridge = std::move(person).take();
    if (!bridge.edit(mgtest::modeSong(), "seed").ok()) return std::nullopt;
    orch::SessionService sessions(song.store());
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main");
    if (!sid.ok()) return std::nullopt;
    auto c = mgtest::produceCandidate(song, sessions, sid.value(), "bass@s01", "main");
    if (!c.ok()) return std::nullopt;
    return Seed{QString::fromStdString(c.value().recordHash), c.value().record.task};
}

// One song file, opened like the studio opens it.
struct Song {
    QString path;
    std::unique_ptr<ws::SqliteWorkspaceStore> store;
    std::optional<ws::WorkspaceService> service;
    bool open(const QString& file, bool create) {
        path = file;
        auto s = ws::SqliteWorkspaceStore::open(file.toStdString(), ws::SqliteOptions{});
        if (!s.ok()) return false;
        store = std::move(s).take();
        auto w = create ? ws::WorkspaceService::create(*store, "revision") : ws::WorkspaceService::open(*store);
        if (!w.ok()) return false;
        service.emplace(std::move(w).take());
        return true;
    }
    void close() {
        service.reset();
        store.reset();
    }
};
RevisionRequestPanel::StoreOpener openerOf(const QString& path) {
    return [file = path.toStdString()]() -> Result<std::unique_ptr<ws::WorkspaceStore>> {
        auto s = ws::SqliteWorkspaceStore::open(file, ws::SqliteOptions{});
        if (!s.ok()) return s.error();
        return std::unique_ptr<ws::WorkspaceStore>(std::move(s).take());
    };
}

void ask(RevisionRequestPanel& panel, const Seed& s, const std::shared_ptr<StandIn>& in, Answer answer = Answer::Good) {
    (void)panel.setCandidate(s.candidate);
    panel.setBars(1, 1);
    panel.setTracks({"Bass"});
    panel.setText("make it lead into bar 2");
    panel.setProvider("pp_00000000000000a1", "scripted-mock", true);
    panel.setConsentCheck([](const QString&, const QString&) { return true; });
    panel.setSender(sender(in, answer));
    (void)panel.previewText();  // the line about another model is on screen before the send
}

bool backgroundEnded() { return QThreadPool::globalInstance()->waitForDone(kLimitMs); }

std::vector<orch::RevisionRequestView> requestsOf(ws::WorkspaceService& song, const Seed& s) {
    auto all = orch::revisionRequests(song, s.task);
    return all.ok() ? all.value() : std::vector<orch::RevisionRequestView>{};
}
std::size_t candidatesOf(ws::WorkspaceService& song, const Seed& s) {
    auto all = orch::listCandidates(song, s.task);
    return all.ok() ? all.value().size() : 0;
}

// The one request of the song is stored with one new candidate.
#define ONE_STORED_ANSWER(song, seeded)                                                                        \
    do {                                                                                                       \
        const auto requests = requestsOf(song, seeded);                                                        \
        QCOMPARE(requests.size(), std::size_t(1));                                                             \
        QVERIFY2(requests[0].state == orch::RevisionState::Stored, requests[0].stateText().c_str());           \
        QVERIFY(!requests[0].child.empty());                                                                   \
        QCOMPARE(candidatesOf(song, seeded), std::size_t(2));                                                  \
    } while (false)

class MemoryKeys : public qt::CredentialStore {
public:
    std::map<QString, QString> items;
    std::optional<QString> read(const QString& t) const override {
        auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override {
        items[t] = s;
        return true;
    }
    Result<bool> remove(const QString& t) override { return items.erase(t) > 0; }
    QString backendName() const override { return "memory (test)"; }
};

MainWindow::Options windowOptions(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.credentialStore = std::make_shared<MemoryKeys>();
    o.credentialTarget = "MidiGenesis/test-mg4956-memory";
    return o;
}

RevisionRequestPanel* revisionTab(MainWindow& w) {
    auto* dock = w.studioShell() ? w.studioShell()->compareDock() : nullptr;
    if (!dock) return nullptr;
    w.studioShell()->showCompare();
    for (int i = 0; i < dock->tabs()->count(); ++i)
        if (dock->tabs()->widget(i)->property("mgTab").toString() == QLatin1String("revision")) {
            dock->tabs()->setCurrentIndex(i);
            if (auto* host = qobject_cast<WorkspacePanelHost*>(dock->tabs()->widget(i))) return qobject_cast<RevisionRequestPanel*>(host->ensurePanel());
        }
    return nullptr;
}

// A variant generator that waits until the test lets it go on.
struct HeldGenerator {
    QSemaphore entered, go;
    std::atomic<int> calls{0}, ended{0};
};
orch::VariantGenerator held(const std::shared_ptr<HeldGenerator>& h) {
    return [h](const orch::VariantWork& w) -> Result<orch::VariantProduct> {
        ++h->calls;
        h->entered.release();
        (void)h->go.tryAcquire(1, kLimitMs);
        orch::NotePatch p;
        p.add = {orch::NoteAdd{"Bass", 40 + w.index, 240, 240, 90}};
        orch::VariantProduct out;
        out.roleResult = orch::roleResultDocument("held", {}, p);
        out.tokens = 0;
        ++h->ended;
        return out;
    };
}

}  // namespace

class TestRevisionReplyKept : public QObject {
    Q_OBJECT
private slots:
    void cleanup() { QVERIFY(backgroundEnded()); }

    // US1.1: the panel goes during the send.
    void panelGone() {
        QTemporaryDir dir;
        Song song;
        QVERIFY(song.open(dir.filePath("song.sqlite3"), true));
        const auto s = seed(*song.service);
        QVERIFY(s);
        auto in = std::make_shared<StandIn>();
        auto panel = std::make_unique<RevisionRequestPanel>(*song.service);
        panel->setStoreOpener([&] { return openerOf(song.path); });
        ask(*panel, *s, in);
        QVERIFY2(panel->submit(), qPrintable(panel->statusText()));
        QVERIFY(in->entered.tryAcquire(1, kLimitMs));
        panel.reset();
        QCOMPARE(requestsOf(*song.service, *s).at(0).state, orch::RevisionState::Uncertain);
        in->go.release();
        QVERIFY(backgroundEnded());
        ONE_STORED_ANSWER(*song.service, *s);
        QCOMPARE(in->sends.load(), 1);
    }

    // US1.2: the whole song is closed first.
    void songClosed() {
        QTemporaryDir dir;
        const QString path = dir.filePath("song.sqlite3");
        std::optional<Seed> s;
        auto in = std::make_shared<StandIn>();
        {
            Song song;
            QVERIFY(song.open(path, true));
            s = seed(*song.service);
            QVERIFY(s);
            RevisionRequestPanel panel(*song.service);
            panel.setStoreOpener([&] { return openerOf(path); });
            ask(panel, *s, in);
            QVERIFY2(panel.submit(), qPrintable(panel.statusText()));
            QVERIFY(in->entered.tryAcquire(1, kLimitMs));
        }
        in->go.release();
        QVERIFY(backgroundEnded());
        Song again;
        QVERIFY(again.open(path, false));
        ONE_STORED_ANSWER(*again.service, *s);
    }

    // US1.2 in the real window: the studio hands the Revision tab the way to open the song's store.
    void throughTheStudio() {
        QTemporaryDir dir;
        const QString folder = dir.filePath("song");
        std::optional<Seed> s;
        auto in = std::make_shared<StandIn>();
        {
            MainWindow w(windowOptions(dir));
            QVERIFY(w.document()->attachWorkspace(folder, QStringLiteral("Revision")).ok());
            s = seed(*w.document()->workspaceService());
            QVERIFY(s);
            (void)w.document()->followCommittedHead();
            auto* panel = revisionTab(w);
            QVERIFY(panel);
            ask(*panel, *s, in);
            QVERIFY2(panel->submit(), qPrintable(panel->statusText()));
            QVERIFY(in->entered.tryAcquire(1, kLimitMs));
        }
        in->go.release();
        QVERIFY(backgroundEnded());
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(folder, QStringLiteral("Revision")).ok());
        ONE_STORED_ANSWER(*doc.workspaceService(), *s);
    }

    // US1.3: a failure and a refused answer are stored as such.
    void failedWithoutPanel() {
        for (const Answer a : {Answer::Failure, Answer::OutsideTheRegion}) {
            QTemporaryDir dir;
            Song song;
            QVERIFY(song.open(dir.filePath("song.sqlite3"), true));
            const auto s = seed(*song.service);
            QVERIFY(s);
            auto in = std::make_shared<StandIn>();
            auto panel = std::make_unique<RevisionRequestPanel>(*song.service);
            panel->setStoreOpener([&] { return openerOf(song.path); });
            ask(*panel, *s, in, a);
            QVERIFY2(panel->submit(), qPrintable(panel->statusText()));
            QVERIFY(in->entered.tryAcquire(1, kLimitMs));
            panel.reset();
            in->go.release();
            QVERIFY(backgroundEnded());
            const auto requests = requestsOf(*song.service, *s);
            QCOMPARE(requests.size(), std::size_t(1));
            QVERIFY2(requests[0].state == (a == Answer::Failure ? orch::RevisionState::Failed : orch::RevisionState::Refused),
                     requests[0].stateText().c_str());
            QVERIFY(!requests[0].code.empty());
            QCOMPARE(candidatesOf(*song.service, *s), std::size_t(1));
        }
    }

    // US1.4: an open panel shows the outcome, which is stored once.
    void panelOpen() {
        QTemporaryDir dir;
        Song song;
        QVERIFY(song.open(dir.filePath("song.sqlite3"), true));
        const auto s = seed(*song.service);
        QVERIFY(s);
        auto in = std::make_shared<StandIn>();
        RevisionRequestPanel panel(*song.service);
        panel.setStoreOpener([&] { return openerOf(song.path); });
        ask(panel, *s, in);
        QSignalSpy finished(&panel, &RevisionRequestPanel::revisionFinished);
        in->go.release();
        QVERIFY2(panel.submit(), qPrintable(panel.statusText()));
        QVERIFY(finished.count() > 0 || finished.wait(kLimitMs));
        QVERIFY2(finished.at(0).at(0).toBool(), qPrintable(panel.statusText()));
        ONE_STORED_ANSWER(*song.service, *s);
        const auto request = requestsOf(*song.service, *s).at(0);
        QCOMPARE(panel.lastChild(), QString::fromStdString(request.child));
        QCOMPARE(panel.statusText(), QString::fromStdString(request.stateText()));
        QVERIFY(!panel.busy());
    }

    // US1.5: the song's file can't be opened a second time.
    void panelStoresItself() {
        QTemporaryDir dir;
        Song song;
        QVERIFY(song.open(dir.filePath("song.sqlite3"), true));
        const auto s = seed(*song.service);
        QVERIFY(s);
        auto in = std::make_shared<StandIn>();
        RevisionRequestPanel panel(*song.service);
        panel.setStoreOpener([]() -> RevisionRequestPanel::StoreOpener {
            return []() -> Result<std::unique_ptr<ws::WorkspaceStore>> { return Error{"test.store", "the file can't be opened"}; };
        });
        ask(panel, *s, in);
        QSignalSpy finished(&panel, &RevisionRequestPanel::revisionFinished);
        in->go.release();
        QVERIFY2(panel.submit(), qPrintable(panel.statusText()));
        QVERIFY(finished.count() > 0 || finished.wait(kLimitMs));
        QVERIFY2(finished.at(0).at(0).toBool(), qPrintable(panel.statusText()));
        ONE_STORED_ANSWER(*song.service, *s);
    }

    // US2: a second panel doesn't send the running request again and asks nothing.
    void notSentTwice() {
        QTemporaryDir dir;
        Song song;
        QVERIFY(song.open(dir.filePath("song.sqlite3"), true));
        const auto s = seed(*song.service);
        QVERIFY(s);
        auto in = std::make_shared<StandIn>();
        auto first = std::make_unique<RevisionRequestPanel>(*song.service);
        first->setStoreOpener([&] { return openerOf(song.path); });
        ask(*first, *s, in);
        QVERIFY2(first->submit(), qPrintable(first->statusText()));
        QVERIFY(in->entered.tryAcquire(1, kLimitMs));
        first.reset();
        const QString request = QString::fromStdString(requestsOf(*song.service, *s).at(0).id);

        RevisionRequestPanel second(*song.service);
        second.setStoreOpener([&] { return openerOf(song.path); });
        ask(second, *s, in);
        int questions = 0;
        second.setChargeAcknowledgement([&questions](const QString&) {
            ++questions;
            return true;
        });
        const bool again = second.resend(request);
        const QString said = second.statusText();
        in->go.release(2);  // a wrong second send ends too
        QVERIFY(backgroundEnded());
        QVERIFY(!again);
        QCOMPARE(questions, 0);
        QCOMPARE(in->sends.load(), 1);
        QVERIFY2(said.contains("is being sent"), qPrintable(said));

        // After the end the request reads "stored" and isn't awaited any longer.
        QVERIFY(second.setCandidate(s->candidate));
        QVERIFY2(second.requestLines().join('\n').contains("stored"), qPrintable(second.requestLines().join('\n')));
        QVERIFY(!second.resend(request));
        QVERIFY2(!second.statusText().contains("is being sent"), qPrintable(second.statusText()));
        QCOMPARE(in->sends.load(), 1);
        ONE_STORED_ANSWER(*song.service, *s);
    }

    // US3: closing doesn't wait for the offline generator; its variant can be made later.
    void variantPanelCloses() {
        QTemporaryDir dir;
        Song song;
        QVERIFY(song.open(dir.filePath("song.sqlite3"), true));
        const auto s = seed(*song.service);
        QVERIFY(s);
        orch::SessionService sessions(song.service->store());
        orch::VariantJobService jobs(*song.service, sessions);
        auto h = std::make_shared<HeldGenerator>();
        auto panel = std::make_unique<VariantGenerationPanel>(jobs);
        panel->setEngine("native", "offline", "native", false, 0, held(h));
        panel->setTask(s->task, "bass, intro, bars 1-4", {"Bass"});
        panel->findChild<QSpinBox*>("variantCount")->setValue(2);
        QVERIFY2(panel->generate(), qPrintable(panel->statusText()));
        QVERIFY2(h->entered.tryAcquire(1, kLimitMs), qPrintable(panel->statusText()));
        QElapsedTimer t;
        t.start();
        panel.reset();
        const qint64 took = t.elapsed();
        h->go.release(8);
        QVERIFY(backgroundEnded());
        QVERIFY2(took < 1000, qPrintable(QString::number(took)));
        QCOMPARE(h->calls.load(), 1);

        VariantGenerationPanel later(jobs);
        later.setEngine("native", "offline", "native", false, 0, held(h));
        later.setTask(s->task, "bass, intro, bars 1-4", {"Bass"});
        QCOMPARE(later.jobCount(), 1);
        QVERIFY2(later.rowText(0, 2).contains("interrupted"), qPrintable(later.rowText(0, 2)));
        QVERIFY2(later.continueJob(), qPrintable(later.statusText()));
        QTRY_VERIFY_WITH_TIMEOUT(!later.busy(), kLimitMs);
        QCOMPARE(h->calls.load(), 3);
        QVERIFY2(later.rowText(0, 2).contains("stored"), qPrintable(later.rowText(0, 2)));
    }

    // FR-008: a provider's generator is waited for.
    void providerVariantIsWaitedFor() {
        QTemporaryDir dir;
        Song song;
        QVERIFY(song.open(dir.filePath("song.sqlite3"), true));
        const auto s = seed(*song.service);
        QVERIFY(s);
        orch::SessionService sessions(song.service->store());
        orch::VariantJobService jobs(*song.service, sessions);
        auto h = std::make_shared<HeldGenerator>();
        auto panel = std::make_unique<VariantGenerationPanel>(jobs);
        panel->setEngine("mock:claude", "pp_0011223344556677", "mock-model", true, 100, held(h));
        panel->setTask(s->task, "bass, intro, bars 1-4", {"Bass"});
        panel->findChild<QSpinBox*>("variantCount")->setValue(1);
        panel->findChild<QSpinBox*>("variantMaxRequests")->setValue(1);  // 0 allows no provider request (MG-457)
        QVERIFY2(panel->generate(), qPrintable(panel->statusText()));
        QVERIFY2(h->entered.tryAcquire(1, kLimitMs), qPrintable(panel->statusText()));
        std::thread later([h] {
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
            h->go.release();
        });
        panel.reset();
        const int ended = h->ended.load();
        later.join();
        QCOMPARE(ended, 1);
    }
};

MG_QTEST_MAIN(test_revision_reply_kept, TestRevisionReplyKept)
#include "test_revision_reply_kept.moc"
