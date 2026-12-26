#pragma once
// MG-451 plan card panel: a read-only, plain-language view of the song's plan (sections, chords, themes, tracks, key,
// tempo, meter, estimated duration) with an "Advanced" toggle that shows the canonical MGL text of exactly the same
// plan. It shows the accepted (or detached) plan of the current version, or an offline preview planned from the brief
// in a BriefPanel. Nothing here writes: no version, plan, draft or history changes, no provider contact.
// Shown in the composer tabs
// (Plan card).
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
    // MG-592: shows a stored AI plan proposal (MGL text) as a preview card naming its source; writes nothing.
    bool showProposedPlan(const QString& mglText, const QString& source);
    // MG-3985: the card shows a plan proposal (not a preview, the song's stored plan or an approved plan).
    bool showsProposedPlan() const { return proposed_ && card_.has_value(); }
    // MG-3775: the approved (adopted) plan of the AI song flow, shown on reopen; `source` names it. Writes nothing.
    bool showApprovedPlan(const QString& mglText, const QString& source);
    void setAdvancedVisible(bool visible);
    // MG-466 follow-up ("Edit plan"): emits editPlanRequested with composer::planDraftFromCard of the shown card and the
    // brief panel's brief (when not empty); false when no card is shown. Writes nothing.
    bool editPlan();
    QString cardText() const;
    QString advancedText() const;
    QString sourceText() const;
    const std::optional<composer::PlanCard>& card() const { return card_; }

signals:
    void editPlanRequested(const mg::orch::PlanDraft& draft);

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
    QPushButton* edit_ = nullptr;
    std::optional<composer::PlanCard> card_;
    bool proposed_ = false;  // MG-3985
};

}  // namespace mg::gui
