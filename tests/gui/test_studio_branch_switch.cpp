// MG-382 branch switch in the studio on real temporary workspaces (SQLite files). The pending debounced edit is stored on
// the leaving branch before the switch; drafts stay with their branch; a refused save refuses the switch and keeps the
// active branch; work prepared for one branch (composer session / assistant candidate, approval with an origin) is
// refused on another branch even when both heads are the same version, with nothing written; a read-only second window
// can switch without writing; the window's Switch branch command has a shortcut and the active branch is shown as text.
// No provider exists in these tests.
#include "mg_test_main.h"
#include <QAction>
#include <QCryptographicHash>
#include <QFile>
#include <QLabel>
#include <QTemporaryDir>
#include <QtTest>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/timeline/selection.h"
#include "midigenesis/timeline/selection_carry.h"
#include "midigenesis/workspace/autosave.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "midigenesis/workspace_qt/project_lock.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition seed(int offset = 0) {
    Composition c;
    c.title = "Switch";
    for (int k = 0; k < 2; ++k) {
        Track t;
        t.id = c.allocateId();
        t.name = k == 0 ? "Lead" : "Bass";
        t.role = k == 0 ? TrackRole::Lead : TrackRole::Bass;
        t.channel = static_cast<std::uint8_t>(k);
        for (int i = 0; i < 4; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = i * 480;
            n.duration = 480;
            n.pitch = static_cast<std::uint8_t>(60 - 24 * k + i + offset);
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    return c;
}
std::string canon(const Composition& c) { return toJson(c).dump(); }
QByteArray fileHash(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256);
}
std::size_t versions(StudioDocument& d) {
    auto g = d.workspaceService()->graph();
    return g.ok() ? g->size() : 0;
}
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    return o;
}
}  // namespace

class TestStudioBranchSwitch : public QObject {
    Q_OBJECT
private slots:
    void roundTripAndDrafts();
    void pendingEditStaysOnLeavingBranch();
    void refusedSaveRefusesSwitch();
    void crossBranchApprovalsRefused();
    void readOnlyWindowSwitchesWithoutWriting();
    void selectionCarried();
    void windowCommandAndBadge();
};

// US1 + US4: heads, undo and drafts belong to their branch.
void TestStudioBranchSwitch::roundTripAndDrafts() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
    doc.setComposition(seed(), "seed");
    QVERIFY(doc.workspaceService()->createBranch("Darker chorus", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
    QCOMPARE(doc.activeBranch(), QStringLiteral("main"));
    QVERIFY(doc.branchNames().contains(QStringLiteral("Darker chorus")));
    QVERIFY(doc.setDraftDirty("mgl.source", "MAIN DRAFT").ok());
    const std::string mainScore = canon(doc.comp());
    const QString mainToken = doc.revisionToken();

    QString why;
    QVERIFY2(doc.switchBranch("Darker chorus", nullptr, &why), qPrintable(why));
    QCOMPARE(doc.activeBranch(), QStringLiteral("Darker chorus"));
    QVERIFY(!doc.draft("mgl.source").has_value() || *doc.draft("mgl.source") != QStringLiteral("MAIN DRAFT"));
    QVERIFY(!doc.canUndo());  // a new branch starts with empty stacks
    QVERIFY(doc.apply("alt edit", [](Composition& c) { c.tracks[0].notes[0].pitch = 72; return okStatus(); }));
    QVERIFY(doc.canUndo());
    QVERIFY(doc.setDraftDirty("mgl.source", "ALT DRAFT").ok());

    QVERIFY(doc.switchBranch("main", nullptr, &why));
    QCOMPARE(canon(doc.comp()), mainScore);  // main untouched by work on the alternative
    QCOMPARE(doc.revisionToken(), mainToken);
    QCOMPARE(doc.draft("mgl.source").value_or(QString()), QStringLiteral("MAIN DRAFT"));
    QVERIFY(doc.switchBranch("Darker chorus", nullptr, &why));
    QCOMPARE(doc.draft("mgl.source").value_or(QString()), QStringLiteral("ALT DRAFT"));
    QCOMPARE(int(doc.comp().tracks[0].notes[0].pitch), 72);

    // Refusals keep the active branch.
    QVERIFY(!doc.switchBranch("no such branch", nullptr, &why));
    QCOMPARE(doc.lastErrorCode(), QStringLiteral("ws.switch.unknown"));
    QCOMPARE(doc.activeBranch(), QStringLiteral("Darker chorus"));
    QVERIFY(doc.switchBranch("Darker chorus", nullptr, &why));  // no-op
}

// US4/AC1: a pending debounced edit is stored on the branch it was made on.
void TestStudioBranchSwitch::pendingEditStaysOnLeavingBranch() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
    doc.setComposition(seed(), "seed");
    QVERIFY(doc.workspaceService()->createBranch("alt", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
    QVERIFY(doc.setAutosaveOptions(ws::AutosaveOptions{500, 2000}).ok());
    QVERIFY(doc.apply("pending", [](Composition& c) { c.tracks[1].notes[1].pitch = 30; return okStatus(); }));
    QVERIFY(doc.hasPendingEdits());
    const std::string altBefore = canon(doc.workspaceService()->snapshot("alt")->envelope.score);
    QString why;
    QVERIFY2(doc.switchBranch("alt", nullptr, &why), qPrintable(why));
    QVERIFY(!doc.hasPendingEdits());
    QCOMPARE(int(doc.workspaceService()->snapshot("main")->envelope.score.tracks[1].notes[1].pitch), 30);
    QCOMPARE(canon(doc.workspaceService()->snapshot("alt")->envelope.score), altBefore);
    QCOMPARE(canon(doc.comp()), altBefore);
}

// US4/AC2: when the pending edit cannot be stored the switch is refused and nothing moves.
void TestStudioBranchSwitch::refusedSaveRefusesSwitch() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
    doc.setComposition(seed(), "seed");
    QVERIFY(doc.workspaceService()->createBranch("alt", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
    QVERIFY(doc.setAutosaveOptions(ws::AutosaveOptions{500, 2000}).ok());
    QVERIFY(doc.apply("pending", [](Composition& c) { c.tracks[0].notes[3].pitch = 77; return okStatus(); }));
    {  // another writer moves main first: the pending edit is now stale and will be refused
        auto other = ws::DocumentBridge::attach(*doc.workspaceService()).take();
        Composition c = other.score();
        c.tracks[1].notes[0].pitch = 31;
        QVERIFY(other.edit(c, "other writer").ok());
    }
    const std::size_t before = versions(doc);
    QString why;
    QVERIFY(!doc.switchBranch("alt", nullptr, &why));
    QCOMPARE(doc.lastErrorCode(), QStringLiteral("ws.service.stale"));
    QCOMPARE(doc.activeBranch(), QStringLiteral("main"));
    QCOMPARE(versions(doc), before);
}

// US2: work prepared for main is refused on a twin branch whose head is the same version; accepted on main.
void TestStudioBranchSwitch::crossBranchApprovalsRefused() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
    doc.setComposition(seed(), "seed");
    auto* svc = doc.workspaceService();
    QVERIFY(svc->createBranch("twin", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
    const QString mainId = doc.activeBranchId();
    const QString baseToken = doc.revisionToken();
    Composition proposed = doc.comp();
    proposed.tracks[0].notes[2].pitch = 79;
    auto env = ws::envelopeWithScore(doc.bridge()->head().envelope, proposed, "candidate");
    QVERIFY(env.ok());
    auto saved = ws::saveCandidate(*svc, doc.bridge()->head(), "session/p1", env.value(), "composer", "candidate");
    QVERIFY(saved.ok());
    QCOMPARE(QString::fromStdString(saved->origin.str()), mainId);

    QString why;
    QVERIFY(doc.switchBranch("twin", nullptr, &why));
    QCOMPARE(doc.revisionToken(), baseToken);  // same version on both branches
    const std::size_t before = versions(doc);
    QVERIFY(!doc.acceptStoredCandidate(QString::fromStdString(saved->revision.str()), QString::fromStdString(saved->hash), baseToken,
                                       "approve on twin", &why, mainId));
    QCOMPARE(doc.lastErrorCode(), QStringLiteral("ws.bridge.branch"));
    QVERIFY(why.contains("twin"));
    QVERIFY(!doc.approve(proposed, baseToken, "approve on twin", &why, mainId));
    QCOMPARE(doc.lastErrorCode(), QStringLiteral("ws.bridge.branch"));
    QCOMPARE(versions(doc), before);
    QCOMPARE(doc.revisionToken(), baseToken);

    QVERIFY(doc.switchBranch("main", nullptr, &why));
    QVERIFY2(doc.acceptStoredCandidate(QString::fromStdString(saved->revision.str()), QString::fromStdString(saved->hash), baseToken,
                                       "approve on main", &why, mainId),
             qPrintable(why));
    QCOMPARE(int(doc.comp().tracks[0].notes[2].pitch), 79);
}

// Edge case: a read-only second window can look at another branch; nothing is written.
void TestStudioBranchSwitch::readOnlyWindowSwitchesWithoutWriting() {
    QTemporaryDir dir;
    const QString wsDir = dir.filePath("ws");
    StudioDocument owner;
    QVERIFY(owner.attachWorkspace(wsDir).ok());
    owner.setComposition(seed(), "seed");
    QVERIFY(owner.workspaceService()->createBranch("alt", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
    StudioDocument viewer;
    QVERIFY(viewer.attachWorkspace(wsDir).ok());
    QVERIFY(viewer.workspaceReadOnly());
    const QString db = wsDir + "/" + QString::fromUtf8(ws::kDatabaseFileName);
    const QByteArray before = fileHash(db);
    const std::size_t v = versions(viewer);
    QString why;
    QVERIFY2(viewer.switchBranch("alt", nullptr, &why), qPrintable(why));
    QCOMPARE(viewer.activeBranch(), QStringLiteral("alt"));
    QCOMPARE(versions(viewer), v);
    QCOMPARE(fileHash(db), before);
}

// US3: the shared selection follows by stable identity; dropped items are counted.
void TestStudioBranchSwitch::selectionCarried() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
    doc.setComposition(seed(), "seed");
    QVERIFY(doc.workspaceService()->createBranch("alt", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
    QString why;
    QVERIFY(doc.switchBranch("alt", nullptr, &why));
    const StableId gone = doc.comp().tracks[0].notes[0].id;
    QVERIFY(doc.apply("remove a note", [](Composition& c) { c.tracks[0].notes.erase(c.tracks[0].notes.begin()); return okStatus(); }));
    QVERIFY(doc.switchBranch("main", nullptr, &why));
    tl::SharedSelection sel;
    sel.selectTrack(doc.comp().tracks[0].id);
    sel.setNotes({gone, doc.comp().tracks[0].notes[1].id});
    QVERIFY(doc.switchBranch("alt", &sel, &why));
    QVERIFY(doc.lastCarry());
    QCOMPARE(doc.lastCarry()->droppedNotes, std::size_t(1));
    QCOMPARE(sel.notes().size(), std::size_t(1));
    QCOMPARE(sel.activeTrack(), doc.comp().tracks[0].id);
}

// FR-010: keyboard command and the active branch as text.
void TestStudioBranchSwitch::windowCommandAndBadge() {
    QTemporaryDir dir;
    auto o = opts(dir);
    o.workspaceDir = dir.filePath("win.mgworkspace");
    MainWindow w(o);
    QVERIFY(w.document()->attached());
    auto* action = w.findChild<QAction*>("actionSwitchBranch");
    QVERIFY(action);
    QCOMPARE(action->shortcut(), QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_B));
    auto* badge = w.branchBadgeLabel();
    QVERIFY(badge);
    QCOMPARE(badge->text(), QStringLiteral("Branch: main"));
    QCOMPARE(badge->accessibleName(), QStringLiteral("Active branch: main"));
    QVERIFY(w.document()->workspaceService()->createBranch("alt", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
    QVERIFY(w.switchBranchInteractive("alt"));
    QCOMPARE(badge->text(), QStringLiteral("Branch: alt"));
    QVERIFY(!w.switchBranchInteractive("missing"));
    QCOMPARE(badge->text(), QStringLiteral("Branch: alt"));
}

MG_QTEST_MAIN(test_studio_branch_switch, TestStudioBranchSwitch)
#include "test_studio_branch_switch.moc"
