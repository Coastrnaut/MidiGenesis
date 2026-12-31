// MG-3660: the new-song window. See ai_new_song_window.h.
#include "ai_new_song_window.h"

#include <QDir>
#include <QEvent>
#include <QFileInfo>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

#include <algorithm>
#include <filesystem>
#include <utility>
#include <vector>

#include "ai_answer_box.h"
#include "ai_verb_panel.h"
#include "ai_verb_transport.h"
#include "brief_editor.h"
#include "document.h"
#include "midigenesis/composer/quickstart.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/orchestration/sentence_song.h"
#include "midigenesis/qt/cli_studio_route.h"
#include "midigenesis/workspace/approval_author.h"
#include "midigenesis/workspace/chart_project.h"
#include "new_song_folder.h"

#ifndef MIDIGENESIS_VERSION
#define MIDIGENESIS_VERSION "0.0.0"
#endif

namespace mg::gui {

namespace cp = mg::ws::chartproj;

namespace {
QString firstWords(const QString& sentence, int n) {
    const QStringList words = sentence.simplified().split(QLatin1Char(' '), Qt::SkipEmptyParts);
    return words.mid(0, n).join(QLatin1Char(' '));
}
bool occupied(const QString& dir) {
    QFileInfo fi(dir);
    return fi.exists() && (!fi.isDir() || !QDir(dir).entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System).isEmpty());
}
std::function<QStringList()>& recentSongsSource() {
    static std::function<QStringList()> source;
    return source;
}
QString native(const std::string& utf8) { return QDir::toNativeSeparators(QString::fromStdString(utf8)); }
// MG-5284 (reader's M4): whether the drive or the network share that a path names isn't there (a drive that isn't connected)
bool driveMissing(const QString& place) {
    const QString abs = QDir::cleanPath(QDir(place).absolutePath());
    QString root = QStringLiteral("/");
    if (abs.startsWith(QStringLiteral("//"))) {
        const QStringList parts = abs.mid(2).split(QLatin1Char('/'), Qt::SkipEmptyParts);
        if (parts.size() < 2) return false;
        root = QStringLiteral("//%1/%2").arg(parts[0], parts[1]);
    } else if (abs.size() >= 2 && abs[1] == QLatin1Char(':')) {
        root = abs.left(2) + QLatin1Char('/');
    }
    return !QFileInfo::exists(root);
}
}  // namespace

void AiNewSongWindow::setRecentSongsSource(std::function<QStringList()> recent) { recentSongsSource() = std::move(recent); }

AiNewSongWindow::AiNewSongWindow(StudioDocument* doc, std::function<QString()> songsFolder, QWidget* parent)
    : QDialog(parent), doc_(doc), songsFolder_(std::move(songsFolder)) {
    setObjectName(QStringLiteral("aiNewSongWindow"));
    setWindowTitle(tr("New song with AI"));
    setAccessibleName(tr("New song with AI"));
    setModal(false);
    svc_.emplace(ws::WorkspaceService::create(staging_, "New song with AI").take());  // in memory: nothing on disk
    auto* lay = new QVBoxLayout(this);
    status_ = new QLabel(tr("The new song is kept in memory until you apply the AI's song; no song is saved before that. An answer of Claude or Claude Code "
                               "is kept as readable text in your application data folder."), this);
    status_->setObjectName(QStringLiteral("aiNewSongStatus"));
    status_->setWordWrap(true);
    status_->setAccessibleName(tr("New song status"));
    lay->addWidget(status_);
    place_ = new QLabel(this);
    place_->setObjectName(QStringLiteral("aiNewSongPlace"));
    place_->setWordWrap(true);
    lay->addWidget(place_);
    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    panel_ = new AiVerbPanel(*svc_, "main", scroll);
    panel_->setSongStored(false);  // ruling 450: the song is in memory; its paid requests are listed at every opening while open
    panel_->proofE()->setSongInMemory(true);  // MG-3939: the song is in memory, so its draft line keeps nothing
    scroll->setWidget(panel_);
    // MG-4260: a song that is opened meanwhile keeps the calls of this window in its record; the preview says so.
    panel_->setRecordSong([this] { return doc_ ? doc_->workspaceService() : nullptr; });
    panel_->setSongInMemory(true);
    lay->addWidget(scroll, 1);
    save_ = new QPushButton(tr("Save the song"), this);
    save_->setObjectName(QStringLiteral("aiNewSongSave"));
    save_->setAutoDefault(false);
    save_->setVisible(false);
    connect(save_, &QPushButton::clicked, this, [this] {
        const auto song = std::exchange(unsaved_, std::nullopt);
        if (!song || panel_->busy()) return unsaved_ = song, void();
        panel_->answerAppliedAgain(song->ofVerb);
        store(song->sentence, song->wholeChart);
    });
    lay->addWidget(save_);
    auto* close = new QPushButton(tr("Close"), this);
    close->setObjectName(QStringLiteral("aiNewSongClose"));
    close->setAccessibleName(tr("Close without saving a song"));
    connect(close, &QPushButton::clicked, this, &QDialog::reject);  // Escape also rejects (QDialog)
    lay->addWidget(close);
    connect(panel_, &AiVerbPanel::resultApplied, this, [this](const QString& sentence, bool wholeChart) { store(sentence, wholeChart); });
    showFolder();
    offerNewSongAnswers();  // MG-5284 (FR-009)
    resize(760, 640);
}

// MG-5284 (N4, reader's findings 2 and 3): a `being stored in <id>` mark: the song is looked for in the songs folder and among
// the recent songs, each opened read-only, without its lock and without any upgrade (nothing of the person's songs is written).
// Found and holding the answer: the mark is completed and the answer settled (used, `in_song`), so it isn't offered. Found
// without it, or every place read and not found: the song wasn't stored with it, and the answer is offered. Not found while a
// song or the songs folder can't be read: it may be there, so the mark stays, Apply is off (FR-009, rows 20a and 20b) and the
// reason is returned under `<key>/<answer>`.
std::map<std::string, QString> AiNewSongWindow::resolveStoringMarks(const std::filesystem::path& folder, std::vector<ai::apiroute::UnusedAnswer>& answers) {
    namespace ar = ai::apiroute;
    std::map<std::string, QString> reasons;
    QStringList places, recent;
    QString songsUnreadable;
    bool looked = false;
    std::vector<ar::UnusedAnswer> rest;
    for (auto& a : answers) {
        if (a.storingIn.empty()) {
            rest.push_back(std::move(a));
            continue;
        }
        if (!looked) {
            looked = true;
            if (const QString songs = songsFolder_(); !songs.isEmpty()) {
                const QFileInfo fi(songs);
                if (!fi.isDir() || !fi.isReadable()) songsUnreadable = songs;
                else
                    for (const QString& name : QDir(songs).entryList(QDir::Dirs | QDir::NoDotAndDotDot)) places << QDir(songs).filePath(name);
            }
            if (recentSongsSource()) recent = recentSongsSource()();
            places << recent;
        }
        bool found = false, held = false;
        QString unreadable;
        for (const QString& place : places) {
            if (!StudioDocument::holdsSong(place)) {
                // M4 (FR-009): a recent song on a drive that isn't there may be the one; one that is gone from a drive that is
                // there, and a folder that holds no song, are not
                if (unreadable.isEmpty() && recent.contains(place) && driveMissing(place)) unreadable = place;
                continue;
            }
            // read-only: never upgrades or changes the file, and takes no lock (reader's finding 3)
            const Status looked_in = StudioDocument::lookIntoSong(place, [&](ws::WorkspaceService& song) {
                if (song.info().id.str() != a.storingIn) return;
                found = true;
                held = answerHeldInSong(song, a, chart::Dialect::Industrial);
            });
            if (found) break;
            if (!looked_in.ok() && unreadable.isEmpty()) unreadable = place;
        }
        if (!found && (!unreadable.isEmpty() || !songsUnreadable.isEmpty())) {
            reasons[a.key + "/" + a.answer] =
                !unreadable.isEmpty()
                    ? tr("This answer may already be in a song that the studio can't read right now (%1), so it can't be applied. You can show, copy, "
                         "save or delete it. Nothing was changed. Close other programs that may be using the song, or connect its drive, and open "
                         "this window again. If the song was made by an older or newer MidiGenesis, open it once in the studio.")
                          .arg(QDir::toNativeSeparators(unreadable))
                    : tr("This answer may already be in a song, but the studio can't read your songs folder right now (%1), so it can't be applied. "
                         "You can show, copy, save or delete it. Nothing was changed. Connect the drive, or choose the folder again, and open this "
                         "window again.").arg(QDir::toNativeSeparators(songsUnreadable));
            a.markUnreadable = true;  // Apply off; the mark is left as it is
            rest.push_back(std::move(a));
            continue;
        }
        if (!held) {
            rest.push_back(std::move(a));
            continue;
        }
        (void)ar::markSongStored(folder, a.key, a.storingIn);
        const bool marked = a.taken ? ar::settleTaken(folder, a.key, a.answer, a.takenAt) : ar::markAnswerUsed(a.file);
        if (marked) (void)ar::recordAnswer(folder, a.key, a.callId, ar::kInSong);
    }
    answers = std::move(rest);
    return reasons;
}

void AiNewSongWindow::offerNewSongAnswers() {
    namespace ar = ai::apiroute;
    const auto t = currentVerbTransport();
    if (!t) return;
    const std::filesystem::path folder = t->answersFolder();
    if (folder.empty()) return;
    auto answers = t->newSongAnswers();
    const auto reasons = resolveStoringMarks(folder, answers);
    QStringList said;
    std::vector<ar::UnusedAnswer> offer;
    for (auto& a : answers) {
        if (!a.problem.empty()) {  // reader's last look, section 4: named with the words of the song's opening (MG-5231); it stays
            said << tr("An answer of an earlier Claude API request can't be read (%1: %2). Nothing was sent.")
                        .arg(QDir::toNativeSeparators(QString::fromStdString(a.file)), QString::fromStdString(a.problem));
            continue;
        }
        if (a.taken) {  // ruling 508, V1: only when every studio that ran at its take time has ended, this one included
            if (!ar::giveBackFoundTaken(folder, a.key, a.answer)) {
                said << tr("Another New song window or another studio may be using an earlier answer for a new song (%1). It is left alone for now. "
                           "Close all studio windows and start again to get it back.").arg(QString::fromStdString(a.callId));
                continue;
            }
            a.file = QString::fromStdWString((folder / "projects" / a.key / "replies" / (a.answer + ".txt")).generic_wstring()).toUtf8().toStdString();
            a.taken = false;
            a.takenAt = -1;
        }
        offer.push_back(std::move(a));
    }
    if (!offer.empty()) {
        const bool shown = panel_->offerAnswers(offer);
        const QString dir = QDir::toNativeSeparators(QFileInfo(QString::fromStdString(offer.front().file)).path());
        QString reason;  // rows 20a, 20b: the shown answer may be in a song that can't be read
        for (const auto& a : offer)
            if (shown && QString::fromStdString(a.file) == panel_->answerBox()->routeFile())
                if (const auto r = reasons.find(a.key + "/" + a.answer); r != reasons.end()) reason = r->second;
        if (!reason.isEmpty())
            said.prepend(reason);
        else if (offer.size() == 1)
            said.prepend(tr("An earlier answer from the Claude API for a new song you didn't save is back. It is in %1. Nothing was sent.").arg(dir));
        else
            // row 9 (reader's last look): answers of several new songs lie in several folders; %2 is the first one's
            said.prepend((shown ? tr("%1 earlier answers from the Claude API for new songs you didn't save weren't used. One is shown. The first is in %2. Nothing was sent.")
                                : tr("%1 earlier answers from the Claude API for new songs you didn't save weren't used. The first is in %2. Nothing was sent."))
                             .arg(static_cast<int>(offer.size()))
                             .arg(dir));
    }
    if (const auto unread = t->newSongAnswersUnread(); unread.count > 0)
        said << (unread.count == 1 ? tr("An earlier answer from the Claude API can't be offered here, because its record of requests is missing or damaged. "
                                        "It is in %1. Nothing was sent.").arg(native(unread.folder))
                                   : tr("%1 earlier answers from the Claude API can't be offered here, because their record of requests is missing or damaged. "
                                        "They are in %2. Nothing was sent.").arg(static_cast<int>(unread.count)).arg(native(unread.folder)));
    if (!said.isEmpty()) status_->setText(status_->text() + QLatin1Char(' ') + said.join(QLatin1Char(' ')));
}

AiNewSongWindow::~AiNewSongWindow() = default;

QString AiNewSongWindow::statusText() const { return status_->text(); }

// MG-5250: another studio can have changed the folder while the person was there.
bool AiNewSongWindow::event(QEvent* e) {
    if (e->type() == QEvent::WindowActivate) showFolder();
    return QDialog::event(e);
}

void AiNewSongWindow::showFolder() {
    const QString folder = songsFolder_(), where = QDir::toNativeSeparators(folder);
    const QString change = tr("Settings > Advanced > Folder for new songs");
    if (folder.isEmpty()) {
        place_->setText(tr("No Documents folder was found. Choose a folder for new songs in %1.").arg(change));
    } else if (const QString why = whyFolderUnusable(folder); !why.isEmpty()) {
        place_->setText(tr("The song can't be saved in %1 at the moment: %2. Choose another one in %3.").arg(where, why, change));
    } else {
        const QString warning = folderWarning(folder);
        place_->setText(tr("The song will be saved in a new folder in %1.").arg(where) +
                        (warning.isEmpty() ? QString() : QLatin1Char(' ') + tr("Warning: %1 You can change it in %2.").arg(warning, change)));
    }
    place_->setAccessibleName(place_->text());
}

void AiNewSongWindow::done(int result) {
    panel_->answersLetGo();
    QDialog::done(result);
}

void AiNewSongWindow::reject() {
    if (mayCloseNow()) QDialog::reject();  // MG-3939
}

// MG-4260: when the person stopped a running request, the window closes by itself once that has ended.
bool AiNewSongWindow::mayCloseNow() {
    if (panel_->mayLoseReply()) return true;
    if (panel_->closesWhenStopped()) {
        connect(panel_, &AiVerbPanel::readyToClose, this, &AiNewSongWindow::reject,
                static_cast<Qt::ConnectionType>(Qt::QueuedConnection | Qt::UniqueConnection | Qt::SingleShotConnection));
        status_->setText(tr("This window closes when the AI request has stopped."));
    }
    return false;
}

// MG-4260: the panel applied the AI's song, but it has no folder: the answer counts as unsaved again.
void AiNewSongWindow::notStored(const QString& reason) {
    status_->setText(QStringLiteral("%1 %2").arg(reason, panel_->answerNotStored(reason)).trimmed());
}

void AiNewSongWindow::prepareCreate(const QString& sentence) {
    // MG-5284 (reader's finding 1): an offered answer that can be applied is shown first (releaseResult would drop it); the
    // person's sentence waits in the box and nothing is prepared
    if (!panel_->busy() && panel_->holdsBroughtBack()) {
        panel_->setVerb(ai::verbs::Verb::Create);  // reader's M2: never under "Ask"; the offer stays (M3)
        panel_->setSentence(sentence);
        show();
        raise();
        activateWindow();
        return;
    }
    if (panel_->busy() || !panel_->releaseResult()) {  // MG-4260: a request runs, or the person goes back to the unsaved song
        show();
        raise();
        activateWindow();
        return;
    }
    unsaved_.reset();
    save_->setVisible(false);
    showFolder();
    panel_->setVerb(ai::verbs::Verb::Create);
    panel_->setSentence(sentence);
    (void)panel_->prepare();
    show();
    raise();
    activateWindow();
}

void AiNewSongWindow::store(const QString& sentence, bool wholeChart) {
    auto head = svc_->snapshot("main");
    if (!head.ok()) {
        notStored(tr("The AI's song could not be read (%1); nothing was saved.").arg(QString::fromStdString(head.error().message)));
        return;
    }
    const Composition& score = head.value().envelope.score;
    const QString title = firstWords(sentence, 6), songsFolder = songsFolder_();
    // MG-5284 (FR-009): the two-step `song-stored` mark, for this window's own record and for that of a brought-back answer, in the
    // folder of the connection the panel sent through
    const auto t = panel_->sendingTransport();
    std::vector<std::pair<std::filesystem::path, std::string>> marks;  // folder and record key
    if (const std::filesystem::path own = t ? t->answersFolder() : std::filesystem::path(); !own.empty())
        marks.emplace_back(own, ai::apiroute::projectKey(svc_->info().id.str()));
    // reader's finding 6: only the key of a brought-back answer that was applied; the shown one may not be the one in the song.
    // Reader's last look, point 3: in the folder of the answer's own file, also when the AI was changed meanwhile.
    if (const std::string k = panel_->broughtBackKey(); !k.empty() && k != ai::apiroute::projectKey(svc_->info().id.str()) &&
                                                        panel_->answerBox()->applied() && !panel_->broughtBackFolder().empty())
        marks.emplace_back(panel_->broughtBackFolder(), k);
    // MG-5354: this window's record of Claude API requests too when another AI was chosen since, so that the song's earlier sends are found.
    const QString dataFolder = doc_ ? doc_->studioDataFolder() : QString();
    if (!dataFolder.isEmpty()) {
        const std::pair<std::filesystem::path, std::string> api(std::filesystem::path(QDir(dataFolder).filePath(QStringLiteral("claude-api")).toStdWString()),
                                                               ai::apiroute::projectKey(svc_->info().id.str()));
        std::error_code ec;
        const bool named = std::any_of(marks.begin(), marks.end(), [&](const auto& m) { return m.second == api.second && std::filesystem::equivalent(m.first, api.first, ec); });
        if (!named && std::filesystem::exists(api.first / "projects" / api.second / "calls.jsonl", ec)) marks.push_back(api);
    }
    std::string storedId;
    bool linked = true;  // MG-5354: whether the stored song finds the requests of this window
    const std::string ownTaken = panel_->answerBox()->applied() ? panel_->answerBox()->takenAnswer() : std::string();
    const Storing storing = [&](const std::string& id) {
        storedId = id;
        if (!dataFolder.isEmpty()) linked = qt::cliCallsStoredAs(QDir(dataFolder).filePath(QStringLiteral("claude-cli")), svc_->info().id.str(), id);  // MG-5354
        for (const auto& [folder, k] : marks) {
            linked = ai::apiroute::linkStoredSong(folder, k, id).ok() && linked;  // before the mark, which forgets the song stored before
            (void)ai::apiroute::markSongStoring(folder, k, id, ownTaken);  // finding 5: its own take
        }
    };
    const auto stored = [&]() -> Result<StoredSong> {
        if (wholeChart) {
            auto source = cp::chartSourceOf(score);
            const auto dialect = chart::dialectFromName(score.metadata.count(cp::kDialectKey) ? score.metadata.at(cp::kDialectKey) : std::string());
            if (!source.ok() || !dialect)
                return Result<StoredSong>::fail("ai.new_song.no_chart", tr("The applied reply is not a chart song; nothing was saved.").toStdString());
            const std::string writer = score.metadata.count(cp::kWriterKey) ? score.metadata.at(cp::kWriterKey) : std::string("claude");
            // MG-4146: the AI's song keeps the model its Create named (the staging approval's provider), else unknown-model.
            std::optional<ws::ProviderRef> model;
            if (auto meta = svc_->revisionMetadata(head.value().revision.id.str()); meta.ok()) model = meta->provider;
            if (!model) model = ws::ProviderRef{"ai_verb.create", ws::modelLabel({})};
            return storeChartSong(doc_, songsFolder, title, source.value(), *dialect, writer, model, storing);
        }
        // MG-4260: an edit of a song that has no folder yet, or the offline song: the song as it stands here. It commits as
        // the person's manual edit (whether it should name a model is MG-4146's question).
        return storeSong(doc_, songsFolder, title, [&](ws::WorkspaceService& made) -> Status {
            auto base = made.snapshot("main");
            if (!base.ok()) return Status(base.error());
            auto env = ws::envelopeFromScore(score);
            if (!env.ok()) return Status(env.error());
            ws::ChangeRequest req;
            req.branch = "main";
            req.baseToken = base.value().token.str();
            req.proposed = std::move(env).take();
            req.kind = ws::ChangeKind::ManualEdit;
            req.reason = "New song window";
            req.scope = "song";
            auto c = made.commit(req, ws::Actor::user());
            return c.ok() ? okStatus() : Status(c.error());
        }, false, storing);
    }();
    if (stored.ok() && !storedId.empty()) {
        for (const auto& [folder, k] : marks) (void)ai::apiroute::markSongStored(folder, k, storedId, ownTaken);
        // MG-4440: the yes was given for the song of this window. An answer brought back from another window belongs to another one.
        const std::string back = panel_->answerBox()->applied() ? panel_->broughtBackKey() : std::string();
        if (back.empty() || back == ai::apiroute::projectKey(panel_->songId())) panel_->consentsGoTo(storedId);
    }
    if (!stored.ok()) {
        unsaved_ = Unsaved{sentence, wholeChart, panel_->answerBox()->applied()};
        notStored(QString::fromStdString(stored.error().message));
        const std::string& reason = stored.error().code;
        const bool ofFolder = reason == "ai.new_song.folder" || reason == "ai.new_song.workspace";  // else another folder can't help
        if (ofFolder)
            status_->setText(status_->text() + QLatin1Char(' ') + tr("The song is still here: when the folder can be used, press Save the song. Nothing is sent again."));
        else unsaved_.reset();
        showFolder();
        save_->setVisible(ofFolder);
        return;
    }
    save_->setVisible(false);
    const QString dir = stored->folder;
    saved_ = dir;
    const auto* run = panel_->answerBox()->applied() ? nullptr : panel_->proofE()->run();  // whose Apply this is
    const bool written = wholeChart && run && run->outcome == "applied";
    // The brief goes into the song's record only when the song is open here (MG-4349: it may be stored but not opened).
    const bool opened = stored->notOpened.isEmpty() && doc_->workspaceService();
    panel_->answerStored(written && opened && orch::sentence::recordBrief(*doc_->workspaceService(), *run).ok());
    if (opened) emit songStored(dir);
    else emit songKept(dir, stored->notOpened);
    const bool mayClose = mayCloseNow();
    if (mayClose && linked) return accept();
    QString why;
    if (!mayClose) why = panel_->closesWhenStopped() ? status_->text() : tr("This window stays open because of another answer or request of the AI.");
    if (!linked)  // Owner wording (MG-5354, draft): the window stays open so that it is read
        why = (why + QLatin1Char(' ') + tr("MidiGenesis couldn't note which AI requests this song came from. The list of earlier sends under Edit > Private parts may leave them out.")).trimmed();
    status_->setText((opened ? tr("The song is stored in %1.").arg(QDir::toNativeSeparators(dir)) : stored->notOpened) + QLatin1Char(' ') + why);
}

Result<AiNewSongWindow::StoredSong> AiNewSongWindow::storeChartSong(StudioDocument* doc, const QString& songsFolder, const QString& title,
                                                                    const std::string& chartText, chart::Dialect dialect,
                                                                    const std::string& writer, const std::optional<ws::ProviderRef>& model,
                                                                    const Storing& storing) {
    return storeSong(doc, songsFolder, title, [&](ws::WorkspaceService& service) -> Status {
        ws::Actor person = ws::Actor::user();
        person.fileImport = !model;  // MG-4146: an AI's chart is the person's approval naming the model, not a file import
        auto imported = cp::importChart(service, "main", chartText, dialect, writer, person, {}, model);
        return imported.ok() ? okStatus() : Status(imported.error());
    }, true, storing);
}

Result<AiNewSongWindow::StoredSong> AiNewSongWindow::storeSong(StudioDocument* doc, const QString& songsFolder, const QString& title,
                                                               const std::function<Status(ws::WorkspaceService&)>& write, bool chart,
                                                               const Storing& storing) {
    using R = Result<StoredSong>;
    auto made = newFolder(doc, songsFolder, title);
    if (!made.ok()) return made.error();
    const QString dir = made.value();
    const QString name = title.isEmpty() ? QString::fromLatin1(composer::kUntitledFolder) : title;
    // MG-4349: stored and closed before the document (and its question about an unsaved song) comes into play.
    bool importing = false;
    const auto written = StudioDocument::writeSongFolder(dir, name, [&](ws::WorkspaceService& service) -> Status {
        importing = true;
        if (storing) storing(service.info().id.str());  // MG-5284: "being stored in <id>" before the song is written
        return write(service);
    });
    if (!written.ok()) {
        const QString why = QString::fromStdString(written.error().message);
        const bool ofFolder = !importing || written.error().code.rfind("ws.store.", 0) == 0;
        return importing ? R::fail(ofFolder ? "ai.new_song.workspace" : "ai.new_song.import", (chart ? tr("The chart could not be stored in the new song (%1).") : tr("The song could not be stored in the new folder (%1).")).arg(why).toStdString())
                         : R::fail("ai.new_song.workspace", tr("The song workspace could not be created (%1).").arg(why).toStdString());
    }
    StoredSong stored{dir, {}};
    if (auto st = doc->openWorkspace(dir, name); !st.ok()) {
        QString why = QString::fromStdString(st.error().message);
        if (!why.endsWith(QLatin1Char('.'))) why += QLatin1Char('.');
        stored.notOpened = tr("The new song is saved in %1, but not opened. %2 You find it in the recent songs (File > Start screen...).")
                               .arg(QDir::toNativeSeparators(dir), why);
    }
    return stored;
}

Result<QString> AiNewSongWindow::newFolder(StudioDocument* doc, const QString& songsFolder, const QString& title) {
    using R = Result<QString>;
    if (!doc || doc->workspaceService())
        return R::fail("ai.new_song.open", tr("A song is already open in this window; the new song was not saved.").toStdString());
    // The quick start's folder rule; " 2", " 3", ... until the place is free.
    const std::string base = composer::proposeFolderName(title.toStdString());
    QString dir;
    for (int n = 1; n < 100 && dir.isEmpty(); ++n) {
        const std::string folder = n == 1 ? base : base + " " + std::to_string(n);
        const auto check = composer::checkLocation(songsFolder.toStdString(), folder, {});
        if (!check.ok()) continue;
        const QString path = QString::fromStdString(check.path);
        if (!occupied(path)) dir = path;
    }
    if (dir.isEmpty() || !QDir().mkpath(dir))
        return R::fail("ai.new_song.folder", tr("The song folder cannot be created in %1 (permissions or disk). Nothing was saved.").arg(songsFolder).toStdString());
    return R(dir);
}

}  // namespace mg::gui
