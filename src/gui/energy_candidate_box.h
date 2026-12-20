#pragma once
// MG-1679 (CAP-0242 AC-2): the Energy candidate box. It answers the Energy curve panel's "Request generation" with an
// offline candidate (arrange::makeEnergyCandidate) and shows the section's measured energy now and in the candidate,
// with Accept (one undo step, refused when the song changed since) and Discard (song unchanged). Non-modal; one box
// per window, a new request replaces its candidate.
#include <optional>

#include <QWidget>

#include "midigenesis/arrange/energy_candidate.h"
#include "midigenesis/arrange/energy_curve.h"

class QLabel;
class QPushButton;

namespace mg::gui {

class StudioDocument;

class EnergyCandidateBox : public QWidget {
    Q_OBJECT
public:
    EnergyCandidateBox(StudioDocument* doc, QWidget* parent = nullptr);
    // Makes a candidate for the request and shows it (or the refusal). True when a candidate is shown.
    bool request(const mg::arrange::EnergyGenerationRequest& r);
    bool accept(QString* error = nullptr);  // applies the candidate as one undo step
    void discard();                         // drops the candidate; the song is unchanged
    const std::optional<mg::arrange::EnergyCandidate>& candidate() const { return candidate_; }
    QString statusText() const;

private:
    void refresh();
    StudioDocument* doc_;
    std::optional<mg::arrange::EnergyCandidate> candidate_;
    QLabel* summary_ = nullptr;
    QLabel* status_ = nullptr;
    QPushButton* accept_ = nullptr;
    QPushButton* discard_ = nullptr;
};

}  // namespace mg::gui
