// MG-553 new-user journeys: a first launch (fresh settings, no provider, empty counting credential store) through
// creating a song offline to saving it. new_user follows the default launch (no song workspace folder); new_user_workspace
// opens the studio on a new song workspace folder as a counted launch step. Scripted automation of the real studio;
// not a usability result.
#include <QApplication>
#include <QCheckBox>
#include <QDialog>
#include <QLabel>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>

#include <QSettings>

#include "harness.h"
#include "midigenesis/composer/quickstart.h"
#include "quick_start_wizard.h"
#include "simple_compose_page.h"
#include "studio_shell.h"

namespace mg::harness {

namespace {

using shell::FlowState;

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

// Untimed precondition of the default launch: the per-user wizard draft holds only the location (the run folder), as
// after a person chose it once; title and description stay empty. The run folder path differs between runs, so typing
// it would make the interaction counts unstable, and the wizard's own default may point into the real user profile.
void newUserSetup(Harness& h) {
    composer::QuickStartDraft d;
    d.parent = QDir::toNativeSeparators(h.runFolder()).toStdString();
    QSettings s(h.options(false).settingsFile, QSettings::IniFormat);
    s.setValue(gui::QuickStartWizard::settingsKey(), QString::fromStdString(composer::quickStartToText(d)));
    s.sync();
}

// ---------------------------------------------------------------- new_user (default first launch, no workspace)
// File > New song... (MG-448 quick-start wizard, follow-up of the MG-553 gap) creates and saves the song workspace
// before anything is composed; then the person describes, creates, listens and saves as on the workspace launch.
void newUserRun(Harness& h) {
    // The wizard is window modal: the person's steps inside it run while it is open (dialog handler).
    bool reached = false;
    h.step("new_song", "menu", true);
    h.expectDialog([&h, &reached](QWidget* wizard) {
        reached = true;
        h.ok(QStringLiteral("File > New song..."));
        auto button = [wizard](const char* name) { return wizard->findChild<QPushButton*>(QLatin1String(name)); };
        h.step("song_title", "type", false);
        auto* title = wizard->findChild<QLineEdit*>(QStringLiteral("quickStartTitle"));
        h.click(title);
        h.type(title, QStringLiteral("First song"));
        h.ok(QStringLiteral("title typed"));
        h.step("song_brief", "type", false);
        auto* prompt = wizard->findChild<QPlainTextEdit*>(QStringLiteral("briefPrompt"));
        if (!prompt) return h.error(QStringLiteral("no description field in the wizard"));
        h.click(prompt);
        h.type(prompt, QStringLiteral("calm piano in c"));
        h.ok(QStringLiteral("description typed"));
        h.step("next_to_composer", "click", false);
        h.click(button("quickStartNext"));
        h.ok(QStringLiteral("composer step: offline (native algorithms) is selected by default"));
        h.step("next_to_location", "click", false);
        h.click(button("quickStartNext"));
        auto* parent = wizard->findChild<QLineEdit*>(QStringLiteral("quickStartParent"));
        if (parent && QDir(parent->text()) == QDir(h.runFolder())) h.ok(QStringLiteral("location step: the kept location (the run folder) is proposed"));
        else h.error(QStringLiteral("unexpected proposed location"));
        h.step("next_to_review", "click", false);
        h.click(button("quickStartNext"));
        auto* create = button("quickStartCreate");
        auto* status = wizard->findChild<QLabel*>(QStringLiteral("quickStartStatus"));
        if (!create || !create->isVisible()) return h.error(QStringLiteral("review page not reached: %1").arg(status ? status->text() : QString()));
        h.ok(QStringLiteral("review page"));
        h.step("plan_later", "click", false);  // composing happens on the Compose page in this journey
        auto* planNow = wizard->findChild<QCheckBox*>(QStringLiteral("quickStartPlanNow"));
        h.click(planNow, QPoint(8, planNow->height() / 2));
        if (!planNow->isChecked()) h.ok(QStringLiteral("Start planning now unchecked"));
        else h.error(QStringLiteral("Start planning now still checked"));
        h.step("create_song", "click", true);
        h.click(create);
        if (h.doc()->attached()) h.ok(QStringLiteral("song workspace created and opened"));
        else h.error(QStringLiteral("song workspace not created: %1").arg(status ? status->text() : QString()));
    });
    (void)h.menu("actionNewSong");
    (void)h.waitFor([&h, &reached] { return reached && h.doc()->attached(); }, 5000, QStringLiteral("the new song workspace"));
    if (!reached) return h.error(QStringLiteral("File > New song... did not open the wizard"));
    if (!h.doc()->attached()) return;
    // The state just before the first compose action.
    const QString folder = h.doc()->workspaceFolder();
    const QStringList dbs = QDir(folder).entryList({QStringLiteral("*.sqlite")}, QDir::Files);
    const qint64 dbSize = dbs.isEmpty() ? 0 : QFileInfo(folder + QLatin1Char('/') + dbs.first()).size();
    const QString token = h.doc()->committedRevisionToken();
    const bool durable = !h.doc()->workspaceReadOnly() && dbSize > 0 && !token.isEmpty();
    const int history = static_cast<int>(h.doc()->historyEntries().size());
    const QString ev = QStringLiteral("before composing (File > New song...): writable %1, database file %2 bytes, committed version %3")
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
    gui::StudioDocument reader;  // read-only second reader of the new workspace database
    const bool opened = reader.attachWorkspace(folder).ok();
    h.oracle(QStringLiteral("stored in the workspace"), opened && songJson(reader.comp()) == songJson(h.doc()->comp()),
             QStringLiteral("a second reader sees the same song"));
    h.oracle(QStringLiteral("song has notes"), noteCount(h.doc()->comp()) > 0);
    credentialOracles(h);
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
                   QStringLiteral("First launch without a song workspace: File > New song..., then describe, create, listen and save a song offline"),
                   QStringLiteral("MG-553"), newUserSetup, newUserRun, Launch::Legacy});
    out.push_back({QStringLiteral("new_user_workspace"), QStringLiteral("New user, song workspace launch"),
                   QStringLiteral("Open a new song workspace, then describe, create, listen and save a song offline"),
                   QStringLiteral("MG-553"), nullptr, newUserWorkspaceRun, Launch::Timed});
}

}  // namespace mg::harness
