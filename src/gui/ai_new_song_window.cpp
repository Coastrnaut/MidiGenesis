// MG-3660: the new-song window. See ai_new_song_window.h.
#include "ai_new_song_window.h"

#include <QDir>
#include <QFileInfo>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

#include "ai_verb_panel.h"
#include "brief_editor.h"
#include "document.h"
#include "midigenesis/composer/quickstart.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/workspace/approval_author.h"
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
    panel_->proofE()->setSongInMemory(true);  // MG-3939: the song is in memory, so its draft line keeps nothing
    scroll->setWidget(panel_);
    lay->addWidget(scroll, 1);
    auto* close = new QPushButton(tr("Close"), this);
    close->setObjectName(QStringLiteral("aiNewSongClose"));
    close->setAccessibleName(tr("Close without saving a song"));
    connect(close, &QPushButton::clicked, this, &QDialog::reject);  // Escape also rejects (QDialog)
    lay->addWidget(close);
    connect(panel_, &AiVerbPanel::createApplied, this, [this] { store(); });
    resize(760, 640);
}

AiNewSongWindow::~AiNewSongWindow() = default;

QString AiNewSongWindow::statusText() const { return status_->text(); }

void AiNewSongWindow::prepareCreate(const QString& sentence) {
    panel_->setVerb(ai::verbs::Verb::Create);
    panel_->setSentence(sentence);
    (void)panel_->prepare();
    setProperty("mgSentence", sentence);
    show();
    raise();
    activateWindow();
}

void AiNewSongWindow::reject() {
    if (panel_->mayLoseReply()) QDialog::reject();
}

void AiNewSongWindow::notStored(const QString& reason) { status_->setText((reason + QLatin1Char(' ') + panel_->keepLastReply()).trimmed()); }

void AiNewSongWindow::store() {
    auto head = svc_->snapshot("main");
    if (!head.ok()) {
        notStored(tr("The AI's song could not be read (%1); nothing was saved.").arg(QString::fromStdString(head.error().message)));
        return;
    }
    const Composition& score = head.value().envelope.score;
    auto source = cp::chartSourceOf(score);
    const auto dialect = chart::dialectFromName(score.metadata.count(cp::kDialectKey) ? score.metadata.at(cp::kDialectKey) : std::string());
    if (!source.ok() || !dialect) {
        notStored(tr("The applied reply is not a chart song; nothing was saved."));
        return;
    }
    const std::string writer = score.metadata.count(cp::kWriterKey) ? score.metadata.at(cp::kWriterKey) : std::string("claude");
    // MG-4146: the AI's song keeps the model its Create named (the staging approval's provider), else unknown-model.
    std::optional<ws::ProviderRef> model;
    if (auto meta = svc_->revisionMetadata(head.value().revision.id.str()); meta.ok()) model = meta->provider;
    if (!model) model = ws::ProviderRef{"ai_verb.create", ws::modelLabel({})};
    auto stored = storeChartSong(doc_, songsFolder_, firstWords(property("mgSentence").toString(), 6), source.value(), *dialect, writer, model);
    if (!stored.ok()) {
        notStored(QString::fromStdString(stored.error().message));
        return;
    }
    saved_ = stored->folder;
    if (stored->notOpened.isEmpty()) emit songStored(saved_);
    else emit songKept(saved_, stored->notOpened);
    accept();
}

Result<AiNewSongWindow::StoredSong> AiNewSongWindow::storeChartSong(StudioDocument* doc, const QString& songsFolder, const QString& title,
                                                                    const std::string& chartText, chart::Dialect dialect,
                                                                    const std::string& writer, const std::optional<ws::ProviderRef>& model) {
    using R = Result<StoredSong>;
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
    const QString name = title.isEmpty() ? QString::fromLatin1(composer::kUntitledFolder) : title;
    // MG-4349: stored and closed before the document (and its question about an unsaved song) comes into play.
    bool importing = false;
    const auto written = StudioDocument::writeSongFolder(dir, name, [&](ws::WorkspaceService& service) -> Status {
        importing = true;
        ws::Actor person = ws::Actor::user();
        person.fileImport = !model;  // MG-4146: an AI's chart is the person's approval naming the model, not a file import
        auto imported = cp::importChart(service, "main", chartText, dialect, writer, person, {}, model);
        return imported.ok() ? okStatus() : Status(imported.error());
    });
    if (!written.ok()) {
        const QString why = QString::fromStdString(written.error().message);
        return importing ? R::fail("ai.new_song.import", tr("The chart could not be stored in the new song (%1).").arg(why).toStdString())
                         : R::fail("ai.new_song.workspace", tr("The song workspace could not be created (%1).").arg(why).toStdString());
    }
    StoredSong stored{dir, {}};
    if (auto st = doc->attachWorkspace(dir, name); !st.ok()) {
        QString why = QString::fromStdString(st.error().message);
        if (!why.endsWith(QLatin1Char('.'))) why += QLatin1Char('.');
        stored.notOpened = tr("The new song is saved in %1, but not opened. %2 You find it in the recent songs (File > Start screen...).")
                               .arg(QDir::toNativeSeparators(dir), why);
    }
    return stored;
}

}  // namespace mg::gui
