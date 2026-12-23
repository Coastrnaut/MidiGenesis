// MG-4148, the person's way: an offscreen Studio 2.0 window over a real song folder with a violin melody (D4 to D5). The person
// selects its notes, opens the action and uses the offline engine; nothing is sent.
//   violinLower      Regenerate, Register "Lower": the preview shows a change, the candidate is stored, and every note of it
//                    can be played by a violin (G3 and up)
//   refusedSaysWhy   Revise down an octave: the status line and the preview say why it is refused; the button stays off
#include "mg_test_main.h"
#include <QComboBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QtTest>
#include <algorithm>
#include <memory>

#include "../core_standalone/tuned_answer_fixture.h"
#include "context_action_dialog.h"
#include "context_ai_actions.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/qt/providersettings.h"
#include "pianoroll_raster.h"  // LayeredRollWidget
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;
using tuned::kModeBar;

namespace {

class EmptyStore : public qt::CredentialStore {  // no key, so no connection
public:
    std::optional<QString> read(const QString&) const override { return std::nullopt; }
    Result<bool> write(const QString&, const QString&) override { return true; }
    Result<bool> remove(const QString&) override { return false; }
    QString backendName() const override { return "memory (test)"; }
};

Composition violinSong() {
    Composition c = mgtest::modeSong();
    Track t;
    t.id = c.allocateId();
    t.name = "Violin";
    t.role = TrackRole::Strings;
    t.program = 40;
    const int line[] = {62, 65, 69, 74};
    for (int i = 0; i < 80; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * kModeBar / 4;
        n.duration = kModeBar / 4;
        n.pitch = line[i % 4];
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

struct Studio {
    QTemporaryDir dir;
    std::unique_ptr<MainWindow> w;
    Studio() {
        MainWindow::Options o;
        o.settingsFile = dir.filePath("settings.ini");
        o.journalPath = dir.filePath("recovery.mgj");
        o.libraryPath = dir.filePath("library.sqlite");
        o.extensionDir = dir.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        o.workspaceDir = dir.filePath("violin.mgworkspace");
        o.credentialStore = std::make_shared<EmptyStore>();
        w = std::make_unique<MainWindow>(o);
        w->show();
        w->document()->setComposition(violinSong(), QStringLiteral("seed"));
        QString why;
        if (!w->document()->flushAutosave(&why)) qWarning() << why;
    }
    ws::WorkspaceService* song() const { return w->document()->workspaceService(); }
    // Selects the violin notes of bars 5 to 8 and opens the action on them.
    ContextActionDialog* open(ContextActionKind kind) const {
        auto* acts = w->findChild<ContextAiActions*>("contextAiActions");
        std::vector<StableId> notes;
        for (const auto& t : song()->snapshot("main").value().envelope.score.tracks)
            if (t.name == "Violin")
                for (const auto& n : t.notes)
                    if (n.start >= 4 * kModeBar && n.start < 8 * kModeBar) notes.push_back(n.id);
        if (!acts || notes.size() != 16 || !w->studioShell()->selection().setNotes(notes)) return nullptr;
        return acts->openAction(w->studioShell()->layeredRoll(), kind, ContextTargetKind::Selection);
    }
};

}  // namespace

class TestMg4148SteeringRange : public QObject {
    Q_OBJECT
private slots:
    void violinLower() {
        Studio s;
        ContextActionDialog* dlg = s.open(ContextActionKind::Regenerate);
        QVERIFY(dlg);
        dlg->findChild<QComboBox*>("contextActionRegister")->setCurrentText(QStringLiteral("Lower"));
        auto* create = dlg->findChild<QPushButton*>("contextActionCreate");
        for (int seed = 1; seed <= 5; ++seed) {
            dlg->findChild<QSpinBox*>("contextActionSeed")->setValue(seed);
            QVERIFY2(!dlg->previewText().contains(QStringLiteral("refused")) && dlg->previewText().contains(QStringLiteral("Asked for: lower register")),
                     qPrintable(dlg->previewText()));
            QVERIFY2(create->isEnabled() && dlg->statusText().contains(QStringLiteral("Preview ready")), qPrintable(dlg->statusText()));
        }
        QVERIFY2(dlg->createCandidates(), qPrintable(dlg->statusText()));

        // The person approves it: the violin of the song changed and stays playable.
        SessionService sessions(s.song()->store());
        auto inbox = buildApprovalInbox(*s.song(), sessions);
        QVERIFY(inbox.ok());
        const InboxItem* item = nullptr;
        for (const auto& i : inbox.value().items)
            if (i.kind == InboxItemKind::Patch) item = &i;
        QVERIFY(item);
        ApprovalInboxActions approvals(*s.song(), sessions);
        auto decided = approvals.decide(*item, DecisionChoice::Approve, TaskActor::user(), "good");
        QVERIFY2(decided.ok(), decided.ok() ? "" : decided.error().message.c_str());
        const Composition now = s.song()->snapshot("main").value().envelope.score;
        const auto violin = std::find_if(now.tracks.begin(), now.tracks.end(), [](const Track& t) { return t.name == "Violin"; });
        QVERIFY(violin != now.tracks.end());
        QVERIFY(violin->notes != violinSong().tracks[1].notes);
        for (const auto& n : violin->notes) QVERIFY2(n.pitch >= 55 && n.pitch <= 103, qPrintable(QString::number(n.pitch)));
    }

    void refusedSaysWhy() {
        Studio s;
        ContextActionDialog* dlg = s.open(ContextActionKind::Revise);
        QVERIFY(dlg);
        auto* create = dlg->findChild<QPushButton*>("contextActionCreate");
        QVERIFY(create->isEnabled());
        dlg->findChild<QSpinBox*>("contextActionAmount")->setValue(-12);  // D4 becomes D3; the lowest violin note is G3
        QVERIFY(!create->isEnabled());
        QVERIFY2(dlg->statusText().startsWith(QStringLiteral("Refused: Violin, bar 5, beat 1")) && dlg->statusText().contains(QStringLiteral("outside violin G3")),
                 qPrintable(dlg->statusText()));
        QVERIFY2(!dlg->statusText().contains(QStringLiteral("Nothing would change")), qPrintable(dlg->statusText()));
        QVERIFY2(dlg->previewText().contains(QStringLiteral("outside violin G3")), qPrintable(dlg->previewText()));
        // A step up is a change again.
        dlg->findChild<QSpinBox*>("contextActionAmount")->setValue(1);
        QVERIFY(create->isEnabled());
    }
};

MG_QTEST_MAIN(test_mg4148_steering_range, TestMg4148SteeringRange)
#include "test_mg4148_steering_range.moc"
