// MG-502 compare metrics panel.
#include "compare_metrics_panel.h"

#include <QCheckBox>
#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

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
}  // namespace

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
    exposeLabelTextTree(this);
    inputs_->setText(tr("No candidates chosen."));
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
        status_->setText(tr("Not compared: %1").arg(q(r.error().message)));
        return false;
    }
    comparison_ = std::move(r).take();
    have_ = true;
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
    table_->clear();
    table_->setRowCount(0);
    if (!have_) {
        table_->setColumnCount(0);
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
}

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
