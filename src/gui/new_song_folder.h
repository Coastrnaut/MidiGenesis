#pragma once
// MG-5250: where new songs are saved. The page New song, New song with AI and a song opened from an AI batch all ask here, each time.
#include <QSettings>
#include <QString>
#include <QWidget>
#include <functional>

#include "midigenesis/core/result.h"
#include "midigenesis/qt/studio_profile.h"

class QLabel;
class QPushButton;

namespace mg::gui {

inline constexpr const char* kNewSongFolderKey = "songs/newSongFolder";

struct NewSongFolder {
    QString path;     // the folder in use; empty only when nothing is set and the computer has no Documents folder
    bool chosen = false;
    QString ignored;  // a stored value that is no full path; the default is used
};
NewSongFolder newSongFolder(const QSettings& settings);
QString defaultNewSongFolder();  // Documents/MidiGenesis
// Refused with the reason when a song folder can't be made there; the earlier value stays. Empty: back to the default.
Status setNewSongFolder(QSettings& settings, const QString& folder);

// Both look only and make nothing.
QString whyFolderUnusable(const QString& folder);  // empty: new songs can be saved there
QString folderWarning(const QString& folder);      // a synced folder or a network share, in the words of the page New song; else empty
// A folder in the person's user folder when `folder` is synced or a network share, and that one isn't; else empty.
// With a profile of its own the studio has no user folder to propose (qt::studioHomeFolder), so it is empty, too.
QString suggestedSongFolder(const QString& folder, const QString& home = qt::studioHomeFolder());

// The page in Settings > Advanced.
class NewSongFolderPage : public QWidget {
    Q_OBJECT
public:
    using Picker = std::function<QString(const QString& start)>;
    explicit NewSongFolderPage(QString settingsFile, QWidget* parent = nullptr, QString home = qt::studioHomeFolder());
    void setPicker(Picker p) { pick_ = std::move(p); }  // tests: in the place of the system's folder window

signals:
    void folderChanged();

private:
    void refresh(const QString& said = {});
    void use(const QString& folder);

    QString file_, home_;
    Picker pick_;
    QLabel* folder_;
    QLabel* note_;
    QPushButton* suggest_;
    QPushButton* standard_;
};

}  // namespace mg::gui
