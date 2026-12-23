#pragma once
// MG-4260: the line above Send that says, before anything is sent, that an encrypted copy of the request and the answer will be
// kept in another song than the one shown here. The new-song window works on a song in memory, but the studio's connection keeps
// each call in the record of the open song (MG-4207). Hidden when no such copy will be kept.
#include <QLabel>
#include <QString>

#include <functional>
#include <string>

namespace mg::ws {
class WorkspaceService;
}

namespace mg::gui {

class VerbTransport;

class CopyNotice : public QLabel {
public:
    // The open song in whose record the studio keeps the calls of this window; null when no song is open. GUI thread.
    using RecordSong = std::function<ws::WorkspaceService*()>;
    explicit CopyNotice(QWidget* parent = nullptr);

    void setRecordSong(RecordSong song) { song_ = std::move(song); }
    bool otherSong() const { return static_cast<bool>(song_); }
    ws::WorkspaceService* recordSong() const { return song_ ? song_() : nullptr; }

    void tell(const VerbTransport* transport);       // for a new preview
    void forget();                                   // no preview is shown
    bool stillTrue(const VerbTransport* transport);  // false: it changed since the preview; the line now says what holds
    QString textFor(const VerbTransport* transport) const;  // empty: no copy will be kept in another song
    void sending();  // remembers whose record the call about to be sent goes to
    ws::WorkspaceService* sentSong() const;  // that song while it is still the open one, else null
    static QString songName(const ws::WorkspaceService& song);

private:
    RecordSong song_;
    std::string sentId_;
};

}  // namespace mg::gui
