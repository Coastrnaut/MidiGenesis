#pragma once
// MG-502 compare metrics panel: for 1..8 stored candidates (and, by default, their base version as the reference
// column) it shows one row per symbolic metric with the measured raw value and units, normalized value and confidence
// per column, "unknown (reason)" where the registry cannot measure, the advisory target range and fit, and the
// difference from the reference column. Localized findings and the full provenance (inputs, metric registry, style,
// fingerprint) are listed below. Measurements only: no score, no ranking, nothing written. Not docked yet.
#include <QString>
#include <QStringList>
#include <QWidget>

#include "midigenesis/orchestration/compare_metrics.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QTableWidget;

namespace mg::gui {

class CompareMetricsPanel : public QWidget {
    Q_OBJECT
public:
    explicit CompareMetricsPanel(ws::WorkspaceService& song, QWidget* parent = nullptr);
    void setCandidates(const QStringList& recordHashes);
    void setBaseReference(bool on);
    void setChangedOnly(bool on);
    void setMetricFilter(const QString& text);  // substring of the metric id; empty = all
    // "" = the reference version's metadata style; "none" = registry neutral ranges; else a registry style name.
    bool setStyle(const QString& style);
    bool compare();
    int rowCount() const;
    int columnCount() const;
    QString cellText(int row, int column) const;
    QString headerText(int column) const;
    QStringList findingLines() const;
    QString provenanceText() const;
    QString statusText() const;
    const orch::MetricComparison& comparison() const { return comparison_; }

private:
    void fillTable();

    ws::WorkspaceService* song_;
    QStringList candidates_;
    orch::MetricComparison comparison_{};
    bool have_ = false;
    QLabel* inputs_ = nullptr;
    QCheckBox* baseRef_ = nullptr;
    QCheckBox* changedOnly_ = nullptr;
    QComboBox* style_ = nullptr;
    QLineEdit* filter_ = nullptr;
    QPushButton* compare_ = nullptr;
    QTableWidget* table_ = nullptr;
    QListWidget* findings_ = nullptr;
    QPlainTextEdit* provenance_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
