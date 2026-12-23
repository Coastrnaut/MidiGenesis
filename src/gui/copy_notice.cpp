// MG-4260: see copy_notice.h.
#include "copy_notice.h"

#include <QCoreApplication>

#include "ai_verb_transport.h"
#include "midigenesis/qt/transcript_cipher.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/transcripts.h"

namespace mg::gui {

CopyNotice::CopyNotice(ws::WorkspaceService* own, QWidget* parent) : QLabel(parent), own_(own) {
    setTextFormat(Qt::PlainText);
    setWordWrap(true);
    setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    setAccessibleDescription(QCoreApplication::translate("CopyNotice", "Whether the open song keeps an encrypted copy of what you send"));
    forget();
}

QString CopyNotice::songName(const ws::WorkspaceService& song) {
    return QString::fromStdString(song.info().title.empty() ? song.info().id.str() : song.info().title);
}

QString CopyNotice::textFor(const VerbTransport* transport) const {
    if (!transport || !transport->keptInSongRecord()) return {};
    ws::WorkspaceService* song = recordSong();
    if (!song) return {};
    const auto settings = ws::TranscriptVault(song->store()).settings();
    if (!settings.ok() || !settings.value().enabled) return {};
    const auto cipher = qt::makePlatformTranscriptCipher();
    if (!cipher || cipher->scheme() == "unavailable") return {};  // no copy is kept on this computer
    return QCoreApplication::translate("CopyNotice",
                                       "Transcripts are on for the open song \"%1\": an encrypted copy of what you send and of the answer will be kept in that song.")
        .arg(songName(*song));
}

void CopyNotice::sending() {
    const ws::WorkspaceService* song = recordSong();
    sentId_ = song ? song->info().id.str() : std::string();
}

ws::WorkspaceService* CopyNotice::sentSong() const {
    ws::WorkspaceService* song = recordSong();
    return song && song->info().id.str() == sentId_ ? song : nullptr;
}

void CopyNotice::tell(const VerbTransport* transport) {
    setText(textFor(transport));
    setVisible(!text().isEmpty());
}

void CopyNotice::forget() {
    clear();
    setVisible(false);
}

bool CopyNotice::stillTrue(const VerbTransport* transport) {
    if (textFor(transport) == text()) return true;
    tell(transport);
    return false;
}

}  // namespace mg::gui
