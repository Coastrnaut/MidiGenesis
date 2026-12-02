// MG-442 arrangement template panel.
#include "arrangement_template_panel.h"

#include "accessible_naming.h"
#include "midigenesis/arrange/template_alternative.h"
#include "midigenesis/workspace/document_bridge.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

ArrangementTemplatePanel::ArrangementTemplatePanel(StudioDocument* doc, QWidget* parent) : QWidget(parent), doc_(doc) {
    setObjectName("templatePanel");
    setAccessibleName(tr("Arrangement templates"));
    auto* root = new QVBoxLayout(this);
    auto* form = new QFormLayout();
    filter_ = new QLineEdit(this);
    filter_->setObjectName("templateFilter");
    filter_->setAccessibleName(tr("Filter templates by name, id, alias or family"));
    filter_->setPlaceholderText(tr("Type to filter"));
    form->addRow(tr("&Filter"), filter_);
    family_ = new QComboBox(this);
    family_->setObjectName("templateFamily");
    family_->setAccessibleName(tr("Template family"));
    family_->addItem(tr("All families"), QString());
    for (const auto& f : arrange::templateFamilies()) family_->addItem(q(f), q(f));
    form->addRow(tr("F&amily"), family_);
    root->addLayout(form);
    list_ = new QListWidget(this);
    list_->setObjectName("templateList");
    list_->setAccessibleName(tr("Arrangement templates"));
    root->addWidget(list_, 1);
    detail_ = new QPlainTextEdit(this);
    detail_->setObjectName("templateDetail");
    detail_->setAccessibleName(tr("Sections of the selected template"));
    detail_->setReadOnly(true);
    root->addWidget(detail_, 1);
    applyRoles_ = new QCheckBox(tr("Silence tracks the template gives no part in a section"), this);
    applyRoles_->setObjectName("templateApplyRoles");
    applyRoles_->setAccessibleName(tr("Silence tracks the template gives no part in a section"));
    applyRoles_->setChecked(true);
    root->addWidget(applyRoles_);
    preview_ = new QPlainTextEdit(this);
    preview_->setObjectName("templatePreview");
    preview_->setAccessibleName(tr("Preview of the alternative (the open song is not changed)"));
    preview_->setReadOnly(true);
    root->addWidget(preview_, 1);
    auto* buttons = new QHBoxLayout();
    create_ = new QPushButton(tr("&Create alternative"), this);
    create_->setObjectName("templateCreate");
    create_->setAccessibleName(tr("Create a draft alternative from the selected template"));
    buttons->addWidget(create_);
    buttons->addStretch(1);
    root->addLayout(buttons);
    status_ = new QLabel(this);
    status_->setObjectName("templateStatus");
    status_->setAccessibleDescription(tr("Arrangement template status"));
    status_->setWordWrap(true);
    root->addWidget(status_);

    connect(filter_, &QLineEdit::textChanged, this, [this] { refill(); });
    connect(family_, &QComboBox::currentIndexChanged, this, [this] { refill(); });
    connect(list_, &QListWidget::currentRowChanged, this, [this] { updateSelection(); });
    connect(applyRoles_, &QCheckBox::toggled, this, [this] { repreview(); });
    connect(create_, &QPushButton::clicked, this, [this] { createAlternative(); });
    connect(doc_, &StudioDocument::changed, this, [this] { repreview(); });
    refill();
    exposeLabelTextTree(this);
}

void ArrangementTemplatePanel::refill() {
    const QString keep = selectedTemplateId();
    const auto items = arrange::filterTemplates(filter_->text().toStdString(), family_->currentData().toString().toStdString());
    {
        const QSignalBlocker b(list_);
        list_->clear();
        int row = -1;
        for (const auto& s : items) {
            auto* it = new QListWidgetItem(q(arrange::templateSummaryLine(s)), list_);
            it->setData(Qt::UserRole, q(s.id));
            if (q(s.id) == keep) row = list_->count() - 1;
        }
        list_->setCurrentRow(row >= 0 ? row : (list_->count() > 0 ? 0 : -1));
    }
    updateSelection();
}

int ArrangementTemplatePanel::listedCount() const { return list_->count(); }

QString ArrangementTemplatePanel::selectedTemplateId() const {
    auto* it = list_ ? list_->currentItem() : nullptr;
    return it ? it->data(Qt::UserRole).toString() : QString();
}

bool ArrangementTemplatePanel::selectTemplate(const QString& id) {
    for (int i = 0; i < list_->count(); ++i)
        if (list_->item(i)->data(Qt::UserRole).toString() == id) {
            list_->setCurrentRow(i);
            return true;
        }
    return false;
}

void ArrangementTemplatePanel::updateSelection() {
    const QString id = selectedTemplateId();
    if (id.isEmpty()) {
        detail_->setPlainText(tr("No template matches the filter."));
    } else if (auto t = gen::findArrangementTemplate(id.toStdString()); t.ok()) {
        detail_->setPlainText(q(arrange::templateDetailText(t.value())));
    }
    repreview();
}

void ArrangementTemplatePanel::repreview() {
    adaptation_.reset();
    previewToken_.clear();
    const QString id = selectedTemplateId();
    if (id.isEmpty()) {
        preview_->setPlainText(QString());
        create_->setEnabled(false);
        return;
    }
    arrange::TemplateAdaptOptions o;
    o.applyRoles = applyRoles_->isChecked();
    auto a = arrange::adaptToTemplate(doc_->comp(), id.toStdString(), o);
    if (!a.ok()) {
        preview_->setPlainText(tr("This template cannot be applied to the song: %1").arg(q(a.error().message)));
        create_->setEnabled(false);
        return;
    }
    preview_->setPlainText(q(a->text()));
    // MG-596 (hosted in the studio): a preview is a display, so it reads the non-flushing token; storing pending edits
    // on every song change would save each keystroke and, on a failing store, re-enter this preview without end.
    previewToken_ = doc_->displayToken();
    adaptation_ = std::move(a).take();
    create_->setEnabled(adaptation_->lockViolations.empty() && !doc_->workspaceReadOnly());
}

QString ArrangementTemplatePanel::detailText() const { return detail_->toPlainText(); }
QString ArrangementTemplatePanel::previewText() const { return preview_->toPlainText(); }
QString ArrangementTemplatePanel::statusText() const { return status_->text(); }

bool ArrangementTemplatePanel::createAlternative(const QString& legacyPath) {
    if (!adaptation_) {
        status_->setText(tr("Nothing stored: select a template the song can be adapted to."));
        return false;
    }
    const auto a = *adaptation_;  // copy: storing may emit signals that re-preview
    if (doc_->displayToken() != previewToken_) {
        repreview();
        status_->setText(tr("Nothing stored: the song changed since the preview. The preview was refreshed; check it and try again."));
        return false;
    }
    // The person asked to store: now pending edits are stored first and the exact revision of the previewed song is
    // the base of the alternative (MG-327).
    const QString base = doc_->revisionToken();
    if (doc_->attached()) {
        auto* svc = doc_->workspaceService();
        auto* bridge = doc_->bridge();
        if (!svc || !bridge) {
            status_->setText(tr("Nothing stored: the workspace is not available."));
            return false;
        }
        auto r = arrange::saveTemplateAlternative(*svc, bridge->head(), base.toStdString(), a);
        if (!r.ok()) {
            if (r.error().code == "template.stale_preview") repreview();
            status_->setText(tr("Nothing stored: %1").arg(q(r.error().message)));
            return false;
        }
        lastBranch_ = q(r->branch);
        status_->setText(tr("Alternative stored as branch '%1' (one version by you). The main branch and the open song are unchanged.")
                             .arg(lastBranch_));
        return true;
    }
    QString path = legacyPath;
    if (path.isEmpty())
        path = QFileDialog::getSaveFileName(this, tr("Save alternative as new song"), QString(), tr("MidiGenesis project (*.mgproj)"),
                                            nullptr, QFileDialog::DontConfirmOverwrite);
    if (path.isEmpty()) {
        status_->setText(tr("Nothing stored: no file name chosen."));
        return false;
    }
    auto s = arrange::writeTemplateAlternativeFile(path.toStdString(), doc_->path().toStdString(), doc_->comp(), a);
    if (!s.ok()) {
        status_->setText(tr("Nothing stored: %1").arg(q(s.error().message)));
        return false;
    }
    status_->setText(tr("Alternative saved as the new file '%1'. The open song is unchanged.").arg(path));
    return true;
}

}  // namespace mg::gui
