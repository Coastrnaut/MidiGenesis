#pragma once
// MG-492 transcript controls: shows and changes whether the project keeps encrypted transcripts (default off) and for
// how long (1..365 days), lists stored transcripts as metadata only (never decrypting them), and deletes selected,
// all or expired transcripts after confirmation. Explains that transcripts are encrypted for this Windows account
// (normally only on this computer), are never included in project exports, that copies in earlier backups or exports
// can remain, and that deletion never touches the music, its history, candidates or the audit of each exchange.
// All changes go through mg::ws::TranscriptPort (the workspace writer path); this dialog has no database access.
#include <QDialog>
#include <filesystem>
#include <functional>
#include <string>

#include "midigenesis/workspace/transcripts.h"

class QCheckBox;
class QLabel;
class QPushButton;
class QSpinBox;
class QTableWidget;

namespace mg::gui {

// MG-5040: the records of a song's Claude requests outside the song, which "Delete all records" leaves. A folder is named when it
// holds a file, or when it can't be looked at; "" when nothing is there. Only looks; nothing is read, made or changed.
struct RecordsOutside {
    QString apiFolder;        // the song's folder under claude-api, when more is in it than what goes with the records
    QString cliFolder;        // the song's folder under claude-cli
    bool cliAnswers = false;  // it holds Claude Code's answers as plain text
    bool any() const { return !apiFolder.isEmpty() || !cliFolder.isEmpty(); }
};
RecordsOutside recordsOutsideSong(const std::filesystem::path& apiFolder, const std::filesystem::path& cliFolder, const std::string& songId);

class TranscriptControlsDialog : public QDialog {
    Q_OBJECT
public:
    using Confirmer = std::function<bool(const QString& question)>;
    explicit TranscriptControlsDialog(mg::ws::TranscriptPort& port, QWidget* parent = nullptr);

    // Replaces the confirmation prompt (default: a modal question whose default button is "No").
    void setConfirmer(Confirmer c) { confirm_ = std::move(c); }
    // MG-4776: runs after "Delete all records" deleted them, for what is kept about the song outside its folder.
    void setRecordsDeleted(std::function<void()> then) { recordsDeleted_ = std::move(then); }
    void setClock(std::function<mg::ws::UtcTime()> clock) { clock_ = std::move(clock); }
    // MG-5040: asked each time the window reads its state. Not set: nothing is said about records outside the song.
    void setRecordsOutside(std::function<RecordsOutside()> look);
    // Read-only projects (second instance): state is shown, changes are disabled with the reason.
    void setReadOnly(bool readOnly, const QString& reason);
    void refresh();

    // Actions (also bound to the buttons).
    void applySettings();
    void deleteSelected();
    void deleteAll();
    void deleteExpired();
    void deleteRecords();  // MG-4207: every record of an AI exchange, and every transcript with it

    QString infoText() const;
    QString statusText() const;
    int rowCount() const;
    // MG-4207: whether this computer can encrypt transcripts (default true); and why an empty list is empty ("" when the
    // list has rows): transcripts off, this computer cannot encrypt, or none kept yet (expired or deleted).
    void setEncryptionAvailable(bool available);
    QString emptyReasonText() const;
    // MG-4207: what is kept without text, also when transcripts are off, and how many records there are now.
    QString recordsText() const;

private:
    void setStatus(const QString& text);
    void updateEnabled();
    mg::ws::TranscriptPort& port_;
    Confirmer confirm_;
    std::function<void()> recordsDeleted_;
    std::function<RecordsOutside()> outsideOf_;
    QLabel* outside_ = nullptr;  // MG-5040: transcriptOutsideLabel
    std::function<mg::ws::UtcTime()> clock_;
    bool readOnly_ = false;
    QCheckBox* keep_ = nullptr;
    QSpinBox* retention_ = nullptr;
    QPushButton* apply_ = nullptr;
    QTableWidget* table_ = nullptr;
    QPushButton* deleteOne_ = nullptr;
    QPushButton* deleteAll_ = nullptr;
    QPushButton* purge_ = nullptr;
    QPushButton* deleteRecords_ = nullptr;  // MG-4207
    QLabel* records_ = nullptr;             // MG-4207: transcriptRecordsLabel
    std::size_t recordCount_ = 0;
    QLabel* info_ = nullptr;
    QLabel* status_ = nullptr;
    QLabel* empty_ = nullptr;  // MG-4207: transcriptEmptyLabel
    bool canEncrypt_ = true;
};

}  // namespace mg::gui
