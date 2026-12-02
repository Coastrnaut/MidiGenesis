// MG-553 new-user journeys: a first launch (fresh settings, no provider, empty counting credential store) through
// creating a song offline to saving it. new_user follows the default launch (no song workspace folder); new_user_workspace
// opens the studio on a new song workspace folder as a counted launch step. Scripted automation of the real studio;
// not a usability result.
#include <QApplication>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>

#include "harness.h"
#include "simple_compose_page.h"
#include "studio_shell.h"

namespace mg::harness {

namespace {

using shell::FlowState;

QPushButton* boxButton(QWidget* dialog, QDialogButtonBox::StandardButton which) {
    for (auto* box : dialog->findChildren<QDialogButtonBox*>())
        if (QPushButton* b = box->button(which)) return b;
    return nullptr;
}

QStringList outFiles(Harness& h) { return QDir(h.runFolder() + QStringLiteral("/out")).entryList(QDir::Files); }

// Describe, create and listen on the Compose page (shared by both journeys). Returns false when the song was not made.
bool composeSong(Harness& h) {
    gui::SimpleComposePage* p = h.studio()->studioShell()->composePage();
    h.step("describe", "type", false);
    // MG-539 first run puts the caret in the description; a click is needed (and counted) only when it does not.
    if (QApplication::focusWidget() != p->promptEdit()) h.click(p->promptEdit());
    h.type(p->promptEdit(), QStringLiteral("calm piano in c"));
    h.ok(QStringLiteral("description typed into the Compose page"));
    h.step("create", "click", true);
    h.click(p->createButton());
    bool made = false;
    if (h.waitFor([p] { return p->flow().state() == FlowState::Created || p->flow().state() == FlowState::Failed; }, 120000,
                  QStringLiteral("the song to be created"))) {
        made = p->flow().state() == FlowState::Created;
        if (made) h.ok(QStringLiteral("song created offline"));
        else h.error(QStringLiteral("composing failed: %1").arg(p->stateLabel()->text()));
    }
    h.step("listen", "click", true);
    const QString next = p->nextButton()->text();
    h.click(p->nextButton());
    if (next == QStringLiteral("Listen") && h.studio()->transport()->isPlaying()) h.ok(QStringLiteral("playing"));
    else h.error(QStringLiteral("next action was '%1'").arg(next));
    if (QAction* stop = h.studio()->findChild<QAction*>(QStringLiteral("actionStop"))) stop->trigger();  // tidy, not counted
    return made;
}

void credentialOracles(Harness& h) {
    const int writes = h.credentialWrites(), reads = h.credentialReads();
    const QString ev = QStringLiteral("credential store: %1 read(s) for status, %2 write(s); no credential, key or consent dialog").arg(reads).arg(writes);
    h.oracle(QStringLiteral("no credential written"), writes == 0, ev);
    h.acceptance(QStringLiteral("no_credentials"), writes == 0 ? QStringLiteral("met") : QStringLiteral("not_met"), ev);
}

// ---------------------------------------------------------------- new_user (default first launch, no workspace)
void newUserRun(Harness& h) {
    if (!composeSong(h)) return;
    h.gap("create_song_workspace",
          QStringLiteral("no command creates a song workspace from a first launch: the quick-start wizard (New song) is not wired "
                         "into the Studio 2.0 shell, so the default launch opens an unsaved legacy song"),
          "MG-448");
    const std::string song = songJson(h.doc()->comp());
    // Error-state probe: Save opens the file dialog; cancelling it saves nothing and keeps the song.
    h.step("save_cancel_probe", "keys", true);
    h.expectDialog([&h](QWidget* d) {
        if (QPushButton* cancel = boxButton(d, QDialogButtonBox::Cancel)) h.click(cancel);
        else {
            h.error(QStringLiteral("save dialog has no Cancel button"));
            if (auto* fd = qobject_cast<QDialog*>(d)) fd->reject();
        }
    });
    h.chord(h.studio(), Qt::Key_S, Qt::ControlModifier);
    if (outFiles(h).isEmpty() && songJson(h.doc()->comp()) == song && h.doc()->path().isEmpty())
        h.refusedExpected(QStringLiteral("cancelled: no file written, the song is kept"));
    else h.error(QStringLiteral("cancelling the save dialog wrote a file or changed the song"));
    h.step("save", "keys", true);
    h.expectDialog([&h](QWidget* d) {
        h.step("name_file", "dialog", true);
        auto* fd = qobject_cast<QFileDialog*>(d);
        auto* name = d->findChild<QLineEdit*>(QStringLiteral("fileNameEdit"));
        if (!fd || !name) {
            h.error(QStringLiteral("save dialog without a file name field"));
            if (auto* dd = qobject_cast<QDialog*>(d)) dd->reject();
            return;
        }
        fd->setDirectory(h.runFolder() + QStringLiteral("/out"));  // documented assumption: the dialog opens in the run folder
        Harness::settle();
        h.click(name);
        h.type(name, QStringLiteral("first song.mgproj"));
        h.chord(name, Qt::Key_Return);
    });
    h.chord(h.studio(), Qt::Key_S, Qt::ControlModifier);
    const QString path = h.doc()->path();
    if (!path.isEmpty() && QFileInfo::exists(path)) h.ok(QStringLiteral("saved %1").arg(QFileInfo(path).fileName()));
    else h.error(QStringLiteral("no project file was saved"));
    gui::StudioDocument reader;
    const bool loaded = !path.isEmpty() && reader.load(path).ok();
    h.oracle(QStringLiteral("saved file opens with the same song"), loaded && songJson(reader.comp()) == songJson(h.doc()->comp()),
             QStringLiteral("%1 notes").arg(loaded ? noteCount(reader.comp()) : -1));
    h.oracle(QStringLiteral("song has notes"), noteCount(h.doc()->comp()) > 0);
    credentialOracles(h);
    h.acceptance(QStringLiteral("workspace_before_compose"), QStringLiteral("gap"),
                 QStringLiteral("the default first launch composes into an unsaved legacy song; no in-app command creates a song "
                                "workspace (quick-start wizard not in the shell, MG-448)"));
}

// ---------------------------------------------------------------- new_user_workspace (launch on a workspace folder)
void newUserWorkspaceRun(Harness& h) {
    h.step("launch", "launch", true);
    h.openStudio(true);
    if (h.doc() && h.doc()->attached()) h.ok(QStringLiteral("the studio opened on a new song workspace folder (no pointer input)"));
    else {
        h.error(QStringLiteral("the studio did not attach the song workspace"));
        return;
    }
    // The state just before the first compose action.
    const QStringList dbs = QDir(h.songFolder()).entryList({QStringLiteral("*.sqlite")}, QDir::Files);
    const qint64 dbSize = dbs.isEmpty() ? 0 : QFileInfo(h.songFolder() + QLatin1Char('/') + dbs.first()).size();
    const QString token = h.doc()->committedRevisionToken();
    const bool durable = !h.doc()->workspaceReadOnly() && dbSize > 0 && !token.isEmpty();
    const int history = static_cast<int>(h.doc()->historyEntries().size());
    const QString ev = QStringLiteral("before composing: writable %1, database file %2 bytes, committed version %3")
                           .arg(!h.doc()->workspaceReadOnly())
                           .arg(dbSize)
                           .arg(token);
    h.oracle(QStringLiteral("durable workspace before composing"), durable, ev);
    h.acceptance(QStringLiteral("workspace_before_compose"), durable ? QStringLiteral("met") : QStringLiteral("not_met"), ev);
    if (!composeSong(h)) return;
    h.step("save", "keys", true);
    h.chord(h.studio(), Qt::Key_S, Qt::ControlModifier);
    if (!h.doc()->hasPendingEdits()) h.ok(QStringLiteral("Save: every change is a version in the song workspace"));
    else h.error(QStringLiteral("pending edits after Save"));
    const int after = static_cast<int>(h.doc()->historyEntries().size());
    h.oracle(QStringLiteral("song is the next committed version"), after == history + 1 && h.doc()->revisionToken() == h.doc()->committedRevisionToken(),
             QStringLiteral("%1 -> %2 versions").arg(history).arg(after));
    gui::StudioDocument reader;  // read-only second reader of the workspace database
    const bool opened = reader.attachWorkspace(h.songFolder()).ok();
    h.oracle(QStringLiteral("stored in the workspace"), opened && songJson(reader.comp()) == songJson(h.doc()->comp()),
             QStringLiteral("a second reader sees the same song"));
    h.oracle(QStringLiteral("song has notes"), noteCount(h.doc()->comp()) > 0);
    credentialOracles(h);
}

}  // namespace

void registerNewUserJourneys(std::vector<Journey>& out) {
    out.push_back({QStringLiteral("new_user"), QStringLiteral("New user, default first launch"),
                   QStringLiteral("First launch without a song workspace: describe, create, listen and save a song offline"),
                   QStringLiteral("MG-553"), nullptr, newUserRun, Launch::Legacy});
    out.push_back({QStringLiteral("new_user_workspace"), QStringLiteral("New user, song workspace launch"),
                   QStringLiteral("Open a new song workspace, then describe, create, listen and save a song offline"),
                   QStringLiteral("MG-553"), nullptr, newUserWorkspaceRun, Launch::Timed});
}

}  // namespace mg::harness
