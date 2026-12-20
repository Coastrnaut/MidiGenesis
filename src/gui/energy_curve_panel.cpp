// MG-441 energy curve panel.
#include "energy_curve_panel.h"

#include "accessible_naming.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QVBoxLayout>

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

EnergyCurveChart::EnergyCurveChart(QWidget* parent) : QWidget(parent) {
    setObjectName("energyCurveChart");
    setAccessibleName(tr("Energy curve chart"));
    setMinimumHeight(90);
}

void EnergyCurveChart::setCurve(const arrange::EnergyCurve& c) {
    curve_ = c;
    setAccessibleDescription(tr("Dashed line: intended energy (section targets). Solid line with dots: measured energy. ") +
                             q(c.text()));
    update();
}

void EnergyCurveChart::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.fillRect(rect(), palette().base());
    const int n = static_cast<int>(curve_.points.size());
    if (n == 0) {
        p.setPen(palette().color(QPalette::Text));
        p.drawText(rect(), Qt::AlignCenter, tr("No bars"));
        return;
    }
    const QRectF area = QRectF(rect()).adjusted(8, 8, -8, -8);
    const double w = area.width() / n;
    auto y = [&](double v) { return area.bottom() - v * area.height(); };
    // Intended: dashed step line per bar.
    QPen dashed(palette().color(QPalette::Text), 2, Qt::DashLine);
    p.setPen(dashed);
    for (int i = 0; i < n; ++i)
        if (curve_.points[static_cast<std::size_t>(i)].target) {
            const double yy = y(*curve_.points[static_cast<std::size_t>(i)].target);
            p.drawLine(QPointF(area.left() + i * w, yy), QPointF(area.left() + (i + 1) * w, yy));
        }
    // Measured: solid polyline through bar centres with dots; gaps where there is no material.
    QPen solid(palette().color(QPalette::Highlight), 2, Qt::SolidLine);
    p.setPen(solid);
    QPainterPath path;
    bool open = false;
    for (int i = 0; i < n; ++i) {
        const auto& m = curve_.points[static_cast<std::size_t>(i)].measured;
        if (!m) {
            open = false;
            continue;
        }
        const QPointF pt(area.left() + (i + 0.5) * w, y(*m));
        if (open) path.lineTo(pt);
        else path.moveTo(pt);
        open = true;
        p.drawEllipse(pt, 2.5, 2.5);
    }
    p.drawPath(path);
}

EnergyCurvePanel::EnergyCurvePanel(StudioDocument* doc, QWidget* parent) : QWidget(parent), doc_(doc) {
    setObjectName("energyCurvePanel");
    setAccessibleName(tr("Energy curve"));
    auto* root = new QVBoxLayout(this);
    chart_ = new EnergyCurveChart(this);
    root->addWidget(chart_);
    auto* note = new QLabel(q(arrange::kEnergyMeasurementNote), this);
    note->setObjectName("energyCurveNote");
    note->setWordWrap(true);
    root->addWidget(note);
    list_ = new QListWidget(this);
    list_->setObjectName("energyCurveList");
    list_->setAccessibleName(tr("Sections with intended and measured energy"));
    root->addWidget(list_, 1);

    auto* form = new QFormLayout();
    section_ = new QComboBox(this);
    section_->setObjectName("energyTargetSection");
    section_->setAccessibleName(tr("Section whose target to change"));
    form->addRow(tr("&Section"), section_);
    value_ = new QDoubleSpinBox(this);
    value_->setObjectName("energyTargetValue");
    value_->setAccessibleName(tr("Energy target from 0 to 1"));
    value_->setRange(0.0, 1.0);
    value_->setDecimals(2);
    value_->setSingleStep(0.05);
    value_->setKeyboardTracking(false);
    form->addRow(tr("&Target"), value_);
    root->addLayout(form);
    inspection_ = new QLabel(this);  // MG-1438
    inspection_->setObjectName("energySectionInspection");
    inspection_->setAccessibleName(tr("Selected section: values per bar and denominators"));
    inspection_->setAccessibleDescription(tr("Per-bar measured energy, bars in the mean and the busiest bar of the song"));
    inspection_->setWordWrap(true);
    inspection_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    root->addWidget(inspection_);
    auto* buttons = new QHBoxLayout();
    set_ = new QPushButton(tr("Set &target"), this);
    set_->setObjectName("energySetTarget");
    set_->setAccessibleName(tr("Set the energy target (no notes change)"));
    request_ = new QPushButton(tr("&Request generation for this section..."), this);
    request_->setObjectName("energyRequestGeneration");
    request_->setAccessibleName(tr("Request generation for the selected section"));
    buttons->addWidget(set_);
    buttons->addWidget(request_);
    root->addLayout(buttons);
    status_ = new QLabel(this);
    status_->setObjectName("energyCurveStatus");
    status_->setAccessibleDescription(tr("Energy curve status"));
    status_->setWordWrap(true);
    root->addWidget(status_);

    connect(section_, &QComboBox::currentIndexChanged, this, [this](int i) {
        if (i >= 0 && i < static_cast<int>(curve_.sections.size())) {
            const QSignalBlocker b(value_);
            value_->setValue(curve_.sections[std::size_t(i)].target);
        }
        showInspection();
    });
    connect(set_, &QPushButton::clicked, this, [this] { setTarget(); });
    connect(request_, &QPushButton::clicked, this, [this] { requestGeneration(); });
    connect(doc_, &StudioDocument::changed, this, &EnergyCurvePanel::rebuild);
    rebuild();
    exposeLabelTextTree(this);
}

void EnergyCurvePanel::rebuild() {
    auto c = arrange::buildEnergyCurve(doc_->comp());
    const int keep = section_->currentIndex();
    curve_ = c ? c.value() : arrange::EnergyCurve{};
    chart_->setCurve(curve_);
    list_->clear();
    if (!c) list_->addItem(tr("Energy curve unavailable: %1").arg(q(c.error().message)));
    if (curve_.sections.empty()) list_->addItem(tr("No plan targets: the song has no sections"));
    for (const auto& s : curve_.sections)
        list_->addItem(tr("%1 (bars %2-%3)").arg(q(s.description)).arg(s.startBar + 1).arg(s.startBar + s.bars));
    {
        const QSignalBlocker b(section_);
        section_->clear();
        for (const auto& s : curve_.sections) section_->addItem(q(s.label), int(s.index));
        if (keep >= 0 && keep < section_->count()) section_->setCurrentIndex(keep);
    }
    const int sel = selectedSection();
    if (sel >= 0) {
        const QSignalBlocker b(value_);
        value_->setValue(curve_.sections[std::size_t(sel)].target);
    }
    set_->setEnabled(sel >= 0);
    request_->setEnabled(sel >= 0);
    showInspection();
}

void EnergyCurvePanel::showInspection() {
    const int sel = selectedSection();
    auto in = sel >= 0 ? arrange::inspectEnergySection(curve_, std::size_t(sel)) : Result<arrange::SectionInspection>::fail("energy.bad_section", "");
    inspection_->setText(in ? q(in->text()).trimmed() : QString());
}

QString EnergyCurvePanel::inspectionText() const { return inspection_->text(); }

int EnergyCurvePanel::selectedSection() const {
    const int i = section_->currentIndex();
    return i >= 0 && i < static_cast<int>(curve_.sections.size()) ? i : -1;
}

bool EnergyCurvePanel::setTarget() {
    const int sel = selectedSection();
    if (sel < 0) return false;
    const std::size_t index = curve_.sections[std::size_t(sel)].index;
    const double v = value_->value();
    QString err;
    // Workspace seam (MG-327): one StudioDocument undo step; only Section::energy changes; nothing is generated.
    const QString label = tr("Set energy target of '%1' to %2").arg(q(curve_.sections[std::size_t(sel)].label)).arg(v, 0, 'f', 2);
    const bool ok = doc_->apply(label, [&](Composition& c) { return arrange::setEnergyTarget(c, index, v); }, &err);
    status_->setText(ok ? tr("%1 (one undo step; notes unchanged).").arg(label) : tr("Target not changed: %1").arg(err));
    return ok;
}

bool EnergyCurvePanel::requestGeneration() {
    const int sel = selectedSection();
    if (sel < 0) return false;
    auto r = arrange::requestEnergyGeneration(doc_->comp(), curve_.sections[std::size_t(sel)].index);
    if (!r) {
        status_->setText(tr("No request sent: %1").arg(q(r.error().message)));
        return false;
    }
    status_->setText(tr("Generation request sent for '%1' (bars %2-%3, target %4). Nothing has been generated yet.")
                         .arg(q(r->label))
                         .arg(r->startBar + 1)
                         .arg(r->endBar)
                         .arg(r->target, 0, 'f', 2));
    emit generationRequested(r.value());
    return true;
}

QString EnergyCurvePanel::curveText() const { return q(curve_.text()); }
QString EnergyCurvePanel::statusText() const { return status_->text(); }

}  // namespace mg::gui
