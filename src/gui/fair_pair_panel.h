#pragma once
// Fair pair controls of the A/B page (MG-1384): the target track, the bars or the whole song, the seed and the one
// setting that side B has and side A doesn't, "Make a fair pair", and for the loaded pair how each side was made (seed,
// track, bars, method) with the verdict, all in words. A setting that can't do anything for the chosen bars, and the whole
// song while no setting can, are greyed out with the reason (mg::orch::checkFairRequest). The panel only collects and shows;
// the Compare dock makes the pair (mg::orch::makeFairPair) and reads the records.
#include <QString>
#include <QWidget>
#include <optional>
#include <vector>

#include "midigenesis/orchestration/fair_ab.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QPushButton;
class QSpinBox;

namespace mg::gui {

class FairPairPanel : public QWidget {
    Q_OBJECT
public:
    explicit FairPairPanel(QWidget* parent = nullptr);
    // The tracks and the length of the song the next pair starts from; keeps the chosen track. No tracks = `why` is shown
    // and the button is off.
    void setSong(const Composition* song, const QString& why);
    orch::FairPairRequest request() const;
    void setBusy(bool busy);
    void setStatus(const QString& text);
    // How the two loaded sides were made; nothing loaded clears the text.
    void setOrigins(const std::optional<orch::CandidateOrigin>& a, const std::optional<orch::CandidateOrigin>& b);
    QString statusText() const;
    QString originText() const;

signals:
    void makeRequested();
    void shown();

protected:
    void showEvent(QShowEvent* event) override;

private:
    void updateButtons();
    void updateChoices();  // what the chosen bars allow, with the reasons
    QComboBox* track_ = nullptr;
    QCheckBox* whole_ = nullptr;
    QSpinBox* from_ = nullptr;
    QSpinBox* to_ = nullptr;
    QSpinBox* seed_ = nullptr;
    QComboBox* setting_ = nullptr;
    QPushButton* make_ = nullptr;
    QLabel* reason_ = nullptr;  // why a choice is greyed out
    QLabel* origin_ = nullptr;
    QLabel* status_ = nullptr;
    bool busy_ = false;
    bool anyUnlocked_ = false;
    bool possible_ = true;            // the chosen setting can do something for the chosen bars
    std::optional<Composition> song_;  // the song the next pair starts from
    QString blocked_;  // why the request is unavailable, as shown
};

}  // namespace mg::gui
