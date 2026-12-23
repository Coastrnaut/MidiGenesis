#pragma once
// MG-1414 album panel: the workspace album's tracks in album order, and the album commands create, add track, order,
// check and export. Every action runs the same studio command as `studio album ...` (mg::studio::executeRequest on the
// document's workspace), so an export from the panel writes the same bundle files, byte for byte, as `studio album
// export`. Works only when the document is attached to a song workspace. Docked in the studio window as "dockAlbum"
// (View > Panels > Album, Arrange page, professional level).
// MG-3946: "Section boundaries of the selected track" lists the core MG-1422 boundary report of the album track chosen
// in the track list; selecting a row (click, keyboard, Enter to replay) plays the core excerpt of that boundary's play
// range (two bars around) through the studio's one transport as the candidate audition "album-boundary" and stops at the
// range's length. The focus alone chooses no row in either list. Without an audio output (or a transport) the play is refused in words before anything is loaded.
// Contract: specs/3946-mg-3946-album-range-playback/contracts/album-range-playback.md.
#include <functional>
#include <optional>

#include <QString>
#include <QStringList>
#include <QWidget>

#include "document.h"
#include "midigenesis/analysis/boundary_report.h"
#include "midigenesis/core/json.h"

class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QTimer;

namespace mg::qt {
class TransportService;
}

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

    // MG-3946
    void setTransport(qt::TransportService* transport) { transport_ = transport; }
    void setAudioDeviceCheck(std::function<bool()> check) { deviceCheck_ = std::move(check); }  // true: an output exists
    bool selectTrack(const QString& id);  // lists that track's boundaries; false when the album has no such track
    bool playBoundary(int k);             // 1-based; false when refused (the status says why)
    bool checkRangeEnd();                 // stops at the range length (or when the excerpt ended); true when it stopped
    QStringList boundaryRows() const;
    std::optional<analysis::BoundaryPlayRange> playedRange() const { return played_; }
    double rangeLength() const { return rangeLength_; }
    static QString boundaryRowText(const analysis::BoundaryEntry& e);

public slots:
    void refresh();

private:
    bool runCommand(const char* command, Json params, const QString& done);
    struct TrackSong {
        Composition song;
        std::string revision;
    };
    std::optional<TrackSong> trackSong(const QString& id, QString* why) const;
    void fillBoundaries();
    void releaseRange();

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
    QListWidget* boundaries_ = nullptr;
    QTimer* rangeTimer_ = nullptr;
    qt::TransportService* transport_ = nullptr;
    std::function<bool()> deviceCheck_;
    QString track_;  // the album track whose boundaries are listed ("" = none chosen)
    bool refilling_ = false;
    std::optional<analysis::BoundaryPlayRange> played_;
    double rangeLength_ = 0.0;
};

}  // namespace mg::gui
