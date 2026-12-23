#pragma once
// MG-4123: Edit > Fit words to melody... (contract: specs/4123-mg-4123-words-fitted-to-existing-melody/contracts/lyric-fit.md).
// The person picks a part (the first lead part is chosen), types marked words and presses Fit: the report (the same lines as
// `studio lyric fit`) is shown and nothing changes. Save keeps the words in the song as one undoable step (one version when
// the song is a workspace); every note stays as it is. A part without notes: "This part has no melody to fit." and Save
// stays unavailable. Tab order: part, words, Fit, Save, Close. Offline, no provider.
#include <QDialog>
#include <QString>

#include "midigenesis/core/score.h"

class QComboBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;

namespace mg::gui {

class StudioDocument;

class LyricFitDialog : public QDialog {
    Q_OBJECT
public:
    explicit LyricFitDialog(StudioDocument* doc, QWidget* parent = nullptr);
    QComboBox* partBox() const { return parts_; }
    QPlainTextEdit* wordsBox() const { return words_; }
    QPushButton* fitButton() const { return fit_; }
    QPushButton* saveButton() const { return save_; }
    QPushButton* closeButton() const { return close_; }
    QLabel* reportLabel() const { return report_; }
    // Shows the fit of the words on the chosen part; changes nothing. True when it can be saved.
    bool fit();
    // Keeps the words that Fit showed in the song as one step; true on success (the dialog then closes).
    bool save();
    QString statusText() const { return status_; }

private:
    void invalidate();

    StudioDocument* doc_;
    QComboBox* parts_;
    QPlainTextEdit* words_;
    QPushButton* fit_;
    QPushButton* save_;
    QPushButton* close_;
    QLabel* report_;
    StableId fittedTrack_ = 0;
    QString fittedWords_;
    QString status_;
};

}  // namespace mg::gui
