#pragma once
// MG-276 evaluation visualization (studio presentation layer). Table models over the Qt-free
// analysis::EvaluationView, a painted plot (self-similarity heatmap, tension/energy curves) and a panel with
// per-track breakdown, candidate differences and JSON/CSV export. All computation stays in mg_core.
#include <QAbstractTableModel>
#include <QImage>
#include <QPalette>
#include <QWidget>

#include "document.h"
#include "midigenesis/analysis/evaluation_view.h"

class QLabel;
class QPushButton;
class QTabWidget;
class QTableView;

namespace mg::gui {

class OriginalityPanel;

// Bar x bar similarity; DisplayRole "0.000", BackgroundRole heat colour, ToolTipRole "bars i / j: value".
class SimilarityHeatmapModel : public QAbstractTableModel {
    Q_OBJECT
public:
    using QAbstractTableModel::QAbstractTableModel;
    void setMatrix(std::vector<std::vector<double>> m);
    int rowCount(const QModelIndex& parent = {}) const override;
    int columnCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation o, int role = Qt::DisplayRole) const override;
    static QColor heatColor(double v);  // 0 -> white, 1 -> dark blue

private:
    std::vector<std::vector<double>> m_;
};

// Rows = bars; columns: bar, tension, energy ("unknown" for bars without material).
class CurveModel : public QAbstractTableModel {
    Q_OBJECT
public:
    using QAbstractTableModel::QAbstractTableModel;
    void setCurves(std::vector<analysis::CurvePoint> tension, std::vector<analysis::CurvePoint> energy);
    int rowCount(const QModelIndex& parent = {}) const override;
    int columnCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation o, int role = Qt::DisplayRole) const override;

private:
    std::vector<analysis::CurvePoint> t_, e_;
};

// Rows = tracks; columns: track, notes, then one column per breakdown metric.
class TrackBreakdownModel : public QAbstractTableModel {
    Q_OBJECT
public:
    using QAbstractTableModel::QAbstractTableModel;
    void setBreakdown(std::vector<std::string> ids, std::vector<analysis::TrackBreakdown> tracks);
    int rowCount(const QModelIndex& parent = {}) const override;
    int columnCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation o, int role = Qt::DisplayRole) const override;

private:
    std::vector<std::string> ids_;
    std::vector<analysis::TrackBreakdown> tracks_;
};

// Rows = metrics (largest |delta| first); columns: metric, A, B, delta (B - A).
class CandidateDiffModel : public QAbstractTableModel {
    Q_OBJECT
public:
    using QAbstractTableModel::QAbstractTableModel;
    void setDifferences(std::vector<analysis::CandidateDifference> d);
    const std::vector<analysis::CandidateDifference>& differences() const { return d_; }
    int rowCount(const QModelIndex& parent = {}) const override;
    int columnCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation o, int role = Qt::DisplayRole) const override;

private:
    std::vector<analysis::CandidateDifference> d_;
};

// MG-2797: the plot's colours, read from its palette at paint time. A light palette (base lightness 128 or more) gives the
// MG-276 colours, so the light image is unchanged; a dark palette (dark, high-contrast) gives the base colour, the border
// colour and fixed light curve and heatmap colours with at least 3:1 contrast against the dark themes' base.
struct PlotColours {
    bool dark = false;
    QColor background, frame, tension, energy, ink;
    QColor heat(double v) const;  // similarity 0 -> background (dark) or white (light), 1 -> darkest/lightest cell
};

// Painted plot: heatmap in the left square, tension (red) and energy (green) polylines on the right.
class EvaluationPlot : public QWidget {
    Q_OBJECT
public:
    explicit EvaluationPlot(QWidget* parent = nullptr);
    void setView(const analysis::EvaluationView* v) { view_ = v; update(); }
    QImage render(QSize size) const;                       // offscreen rendering (tests, export)
    QRect heatmapRect(QSize size) const;                   // where the heatmap is drawn
    QRect curveRect(QSize size) const;                     // where the curves are drawn
    QPoint curvePoint(QSize size, int bar, double v) const;  // pixel of a curve value
    static QColor tensionColor() { return QColor(200, 30, 30); }
    static QColor energyColor() { return QColor(20, 150, 60); }
    static PlotColours coloursFor(const QPalette& palette);  // MG-2797

protected:
    void paintEvent(QPaintEvent*) override;

private:
    const analysis::EvaluationView* view_ = nullptr;
    void paintOn(QPainter& p, QSize size) const;
};

class EvaluationPanel : public QWidget {
    Q_OBJECT
public:
    explicit EvaluationPanel(StudioDocument* doc, QWidget* parent = nullptr);
    void refresh();  // recomputes from the document now
    void setCandidates(const Composition& a, const Composition& b, const QString& nameA, const QString& nameB);
    bool exportJson(const QString& path, QString* error = nullptr) const;
    bool exportCsv(const QString& path, QString* error = nullptr) const;
    const analysis::EvaluationView& view() const { return view_; }
    SimilarityHeatmapModel* heatmapModel() const { return heat_; }
    CurveModel* curveModel() const { return curves_; }
    TrackBreakdownModel* breakdownModel() const { return breakdown_; }
    CandidateDiffModel* diffModel() const { return diff_; }
    EvaluationPlot* plot() const { return plot_; }
    bool stale() const { return stale_; }
    OriginalityPanel* originality() const { return originality_; }  // MG-3808: references and the near-literal screen

protected:
    void showEvent(QShowEvent* e) override;

private:
    StudioDocument* doc_;
    analysis::EvaluationView view_;
    QString nameA_, nameB_;
    bool stale_ = true;
    bool refreshQueued_ = false;
    SimilarityHeatmapModel* heat_;
    CurveModel* curves_;
    TrackBreakdownModel* breakdown_;
    CandidateDiffModel* diff_;
    EvaluationPlot* plot_;
    OriginalityPanel* originality_;
    QLabel* status_;
    QPushButton *refreshBtn_, *jsonBtn_, *csvBtn_;
};

}  // namespace mg::gui
