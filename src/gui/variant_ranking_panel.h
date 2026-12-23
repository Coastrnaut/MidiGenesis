#pragma once
// MG-506 variant ranking panel: the person chooses what to rank the candidates of a task by - symbolic metric criteria
// (more, less or a target band, with weights), their own recorded choices (with a weight) and variety - and how to
// place candidates with unknown values. Rank shows each position with the numbers that placed it, unknown criteria
// named, the known share of weight and the inputs fingerprint. The ranking approves nothing: there is no approve or
// promote control here, and nothing is written. Shown in the Compare candidates dock (Ranking tab).
#include <QString>
#include <QStringList>
#include <QWidget>

#include "midigenesis/orchestration/variant_ranking.h"

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QListWidget;
class QPushButton;

namespace mg::gui {

class VariantRankingPanel : public QWidget {
    Q_OBJECT
public:
    explicit VariantRankingPanel(ws::WorkspaceService& song, QWidget* parent = nullptr);
    bool setTaskOf(const QString& candidateRecordHash);
    bool addMetricCriterion(const QString& metric, analysis::ObjectiveSense sense, double weight, double low = 0.0, double high = 1.0);
    void clearCriteria();
    void setPreferenceWeight(double weight);
    void setDiversity(double diversity);
    void setUnknownLast(bool on);
    bool rank();
    QStringList criteriaLines() const;
    QStringList resultLines() const;
    QString explanation(int position) const;  // 1-based
    QString inputsHash() const;
    QString statusText() const;

private:
    ws::WorkspaceService* song_;
    ws::TaskId task_;
    bool have_ = false;
    orch::RankingCriteria criteria_;
    orch::VariantRanking ranking_{};
    QComboBox* metric_ = nullptr;
    QComboBox* sense_ = nullptr;
    QDoubleSpinBox* weight_ = nullptr;
    QDoubleSpinBox* low_ = nullptr;
    QDoubleSpinBox* high_ = nullptr;
    QPushButton* add_ = nullptr;
    QPushButton* clear_ = nullptr;
    QListWidget* criteriaList_ = nullptr;
    QDoubleSpinBox* preferenceWeight_ = nullptr;
    QDoubleSpinBox* diversity_ = nullptr;
    QCheckBox* unknownLast_ = nullptr;
    QPushButton* rank_ = nullptr;
    QListWidget* results_ = nullptr;
    QLabel* fingerprint_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
