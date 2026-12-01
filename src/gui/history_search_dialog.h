#pragma once
// MG-387 history search dialog: the studio surface of midigenesis/workspace/history_search.h. The person filters every
// retained version by author (person, agent role, system), provider profile and model, a time window, instrument (track
// name, "program:<n>" or "trk:<id>"), section (label or "bar:<n>") and decision; results are newest first with time,
// author, provider, operation and the change summary. Read only: the dialog never writes. Keyboard: every control is in
// the tab order with an accessible name; Search is the default button; results are plain text (no colour-only cues).
#include <QDialog>
#include <QString>
#include <optional>

#include "midigenesis/workspace/history_search.h"

class QComboBox;
class QDateTimeEdit;
class QCheckBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;

namespace mg::gui {

class StudioDocument;

class HistorySearchDialog : public QDialog {
    Q_OBJECT
public:
    explicit HistorySearchDialog(StudioDocument* doc, QWidget* parent = nullptr);

    // Test and automation hooks (the same paths the controls use).
    QComboBox* authorBox() const { return author_; }
    QLineEdit* roleEdit() const { return role_; }
    QLineEdit* providerEdit() const { return provider_; }
    QLineEdit* modelEdit() const { return model_; }
    QLineEdit* instrumentEdit() const { return instrument_; }
    QLineEdit* sectionEdit() const { return section_; }
    QComboBox* decisionBox() const { return decision_; }
    QComboBox* branchBox() const { return branch_; }
    QCheckBox* windowCheck() const { return useWindow_; }
    QDateTimeEdit* fromEdit() const { return from_; }
    QDateTimeEdit* toEdit() const { return to_; }
    QListWidget* results() const { return results_; }
    QPushButton* searchButton() const { return search_; }
    bool search();                       // runs the query; fills the result list
    ws::HistoryQuery currentQuery() const;
    QString statusText() const;
    QString selectedRevision() const;    // "rev_..." of the selected result, or ""

private:
    StudioDocument* doc_;
    std::optional<ws::HistoryIndex> index_;
    QComboBox* author_ = nullptr;
    QLineEdit* role_ = nullptr;
    QLineEdit* provider_ = nullptr;
    QLineEdit* model_ = nullptr;
    QCheckBox* useWindow_ = nullptr;
    QDateTimeEdit* from_ = nullptr;
    QDateTimeEdit* to_ = nullptr;
    QLineEdit* instrument_ = nullptr;
    QLineEdit* section_ = nullptr;
    QComboBox* decision_ = nullptr;
    QComboBox* branch_ = nullptr;
    QListWidget* results_ = nullptr;
    QLabel* status_ = nullptr;
    QPushButton* search_ = nullptr;
};

}  // namespace mg::gui
