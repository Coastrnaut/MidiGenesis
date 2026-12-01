// MG-471 provenance badge label.
#include "provenance_badge_label.h"

#include "agent_viz_style.h"
#include "midigenesis/orchestration/agent_viz.h"

namespace mg::gui {

ProvenanceBadgeLabel::ProvenanceBadgeLabel(QWidget* parent) : QLabel(parent) {
    setObjectName("provenanceBadge");
    setTextFormat(Qt::PlainText);
    setBadge(orch::ProvenanceBadge{});
}

void ProvenanceBadgeLabel::setBadge(const orch::ProvenanceBadge& badge) {
    badge_ = badge;
    const QString text = QString::fromStdString(badge.text());
    setText(text);
    setAccessibleName(text);
    color_ = agentVizColor(this, orch::vizCue(orch::authorKindWord(badge.kind)).colorToken);
    QPalette p = palette();
    p.setColor(QPalette::WindowText, color_);
    setPalette(p);
}

}  // namespace mg::gui
