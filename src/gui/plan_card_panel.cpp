// MG-451 plan card panel: read-only plain-language plan with an advanced canonical MGL view; writes nothing.
#include "plan_card_panel.h"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include "accessible_naming.h"
#include "brief_panel.h"
#include "midigenesis/mgl/editor.h"

namespace mg::gui {

namespace {
QString qs(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

PlanCardPanel::PlanCardPanel(StudioDocument* doc, BriefPanel* brief, QWidget* parent) : QWidget(parent), doc_(doc), brief_(brief) {
    setObjectName(QStringLiteral("planCardPanel"));
    setWindowTitle(tr("Plan card"));
    auto* root = new QVBoxLayout(this);
    source_ = new QLabel(this);
    source_->setObjectName(QStringLiteral("planCardSource"));
    source_->setWordWrap(true);
    root->addWidget(source_);
    text_ = new QPlainTextEdit(this);
    text_->setObjectName(QStringLiteral("planCardText"));
    text_->setAccessibleName(tr("Plan in plain language"));
    text_->setReadOnly(true);
    text_->setTabChangesFocus(true);
    root->addWidget(text_);
    advanced_ = new QCheckBox(tr("&Advanced: show the plan as MGL"), this);
    advanced_->setObjectName(QStringLiteral("planCardAdvanced"));
    root->addWidget(advanced_);
    mgl_ = new QPlainTextEdit(this);
    mgl_->setObjectName(QStringLiteral("planCardMgl"));
    mgl_->setAccessibleName(tr("Plan as MGL text (read-only)"));
    mgl_->setReadOnly(true);
    mgl_->setTabChangesFocus(true);
    mgl_->setVisible(false);
    root->addWidget(mgl_);
    auto* row = new QHBoxLayout;
    stored_ = new QPushButton(tr("Show &stored plan"), this);
    stored_->setObjectName(QStringLiteral("planCardStored"));
    stored_->setAccessibleName(tr("Show stored plan"));
    preview_ = new QPushButton(tr("&Preview plan from brief"), this);
    preview_->setObjectName(QStringLiteral("planCardPreview"));
    preview_->setAccessibleName(tr("Preview plan from brief"));
    preview_->setAccessibleDescription(tr("Plans offline from the brief; nothing is saved or sent"));
    // MG-466 follow-up: opens the MG-452 plan editor on the same plan (an unsaved draft; nothing is written here).
    edit_ = new QPushButton(tr("Edit plan"), this);
    edit_->setObjectName(QStringLiteral("planCardEdit"));
    edit_->setAccessibleName(tr("Edit plan"));
    edit_->setAccessibleDescription(tr("Opens this plan in the plan editor as an unsaved draft"));
    row->addWidget(stored_);
    row->addWidget(preview_);
    row->addWidget(edit_);
    root->addLayout(row);
    exposeLabelTextTree(this);
    connect(advanced_, &QCheckBox::toggled, this, [this](bool on) { setAdvancedVisible(on); });
    connect(stored_, &QPushButton::clicked, this, [this] { showStoredPlan(); });
    connect(preview_, &QPushButton::clicked, this, [this] { previewFromBrief(); });
    connect(edit_, &QPushButton::clicked, this, [this] { editPlan(); });
    preview_->setEnabled(brief_ != nullptr);
    showStoredPlan();
}

bool PlanCardPanel::editPlan() {
    if (!card_) return false;
    std::optional<composer::SongBrief> brief;
    if (brief_) {
        const composer::SongBrief b = brief_->brief();
        if (!composer::briefIsEmpty(b)) brief = b;
    }
    emit editPlanRequested(composer::planDraftFromCard(*card_, brief));
    return true;
}

void PlanCardPanel::showCard() {
    proposed_ = false;  // MG-3985: set again by showProposedPlan
    if (edit_) edit_->setEnabled(card_.has_value());
    if (!card_) {
        text_->clear();
        mgl_->clear();
        return;
    }
    QStringList lines;
    for (const auto& l : card_->lines) lines << qs(l);
    text_->setPlainText(lines.join(QLatin1Char('\n')));
    mgl_->setPlainText(qs(card_->advancedText));
    switch (card_->source) {
        case composer::PlanSource::Accepted: source_->setText(tr("Source: accepted plan of the current version")); break;
        case composer::PlanSource::Detached: source_->setText(tr("Source: detached plan, reference only")); break;
        case composer::PlanSource::Preview: source_->setText(tr("Source: preview from the brief (not saved)")); break;
    }
}

bool PlanCardPanel::showStoredPlan() {
    card_.reset();
    if (!doc_ || !doc_->workspaceService() || !doc_->bridge()) {
        showCard();
        source_->setText(tr("No song workspace is open, so there is no stored plan."));
        return false;
    }
    auto c = composer::planCardForSong(*doc_->workspaceService(), doc_->bridge()->branch());
    if (!c.ok()) {
        showCard();
        source_->setText(tr("The plan could not be read: %1").arg(qs(c.error().message)));
        return false;
    }
    if (!c.value()) {
        showCard();
        source_->setText(tr("This version has no plan yet. Preview one from the brief."));
        return false;
    }
    card_ = std::move(*c.value());
    showCard();
    return true;
}

bool PlanCardPanel::previewFromBrief() {
    if (!brief_) return false;
    auto c = composer::planCardFromBrief(brief_->brief());
    if (!c.ok()) {
        card_.reset();
        showCard();
        source_->setText(tr("No preview: %1").arg(qs(c.error().message)));
        return false;
    }
    card_ = std::move(c).take();
    showCard();
    return true;
}

bool PlanCardPanel::showProposedPlan(const QString& mglText, const QString& source) {
    auto loaded = mgl::loadPlanSource(mglText.toStdString());
    if (!loaded.document) {
        card_.reset();
        showCard();
        source_->setText(tr("The proposed plan could not be shown: it does not load as MGL."));
        return false;
    }
    auto c = composer::buildPlanCard(*loaded.document, composer::PlanSource::Preview);
    if (!c.ok()) {
        card_.reset();
        showCard();
        source_->setText(tr("The proposed plan could not be shown: %1").arg(qs(c.error().message)));
        return false;
    }
    card_ = std::move(c).take();
    showCard();
    proposed_ = true;
    source_->setText(tr("Proposed plan from %1, stored in the song and not applied yet. Review it here and in Plan editor.").arg(source));
    return true;
}

bool PlanCardPanel::showApprovedPlan(const QString& mglText, const QString& source) {  // MG-3775
    auto loaded = mgl::loadPlanSource(mglText.toStdString());
    auto c = loaded.document ? composer::buildPlanCard(*loaded.document, composer::PlanSource::Accepted) : Result<composer::PlanCard>(Error{"composer.plan.format", ""});
    if (!c.ok()) {
        card_.reset();
        showCard();
        source_->setText(tr("The approved plan could not be shown."));
        return false;
    }
    card_ = std::move(c).take();
    showCard();
    source_->setText(tr("Plan from %1, stored in the song: the generation and your approvals follow it.").arg(source));
    return true;
}

void PlanCardPanel::setAdvancedVisible(bool visible) {
    if (advanced_->isChecked() != visible) advanced_->setChecked(visible);
    mgl_->setVisible(visible);
}

QString PlanCardPanel::cardText() const { return text_->toPlainText(); }
QString PlanCardPanel::advancedText() const { return mgl_->toPlainText(); }
QString PlanCardPanel::sourceText() const { return source_->text(); }

}  // namespace mg::gui
