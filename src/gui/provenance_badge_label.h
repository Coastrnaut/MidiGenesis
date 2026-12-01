#pragma once
// MG-471 provenance badge label: shows one authorship badge (person, Claude, Qwen, local model, algorithmic, mock,
// replay, unknown provider, system) as its symbol and text in the kind's MG-312 token colour of the current theme; the
// accessible name is the full badge text, so the kind never depends on colour. Mock and replay badges never name a model.
#include <QLabel>

#include "midigenesis/orchestration/provenance_badges.h"

namespace mg::gui {

class ProvenanceBadgeLabel : public QLabel {
    Q_OBJECT
public:
    explicit ProvenanceBadgeLabel(QWidget* parent = nullptr);
    void setBadge(const orch::ProvenanceBadge& badge);
    const orch::ProvenanceBadge& badge() const { return badge_; }
    QColor badgeColor() const { return color_; }

private:
    orch::ProvenanceBadge badge_;
    QColor color_;
};

}  // namespace mg::gui
