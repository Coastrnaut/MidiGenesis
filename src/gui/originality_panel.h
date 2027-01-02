#pragma once
// MG-3808: the page "Originality" of the Evaluation panel. A person chooses reference files, says for each whether it is
// their own work or who approved it, and runs the near-literal screen of the song on screen. The report comes from
// analysis::originalityScreenJson; this page only collects the references and shows the report. The bundle export of the
// window uses the same references. Nothing in the song changes, and the references are kept only until the program ends.
// Contract: specs/3808-mg-3808-originality-screen-studio-references-and-export/contracts/originality-page.md.
#include <QString>
#include <QWidget>
#include <optional>
#include <vector>

#include "document.h"
#include "midigenesis/analysis/originality_screen.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QTableWidget;

namespace mg::gui {

class OriginalityPanel : public QWidget {
    Q_OBJECT
public:
    explicit OriginalityPanel(StudioDocument* doc, QWidget* parent = nullptr);

    // Adds the file with what the fields of the page say. False when it is refused; the status line says why.
    bool addReferenceFile(const QString& path);
    void removeReference(int row);
    bool runScreen();  // false when there is nothing to screen, a run is going on or the screen refuses

    const std::vector<analysis::ScreenSource>& references() const { return references_; }
    analysis::ScreenMode mode() const;  // the choice of the page now; the bundle export uses it (MG-4007)
    const std::optional<Json>& report() const { return report_; }  // of the last run
    bool resultIsOld() const { return !oldBecause_.isEmpty(); }

private:
    void songChanged();
    void referencesChanged();
    void showReferences();
    void showResult();
    void updateButtons();
    void say(const QString& sentence);

    StudioDocument* doc_;
    std::vector<analysis::ScreenSource> references_;
    std::optional<Json> report_;
    std::string screenedSong_;  // the song the report belongs to
    QString oldBecause_;        // why the result is old ("" = it is not)
    bool running_ = false;

    QLineEdit *name_, *approver_, *version_;
    QComboBox *approval_, *mode_;
    QPushButton *add_, *remove_, *run_;
    QTableWidget* table_;
    QLabel* status_;
    QPlainTextEdit* result_;
};

}  // namespace mg::gui
