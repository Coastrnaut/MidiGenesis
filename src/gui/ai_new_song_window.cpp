// MG-3660: the new-song window. See ai_new_song_window.h.
#include "ai_new_song_window.h"

#include <QDir>
#include <QFileInfo>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

#include "ai_answer_box.h"
#include "ai_verb_panel.h"
#include "brief_editor.h"
#include "document.h"
#include "midigenesis/composer/quickstart.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/orchestration/sentence_song.h"
#include "midigenesis/workspace/chart_project.h"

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
}  // namespace

AiNewSongWindow::AiNewSongWindow(StudioDocument* doc, QString songsFolder, QWidget* parent)
    : QDialog(parent), doc_(doc), songsFolder_(std::move(songsFolder)) {
    setObjectName(QStringLiteral("aiNewSongWindow"));
    setWindowTitle(tr("New song with AI"));
    setAccessibleName(tr("New song with AI"));
    setModal(false);
    svc_.emplace(ws::WorkspaceService::create(staging_, "New song with AI").take());  // in memory: nothing on disk
    auto* lay = new QVBoxLayout(this);
    status_ = new QLabel(tr("The new song is kept in memory until you apply the AI's song; nothing is saved before that."), this);
    status_->setObjectName(QStringLiteral("aiNewSongStatus"));
    status_->setWordWrap(true);
    status_->setAccessibleName(tr("New song status"));
    lay->addWidget(status_);
    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    panel_ = new AiVerbPanel(*svc_, "main", scroll);
    scroll->setWidget(panel_);
    // MG-4260: a song that is opened meanwhile keeps the calls of this window in its record; the preview says so.
    panel_->setRecordSong([this] { return doc_ ? doc_->workspaceService() : nullptr; });
    panel_->setSongInMemory(true);
    lay->addWidget(scroll, 1);
    auto* close = new QPushButton(tr("Close"), this);
    close->setObjectName(QStringLiteral("aiNewSongClose"));
    close->setAccessibleName(tr("Close without saving a song"));
    connect(close, &QPushButton::clicked, this, &QDialog::reject);  // Escape also rejects (QDialog)
    lay->addWidget(close);
    connect(panel_, &AiVerbPanel::resultApplied, this, [this](const QString& sentence, bool wholeChart) { store(sentence, wholeChart); });
    resize(760, 640);
}

AiNewSongWindow::~AiNewSongWindow() = default;

QString AiNewSongWindow::statusText() const { return status_->text(); }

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
    if (panel_->busy() || !panel_->releaseResult()) {  // MG-4260: a request runs, or the person goes back to the unsaved song
        show();
        raise();
        activateWindow();
        return;
    }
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
    const QString title = firstWords(sentence, 6);
    const auto stored = [&]() -> Result<QString> {
        if (wholeChart) {
            auto source = cp::chartSourceOf(score);
            const auto dialect = chart::dialectFromName(score.metadata.count(cp::kDialectKey) ? score.metadata.at(cp::kDialectKey) : std::string());
            if (!source.ok() || !dialect)
                return Result<QString>::fail("ai.new_song.no_chart", tr("The applied reply is not a chart song; nothing was saved.").toStdString());
            const std::string writer = score.metadata.count(cp::kWriterKey) ? score.metadata.at(cp::kWriterKey) : std::string("claude");
            return storeChartSong(doc_, songsFolder_, title, source.value(), *dialect, writer);
        }
        // MG-4260: an edit of a song that has no folder yet, or the offline song: the song as it stands here.
        auto dir = newFolder(doc_, songsFolder_, title);
        if (!dir.ok()) return dir;
        ws::WorkspaceService& made = *doc_->workspaceService();
        auto base = made.snapshot("main");
        auto env = ws::envelopeFromScore(score);
        if (!base.ok() || !env.ok())
            return Result<QString>::fail("ai.new_song.import", tr("The song could not be stored in the new folder (%1).").arg(QString::fromStdString(base.ok() ? env.error().message : base.error().message)).toStdString());
        ws::ChangeRequest req;
        req.branch = "main";
        req.baseToken = base.value().token.str();
        req.proposed = std::move(env).take();
        req.kind = ws::ChangeKind::ManualEdit;
        req.reason = "New song window";
        req.scope = "song";
        if (auto c = made.commit(req, ws::Actor::user()); !c.ok())
            return Result<QString>::fail("ai.new_song.import", tr("The song could not be stored in the new folder (%1).").arg(QString::fromStdString(c.error().message)).toStdString());
        return dir;
    }();
    if (!stored.ok()) {
        notStored(QString::fromStdString(stored.error().message));
        return;
    }
    const QString dir = stored.value();
    saved_ = dir;
    const auto* run = panel_->answerBox()->applied() ? nullptr : panel_->proofE()->run();  // whose Apply this is
    const bool written = wholeChart && run && run->outcome == "applied";
    panel_->answerStored(written && orch::sentence::recordBrief(*doc_->workspaceService(), *run).ok());
    emit songStored(dir);
    if (mayCloseNow()) return accept();
    const QString why = panel_->closesWhenStopped() ? status_->text() : tr("This window stays open because of another answer or request of the AI.");
    status_->setText(tr("The song is stored in %1.").arg(QDir::toNativeSeparators(dir)) + QLatin1Char(' ') + why);
}

Result<QString> AiNewSongWindow::storeChartSong(StudioDocument* doc, const QString& songsFolder, const QString& title,
                                                const std::string& chartText, chart::Dialect dialect, const std::string& writer) {
    using R = Result<QString>;
    auto made = newFolder(doc, songsFolder, title);
    if (!made.ok()) return made;
    ws::Actor person = ws::Actor::user();
    person.fileImport = true;
    auto imported = cp::importChart(*doc->workspaceService(), "main", chartText, dialect, writer, person);
    if (!imported.ok())
        return R::fail("ai.new_song.import", tr("The chart could not be stored in the new song (%1).").arg(QString::fromStdString(imported.error().message)).toStdString());
    return made;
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
    if (auto st = doc->attachWorkspace(dir, title.isEmpty() ? QString::fromLatin1(composer::kUntitledFolder) : title); !st.ok())
        return R::fail("ai.new_song.workspace", tr("The song workspace could not be created (%1).").arg(QString::fromStdString(st.error().message)).toStdString());
    return R(dir);
}

}  // namespace mg::gui
