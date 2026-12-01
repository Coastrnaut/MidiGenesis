#pragma once
// MG-442 arrangement template panel: browse the existing template catalog (filter by text and family), see a template's
// sections, preview how the open song would be re-arranged to it, and create a draft alternative. Nothing here changes
// the open song: in a workspace the alternative is a new alternative branch made by the person (main untouched); without
// a workspace it is a new .mgproj file at a path the person picks (an existing file is never overwritten). Not docked
// yet (the studio shell hosts it later, MG-392..406).
#include <QString>
#include <QWidget>
#include <optional>

#include "document.h"
#include "midigenesis/arrange/templates.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;

namespace mg::gui {

class ArrangementTemplatePanel : public QWidget {
    Q_OBJECT
public:
    explicit ArrangementTemplatePanel(StudioDocument* doc, QWidget* parent = nullptr);
    int listedCount() const;
    QString selectedTemplateId() const;
    bool selectTemplate(const QString& id);  // selects a listed template by id
    QString detailText() const;
    QString previewText() const;
    QString statusText() const;
    // Stores the previewed adaptation as a draft alternative. Legacy mode writes `legacyPath` when given, otherwise asks
    // for a file name. Returns false (status says why) when nothing was stored.
    bool createAlternative(const QString& legacyPath = {});
    QString lastBranch() const { return lastBranch_; }

private:
    void refill();
    void updateSelection();
    void repreview();

    StudioDocument* doc_;
    QLineEdit* filter_ = nullptr;
    QComboBox* family_ = nullptr;
    QListWidget* list_ = nullptr;
    QPlainTextEdit* detail_ = nullptr;
    QCheckBox* applyRoles_ = nullptr;
    QPlainTextEdit* preview_ = nullptr;
    QPushButton* create_ = nullptr;
    QLabel* status_ = nullptr;
    std::optional<arrange::TemplateAdaptation> adaptation_;
    QString previewToken_;  // document revision token the preview was computed against
    QString lastBranch_;
};

}  // namespace mg::gui
