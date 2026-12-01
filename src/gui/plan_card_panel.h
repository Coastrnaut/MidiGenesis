#pragma once
// MG-451 plan card panel: a read-only, plain-language view of the song's plan (sections, chords, themes, tracks, key,
// tempo, meter, estimated duration) with an "Advanced" toggle that shows the canonical MGL text of exactly the same
// plan. It shows the accepted (or detached) plan of the current version, or an offline preview planned from the brief
// in a BriefPanel. Nothing here writes: no version, plan, draft or history changes, no provider contact. Not docked yet
// (seam for MG-402..406).
#include <QString>
#include <QWidget>
#include <optional>

#include "document.h"
#include "midigenesis/composer/plan_card.h"

class QLabel;
class QPlainTextEdit;
class QPushButton;
class QCheckBox;

namespace mg::gui {

class BriefPanel;

class PlanCardPanel : public QWidget {
    Q_OBJECT
public:
    PlanCardPanel(StudioDocument* doc, BriefPanel* brief, QWidget* parent = nullptr);

    bool showStoredPlan();     // false when there is no workspace or no plan (the card says so)
    bool previewFromBrief();   // false when the brief cannot be planned (the card says why)
    void setAdvancedVisible(bool visible);
    QString cardText() const;
    QString advancedText() const;
    QString sourceText() const;
    const std::optional<composer::PlanCard>& card() const { return card_; }

private:
    void showCard();

    StudioDocument* doc_;
    BriefPanel* brief_;
    QLabel* source_ = nullptr;
    QPlainTextEdit* text_ = nullptr;
    QCheckBox* advanced_ = nullptr;
    QPlainTextEdit* mgl_ = nullptr;
    QPushButton* stored_ = nullptr;
    QPushButton* preview_ = nullptr;
    std::optional<composer::PlanCard> card_;
};

}  // namespace mg::gui
