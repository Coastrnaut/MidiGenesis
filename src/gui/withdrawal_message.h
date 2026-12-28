#pragma once
// MG-4353: what the window says after a consent was taken back, for the Provider studio and for the Claude Code settings alike.
// Until the owner's yes to the new messages of specs/4353-mg-4353-revoke-means-all/contracts/revoke-messages.md it uses only
// sentences that the studio had before. No key, account or full path is ever part of them: a reason names a file only.
#include <QString>
#include <QStringList>
#include <optional>

class QLabel;

namespace mg::gui {

struct WithdrawalSaid {
    QString button;                    // the name of the button that was pressed
    QString taken;                     // what was taken back, for a withdrawal that was stored
    std::optional<QString> notStored;  // why it was not stored
    bool hadConsent = false;           // there was something to take back
    QStringList leftovers;             // files that kept an old entry
    bool stopped = false;              // a running request was stopped
    bool songBatchRuns = false;        // a song batch of this program ends before its next song
    bool batchAtProvider = false;      // a paid batch is open at the provider
};
QString withdrawalText(const WithdrawalSaid& s);

// Shows `text` on a line that stays, and tells a screen reader.
void sayOn(QLabel* line, const QString& text);

// The song batches that this program shows, in any of its windows. `approved`: one of them has an approval.
struct SongBatches {
    bool running = false;
    bool approved = false;
};
SongBatches songBatchesHere();

}  // namespace mg::gui
