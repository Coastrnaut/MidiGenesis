// MG-276 evaluation visualization panel (presentation only; data from analysis::buildEvaluationView).
#include "evaluation.h"

#include <algorithm>
#include <cmath>

#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QSaveFile>
#include <QTabWidget>
#include <QTableView>
#include <QTimer>
#include <QVBoxLayout>

#include "editors.h"
#include "midigenesis/analysis/calibration.h"
#include "originality_panel.h"

namespace mg::gui {

namespace {
QString fmt(const std::optional<double>& v) { return v ? QString::number(*v, 'f', 3) : QObject::tr("unknown"); }
QTableView* makeTable(QAbstractItemModel* m, const QString& name, QWidget* parent) {
    auto* t = new QTableView(parent);
    t->setModel(m);
    t->setAccessibleName(name);
    t->horizontalHeader()->setStretchLastSection(true);
    nameTableCornerButton(t);
    return t;
}
bool writeText(const QString& path, const std::string& text, QString* error) {
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly)) { if (error) *error = f.errorString(); return false; }
    f.write(QByteArray::fromStdString(text));
    if (!f.commit()) { if (error) *error = f.errorString(); return false; }
    return true;
}
}  // namespace

// ---------------- models ----------------
void SimilarityHeatmapModel::setMatrix(std::vector<std::vector<double>> m) { beginResetModel(); m_ = std::move(m); endResetModel(); }
int SimilarityHeatmapModel::rowCount(const QModelIndex& p) const { return p.isValid() ? 0 : static_cast<int>(m_.size()); }
int SimilarityHeatmapModel::columnCount(const QModelIndex& p) const { return p.isValid() ? 0 : static_cast<int>(m_.size()); }
QColor SimilarityHeatmapModel::heatColor(double v) {
    v = std::clamp(v, 0.0, 1.0);
    return QColor(static_cast<int>(255 - 235 * v), static_cast<int>(255 - 195 * v), static_cast<int>(255 - 115 * v));
}
QVariant SimilarityHeatmapModel::data(const QModelIndex& i, int role) const {
    if (!i.isValid() || i.row() >= rowCount() || i.column() >= columnCount()) return {};
    const double v = m_[static_cast<std::size_t>(i.row())][static_cast<std::size_t>(i.column())];
    if (role == Qt::DisplayRole) return QString::number(v, 'f', 3);
    if (role == Qt::UserRole) return v;
    if (role == Qt::BackgroundRole) return heatColor(v);
    if (role == Qt::ToolTipRole) return tr("bars %1 / %2: similarity %3").arg(i.row() + 1).arg(i.column() + 1).arg(v, 0, 'f', 3);
    return {};
}
QVariant SimilarityHeatmapModel::headerData(int s, Qt::Orientation, int role) const {
    return role == Qt::DisplayRole ? QVariant(tr("Bar %1").arg(s + 1)) : QVariant();
}

void CurveModel::setCurves(std::vector<analysis::CurvePoint> t, std::vector<analysis::CurvePoint> e) {
    beginResetModel(); t_ = std::move(t); e_ = std::move(e); endResetModel();
}
int CurveModel::rowCount(const QModelIndex& p) const { return p.isValid() ? 0 : static_cast<int>(std::max(t_.size(), e_.size())); }
int CurveModel::columnCount(const QModelIndex& p) const { return p.isValid() ? 0 : 3; }
QVariant CurveModel::data(const QModelIndex& i, int role) const {
    if (!i.isValid() || i.row() >= rowCount()) return {};
    const auto r = static_cast<std::size_t>(i.row());
    std::optional<double> v;
    if (i.column() == 1 && r < t_.size()) v = t_[r].value;
    if (i.column() == 2 && r < e_.size()) v = e_[r].value;
    if (role == Qt::DisplayRole) return i.column() == 0 ? QVariant(i.row() + 1) : QVariant(fmt(v));
    if (role == Qt::UserRole && i.column() > 0) return v ? QVariant(*v) : QVariant();
    return {};
}
QVariant CurveModel::headerData(int s, Qt::Orientation o, int role) const {
    if (role != Qt::DisplayRole) return {};
    if (o == Qt::Vertical) return s + 1;
    return s == 0 ? tr("Bar") : s == 1 ? tr("Tension (proxy)") : tr("Energy (proxy)");
}

void TrackBreakdownModel::setBreakdown(std::vector<std::string> ids, std::vector<analysis::TrackBreakdown> tracks) {
    beginResetModel(); ids_ = std::move(ids); tracks_ = std::move(tracks); endResetModel();
}
int TrackBreakdownModel::rowCount(const QModelIndex& p) const { return p.isValid() ? 0 : static_cast<int>(tracks_.size()); }
int TrackBreakdownModel::columnCount(const QModelIndex& p) const { return p.isValid() ? 0 : 2 + static_cast<int>(ids_.size()); }
QVariant TrackBreakdownModel::data(const QModelIndex& i, int role) const {
    if (!i.isValid() || i.row() >= rowCount() || i.column() >= columnCount()) return {};
    const auto& t = tracks_[static_cast<std::size_t>(i.row())];
    if (i.column() == 0) return role == Qt::DisplayRole ? QVariant(QString::fromStdString(t.name)) : QVariant();
    if (i.column() == 1) return role == Qt::DisplayRole ? QVariant(static_cast<qulonglong>(t.notes)) : QVariant();
    const auto k = static_cast<std::size_t>(i.column() - 2);
    if (k >= t.metrics.size()) return {};
    const auto& m = t.metrics[k];
    if (role == Qt::DisplayRole) return m.unknown ? tr("unknown") : QString::number(m.value, 'f', 3);
    if (role == Qt::UserRole) return m.unknown ? QVariant() : QVariant(m.value);
    if (role == Qt::ToolTipRole) return QString::fromStdString(m.explanation);
    return {};
}
QVariant TrackBreakdownModel::headerData(int s, Qt::Orientation o, int role) const {
    if (role != Qt::DisplayRole || o != Qt::Horizontal) return {};
    if (s == 0) return tr("Track");
    if (s == 1) return tr("Notes");
    const auto k = static_cast<std::size_t>(s - 2);
    return k < ids_.size() ? QVariant(QString::fromStdString(ids_[k])) : QVariant();
}

void CandidateDiffModel::setDifferences(std::vector<analysis::CandidateDifference> d) { beginResetModel(); d_ = std::move(d); endResetModel(); }
int CandidateDiffModel::rowCount(const QModelIndex& p) const { return p.isValid() ? 0 : static_cast<int>(d_.size()); }
int CandidateDiffModel::columnCount(const QModelIndex& p) const { return p.isValid() ? 0 : 4; }
QVariant CandidateDiffModel::data(const QModelIndex& i, int role) const {
    if (!i.isValid() || i.row() >= rowCount()) return {};
    const auto& d = d_[static_cast<std::size_t>(i.row())];
    if (role == Qt::DisplayRole) {
        switch (i.column()) {
            case 0: return QString::fromStdString(d.metricId);
            case 1: return fmt(d.a);
            case 2: return fmt(d.b);
            case 3: return d.delta ? QString::number(*d.delta, 'f', 3) : tr("n/a");
        }
    }
    if (role == Qt::UserRole && i.column() == 3) return d.delta ? QVariant(*d.delta) : QVariant();
    return {};
}
QVariant CandidateDiffModel::headerData(int s, Qt::Orientation o, int role) const {
    if (role != Qt::DisplayRole || o != Qt::Horizontal) return {};
    switch (s) {
        case 0: return tr("Metric");
        case 1: return tr("A");
        case 2: return tr("B");
        case 3: return tr("B - A");
    }
    return {};
}

// ---------------- plot ----------------
EvaluationPlot::EvaluationPlot(QWidget* parent) : QWidget(parent) {
    setObjectName("evaluationPlot");
    setAccessibleName(tr("Evaluation plot: self-similarity heatmap and tension/energy curves"));
    setMinimumSize(320, 160);
}
QRect EvaluationPlot::heatmapRect(QSize s) const {
    const int side = std::max(0, std::min(s.width() / 2, s.height()) - 8);
    return QRect(4, 4, side, side);
}
QRect EvaluationPlot::curveRect(QSize s) const {
    const int left = s.width() / 2 + 4;
    return QRect(left, 4, std::max(0, s.width() - left - 4), std::max(0, s.height() - 8));
}
QPoint EvaluationPlot::curvePoint(QSize s, int bar, double v) const {
    const QRect r = curveRect(s);
    const int bars = view_ ? std::max(1, view_->bars) : 1;
    const double x = bars > 1 ? r.left() + (r.width() - 1) * static_cast<double>(bar) / (bars - 1) : r.left() + (r.width() - 1) / 2.0;
    const double y = r.bottom() - (r.height() - 1) * std::clamp(v, 0.0, 1.0);
    return QPoint(static_cast<int>(std::lround(x)), static_cast<int>(std::lround(y)));
}
PlotColours EvaluationPlot::coloursFor(const QPalette& palette) {
    PlotColours c;
    c.background = palette.color(QPalette::Base);
    c.dark = c.background.lightness() < 128;
    if (c.dark) {
        c.frame = palette.color(QPalette::Mid);
        c.tension = QColor(0xFF, 0x78, 0x78);
        c.energy = QColor(0x6E, 0xDC, 0x8C);
        c.ink = QColor(0x96, 0xC8, 0xFF);
    } else {
        c.frame = QColor(160, 160, 160);
        c.tension = tensionColor();
        c.energy = energyColor();
        c.ink = SimilarityHeatmapModel::heatColor(1.0);
    }
    return c;
}
QColor PlotColours::heat(double v) const {
    if (!dark) return SimilarityHeatmapModel::heatColor(v);
    v = std::clamp(v, 0.0, 1.0);
    auto mix = [v](int a, int b) { return static_cast<int>(std::lround(a + (b - a) * v)); };
    return QColor(mix(background.red(), ink.red()), mix(background.green(), ink.green()), mix(background.blue(), ink.blue()));
}
void EvaluationPlot::paintOn(QPainter& p, QSize s) const {
    const PlotColours col = coloursFor(palette());  // MG-2797: the theme's colours, the MG-276 colours on a light theme
    p.fillRect(QRect(QPoint(0, 0), s), col.background);
    if (!view_) return;
    const auto& m = view_->selfSimilarity;
    const QRect h = heatmapRect(s);
    if (!m.empty() && h.width() > 0) {
        const double cell = static_cast<double>(h.width()) / static_cast<double>(m.size());
        for (std::size_t i = 0; i < m.size(); ++i)
            for (std::size_t j = 0; j < m.size(); ++j) {
                QRectF c(h.left() + j * cell, h.top() + i * cell, cell, cell);
                p.fillRect(c, col.heat(m[i][j]));
            }
    }
    const QRect cr = curveRect(s);
    p.setPen(col.frame);
    p.drawRect(cr.adjusted(0, 0, -1, -1));
    auto drawCurve = [&](const std::vector<analysis::CurvePoint>& c, const QColor& col) {
        p.setPen(QPen(col, 2));
        std::optional<QPoint> prev;
        for (const auto& pt : c) {
            if (!pt.value) { prev.reset(); continue; }
            QPoint q = curvePoint(s, pt.bar, *pt.value);
            if (prev) p.drawLine(*prev, q); else p.drawPoint(q);
            prev = q;
        }
    };
    drawCurve(view_->energy, col.energy);
    drawCurve(view_->tension, col.tension);
}
QImage EvaluationPlot::render(QSize size) const {
    QImage img(size, QImage::Format_ARGB32);
    QPainter p(&img);
    paintOn(p, size);
    return img;
}
void EvaluationPlot::paintEvent(QPaintEvent*) {
    QPainter p(this);
    paintOn(p, size());
}

// ---------------- panel ----------------
EvaluationPanel::EvaluationPanel(StudioDocument* doc, QWidget* parent) : QWidget(parent), doc_(doc) {
    setObjectName("evaluationPanel");
    setAccessibleName(tr("Evaluation visualization"));
    heat_ = new SimilarityHeatmapModel(this);
    curves_ = new CurveModel(this);
    breakdown_ = new TrackBreakdownModel(this);
    diff_ = new CandidateDiffModel(this);
    plot_ = new EvaluationPlot(this);
    plot_->setView(&view_);
    auto* tabs = new QTabWidget(this);
    tabs->setAccessibleName(tr("Evaluation views"));
    tabs->addTab(plot_, tr("Plot"));
    tabs->addTab(makeTable(heat_, tr("Self-similarity matrix"), this), tr("Self-similarity"));
    tabs->addTab(makeTable(curves_, tr("Tension and energy curves"), this), tr("Curves"));
    tabs->addTab(makeTable(breakdown_, tr("Per-track metric breakdown"), this), tr("Tracks"));
    tabs->addTab(makeTable(diff_, tr("Candidate differences"), this), tr("Differences"));
    originality_ = new OriginalityPanel(doc_, this);  // MG-3808; scrolls, so that the dock can stay low
    auto* originalityPage = new QScrollArea(this);
    originalityPage->setAccessibleName(tr("Originality page"));
    originalityPage->setWidgetResizable(true);
    originalityPage->setWidget(originality_);
    tabs->addTab(originalityPage, tr("Originality"));
    refreshBtn_ = new QPushButton(tr("Refresh"), this);
    refreshBtn_->setObjectName("evaluationRefresh");
    refreshBtn_->setAccessibleName(tr("Refresh evaluation"));
    jsonBtn_ = new QPushButton(tr("Export JSON..."), this);
    jsonBtn_->setObjectName("evaluationExportJson");
    jsonBtn_->setAccessibleName(tr("Export evaluation as JSON"));
    csvBtn_ = new QPushButton(tr("Export CSV..."), this);
    csvBtn_->setObjectName("evaluationExportCsv");
    csvBtn_->setAccessibleName(tr("Export evaluation as CSV"));
    status_ = new QLabel(tr("Proxies of measurable properties, not quality judgements."), this);
    status_->setWordWrap(true);
    auto* buttons = new QHBoxLayout;
    buttons->addWidget(refreshBtn_);
    buttons->addWidget(jsonBtn_);
    buttons->addWidget(csvBtn_);
    buttons->addStretch();
    auto* lay = new QVBoxLayout(this);
    lay->addWidget(status_);
    lay->addLayout(buttons);
    lay->addWidget(tabs, 1);
    connect(refreshBtn_, &QPushButton::clicked, this, &EvaluationPanel::refresh);
    connect(jsonBtn_, &QPushButton::clicked, this, [this] {
        const QString p = QFileDialog::getSaveFileName(this, tr("Export evaluation"), QString(), tr("JSON (*.json)"));
        QString err;
        if (!p.isEmpty() && !exportJson(p, &err)) status_->setText(tr("Export failed: %1").arg(err));
    });
    connect(csvBtn_, &QPushButton::clicked, this, [this] {
        const QString p = QFileDialog::getSaveFileName(this, tr("Export evaluation"), QString(), tr("CSV (*.csv)"));
        QString err;
        if (!p.isEmpty() && !exportCsv(p, &err)) status_->setText(tr("Export failed: %1").arg(err));
    });
    // Lazy: recompute only while visible (per-track metrics are not free); otherwise mark stale.
    // Coalesced: many document changes in one event-loop pass cause at most one recompute, and only while visible.
    connect(doc_, &StudioDocument::changed, this, [this] {
        stale_ = true;
        if (!isVisible() || refreshQueued_) return;
        refreshQueued_ = true;
        QTimer::singleShot(0, this, [this] { refreshQueued_ = false; if (stale_ && isVisible()) refresh(); });
    });
}

void EvaluationPanel::showEvent(QShowEvent* e) {
    QWidget::showEvent(e);
    if (stale_) refresh();
}

void EvaluationPanel::refresh() {
    auto v = analysis::buildEvaluationView(doc_->comp());
    view_ = v.ok() ? v.value() : analysis::EvaluationView{};
    heat_->setMatrix(view_.selfSimilarity);
    curves_->setCurves(view_.tension, view_.energy);
    breakdown_->setBreakdown(view_.breakdownMetricIds, view_.tracks);
    plot_->setView(&view_);
    stale_ = false;
}

void EvaluationPanel::setCandidates(const Composition& a, const Composition& b, const QString& nameA, const QString& nameB) {
    nameA_ = nameA;
    nameB_ = nameB;
    diff_->setDifferences(analysis::candidateDifferences(analysis::computeSymbolicMetrics(a), analysis::computeSymbolicMetrics(b)));
}

bool EvaluationPanel::exportJson(const QString& path, QString* error) const {
    auto root = Json::parse(analysis::evaluationViewJson(view_));
    auto diffs = Json::parse(analysis::differencesJson(diff_->differences(), nameA_.toStdString(), nameB_.toStdString()));
    if (!root.ok() || !diffs.ok()) { if (error) *error = tr("internal JSON error"); return false; }
    Json out = root.value();
    out[std::string("candidates")] = diffs.value();
    return writeText(path, out.dump(1) + "\n", error);
}

bool EvaluationPanel::exportCsv(const QString& path, QString* error) const {
    const std::string s = analysis::evaluationViewCsv(view_) + analysis::differencesLongCsv(diff_->differences());
    return writeText(path, s, error);
}

}  // namespace mg::gui
