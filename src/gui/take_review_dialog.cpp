#include "take_review_dialog.h"

#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

#include "midigenesis/midi/live.h"

namespace mg::gui {

TakeReviewDialog::TakeReviewDialog(MidiRecorder* recorder, QWidget* parent) : QDialog(parent), recorder_(recorder) {
    setObjectName("takeReviewDialog");
    setWindowTitle(tr("Review recording"));
    setAccessibleName(tr("Review recording"));
    auto* root = new QVBoxLayout(this);
    summary_ = new QLabel(this);
    summary_->setObjectName("takeSummary");
    summary_->setWordWrap(true);
    root->addWidget(summary_);
    auto* form = new QFormLayout;
    grid_ = new QComboBox(this);
    grid_->setObjectName("takeQuantizeGrid");
    grid_->setAccessibleName(tr("Quantize grid"));
    // Grid in quarter-note fractions; the tick value is computed from the song's PPQ.
    grid_->addItem(tr("1/4"), 4);
    grid_->addItem(tr("1/8"), 8);
    grid_->addItem(tr("1/16"), 16);
    grid_->addItem(tr("1/32"), 32);
    grid_->setCurrentIndex(2);
    auto* gridLabel = new QLabel(tr("Quantize &grid:"), this);
    gridLabel->setBuddy(grid_);
    form->addRow(gridLabel, grid_);
    strength_ = new QSpinBox(this);
    strength_->setObjectName("takeQuantizeStrength");
    strength_->setAccessibleName(tr("Quantize strength"));
    strength_->setRange(0, 100);
    strength_->setValue(100);
    strength_->setSuffix(QStringLiteral(" %"));
    auto* strengthLabel = new QLabel(tr("&Strength:"), this);
    strengthLabel->setBuddy(strength_);
    form->addRow(strengthLabel, strength_);
    root->addLayout(form);
    preview_ = new QPlainTextEdit(this);
    preview_->setObjectName("takePreview");
    preview_->setAccessibleName(tr("Recording and quantize preview"));
    preview_->setReadOnly(true);
    preview_->setTabChangesFocus(true);
    root->addWidget(preview_, 1);
    auto* buttons = new QHBoxLayout;
    keep_ = new QPushButton(tr("&Keep recording"), this);
    keep_->setObjectName("takeKeep");
    keepQuantized_ = new QPushButton(tr("Keep &quantized"), this);
    keepQuantized_->setObjectName("takeKeepQuantized");
    useArmed_ = new QPushButton(tr("&Use the armed track"), this);  // MG-5279: only when the take's own track isn't there
    useArmed_->setObjectName("takeUseArmed");
    useArmed_->setAutoDefault(false);
    discard_ = new QPushButton(tr("&Discard recording"), this);
    discard_->setObjectName("takeDiscard");
    buttons->addWidget(keep_);
    buttons->addWidget(keepQuantized_);
    buttons->addWidget(useArmed_);
    buttons->addWidget(discard_);
    root->addLayout(buttons);
    keep_->setDefault(true);

    connect(grid_, &QComboBox::currentIndexChanged, this, &TakeReviewDialog::refresh);
    connect(strength_, &QSpinBox::valueChanged, this, &TakeReviewDialog::refresh);
    connect(keep_, &QPushButton::clicked, this, [this] { keep(false); });
    connect(keepQuantized_, &QPushButton::clicked, this, [this] { keep(true); });
    connect(useArmed_, &QPushButton::clicked, this, [this] {
        QString why;
        const bool done = recorder_->useArmedTrack(&why);
        refresh();
        summary_->setText(done ? recorder_->statusText() : why);
    });
    connect(recorder_, &MidiRecorder::songChangedUnderTake, this, &TakeReviewDialog::offerArmedTrack);
    connect(discard_, &QPushButton::clicked, this, [this] {
        recorder_->discard();
        close();
    });
    refresh();
}

Tick TakeReviewDialog::grid() const {
    // A quarter note is PPQ ticks; 1/n of a whole note is 4*PPQ/n.
    const int ppq = recorder_->ppq();
    return Tick(4 * ppq / std::max(1, grid_->currentData().toInt()));
}

int TakeReviewDialog::strength() const { return strength_->value(); }

void TakeReviewDialog::refresh() {
    const auto& raw = recorder_->pendingTake();
    const auto q = recorder_->quantizedPreview(grid(), strength());
    summary_->setText(raw.empty() ? tr("No recording is waiting for review.")
                                  : tr("%1 notes recorded%2. The preview below does not change the song until you keep the recording.")
                                        .arg(raw.size())
                                        .arg(recorder_->inputLost() ? tr(" (input lost)") : QString()));
    QStringList lines;
    for (std::size_t i = 0; i < raw.size(); ++i)
        lines << tr("%1: start %2 -> %3, length %4, velocity %5")
                     .arg(QString::fromStdString(midi::live::noteName(raw[i].pitch)))
                     .arg(raw[i].start)
                     .arg(q[i].start)
                     .arg(raw[i].duration)
                     .arg(raw[i].velocity);
    preview_->setPlainText(lines.join('\n'));
    keep_->setEnabled(!raw.empty());
    keepQuantized_->setEnabled(!raw.empty());
    offerArmedTrack();
}

void TakeReviewDialog::offerArmedTrack() { useArmed_->setVisible(recorder_->hasPendingTake() && !recorder_->takeTrackIsHere()); }

void TakeReviewDialog::keep(bool quantized) {
    QString err;
    if (!recorder_->keep(quantized, grid(), strength(), &err)) {
        offerArmedTrack();
        summary_->setText(tr("The recording was not kept: %1").arg(err));  // inline, so nothing modal interrupts the review
        return;
    }
    close();
}

}  // namespace mg::gui
