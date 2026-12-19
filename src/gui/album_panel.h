#pragma once
// MG-1414 album panel: the workspace album's tracks in album order, and the album commands create, add track, order,
// check and export. Every action runs the same studio command as `studio album ...` (mg::studio::executeRequest on the
// document's workspace), so an export from the panel writes the same bundle files, byte for byte, as `studio album
// export`. Works only when the document is attached to a song workspace. Docked in the studio window as "dockAlbum"
// (View > Panels > Album, Arrange page, professional level).
#include <QString>
#include <QStringList>
#include <QWidget>

#include "document.h"
#include "midigenesis/core/json.h"

class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;

namespace mg::gui {

class AlbumPanel : public QWidget {
    Q_OBJECT
public:
    // projectDir empty: the document's workspace folder at each action (the docked panel).
    AlbumPanel(StudioDocument* doc, QString projectDir = QString(), QWidget* parent = nullptr);

    QStringList trackIds() const;  // album order
    // Each runs the studio command and returns true on exit 0; message() holds the outcome or the error.
    bool createAlbum(const QString& title, const QString& keys);
    bool addTrack(const QString& mglPath, const QString& id);
    bool order(bool apply);
    bool check();
    bool exportTo(const QString& outDir);
    QString message() const;
    Json lastResult() const { return last_; }

public slots:
    void refresh();

private:
    bool runCommand(const char* command, Json params, const QString& done);

    StudioDocument* doc_;
    QString dir_;
    Json last_;
    QListWidget* tracks_ = nullptr;
    QLineEdit* title_ = nullptr;
    QLineEdit* keys_ = nullptr;
    QLineEdit* mgl_ = nullptr;
    QLineEdit* id_ = nullptr;
    QLineEdit* out_ = nullptr;
    QPlainTextEdit* status_ = nullptr;
};

}  // namespace mg::gui
