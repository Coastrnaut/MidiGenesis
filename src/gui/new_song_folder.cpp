// MG-5250: where new songs are saved. See new_song_folder.h.
#include "new_song_folder.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "midigenesis/composer/quickstart.h"
#include "midigenesis/core/song_location.h"
#include "midigenesis/qt/studio_profile.h"
#include "midigenesis/qt/usersettings.h"
#include "midigenesis/workspace_qt/project_lock.h"

namespace mg::gui {

namespace {
QString native(const QString& d) { return d.isEmpty() ? d : QDir::toNativeSeparators(QDir::cleanPath(d)); }
composer::LocationCheck check(const QString& folder) { return composer::checkLocation(folder.toStdString(), "Song", {}); }
bool fullPath(const QString& folder) {
    for (const auto& p : check(folder).problems)
        if (p.code == "composer.location.relative") return false;
    return true;
}
QString tr(const char* s) { return QObject::tr(s); }
}  // namespace

QString defaultNewSongFolder() {
    const QString docs = qt::studioDocumentsFolder();
    return docs.isEmpty() ? docs : native(QDir(docs).filePath(QStringLiteral("MidiGenesis")));
}

NewSongFolder newSongFolder(const QSettings& settings) {
    const QString kept = settings.value(QLatin1String(kNewSongFolderKey)).toString();
    if (kept.isEmpty()) return {defaultNewSongFolder(), false, {}};
    if (!fullPath(kept)) return {defaultNewSongFolder(), false, kept};
    return {native(kept), true, {}};
}

QString whyFolderUnusable(const QString& folder) {
    if (!fullPath(folder)) return tr("it isn't a full path");
    if (const auto c = check(folder); !c.ok()) {
        QString why = QString::fromStdString(c.problems.front().message);
        return why.endsWith(QLatin1Char('.')) ? why.chopped(1) : why;
    }
    bool found = false;
    for (QString at = QDir::cleanPath(folder);;) {
        const QFileInfo here(at);
        if (here.exists()) {
            if (!found && !here.isDir()) return tr("it is a file, not a folder");
            found = true;
            if (QFileInfo::exists(QDir(at).filePath(QLatin1String(ws::kDatabaseFileName)))) return tr("it is in the folder of a song");
        }
        const QString above = here.path();
        if (above == at) break;
        at = above;
    }
    return found ? QString() : tr("it can't be found, and no folder above it either");
}

Status setNewSongFolder(QSettings& settings, const QString& folder) {
    if (folder.isEmpty()) {
        settings.remove(QLatin1String(kNewSongFolderKey));
    } else {
        if (const QString why = whyFolderUnusable(folder); !why.isEmpty()) return Status::fail("songs.folder_unusable", why.toStdString());
        settings.setValue(QLatin1String(kNewSongFolderKey), native(folder));
    }
    settings.sync();
    if (settings.status() != QSettings::NoError) return Status::fail("songs.folder_not_stored", tr("the settings could not be written").toStdString());
    return okStatus();
}

QString folderWarning(const QString& folder) {
    const auto c = check(folder);
    return c.warnings.empty() ? QString() : QString::fromStdString(c.warnings.front().message);
}

QString suggestedSongFolder(const QString& folder, const QString& home) {
    if (home.isEmpty() || !locationRisk(folder.toStdString())) return {};
    const QString place = native(QDir(home).filePath(QStringLiteral("MidiGenesis Songs")));
    return locationRisk(place.toStdString()) ? QString() : place;
}

NewSongFolderPage::NewSongFolderPage(QString settingsFile, QWidget* parent, QString home)
    : QWidget(parent), file_(std::move(settingsFile)), home_(std::move(home)) {
    setObjectName(QStringLiteral("newSongFolderPage"));
    pick_ = [this](const QString& start) { return QFileDialog::getExistingDirectory(this, tr("Folder for new songs"), start); };
    auto* lay = new QVBoxLayout(this);
    lay->setContentsMargins(0, 0, 0, 0);
    folder_ = new QLabel(this);
    folder_->setObjectName(QStringLiteral("newSongFolderPath"));
    folder_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    note_ = new QLabel(this);
    note_->setObjectName(QStringLiteral("newSongFolderNote"));
    for (QLabel* l : {folder_, note_}) {
        l->setWordWrap(true);
        lay->addWidget(l);
    }
    auto* row = new QHBoxLayout;
    auto* choose = new QPushButton(tr("Choose another folder..."), this);
    choose->setObjectName(QStringLiteral("newSongFolderChoose"));
    suggest_ = new QPushButton(this);
    suggest_->setObjectName(QStringLiteral("newSongFolderSuggest"));
    standard_ = new QPushButton(tr("Use the default folder"), this);
    standard_->setObjectName(QStringLiteral("newSongFolderDefault"));
    for (QPushButton* b : {choose, suggest_, standard_}) {
        b->setAutoDefault(false);
        row->addWidget(b);
    }
    row->addStretch(1);
    lay->addLayout(row);
    connect(choose, &QPushButton::clicked, this, [this] {
        if (const QString d = pick_(newSongFolder(*qt::openUserSettings(file_)).path); !d.isEmpty()) use(d);
    });
    connect(suggest_, &QPushButton::clicked, this, [this] { use(suggestedSongFolder(newSongFolder(*qt::openUserSettings(file_)).path, home_)); });
    connect(standard_, &QPushButton::clicked, this, [this] { use(QString()); });
    refresh();
}

void NewSongFolderPage::use(const QString& folder) {
    auto settings = qt::openUserSettings(file_);
    const Status st = setNewSongFolder(*settings, folder);
    if (st.ok()) {
        refresh();
        emit folderChanged();
        return;
    }
    refresh(tr("%1 isn't used for new songs: %2. The folder stays %3.")
                .arg(native(folder), QString::fromStdString(st.error().message), newSongFolder(*settings).path));
}

void NewSongFolderPage::refresh(const QString& said) {
    const NewSongFolder now = newSongFolder(*qt::openUserSettings(file_));
    folder_->setText(now.path.isEmpty() ? tr("No Documents folder was found. Choose a folder for new songs.") : now.path);
    folder_->setAccessibleName(tr("Folder for new songs: %1").arg(folder_->text()));
    QStringList notes;
    if (!said.isEmpty()) notes << said;
    if (!now.ignored.isEmpty()) notes << tr("The stored folder \"%1\" isn't a full path, so the default folder is used.").arg(now.ignored);
    if (const QString warning = folderWarning(now.path); !warning.isEmpty()) notes << tr("Warning: %1").arg(warning);
    if (now.chosen)
        if (const QString why = whyFolderUnusable(now.path); !why.isEmpty()) notes << tr("New songs can't be saved there at the moment: %1.").arg(why);
    note_->setText(notes.join(QLatin1Char('\n')));
    note_->setAccessibleName(note_->text());
    note_->setVisible(!notes.isEmpty());
    const QString place = suggestedSongFolder(now.path, home_);
    suggest_->setText(tr("Use %1").arg(place));
    suggest_->setVisible(!place.isEmpty());
    standard_->setEnabled(now.chosen || !now.ignored.isEmpty());
}

}  // namespace mg::gui
