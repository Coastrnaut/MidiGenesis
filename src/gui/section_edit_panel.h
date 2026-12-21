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
#include "midigenesis/arrange/section_fill.h"
#include "midigenesis/arrange/shorten.h"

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
    // MG-3778: shorten the song to a number of bars, keeping the peak section. The preview lists the removed bars,
    // sections and the tracks (with roles) that lose notes; Accept is enabled only while that preview is current.
    void setShortenTarget(int bars);
    void setShortenPeak(int section);  // -1 = the most energetic section
    bool previewShorten();
    bool acceptShorten();
    bool hasShortenPreview() const { return pendingShorten_.has_value(); }
    // MG-3834: a drum fill in the bar before the chosen section. The preview changes nothing; Keep applies exactly the
    // preview as one undo step and Discard drops it. One preview (edit, shorten or fill) exists at a time.
    void setFillPart(StableId track);  // a drum part of the song; ignored otherwise
    void setFillVariation(int number);  // 1..9999
    bool previewFill();
    bool keepFill();
    void discardFill();
    const arrange::SectionFillPreview* fillPreview() const { return pendingFill_ ? &*pendingFill_ : nullptr; }

signals:
    void fillPreviewChanged();  // a fill preview appeared, was replaced or is gone

private:
    void rebuildSections();
    void rebuildFillParts();
    void dropFill();  // forgets the fill preview and says so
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
    QSpinBox* shortenTarget_ = nullptr;  // MG-3778
    QComboBox* shortenPeak_ = nullptr;
    QPushButton* shortenPreview_ = nullptr;
    QPushButton* shortenAccept_ = nullptr;
    QComboBox* fillPart_ = nullptr;  // MG-3834
    QSpinBox* fillVariation_ = nullptr;
    QPushButton* fillPreview_ = nullptr;
    QPushButton* fillKeep_ = nullptr;
    QPushButton* fillDiscard_ = nullptr;
    QPlainTextEdit* summary_ = nullptr;
    QLabel* status_ = nullptr;
    struct Pending {
        arrange::SectionEditRequest request;
        std::string fingerprint;
        QString label;
    };
    std::optional<Pending> pending_;
    struct PendingShorten {
        arrange::ShortenRequest request;
        std::string fingerprint;
        QString label;
    };
    std::optional<PendingShorten> pendingShorten_;  // MG-3778
    std::optional<arrange::SectionFillPreview> pendingFill_;  // MG-3834
    bool committing_ = false;
};

}  // namespace mg::gui
