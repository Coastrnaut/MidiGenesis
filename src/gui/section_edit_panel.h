#pragma once
// MG-437 section editing panel: choose a section, an operation and the note/harmony policy, preview the exact result,
// then commit it as one undo step through StudioDocument::apply (the MG-327 workspace bridge seam). The Studio
// 2.0 shell hosts it in the dock "Section inspector" (dockSectionEdit). Any document change invalidates the preview
// (commit disabled).
#include <QWidget>

#include <optional>
#include <string>

#include "document.h"
#include "midigenesis/arrange/section_edit.h"

class QComboBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;

namespace mg::gui {

class SectionEditPanel : public QWidget {
    Q_OBJECT
public:
    explicit SectionEditPanel(StudioDocument* doc, QWidget* parent = nullptr);
    // Select the section to edit (e.g. from ArrangementTimelineView::sectionActivated). Out of range is ignored.
    void setSection(int index);
    bool preview();  // computes a preview; false when refused (the reason is shown)
    bool commit();   // commits the current preview; false when none, stale or refused
    bool hasValidPreview() const { return pending_.has_value(); }
    QString summaryText() const;
    QString statusText() const;
    arrange::SectionEditRequest request() const;

private:
    void rebuildSections();
    void updateControls();
    void invalidate(const QString& why);

    StudioDocument* doc_;
    QComboBox* section_ = nullptr;
    QComboBox* operation_ = nullptr;
    QComboBox* target_ = nullptr;
    QSpinBox* value_ = nullptr;
    QComboBox* notes_ = nullptr;
    QComboBox* harmony_ = nullptr;
    QPushButton* preview_ = nullptr;
    QPushButton* commit_ = nullptr;
    QPlainTextEdit* summary_ = nullptr;
    QLabel* status_ = nullptr;
    struct Pending {
        arrange::SectionEditRequest request;
        std::string fingerprint;
        QString label;
    };
    std::optional<Pending> pending_;
    bool committing_ = false;
};

}  // namespace mg::gui
