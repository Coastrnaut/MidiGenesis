#pragma once
// MG-502 compare metrics panel: for 1..8 stored candidates (and, by default, their base version as the reference
// column) it shows one row per symbolic metric with the measured raw value and units, normalized value and confidence
// per column, "unknown (reason)" where the registry cannot measure, the advisory target range and fit, and the
// difference from the reference column. Localized findings and the full provenance (inputs, metric registry, style,
// fingerprint) are listed below. Measurements only: no score, no ranking, nothing written.
// Shown in the Compare candidates dock (Metrics tab).
// MG-1385: "By section" shows the metrics of the selected rows (before a selection, the ones that changed most) once
// per section and version, "unmeasured (reason)" where there is no value, and draws the focused metric with a gap there.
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

// MG-1385: the section values of one metric; every version has its own line style and point shape.
class SectionLinesView : public QWidget {
    Q_OBJECT
public:
    explicit SectionLinesView(QWidget* parent = nullptr);
    // Draws the metric's lines out of `lines` (both pointers stay the caller's); null clears the drawing.
    void setLines(const orch::SectionLines* lines, const orch::MetricComparison* comparison, const QString& metric);
    QSize sizeHint() const override { return {480, 140}; }
    int pointCount() const { return points_; }  // drawn points = measured values

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    const orch::SectionLines* lines_ = nullptr;
    const orch::MetricComparison* comparison_ = nullptr;
    QString metric_;
    int points_ = 0;
};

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
    // MG-1385: the metrics shown by section and the section table's cells.
    const orch::SectionLines& sections() const { return lines_; }
    QString sectionCellText(int row, int column) const;
    QString sectionNoteText() const;
    SectionLinesView* sectionDrawing() const { return drawing_; }

private:
    void fillTable();
    std::vector<std::string> chosenMetrics() const;  // MG-1385
    void fillSections();
    void drawFocused();

    ws::WorkspaceService* song_;
    QStringList candidates_;
    orch::MetricComparison comparison_{};
    bool have_ = false;
    bool filling_ = false;  // the upper table is being filled: ignore its selection changes
    orch::SectionMeasures measures_;
    QString measureError_;
    orch::SectionLines lines_;
    QLabel* inputs_ = nullptr;
    QCheckBox* baseRef_ = nullptr;
    QCheckBox* changedOnly_ = nullptr;
    QComboBox* style_ = nullptr;
    QLineEdit* filter_ = nullptr;
    QPushButton* compare_ = nullptr;
    QTableWidget* table_ = nullptr;
    QLabel* sampleNote_ = nullptr;  // MG-2630 FR-005
    QLabel* sectionNote_ = nullptr;
    QTableWidget* sections_ = nullptr;
    SectionLinesView* drawing_ = nullptr;
    QListWidget* findings_ = nullptr;
    QPlainTextEdit* provenance_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
