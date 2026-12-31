// MG-502 compare metrics panel.
#include "compare_metrics_panel.h"

#include <QCheckBox>
#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPolygonF>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <optional>

#include "accessible_naming.h"
#include "midigenesis/analysis/metric_registry.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
QString n(double v) { return QString::number(v, 'g', 4); }
// MG-730 (R6-199): the registry card text of a metric (the same text the studio card and the MCP catalog show).
QString cardText(const std::string& id) {
    const analysis::MetricSpec* m = analysis::findMetricSpec(id);
    return m ? q(analysis::metricCardText(m->card)) : QObject::tr("Validity: unchecked. Metric %1 is not in the registry.").arg(q(id));
}

QString cell(const orch::MetricComparisonRow& row, const orch::ComparedValue& v) {
    if (v.unknown) return QObject::tr("unknown (%1)").arg(q(v.explanation));
    QString t = QObject::tr("%1 %2 | norm. %3 | conf. %4 | %5").arg(n(v.raw), q(row.units), n(v.value), n(v.confidence), q(analysis::targetFitName(v.fit)));
    if (v.delta) t += QObject::tr(" | diff %1%2").arg(*v.delta > 0 ? "+" : "", n(*v.delta));
    return t;
}

// MG-1385: versions are told apart by point shape and line style, never by colour. The style moves on by one after every
// four versions, so up to 16 versions differ.
std::size_t shapeOf(std::size_t column) { return column % 4; }
std::size_t styleOf(std::size_t column) { return (column + column / 4) % 4; }

QString lookOf(std::size_t column) {
    const QString shapes[] = {QObject::tr("circles"), QObject::tr("squares"), QObject::tr("triangles"), QObject::tr("crosses")};
    const QString styles[] = {QObject::tr("solid line"), QObject::tr("dashed line"), QObject::tr("dotted line"), QObject::tr("dash-dot line")};
    return shapes[shapeOf(column)] + QStringLiteral(", ") + styles[styleOf(column)];
}

Qt::PenStyle penOf(std::size_t column) {
    constexpr Qt::PenStyle styles[] = {Qt::SolidLine, Qt::DashLine, Qt::DotLine, Qt::DashDotLine};
    return styles[styleOf(column)];
}

void drawPoint(QPainter& p, const QPointF& at, std::size_t shape) {
    constexpr double r = 4.0;
    if (shape == 0) {
        p.drawEllipse(at, r, r);
    } else if (shape == 1) {
        p.drawRect(QRectF(at.x() - r, at.y() - r, 2 * r, 2 * r));
    } else if (shape == 2) {
        QPolygonF triangle;
        triangle << QPointF(at.x(), at.y() - r) << QPointF(at.x() + r, at.y() + r) << QPointF(at.x() - r, at.y() + r);
        p.drawPolygon(triangle);
    } else {
        p.drawLine(QPointF(at.x() - r, at.y() - r), QPointF(at.x() + r, at.y() + r));
        p.drawLine(QPointF(at.x() - r, at.y() + r), QPointF(at.x() + r, at.y() - r));
    }
}
}  // namespace

// ---------------- MG-1385 section drawing ----------------

SectionLinesView::SectionLinesView(QWidget* parent) : QWidget(parent) {
    setObjectName("compareMetricsSectionDrawing");
    setAccessibleName(tr("Drawing of the focused metric by section"));
    setMinimumHeight(110);
}

void SectionLinesView::setLines(const orch::SectionLines* lines, const orch::MetricComparison* comparison, const QString& metric) {
    lines_ = lines;
    comparison_ = comparison;
    metric_ = metric;
    points_ = 0;
    QStringList spoken;
    if (lines_ && comparison_)
        for (const auto& line : lines_->lines) {
            if (q(line.metric) != metric_) continue;
            QStringList values;
            for (std::size_t s = 0; s < line.values.size(); ++s) {
                values << q(lines_->sections[s].text() + ": " + orch::sectionValueText(line.values[s], line.units));
                points_ += line.values[s].measured ? 1 : 0;
            }
            spoken << q(comparison_->columns[line.column].label) + QStringLiteral(" - ") + values.join(QStringLiteral("; "));
        }
    setAccessibleDescription(spoken.isEmpty() ? tr("Nothing to draw.") : metric_ + QStringLiteral(". ") + spoken.join(QStringLiteral(". ")));
    setToolTip(accessibleDescription());
    update();
}

void SectionLinesView::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), palette().base());
    const QColor ink = palette().color(QPalette::Text);
    p.setPen(ink);
    if (!lines_ || !comparison_ || points_ == 0) {
        p.drawText(rect(), int(Qt::AlignCenter) | int(Qt::TextWordWrap),
                   metric_.isEmpty() ? tr("No section values to draw") : tr("%1: nothing could be measured in any section").arg(metric_));
        return;
    }
    std::optional<double> lowest, highest;
    for (const auto& line : lines_->lines) {
        if (q(line.metric) != metric_) continue;
        for (const auto& v : line.values) {
            if (!v.measured) continue;
            lowest = lowest ? std::min(*lowest, v.raw) : v.raw;
            highest = highest ? std::max(*highest, v.raw) : v.raw;
        }
    }
    double low = lowest.value_or(0.0), high = highest.value_or(0.0);
    const bool level = high <= low;  // all values equal: one line in the middle
    const int text = fontMetrics().height();
    const QRectF area(56, text + 8, std::max(10, width() - 66), std::max(10, height() - 2 * text - 18));
    p.drawText(QRectF(4, 2, width() - 8, text), int(Qt::AlignLeft), metric_);
    if (level) {
        p.drawText(QRectF(0, area.center().y() - text / 2.0, 52, text), int(Qt::AlignRight), n(high));
        low -= 0.5;
        high += 0.5;
    } else {
        p.drawText(QRectF(0, area.top() - text / 2.0, 52, text), int(Qt::AlignRight), n(high));
        p.drawText(QRectF(0, area.bottom() - text / 2.0, 52, text), int(Qt::AlignRight), n(low));
    }
    const double cellWidth = area.width() / double(lines_->sections.size());
    for (std::size_t s = 0; s < lines_->sections.size(); ++s) {
        const QRectF cell(area.left() + cellWidth * double(s), area.bottom() + 6, cellWidth, text);
        p.drawText(cell, int(Qt::AlignCenter), fontMetrics().elidedText(q(lines_->sections[s].name), Qt::ElideRight, int(cellWidth) - 4));
    }
    for (const auto& line : lines_->lines) {
        if (q(line.metric) != metric_) continue;
        std::optional<QPointF> before;
        for (std::size_t s = 0; s < line.values.size(); ++s) {
            if (!line.values[s].measured) {  // a gap, never a zero
                before.reset();
                continue;
            }
            const QPointF at(area.left() + cellWidth * (double(s) + 0.5), area.bottom() - area.height() * (line.values[s].raw - low) / (high - low));
            p.setPen(QPen(ink, 1.5, penOf(line.column)));
            if (before) p.drawLine(*before, at);
            p.setPen(QPen(ink, 1.5));
            drawPoint(p, at, shapeOf(line.column));
            before = at;
        }
    }
}

// ---------------- panel ----------------

CompareMetricsPanel::CompareMetricsPanel(ws::WorkspaceService& song, QWidget* parent) : QWidget(parent), song_(&song) {
    setObjectName("compareMetricsPanel");
    setAccessibleName(tr("Compare metrics"));
    auto* root = new QVBoxLayout(this);
    inputs_ = new QLabel(this);
    inputs_->setObjectName("compareMetricsInputs");
    inputs_->setAccessibleDescription(tr("Candidates being compared"));
    inputs_->setWordWrap(true);
    root->addWidget(inputs_);
    auto* opts = new QHBoxLayout();
    baseRef_ = new QCheckBox(tr("&Base version as reference"), this);
    baseRef_->setObjectName("compareMetricsBaseReference");
    baseRef_->setAccessibleName(tr("Use the base version of the first candidate as the reference column"));
    baseRef_->setChecked(true);
    changedOnly_ = new QCheckBox(tr("Changed &rows only"), this);
    changedOnly_->setObjectName("compareMetricsChangedOnly");
    changedOnly_->setAccessibleName(tr("Show only metrics whose value differs from the reference"));
    filter_ = new QLineEdit(this);
    filter_->setObjectName("compareMetricsFilter");
    filter_->setAccessibleName(tr("Filter metrics by id"));
    filter_->setPlaceholderText(tr("Filter metric id"));
    style_ = new QComboBox(this);
    style_->setObjectName("compareMetricsStyle");
    style_->setAccessibleName(tr("Style for the advisory target ranges"));
    style_->addItem(tr("Style from the song"), QString());
    style_->addItem(tr("No style (neutral ranges)"), QStringLiteral("none"));
    for (const auto& st : analysis::styleNames()) style_->addItem(q(st), q(st));
    opts->addWidget(baseRef_);
    opts->addWidget(changedOnly_);
    opts->addWidget(style_);
    opts->addWidget(filter_, 1);
    root->addLayout(opts);
    compare_ = new QPushButton(tr("Co&mpare"), this);
    compare_->setObjectName("compareMetricsRun");
    compare_->setAccessibleName(tr("Measure the chosen candidates side by side"));
    root->addWidget(compare_);
    table_ = new QTableWidget(this);
    table_->setObjectName("compareMetricsTable");
    table_->setAccessibleName(tr("Measured values per metric and candidate"));
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->verticalHeader()->setVisible(false);
    root->addWidget(table_, 3);
    sampleNote_ = new QLabel(this);  // MG-2630 FR-005: what the comparison rests on
    sampleNote_->setObjectName("compareMetricsSample");
    sampleNote_->setAccessibleDescription(tr("How many versions each column rests on"));
    sampleNote_->setWordWrap(true);
    root->addWidget(sampleNote_);
    sectionNote_ = new QLabel(this);
    sectionNote_->setObjectName("compareMetricsSectionNote");
    sectionNote_->setAccessibleDescription(tr("Which metrics are shown by section"));
    sectionNote_->setWordWrap(true);
    root->addWidget(sectionNote_);
    sections_ = new QTableWidget(this);
    sections_->setObjectName("compareMetricsSections");
    sections_->setAccessibleName(tr("Measured values by section"));
    sections_->setAccessibleDescription(
        tr("One row per metric and version, one column per section. Select rows in the table above to choose the metrics."));
    sections_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    sections_->verticalHeader()->setVisible(false);
    root->addWidget(sections_, 2);
    drawing_ = new SectionLinesView(this);
    root->addWidget(drawing_, 1);
    findings_ = new QListWidget(this);
    findings_->setObjectName("compareMetricsFindings");
    findings_->setAccessibleName(tr("Localized findings, advisory"));
    root->addWidget(findings_, 1);
    provenance_ = new QPlainTextEdit(this);
    provenance_->setObjectName("compareMetricsProvenance");
    provenance_->setAccessibleName(tr("What was compared: inputs, metric registry, style and fingerprint"));
    provenance_->setReadOnly(true);
    root->addWidget(provenance_, 1);
    status_ = new QLabel(this);
    status_->setObjectName("compareMetricsStatus");
    status_->setAccessibleDescription(tr("Compare metrics status"));
    status_->setWordWrap(true);
    root->addWidget(status_);
    connect(compare_, &QPushButton::clicked, this, [this] { compare(); });
    connect(changedOnly_, &QCheckBox::toggled, this, [this] { fillTable(); });
    connect(filter_, &QLineEdit::textChanged, this, [this] { fillTable(); });
    // MG-730: keyboard focus on a row shows the metric's validity card in the status line (no hover needed).
    connect(table_, &QTableWidget::currentCellChanged, this, [this](int row, int, int, int) {
        auto* it = row >= 0 ? table_->item(row, 0) : nullptr;
        if (it) status_->setText(it->data(Qt::AccessibleDescriptionRole).toString());
    });
    connect(table_, &QTableWidget::itemSelectionChanged, this, [this] {
        if (!filling_) fillSections();
    });
    connect(sections_, &QTableWidget::currentCellChanged, this, [this] { drawFocused(); });
    exposeLabelTextTree(this);
    inputs_->setText(tr("No candidates chosen."));
    fillSections();
}

void CompareMetricsPanel::setCandidates(const QStringList& recordHashes) {
    candidates_ = recordHashes;
    inputs_->setText(recordHashes.isEmpty() ? tr("No candidates chosen.") : tr("%1 candidate(s) chosen.").arg(recordHashes.size()));
}

void CompareMetricsPanel::setBaseReference(bool on) { baseRef_->setChecked(on); }
void CompareMetricsPanel::setChangedOnly(bool on) { changedOnly_->setChecked(on); }
void CompareMetricsPanel::setMetricFilter(const QString& text) { filter_->setText(text); }
bool CompareMetricsPanel::setStyle(const QString& style) {
    const int i = style_->findData(style);
    if (i < 0) return false;
    style_->setCurrentIndex(i);
    return true;
}

bool CompareMetricsPanel::compare() {
    orch::CompareMetricsRequest req;
    for (const auto& c : candidates_) req.candidates.push_back(c.toStdString());
    req.baseReference = baseRef_->isChecked();
    const QString st = style_->currentData().toString();
    if (st == QStringLiteral("none")) req.style = std::string();
    else if (!st.isEmpty()) req.style = st.toStdString();
    auto r = orch::compareCandidateMetrics(*song_, req);
    if (!r.ok()) {
        have_ = false;
        comparison_ = {};
        table_->clear();
        table_->setRowCount(0);
        table_->setColumnCount(0);
        findings_->clear();
        provenance_->clear();
        sampleNote_->clear();
        fillSections();
        status_->setText(tr("Not compared: %1").arg(q(r.error().message)));
        return false;
    }
    comparison_ = std::move(r).take();
    have_ = true;
    measures_ = {};
    measureError_.clear();
    if (auto m = orch::measureSections(*song_, comparison_); m.ok()) measures_ = std::move(m).take();
    else measureError_ = q(m.error().message);
    fillTable();
    findings_->clear();
    for (const auto& f : comparison_.findings) findings_->addItem(q(comparison_.columns[f.column].label + ": " + f.text()));
    if (comparison_.findings.empty()) findings_->addItem(tr("No localized findings."));
    QString prov = q(comparison_.disclaimer) + "\n";
    for (const auto& c : comparison_.columns) {
        prov += q(c.label) + ": version " + q(c.revision) + ", hash " + q(c.versionHash);
        if (!c.base)
            prov += tr(", candidate %1, role %2, %3, base %4").arg(q(c.candidate), q(c.role), c.mock ? tr("scripted test result") : q(c.providerProfile + " " + c.model), q(c.baseRevision));
        if (c.storedMeasuresAgree) prov += *c.storedMeasuresAgree ? tr(", stored measures agree") : tr(", stored measures DIFFER from the recomputed ones");
        prov += "\n";
    }
    prov += tr("Metric registry %1 (%2 metrics). Target ranges: %3.\nFingerprint %4")
                .arg(q(comparison_.metricSchema))
                .arg(comparison_.registeredMetrics)
                .arg(comparison_.style.empty() ? tr("registry neutral ranges") : q("style " + comparison_.style + " (" + comparison_.styleSource + ")"),
                     q(comparison_.fingerprint));
    provenance_->setPlainText(prov);
    const auto sample = orch::comparisonSample(comparison_);
    sampleNote_->setText(sample.seedSpread || sample.interval ? QString() : tr("One version of each: no spread between seeds and no interval."));
    std::size_t unknown = 0;
    for (const auto& row : comparison_.rows)
        for (const auto& v : row.values) unknown += v.unknown ? 1 : 0;
    status_->setText(tr("Measured %1 metrics for %2 column(s); %3 value(s) unknown. Measurements, not a judgement of quality.")
                         .arg(comparison_.rows.size())
                         .arg(comparison_.columns.size())
                         .arg(unknown));
    return true;
}

void CompareMetricsPanel::fillTable() {
    filling_ = true;
    table_->clear();
    table_->setRowCount(0);
    filling_ = false;
    if (!have_) {
        table_->setColumnCount(0);
        fillSections();
        return;
    }
    QStringList heads{tr("Metric")};
    for (std::size_t i = 0; i < comparison_.columns.size(); ++i) heads << q(comparison_.columns[i].label) + (i == 0 ? tr(" (reference)") : QString());
    table_->setColumnCount(heads.size());
    table_->setHorizontalHeaderLabels(heads);
    const QString f = filter_->text().trimmed();
    for (const auto& row : comparison_.rows) {
        if (changedOnly_->isChecked() && !row.changed) continue;
        if (!f.isEmpty() && !q(row.id).contains(f, Qt::CaseInsensitive)) continue;
        const int r = table_->rowCount();
        table_->insertRow(r);
        auto* id = new QTableWidgetItem(q(row.id));
        // MG-730: the validity card text first (text, no colour cue), then the direction and advisory range.
        const QString card = cardText(row.id);
        id->setToolTip(card + QLatin1Char('\n') +
                       tr("Higher means %1. Advisory range %2..%3 (%4). Confidence: %5")
                           .arg(q(row.direction), n(row.targetLow), n(row.targetHigh), q(row.targetSource), q(row.confidenceRule)));
        id->setData(Qt::AccessibleDescriptionRole, card);
        table_->setItem(r, 0, id);
        for (std::size_t k = 0; k < row.values.size(); ++k) table_->setItem(r, static_cast<int>(k) + 1, new QTableWidgetItem(cell(row, row.values[k])));
    }
    fillSections();
}

// The metrics of the selected rows in the order of the upper table; without a selection the ones that changed most.
std::vector<std::string> CompareMetricsPanel::chosenMetrics() const {
    std::vector<std::string> out;
    for (int r = 0; r < table_->rowCount(); ++r)
        for (int c = 0; c < table_->columnCount(); ++c)
            if (const auto* it = table_->item(r, c); it && it->isSelected()) {
                out.push_back(table_->item(r, 0)->text().toStdString());
                break;
            }
    return out.empty() ? comparison_.localizedMetrics : out;
}

void CompareMetricsPanel::fillSections() {
    drawing_->setLines(nullptr, nullptr, {});  // it reads from lines_, which is replaced here
    lines_ = {};
    sections_->clear();
    sections_->setRowCount(0);
    sections_->setColumnCount(0);
    if (!have_) {
        sectionNote_->setText(tr("By section: compare candidates first."));
        return;
    }
    if (!measureError_.isEmpty()) {
        sectionNote_->setText(tr("By section: not measured: %1").arg(measureError_));
        return;
    }
    if (measures_.sections.empty()) {
        sectionNote_->setText(tr("By section: these versions have no sections."));
        return;
    }
    const auto metrics = chosenMetrics();
    if (metrics.empty()) {
        sectionNote_->setText(tr("By section: no metric changed. Select rows above to choose metrics."));
        return;
    }
    auto lines = orch::sectionLines(measures_, metrics);
    if (!lines.ok()) {
        sectionNote_->setText(tr("By section: %1").arg(q(lines.error().message)));
        return;
    }
    lines_ = std::move(lines).take();
    QStringList heads{tr("Metric"), tr("Version")};
    for (const auto& s : lines_.sections) heads << q(s.text());
    sections_->setColumnCount(int(heads.size()));
    sections_->setHorizontalHeaderLabels(heads);
    sections_->setRowCount(int(lines_.lines.size()));
    for (int r = 0; r < sections_->rowCount(); ++r) {
        const auto& line = lines_.lines[std::size_t(r)];
        sections_->setItem(r, 0, new QTableWidgetItem(q(line.metric)));
        sections_->setItem(r, 1, new QTableWidgetItem(tr("%1 (%2)").arg(q(comparison_.columns[line.column].label), lookOf(line.column))));
        for (std::size_t s = 0; s < line.values.size(); ++s)
            sections_->setItem(r, int(s) + 2, new QTableWidgetItem(q(orch::sectionValueText(line.values[s], line.units))));
    }
    QString note = tr("By section: %1 metric(s), each measured from the section's own notes.").arg(metrics.size() - lines_.leftOut);
    if (lines_.leftOut > 0)
        note += tr(" %1 more selected metric(s) are not shown; at most %2 fit at once.").arg(lines_.leftOut).arg(orch::kMaxSectionMetrics);
    sectionNote_->setText(note);
    drawFocused();
}

// The drawing shows the metric of the focused row of the section table, at first the first one.
void CompareMetricsPanel::drawFocused() {
    const auto row = std::size_t(std::max(0, sections_->currentRow()));
    if (row < lines_.lines.size()) drawing_->setLines(&lines_, &comparison_, q(lines_.lines[row].metric));
}

QString CompareMetricsPanel::sectionCellText(int row, int column) const {
    auto* it = sections_->item(row, column);
    return it ? it->text() : QString();
}
QString CompareMetricsPanel::sectionNoteText() const { return sectionNote_->text(); }

int CompareMetricsPanel::rowCount() const { return table_->rowCount(); }
int CompareMetricsPanel::columnCount() const { return table_->columnCount(); }
QString CompareMetricsPanel::cellText(int row, int column) const {
    auto* it = table_->item(row, column);
    return it ? it->text() : QString();
}
QString CompareMetricsPanel::headerText(int column) const {
    auto* it = table_->horizontalHeaderItem(column);
    return it ? it->text() : QString();
}
QStringList CompareMetricsPanel::findingLines() const {
    QStringList out;
    for (int i = 0; i < findings_->count(); ++i) out << findings_->item(i)->text();
    return out;
}
QString CompareMetricsPanel::provenanceText() const { return provenance_->toPlainText(); }
QString CompareMetricsPanel::statusText() const { return status_->text(); }

}  // namespace mg::gui
