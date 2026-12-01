// MG-506 variant ranking panel.
#include "variant_ranking_panel.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

#include "accessible_naming.h"
#include "midigenesis/orchestration/candidate_store.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

VariantRankingPanel::VariantRankingPanel(ws::WorkspaceService& song, QWidget* parent) : QWidget(parent), song_(&song) {
    setObjectName("variantRankingPanel");
    setAccessibleName(tr("Variant ranking"));
    auto* root = new QVBoxLayout(this);
    auto* add = new QHBoxLayout();
    metric_ = new QComboBox(this);
    metric_->setObjectName("variantRankingMetric");
    metric_->setAccessibleName(tr("Metric to rank by"));
    for (const auto& s : analysis::metricRegistry())
        if (s.family != "audio" && metric_->findData(q(s.id)) < 0) metric_->addItem(q(s.id), q(s.id));
    sense_ = new QComboBox(this);
    sense_->setObjectName("variantRankingSense");
    sense_->setAccessibleName(tr("Prefer more or less of the metric"));
    sense_->addItem(tr("more"), int(analysis::ObjectiveSense::More));
    sense_->addItem(tr("less"), int(analysis::ObjectiveSense::Less));
    sense_->addItem(tr("target band"), int(analysis::ObjectiveSense::Target));
    weight_ = new QDoubleSpinBox(this);
    weight_->setObjectName("variantRankingWeight");
    weight_->setAccessibleName(tr("Weight of the metric criterion"));
    weight_->setRange(0.1, 10.0);
    weight_->setValue(1.0);
    low_ = new QDoubleSpinBox(this);
    low_->setObjectName("variantRankingLow");
    low_->setAccessibleName(tr("Lower end of the target band, 0 to 1"));
    low_->setRange(0.0, 1.0);
    low_->setSingleStep(0.05);
    high_ = new QDoubleSpinBox(this);
    high_->setObjectName("variantRankingHigh");
    high_->setAccessibleName(tr("Upper end of the target band, 0 to 1"));
    high_->setRange(0.0, 1.0);
    high_->setSingleStep(0.05);
    high_->setValue(1.0);
    add_ = new QPushButton(tr("&Add criterion"), this);
    add_->setObjectName("variantRankingAdd");
    add_->setAccessibleName(tr("Add the metric criterion"));
    add->addWidget(metric_, 2);
    add->addWidget(sense_);
    add->addWidget(weight_);
    add->addWidget(low_);
    add->addWidget(high_);
    add->addWidget(add_);
    root->addLayout(add);
    criteriaList_ = new QListWidget(this);
    criteriaList_->setObjectName("variantRankingCriteria");
    criteriaList_->setAccessibleName(tr("Chosen metric criteria"));
    root->addWidget(criteriaList_);
    clear_ = new QPushButton(tr("C&lear criteria"), this);
    clear_->setObjectName("variantRankingClear");
    clear_->setAccessibleName(tr("Remove all metric criteria"));
    root->addWidget(clear_);
    auto* form = new QFormLayout();
    preferenceWeight_ = new QDoubleSpinBox(this);
    preferenceWeight_->setObjectName("variantRankingPreferenceWeight");
    preferenceWeight_->setAccessibleName(tr("Weight of your recorded choices; 0 means not used"));
    preferenceWeight_->setRange(0.0, 10.0);
    diversity_ = new QDoubleSpinBox(this);
    diversity_->setObjectName("variantRankingDiversity");
    diversity_->setAccessibleName(tr("Variety: how strongly similar candidates move down, 0 to 1"));
    diversity_->setRange(0.0, 1.0);
    diversity_->setSingleStep(0.1);
    unknownLast_ = new QCheckBox(tr("Place candidates with &unknown values last"), this);
    unknownLast_->setObjectName("variantRankingUnknownLast");
    unknownLast_->setAccessibleName(tr("Place candidates with unknown values after the fully measured ones"));
    form->addRow(tr("Your &choices weight"), preferenceWeight_);
    form->addRow(tr("&Variety"), diversity_);
    form->addRow(QString(), unknownLast_);
    root->addLayout(form);
    rank_ = new QPushButton(tr("&Rank"), this);
    rank_->setObjectName("variantRankingRun");
    rank_->setAccessibleName(tr("Order the candidates by the chosen criteria; nothing is approved"));
    root->addWidget(rank_);
    results_ = new QListWidget(this);
    results_->setObjectName("variantRankingResults");
    results_->setAccessibleName(tr("Ranked candidates with the reasons for their places"));
    root->addWidget(results_, 1);
    fingerprint_ = new QLabel(this);
    fingerprint_->setObjectName("variantRankingFingerprint");
    fingerprint_->setAccessibleDescription(tr("Inputs fingerprint of this ranking"));
    fingerprint_->setWordWrap(true);
    root->addWidget(fingerprint_);
    status_ = new QLabel(this);
    status_->setObjectName("variantRankingStatus");
    status_->setAccessibleDescription(tr("Ranking status"));
    status_->setWordWrap(true);
    root->addWidget(status_);
    connect(add_, &QPushButton::clicked, this, [this] {
        addMetricCriterion(metric_->currentData().toString(), static_cast<analysis::ObjectiveSense>(sense_->currentData().toInt()), weight_->value(),
                           low_->value(), high_->value());
    });
    connect(clear_, &QPushButton::clicked, this, [this] { clearCriteria(); });
    connect(rank_, &QPushButton::clicked, this, [this] { rank(); });
    exposeLabelTextTree(this);
    status_->setText(tr("No task selected."));
}

bool VariantRankingPanel::setTaskOf(const QString& candidateRecordHash) {
    auto l = orch::loadCandidate(*song_, candidateRecordHash.toStdString());
    if (!l.ok()) {
        have_ = false;
        status_->setText(tr("The candidate could not be read: %1").arg(q(l.error().message)));
        return false;
    }
    task_ = l.value().record.task;
    have_ = true;
    status_->setText(tr("Choose criteria, then Rank. The ranking approves nothing."));
    return true;
}

bool VariantRankingPanel::addMetricCriterion(const QString& metric, analysis::ObjectiveSense sense, double weight, double low, double high) {
    const auto* spec = analysis::findMetricSpec(metric.toStdString());
    if (!spec || spec->family == "audio") {
        status_->setText(tr("'%1' is not a registered symbolic metric.").arg(metric));
        return false;
    }
    if (sense == analysis::ObjectiveSense::Target && !(low >= 0.0 && low <= high && high <= 1.0)) {
        status_->setText(tr("A target band needs 0 <= low <= high <= 1."));
        return false;
    }
    criteria_.metrics.push_back(orch::MetricCriterion{metric.toStdString(), sense, weight, low, high});
    QString line = tr("%1, %2, weight %3").arg(metric, q(analysis::senseName(sense))).arg(weight);
    if (sense == analysis::ObjectiveSense::Target) line += tr(", band %1..%2").arg(low).arg(high);
    criteriaList_->addItem(line);
    return true;
}

void VariantRankingPanel::clearCriteria() {
    criteria_.metrics.clear();
    criteriaList_->clear();
}

void VariantRankingPanel::setPreferenceWeight(double weight) { preferenceWeight_->setValue(weight); }
void VariantRankingPanel::setDiversity(double diversity) { diversity_->setValue(diversity); }
void VariantRankingPanel::setUnknownLast(bool on) { unknownLast_->setChecked(on); }

bool VariantRankingPanel::rank() {
    results_->clear();
    if (!have_) {
        status_->setText(tr("Select a candidate first."));
        return false;
    }
    criteria_.preferenceWeight = preferenceWeight_->value();
    criteria_.diversity = diversity_->value();
    criteria_.unknowns = unknownLast_->isChecked() ? orch::UnknownPlacement::UnknownLast : orch::UnknownPlacement::KnownCriteriaOnly;
    auto r = orch::rankTaskVariants(*song_, task_, criteria_);
    if (!r.ok()) {
        fingerprint_->clear();
        status_->setText(tr("Not ranked: %1").arg(q(r.error().message)));
        return false;
    }
    ranking_ = std::move(r).take();
    for (const auto& row : ranking_.order) {
        QString line = tr("%1. %2").arg(row.position).arg(q(row.candidate.substr(0, 12)));
        line += row.relevance ? tr(" - relevance %1").arg(*row.relevance, 0, 'g', 3) : tr(" - nothing measurable");
        if (!row.unknown.empty()) line += tr(" (%1 unknown)").arg(row.unknown.size());
        auto* item = new QListWidgetItem(line, results_);
        item->setToolTip(q(row.explanation));
    }
    fingerprint_->setText(tr("Inputs fingerprint %1").arg(q(ranking_.inputsHash)));
    QString st = q(ranking_.note);
    if (!ranking_.preferenceSufficiency.empty())
        st += " " + tr("Your choices: %1 (%2, estimate %3).").arg(ranking_.preferenceChoices).arg(q(ranking_.preferenceLabel), q(ranking_.preferenceSufficiency));
    status_->setText(st);
    return true;
}

QStringList VariantRankingPanel::criteriaLines() const {
    QStringList out;
    for (int i = 0; i < criteriaList_->count(); ++i) out << criteriaList_->item(i)->text();
    return out;
}
QStringList VariantRankingPanel::resultLines() const {
    QStringList out;
    for (int i = 0; i < results_->count(); ++i) out << results_->item(i)->text();
    return out;
}
QString VariantRankingPanel::explanation(int position) const {
    if (position < 1 || position > static_cast<int>(ranking_.order.size())) return {};
    return q(ranking_.order[static_cast<std::size_t>(position - 1)].explanation);
}
QString VariantRankingPanel::inputsHash() const { return q(ranking_.inputsHash); }
QString VariantRankingPanel::statusText() const { return status_->text(); }

}  // namespace mg::gui
