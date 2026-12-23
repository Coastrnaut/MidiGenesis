// MG-437 section editing panel.
#include "section_edit_panel.h"

#include "accessible_naming.h"

#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

#include <algorithm>

namespace mg::gui {

using arrange::ContentPolicy;
using arrange::SectionOp;

SectionEditPanel::SectionEditPanel(StudioDocument* doc, QWidget* parent) : QWidget(parent), doc_(doc) {
    setObjectName("sectionEditPanel");
    setAccessibleName(tr("Section editing"));
    auto* root = new QVBoxLayout(this);
    auto* form = new QFormLayout();
    root->addLayout(form);

    section_ = new QComboBox(this);
    section_->setObjectName("sectionEditSection");
    section_->setAccessibleName(tr("Section to change"));
    form->addRow(tr("&Section"), section_);

    operation_ = new QComboBox(this);
    operation_->setObjectName("sectionEditOperation");
    operation_->setAccessibleName(tr("Section operation"));
    operation_->addItem(tr("Move before another section"), int(SectionOp::Move));
    operation_->addItem(tr("Duplicate after itself"), int(SectionOp::Duplicate));
    operation_->addItem(tr("Resize to a number of bars"), int(SectionOp::Resize));
    operation_->addItem(tr("Split after a number of bars"), int(SectionOp::Split));
    operation_->addItem(tr("Delete with its bars"), int(SectionOp::Delete));
    form->addRow(tr("&Operation"), operation_);

    target_ = new QComboBox(this);
    target_->setObjectName("sectionEditTarget");
    target_->setAccessibleName(tr("Move destination"));
    form->addRow(tr("&Destination"), target_);

    value_ = new QSpinBox(this);
    value_->setObjectName("sectionEditValue");
    value_->setAccessibleName(tr("Bars for resize or split"));
    value_->setRange(1, 9999);
    value_->setKeyboardTracking(false);
    form->addRow(tr("&Bars"), value_);

    notes_ = new QComboBox(this);
    notes_->setObjectName("sectionEditNotePolicy");
    notes_->setAccessibleName(tr("Notes and controller events"));
    notes_->addItem(tr("Follow the section"), int(ContentPolicy::FollowSection));
    notes_->addItem(tr("Stay in place (markers only)"), int(ContentPolicy::StayInPlace));
    form->addRow(tr("&Notes"), notes_);

    harmony_ = new QComboBox(this);
    harmony_->setObjectName("sectionEditHarmonyPolicy");
    harmony_->setAccessibleName(tr("Chords and key changes"));
    harmony_->addItem(tr("Follow the section"), int(ContentPolicy::FollowSection));
    harmony_->addItem(tr("Stay in place"), int(ContentPolicy::StayInPlace));
    form->addRow(tr("&Harmony"), harmony_);

    auto* buttons = new QHBoxLayout();
    preview_ = new QPushButton(tr("&Preview"), this);
    preview_->setObjectName("sectionEditPreview");
    preview_->setAccessibleName(tr("Preview the section change"));
    commit_ = new QPushButton(tr("&Commit"), this);
    commit_->setObjectName("sectionEditCommit");
    commit_->setAccessibleName(tr("Commit the previewed section change"));
    buttons->addWidget(preview_);
    buttons->addWidget(commit_);
    root->addLayout(buttons);

    // MG-3778: shorten the song with a preview that keeps the peak section.
    auto* shorten = new QFormLayout();
    root->addLayout(shorten);
    shortenTarget_ = new QSpinBox(this);
    shortenTarget_->setObjectName("sectionEditShortenTarget");
    shortenTarget_->setAccessibleName(tr("Shorten the song to this many bars"));
    shortenTarget_->setRange(1, 9999);
    shortenTarget_->setKeyboardTracking(false);
    shorten->addRow(tr("Shorten &to bars"), shortenTarget_);
    shortenPeak_ = new QComboBox(this);
    shortenPeak_->setObjectName("sectionEditShortenPeak");
    shortenPeak_->setAccessibleName(tr("Peak section to keep"));
    shorten->addRow(tr("&Keep peak"), shortenPeak_);
    auto* shortenButtons = new QHBoxLayout();
    shortenPreview_ = new QPushButton(tr("Preview &shorten"), this);
    shortenPreview_->setObjectName("sectionEditShortenPreview");
    shortenPreview_->setAccessibleName(tr("Preview shortening the song"));
    shortenAccept_ = new QPushButton(tr("&Accept shorten"), this);
    shortenAccept_->setObjectName("sectionEditShortenAccept");
    shortenAccept_->setAccessibleName(tr("Accept the previewed shortening"));
    shortenButtons->addWidget(shortenPreview_);
    shortenButtons->addWidget(shortenAccept_);
    root->addLayout(shortenButtons);

    // MG-3834: a drum fill in the bar before the chosen section, previewed first.
    auto* fill = new QFormLayout();
    root->addLayout(fill);
    fillPart_ = new QComboBox(this);
    fillPart_->setObjectName("sectionEditFillPart");
    fillPart_->setAccessibleName(tr("Drum part for the fill"));
    fill->addRow(tr("Dru&m fill in"), fillPart_);
    fillVariation_ = new QSpinBox(this);
    fillVariation_->setObjectName("sectionEditFillVariation");
    fillVariation_->setAccessibleName(tr("Fill variation number"));
    fillVariation_->setRange(1, 9999);
    fillVariation_->setKeyboardTracking(false);
    fill->addRow(tr("Variation"), fillVariation_);
    auto* fillButtons = new QHBoxLayout();
    fillPreview_ = new QPushButton(tr("Preview fill"), this);
    fillPreview_->setObjectName("sectionEditFillPreview");
    fillPreview_->setAccessibleName(tr("Preview a drum fill before the section"));
    fillKeep_ = new QPushButton(tr("Keep fill"), this);
    fillKeep_->setObjectName("sectionEditFillKeep");
    fillKeep_->setAccessibleName(tr("Keep the previewed drum fill"));
    fillDiscard_ = new QPushButton(tr("Discard fill"), this);
    fillDiscard_->setObjectName("sectionEditFillDiscard");
    fillDiscard_->setAccessibleName(tr("Discard the previewed drum fill"));
    fillButtons->addWidget(fillPreview_);
    fillButtons->addWidget(fillKeep_);
    fillButtons->addWidget(fillDiscard_);
    root->addLayout(fillButtons);

    summary_ = new QPlainTextEdit(this);
    summary_->setObjectName("sectionEditSummary");
    summary_->setAccessibleName(tr("Section edit preview summary"));
    summary_->setReadOnly(true);
    summary_->setTabChangesFocus(true);
    root->addWidget(summary_, 1);

    status_ = new QLabel(this);
    status_->setObjectName("sectionEditStatus");
    status_->setAccessibleDescription(tr("Section editing status"));
    status_->setWordWrap(true);
    root->addWidget(status_);

    auto changedInput = [this] { invalidate(tr("Settings changed; preview again.")); updateControls(); };
    connect(section_, &QComboBox::currentIndexChanged, this, changedInput);
    connect(operation_, &QComboBox::currentIndexChanged, this, changedInput);
    connect(target_, &QComboBox::currentIndexChanged, this, changedInput);
    connect(value_, &QSpinBox::valueChanged, this, changedInput);
    connect(notes_, &QComboBox::currentIndexChanged, this, changedInput);
    connect(harmony_, &QComboBox::currentIndexChanged, this, changedInput);
    connect(shortenTarget_, &QSpinBox::valueChanged, this, changedInput);
    connect(shortenPeak_, &QComboBox::currentIndexChanged, this, changedInput);
    connect(shortenPreview_, &QPushButton::clicked, this, [this] { previewShorten(); });
    connect(shortenAccept_, &QPushButton::clicked, this, [this] { acceptShorten(); });
    connect(fillPart_, &QComboBox::currentIndexChanged, this, changedInput);
    connect(fillVariation_, &QSpinBox::valueChanged, this, changedInput);
    connect(fillPreview_, &QPushButton::clicked, this, [this] { previewFill(); });
    connect(fillKeep_, &QPushButton::clicked, this, [this] { keepFill(); });
    connect(fillDiscard_, &QPushButton::clicked, this, [this] { discardFill(); });
    connect(preview_, &QPushButton::clicked, this, [this] { preview(); });
    connect(commit_, &QPushButton::clicked, this, [this] { commit(); });
    connect(doc_, &StudioDocument::changed, this, [this] {
        if (!committing_) invalidate(tr("The song changed; preview again."));
        rebuildSections();
    });
    rebuildSections();
    exposeLabelTextTree(this);
}

void SectionEditPanel::rebuildSections() {
    const auto& secs = doc_->comp().sections;
    const int keepSection = section_->currentIndex();
    const int keepTarget = target_->currentIndex();
    const int keepPeak = shortenPeak_->currentIndex();
    const QSignalBlocker b1(section_), b2(target_), b3(shortenPeak_), b4(shortenTarget_);
    section_->clear();
    target_->clear();
    shortenPeak_->clear();
    shortenPeak_->addItem(tr("The most energetic section"), -1);
    const PrivateMarks marks = doc_->presentPrivateMarks();
    const TimeMap& time = doc_->comp().timeMap;
    for (std::size_t i = 0; i < secs.size(); ++i) {
        const auto& s = secs[i];
        QString text = tr("%1 (bars %2-%3)").arg(QString::fromStdString(s.label)).arg(s.startBar + 1).arg(s.startBar + s.bars);
        if (const auto word = privatePlaceWord(marks, doc_->comp(), time.barToTick(s.startBar), time.barToTick(s.startBar + s.bars)); !word.empty())
            text += QStringLiteral(", ") + QString::fromStdString(word);  // MG-4341
        section_->addItem(text, int(i));
        target_->addItem(tr("Before %1").arg(text), int(i));
        shortenPeak_->addItem(text, int(i));
    }
    if (keepPeak >= 0 && keepPeak < shortenPeak_->count()) shortenPeak_->setCurrentIndex(keepPeak);
    const int length = arrange::songLengthBars(doc_->comp());
    if (shortenTarget_->value() >= length || shortenTarget_->value() == 1) shortenTarget_->setValue(std::max(1, length - 1));
    rebuildFillParts();
    target_->addItem(tr("After the last section"), int(secs.size()));
    if (keepSection >= 0 && keepSection < section_->count()) section_->setCurrentIndex(keepSection);
    if (keepTarget >= 0 && keepTarget < target_->count()) target_->setCurrentIndex(keepTarget);
    updateControls();
}

void SectionEditPanel::rebuildFillParts() {
    const QSignalBlocker blocker(fillPart_);
    const auto keep = StableId(fillPart_->currentData().toULongLong());
    fillPart_->clear();
    for (StableId id : arrange::drumParts(doc_->comp()))
        for (const auto& t : doc_->comp().tracks)
            if (t.id == id) fillPart_->addItem(QString::fromStdString(t.name), qulonglong(id));
    int at = keep ? fillPart_->findData(qulonglong(keep)) : -1;
    if (at < 0) at = fillPart_->findData(qulonglong(arrange::defaultDrumPart(doc_->comp())));
    if (at >= 0) fillPart_->setCurrentIndex(at);
}

void SectionEditPanel::setSection(int index) {
    if (index >= 0 && index < section_->count()) section_->setCurrentIndex(index);
}

arrange::SectionEditRequest SectionEditPanel::request() const {
    arrange::SectionEditRequest r;
    r.op = static_cast<SectionOp>(operation_->currentData().toInt());
    r.section = static_cast<std::size_t>(std::max(0, section_->currentData().toInt()));
    r.value = r.op == SectionOp::Move ? target_->currentData().toInt() : value_->value();
    if (r.op == SectionOp::Delete) return r;  // its material always goes with it
    r.notes = static_cast<ContentPolicy>(notes_->currentData().toInt());
    r.harmony = static_cast<ContentPolicy>(harmony_->currentData().toInt());
    return r;
}

void SectionEditPanel::updateControls() {
    const bool any = section_->count() > 0;
    const auto op = static_cast<SectionOp>(operation_->currentData().toInt());
    target_->setEnabled(any && op == SectionOp::Move);
    value_->setEnabled(any && (op == SectionOp::Resize || op == SectionOp::Split));
    const bool content = op != SectionOp::Split && op != SectionOp::Delete;
    notes_->setEnabled(any && content);
    harmony_->setEnabled(any && content);
    preview_->setEnabled(any);
    commit_->setEnabled(pending_.has_value());
    shortenTarget_->setEnabled(any);
    shortenPeak_->setEnabled(any);
    shortenPreview_->setEnabled(any);
    shortenAccept_->setEnabled(pendingShorten_.has_value());
    const bool drums = any && fillPart_->count() > 0;
    fillPart_->setEnabled(drums);
    fillVariation_->setEnabled(drums);
    fillPreview_->setEnabled(drums);
    fillPreview_->setToolTip(any && !drums ? tr("The song has no drum part to write a fill in.") : QString());
    fillPreview_->setAccessibleDescription(fillPreview_->toolTip());
    fillKeep_->setEnabled(pendingFill_.has_value());
    fillDiscard_->setEnabled(pendingFill_.has_value());
    if (!any) status_->setText(tr("The song has no sections to edit."));
}

void SectionEditPanel::invalidate(const QString& why) {
    if (pendingShorten_) {  // MG-3778 FR-009: a shorten preview never outlives a change
        pendingShorten_.reset();
        summary_->setPlainText(tr("The shorten preview is out of date."));
        status_->setText(why);
    }
    if (pending_) {
        pending_.reset();
        summary_->clear();
        status_->setText(why);
    }
    if (pendingFill_) {  // MG-3834 FR-009
        dropFill();
        summary_->setPlainText(tr("The fill preview is out of date."));
        status_->setText(why);
    }
    commit_->setEnabled(false);
    shortenAccept_->setEnabled(false);
    fillKeep_->setEnabled(false);
    fillDiscard_->setEnabled(false);
}

bool SectionEditPanel::preview() {
    pending_.reset();
    pendingShorten_.reset();
    dropFill();
    if (section_->count() == 0) {
        updateControls();
        return false;
    }
    const auto r = request();
    auto pv = arrange::previewSectionEdit(doc_->comp(), r);
    if (!pv) {
        summary_->setPlainText(tr("Refused (%1): %2").arg(QString::fromStdString(pv.error().code), QString::fromStdString(pv.error().message)));
        status_->setText(tr("Preview refused; nothing would change."));
        updateControls();
        return false;
    }
    pending_ = Pending{r, pv->baseFingerprint, QString::fromStdString(pv->label)};
    summary_->setPlainText(QString::fromStdString(pv->text()));
    status_->setText(tr("Preview ready. Commit applies exactly this as one undo step."));
    updateControls();
    return true;
}

bool SectionEditPanel::commit() {
    if (!pending_) {
        status_->setText(tr("Preview the edit first."));
        return false;
    }
    const Pending p = *pending_;
    QString err;
    committing_ = true;
    // Workspace seam (MG-327): one StudioDocument undo step today; the bridge commits the same call as one revision.
    const bool ok = doc_->apply(p.label, [&](Composition& c) { return arrange::commitSectionEdit(c, p.request, p.fingerprint); }, &err);
    committing_ = false;
    pending_.reset();
    summary_->clear();
    status_->setText(ok ? tr("%1 (one undo step).").arg(p.label) : tr("Not committed: %1").arg(err));
    updateControls();
    return ok;
}

void SectionEditPanel::setShortenTarget(int bars) { shortenTarget_->setValue(bars); }

void SectionEditPanel::setShortenPeak(int section) {
    const int at = shortenPeak_->findData(section);
    if (at >= 0) shortenPeak_->setCurrentIndex(at);
}

bool SectionEditPanel::previewShorten() {
    pending_.reset();
    pendingShorten_.reset();
    dropFill();
    arrange::ShortenRequest r;
    r.targetBars = shortenTarget_->value();
    if (const int peak = shortenPeak_->currentData().toInt(); peak >= 0) r.peak = std::size_t(peak);
    auto pv = arrange::previewShorten(doc_->comp(), r);
    if (!pv) {
        summary_->setPlainText(tr("Refused (%1): %2").arg(QString::fromStdString(pv.error().code), QString::fromStdString(pv.error().message)));
        status_->setText(tr("Shorten refused; nothing would change."));
        updateControls();
        return false;
    }
    pendingShorten_ = PendingShorten{r, pv->baseFingerprint, QString::fromStdString(pv->label())};
    summary_->setPlainText(QString::fromStdString(pv->text()));
    status_->setText(tr("Shorten preview ready; nothing has changed yet. Accept applies exactly this as one undo step."));
    updateControls();
    return true;
}

bool SectionEditPanel::acceptShorten() {
    if (!pendingShorten_) {
        status_->setText(tr("Preview the shortening first."));
        return false;
    }
    const PendingShorten p = *pendingShorten_;
    QString err;
    committing_ = true;
    const bool ok = doc_->apply(p.label, [&](Composition& c) { return arrange::commitShorten(c, p.request, p.fingerprint); }, &err);
    committing_ = false;
    pendingShorten_.reset();
    summary_->clear();
    status_->setText(ok ? tr("%1 (one undo step).").arg(p.label) : tr("Not shortened: %1").arg(err));
    rebuildSections();
    return ok;
}

void SectionEditPanel::setFillPart(StableId track) {
    const int at = fillPart_->findData(qulonglong(track));
    if (at >= 0) fillPart_->setCurrentIndex(at);
}

void SectionEditPanel::setFillVariation(int number) { fillVariation_->setValue(number); }

void SectionEditPanel::dropFill() {
    if (!pendingFill_) return;
    pendingFill_.reset();
    emit fillPreviewChanged();
}

bool SectionEditPanel::previewFill() {
    pending_.reset();
    pendingShorten_.reset();
    dropFill();
    arrange::SectionFillRequest r;
    r.section = std::size_t(std::max(0, section_->currentIndex()));
    r.track = StableId(fillPart_->currentData().toULongLong());
    r.seed = std::uint64_t(fillVariation_->value());
    auto pv = arrange::previewSectionFill(doc_->comp(), r);
    if (!pv) {
        summary_->setPlainText(tr("Refused (%1): %2").arg(QString::fromStdString(pv.error().code), QString::fromStdString(pv.error().message)));
        status_->setText(tr("Fill refused; nothing would change."));
        updateControls();
        return false;
    }
    pendingFill_ = std::move(pv.value());
    summary_->setPlainText(QString::fromStdString(pendingFill_->text()));
    status_->setText(tr("Fill preview ready; nothing has changed yet. Keep applies exactly this as one undo step."));
    updateControls();
    emit fillPreviewChanged();
    return true;
}

bool SectionEditPanel::keepFill() {
    if (!pendingFill_) {
        status_->setText(tr("Preview the fill first."));
        return false;
    }
    const arrange::SectionFillPreview p = *pendingFill_;
    const QString label = QString::fromStdString(p.label());
    QString err;
    committing_ = true;
    const bool ok = doc_->apply(label, [&](Composition& c) { return arrange::commitSectionFill(c, p); }, &err);
    committing_ = false;
    dropFill();
    summary_->clear();
    status_->setText(ok ? tr("%1 (one undo step).").arg(label) : tr("Fill not kept: %1").arg(err));
    updateControls();
    return ok;
}

void SectionEditPanel::discardFill() {
    if (!pendingFill_) return;
    dropFill();
    summary_->clear();
    status_->setText(tr("Fill discarded; the song is unchanged."));
    updateControls();
}

QString SectionEditPanel::summaryText() const { return summary_->toPlainText(); }
QString SectionEditPanel::statusText() const { return status_->text(); }

}  // namespace mg::gui
