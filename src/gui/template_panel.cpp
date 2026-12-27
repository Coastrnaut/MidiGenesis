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
std::string lowerAscii(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}
// The notice text ends each line with '\n'; the area joins parts with its own line breaks.
QString noticeOf(const std::vector<composer::ScreeningExplanation>& e) {
    QString s = qs(composer::screeningNoticeText(e));
    while (s.endsWith(QLatin1Char('\n'))) s.chop(1);
    return s;
}
bool isScreeningRefusal(const std::string& code) {
    return code == "composer.template.hidden" || code == "composer.template.override" || code == "composer.template.artist";
}
}  // namespace

const composer::PromptTemplate* TemplatePanel::findTemplate(const QString& id) const {
    const auto& all = testSource_ ? *testSource_ : composer::builtinTemplates();
    for (const auto& t : all)
        if (qs(t.id) == id) return &t;
    return nullptr;
}

QString TemplatePanel::screeningRowSuffix(const composer::PromptTemplate& t) {
    const std::size_t n = composer::explainTemplateScreening(t).size();
    if (n == 0) return tr(" - screening: nothing found");
    if (n == 1) return tr(" - screening: 1 finding");
    return tr(" - screening: %1 findings").arg(n);
}

QString TemplatePanel::screeningAreaText(const composer::PromptTemplate& t) {
    const auto e = composer::explainTemplateScreening(t);
    if (e.empty()) return tr("Screening found nothing in this template.");
    const QString head = e.size() == 1 ? tr("Screening found 1 finding in this template:")
                                       : tr("Screening found %1 findings in this template:").arg(e.size());
    return head + QLatin1Char('\n') + noticeOf(e);
}

QString TemplatePanel::screeningText() const { return screening_->text(); }

QString TemplatePanel::rowText(int row) const { return row >= 0 && row < list_->count() ? list_->item(row)->text() : QString(); }

QString TemplatePanel::rowToolTip(int row) const { return row >= 0 && row < list_->count() ? list_->item(row)->toolTip() : QString(); }

void TemplatePanel::setTemplateSourceForTest(std::vector<composer::PromptTemplate> templates) {
    testSource_ = std::move(templates);
    refill();
}

void TemplatePanel::showScreening(const composer::PromptTemplate* t, const std::string& refusalCode) {
    if (!t) {
        screening_->clear();
        return;
    }
    QString text = screeningAreaText(*t);
    if (isScreeningRefusal(refusalCode)) {
        const composer::TemplateValues v = values();
        for (const auto& p : t->parameters) {
            auto it = v.find(p.id);
            if (it == v.end()) continue;
            const auto e = composer::explainScreening(it->second, p.id);
            if (e.empty()) continue;
            text += QLatin1Char('\n') + tr("In the value typed for %1:").arg(qs(p.label)) + QLatin1Char('\n') + noticeOf(e);
        }
    }
    screening_->setText(text);
}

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
    screening_ = new QLabel(this);
    screening_->setObjectName(QStringLiteral("promptTemplateScreening"));
    screening_->setAccessibleName(tr("Template screening"));
    screening_->setWordWrap(true);
    root->addWidget(screening_);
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
                                     tr("Using the template replaces the current description and musical fields. Continue?"),
                                     QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes;  // MG-4864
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
    std::vector<const composer::PromptTemplate*> shown;
    if (testSource_) {
        const std::string q = lowerAscii(filter_->text().toStdString());
        for (const auto& t : *testSource_) {
            if (cat && t.category != *cat) continue;
            if (!q.empty() && lowerAscii(t.id).find(q) == std::string::npos && lowerAscii(t.name).find(q) == std::string::npos &&
                lowerAscii(t.description).find(q) == std::string::npos)
                continue;
            shown.push_back(&t);
        }
    } else {
        shown = composer::filterTemplates(filter_->text().toStdString(), cat);
    }
    for (const auto* t : shown) {
        auto* item = new QListWidgetItem(qs(t->name) + QStringLiteral(" (") + qs(std::string(composer::templateCategoryName(t->category))) +
                                             QStringLiteral(")") + screeningRowSuffix(*t),
                                         list_);
        item->setData(Qt::UserRole, qs(t->id));
        item->setToolTip(screeningAreaText(*t));  // MG-3944: reachable without selecting the row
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
        showScreening(nullptr, {});
        return;
    }
    auto r = composer::renderTemplate(*t, values());
    if (!r.ok()) {
        preview_->clear();
        status_->setText(qs(r.error().message));
        apply_->setEnabled(false);
        showScreening(t, r.error().code);
        return;
    }
    status_->clear();
    showScreening(t, {});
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
        showScreening(t, r.error().code);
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
