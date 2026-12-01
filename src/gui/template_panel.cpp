// MG-449 prompt template panel: generated parameter editors, exact preview, apply to the brief panel (draft only).
#include "template_panel.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include "accessible_naming.h"
#include "brief_panel.h"

namespace mg::gui {

namespace {
QString qs(const std::string& s) { return QString::fromStdString(s); }
const composer::PromptTemplate* findTemplate(const QString& id) {
    for (const auto& t : composer::builtinTemplates())
        if (qs(t.id) == id) return &t;
    return nullptr;
}
}  // namespace

TemplatePanel::TemplatePanel(BriefPanel* target, QWidget* parent) : QWidget(parent), target_(target) {
    setObjectName(QStringLiteral("promptTemplatePanel"));
    setWindowTitle(tr("Prompt templates"));
    auto* root = new QVBoxLayout(this);
    auto* top = new QFormLayout;
    root->addLayout(top);
    category_ = new QComboBox(this);
    category_->setObjectName(QStringLiteral("promptTemplateCategory"));
    category_->setAccessibleName(tr("Template category"));
    category_->addItem(tr("All templates"), QString());
    category_->addItem(tr("Genre"), QStringLiteral("genre"));
    category_->addItem(tr("Arrangement"), QStringLiteral("arrangement"));
    top->addRow(tr("C&ategory"), category_);
    filter_ = new QLineEdit(this);
    filter_->setObjectName(QStringLiteral("promptTemplateFilter"));
    filter_->setAccessibleName(tr("Filter templates"));
    top->addRow(tr("F&ilter"), filter_);
    list_ = new QListWidget(this);
    list_->setObjectName(QStringLiteral("promptTemplateList"));
    list_->setAccessibleName(tr("Templates"));
    root->addWidget(list_);
    description_ = new QLabel(this);
    description_->setObjectName(QStringLiteral("promptTemplateDescription"));
    description_->setWordWrap(true);
    root->addWidget(description_);
    editorsHost_ = new QWidget(this);
    editors_ = new QFormLayout(editorsHost_);
    root->addWidget(editorsHost_);
    preview_ = new QPlainTextEdit(this);
    preview_->setObjectName(QStringLiteral("promptTemplatePreview"));
    preview_->setAccessibleName(tr("Exact description the template puts into the brief"));
    preview_->setReadOnly(true);
    preview_->setTabChangesFocus(true);
    root->addWidget(preview_);
    apply_ = new QPushButton(tr("&Use template"), this);
    apply_->setObjectName(QStringLiteral("promptTemplateApply"));
    apply_->setAccessibleName(tr("Use template"));
    apply_->setAccessibleDescription(tr("Fills the brief; nothing is sent"));
    root->addWidget(apply_);
    status_ = new QLabel(this);
    status_->setObjectName(QStringLiteral("promptTemplateStatus"));
    status_->setWordWrap(true);
    root->addWidget(status_);
    exposeLabelTextTree(this);

    connect(category_, &QComboBox::currentIndexChanged, this, [this] { refill(); });
    connect(filter_, &QLineEdit::textChanged, this, [this] { refill(); });
    connect(list_, &QListWidget::currentRowChanged, this, [this] { rebuildEditors(); });
    connect(apply_, &QPushButton::clicked, this, [this] { applyTemplate(); });
    confirm_ = [this] {
        return QMessageBox::question(this, tr("Replace the brief?"),
                                     tr("Using the template replaces the current description and musical fields. Continue?")) == QMessageBox::Yes;
    };
    refill();
}

void TemplatePanel::refill() {
    const QString keep = selectedTemplateId();
    std::optional<composer::TemplateCategory> cat;
    const QString c = category_->currentData().toString();
    if (c == QLatin1String("genre")) cat = composer::TemplateCategory::Genre;
    if (c == QLatin1String("arrangement")) cat = composer::TemplateCategory::Arrangement;
    list_->blockSignals(true);
    list_->clear();
    for (const auto* t : composer::filterTemplates(filter_->text().toStdString(), cat)) {
        auto* item = new QListWidgetItem(qs(t->name) + QStringLiteral(" (") + qs(std::string(composer::templateCategoryName(t->category))) +
                                             QStringLiteral(")"),
                                         list_);
        item->setData(Qt::UserRole, qs(t->id));
        if (qs(t->id) == keep) list_->setCurrentItem(item);
    }
    if (!list_->currentItem() && list_->count() > 0) list_->setCurrentRow(0);
    list_->blockSignals(false);
    rebuildEditors();
}

int TemplatePanel::listedCount() const { return list_->count(); }

QString TemplatePanel::selectedTemplateId() const { return list_->currentItem() ? list_->currentItem()->data(Qt::UserRole).toString() : QString(); }

bool TemplatePanel::selectTemplate(const QString& id) {
    for (int i = 0; i < list_->count(); ++i)
        if (list_->item(i)->data(Qt::UserRole).toString() == id) {
            list_->setCurrentRow(i);
            rebuildEditors();
            return true;
        }
    return false;
}

void TemplatePanel::rebuildEditors() {
    while (editors_->rowCount() > 0) editors_->removeRow(0);
    editorFor_.clear();
    const auto* t = findTemplate(selectedTemplateId());
    description_->setText(t ? qs(t->description) : QString());
    if (t) {
        for (const auto& p : t->parameters) {
            QWidget* w = nullptr;
            if (p.kind == composer::ParameterKind::Choice) {
                auto* box = new QComboBox(editorsHost_);
                for (const auto& c : p.choices) box->addItem(qs(c));
                box->setCurrentText(qs(p.defaultValue));
                connect(box, &QComboBox::currentIndexChanged, this, [this] { updatePreview(); });
                w = box;
            } else if (p.kind == composer::ParameterKind::Number) {
                auto* spin = new QDoubleSpinBox(editorsHost_);
                spin->setRange(p.min, p.max);
                spin->setSingleStep(p.step);
                spin->setDecimals(p.step < 1 ? 2 : 0);
                spin->setValue(std::stod(p.defaultValue));
                connect(spin, &QDoubleSpinBox::valueChanged, this, [this] { updatePreview(); });
                w = spin;
            } else {
                auto* line = new QLineEdit(editorsHost_);
                line->setMaxLength(static_cast<int>(p.maxLength));
                line->setText(qs(p.defaultValue));
                connect(line, &QLineEdit::textChanged, this, [this] { updatePreview(); });
                w = line;
            }
            w->setObjectName(qs("promptTemplateParam_" + p.id));
            w->setAccessibleName(qs(p.label));
            editors_->addRow(qs(p.label), w);
            editorFor_[p.id] = w;
        }
    }
    updatePreview();
}

composer::TemplateValues TemplatePanel::values() const {
    composer::TemplateValues v;
    const auto* t = findTemplate(selectedTemplateId());
    if (!t) return v;
    for (const auto& p : t->parameters) {
        auto it = editorFor_.find(p.id);
        if (it == editorFor_.end()) continue;
        if (auto* box = qobject_cast<QComboBox*>(it->second)) v[p.id] = box->currentText().toStdString();
        else if (auto* spin = qobject_cast<QDoubleSpinBox*>(it->second)) {
            const double d = spin->value();
            v[p.id] = (d == static_cast<double>(static_cast<long long>(d))) ? std::to_string(static_cast<long long>(d))
                                                                              : QString::number(d, 'g', 10).toStdString();
        } else if (auto* line = qobject_cast<QLineEdit*>(it->second))
            v[p.id] = line->text().toStdString();
    }
    return v;
}

bool TemplatePanel::setValue(const QString& parameter, const QString& value) {
    auto it = editorFor_.find(parameter.toStdString());
    if (it == editorFor_.end()) return false;
    if (auto* box = qobject_cast<QComboBox*>(it->second)) {
        const int i = box->findText(value);
        if (i < 0) return false;
        box->setCurrentIndex(i);
    } else if (auto* spin = qobject_cast<QDoubleSpinBox*>(it->second)) {
        spin->setValue(value.toDouble());
    } else if (auto* line = qobject_cast<QLineEdit*>(it->second)) {
        line->setText(value);
    }
    updatePreview();
    return true;
}

void TemplatePanel::updatePreview() {
    previewOk_ = false;
    const auto* t = findTemplate(selectedTemplateId());
    if (!t) {
        preview_->clear();
        apply_->setEnabled(false);
        return;
    }
    auto r = composer::renderTemplate(*t, values());
    if (!r.ok()) {
        preview_->clear();
        status_->setText(qs(r.error().message));
        apply_->setEnabled(false);
        return;
    }
    status_->clear();
    preview_->setPlainText(qs(r.value().preview));
    previewOk_ = true;
    apply_->setEnabled(target_ != nullptr);
}

QString TemplatePanel::previewText() const { return previewOk_ ? preview_->toPlainText() : QString(); }

QString TemplatePanel::statusText() const { return status_->text(); }

bool TemplatePanel::applyTemplate() {
    const auto* t = findTemplate(selectedTemplateId());
    if (!t || !target_) return false;
    auto r = composer::renderTemplate(*t, values());
    if (!r.ok()) {
        status_->setText(qs(r.error().message));
        return false;
    }
    if (!composer::briefIsEmpty(target_->brief()) && confirm_ && !confirm_()) {
        status_->setText(tr("The brief was kept unchanged."));
        return false;
    }
    target_->setBrief(r.value().brief);
    status_->setText(tr("Template applied to the brief (not sent anywhere)."));
    emit applied(qs(t->id));
    return true;
}

}  // namespace mg::gui
