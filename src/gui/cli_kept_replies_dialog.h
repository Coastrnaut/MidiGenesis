#pragma once
// MG-4903: Tools > Claude Code replies... Lists the answers of Claude Code that the studio keeps as files, also those of earlier starts and
// of other songs, and shows the text of one. It writes, deletes and sends nothing. The words are defaults that wait for the owner.
#include <QDialog>
#include <QString>

#include <string>
#include <vector>

#include "midigenesis/ai/cli_kept_replies.h"

class QLabel;
class QListWidget;
class QPlainTextEdit;
class QPushButton;

namespace mg::gui {

class CliKeptRepliesDialog : public QDialog {
    Q_OBJECT
public:
    explicit CliKeptRepliesDialog(QWidget* parent = nullptr);
    // Reads the list again. `dataDir`: the data folder of the Claude Code route; `openSong`: the id of the open song, or "".
    void showReplies(const QString& dataDir, const std::string& openSong);

private:
    void choose(int row);

    QLabel* note_;
    QListWidget* list_;
    QLabel* place_;
    QPlainTextEdit* text_;
    QPushButton* copy_;
    std::vector<ai::CliKeptReply> replies_;
    QString chosen_;  // the text as it was read; the editor may change line ends
};

}  // namespace mg::gui
