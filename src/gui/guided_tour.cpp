// MG-603 guided tour window. See guided_tour.h.
#include "guided_tour.h"

#include <QApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "midigenesis/qt/studio_profile.h"

namespace mg::gui {

namespace {
QString qs(const std::string& v) { return QString::fromStdString(v); }
}  // namespace

GuidedTourDialog::GuidedTourDialog(QWidget* parent, Store store) : QDialog(parent), store_(std::move(store)) {
    setObjectName(QStringLiteral("guidedTour"));
    setWindowTitle(tr("Guided tour"));
    setAccessibleName(tr("Guided tour"));
    setModal(false);
    setWindowModality(Qt::NonModal);
    setAttribute(Qt::WA_DeleteOnClose, false);
    returnFocus_ = QApplication::focusWidget();

    auto* lay = new QVBoxLayout(this);
    position_ = new QLabel(this);
    position_->setObjectName(QStringLiteral("guidedTourPosition"));
    position_->setAccessibleDescription(tr("Where you are in the tour, in words."));
    lay->addWidget(position_);

    title_ = new QLabel(this);
    title_->setObjectName(QStringLiteral("guidedTourTitle"));
    title_->setAccessibleDescription(tr("The place this step describes."));
    QFont f = title_->font();
    f.setPointSizeF(f.pointSizeF() * 1.25);
    f.setBold(true);
    title_->setFont(f);
    lay->addWidget(title_);

    text_ = new QLabel(this);
    text_->setObjectName(QStringLiteral("guidedTourText"));
    text_->setAccessibleDescription(tr("What the place is for."));
    text_->setWordWrap(true);
    text_->setMinimumWidth(360);
    lay->addWidget(text_);

    keys_ = new QLabel(this);
    keys_->setObjectName(QStringLiteral("guidedTourKeys"));
    keys_->setAccessibleDescription(tr("The key or command that takes you there."));
    keys_->setWordWrap(true);
    lay->addWidget(keys_);

    auto* row = new QHBoxLayout;
    back_ = new QPushButton(tr("&Back"), this);
    back_->setObjectName(QStringLiteral("guidedTourBack"));
    back_->setAccessibleName(tr("Back"));
    back_->setAccessibleDescription(tr("Shows the previous step."));
    next_ = new QPushButton(tr("Ne&xt"), this);
    next_->setObjectName(QStringLiteral("guidedTourNext"));
    next_->setDefault(true);
    skip_ = new QPushButton(tr("&Skip tour"), this);
    skip_->setObjectName(QStringLiteral("guidedTourSkip"));
    skip_->setAccessibleName(tr("Skip tour"));
    skip_->setAccessibleDescription(tr("Closes the tour now. It will not open again by itself; Help > Guided tour... shows it again."));
    row->addWidget(back_);
    row->addWidget(next_);
    row->addStretch(1);
    row->addWidget(skip_);
    lay->addLayout(row);

    setTabOrder(back_, next_);
    setTabOrder(next_, skip_);

    connect(back_, &QPushButton::clicked, this, &GuidedTourDialog::goBack);
    connect(next_, &QPushButton::clicked, this, &GuidedTourDialog::goNext);
    connect(skip_, &QPushButton::clicked, this, &GuidedTourDialog::skipTour);

    showStep();
    next_->setFocus(Qt::OtherFocusReason);
}

void GuidedTourDialog::showStep() {
    const auto& step = session_.step();
    const QString position = qs(mg::shell::tourPositionText(session_.index()));
    position_->setText(position);
    title_->setText(qs(step.title));
    const QString text = qt::keyStoreWords(qs(step.text));
    text_->setText(text);
    keys_->setText(tr("Where: %1").arg(qs(step.keys)));
    // The window says the whole step, so a screen reader announces it when the step changes.
    setAccessibleDescription(tr("%1: %2. %3 Where: %4").arg(position, qs(step.title), text, qs(step.keys)));
    back_->setEnabled(!session_.atFirst());
    const bool last = session_.atLast();
    next_->setText(last ? tr("F&inish") : tr("Ne&xt"));
    next_->setAccessibleName(last ? tr("Finish") : tr("Next"));
    next_->setAccessibleDescription(last ? tr("Ends the tour. It will not open again by itself.") : tr("Shows the next step."));
}

void GuidedTourDialog::goNext() {
    if (ended_) return;
    if (session_.next()) {
        accept();
        return;
    }
    showStep();
    next_->setFocus(Qt::OtherFocusReason);
}

void GuidedTourDialog::goBack() {
    if (ended_) return;
    session_.back();
    showStep();
    if (!back_->isEnabled()) next_->setFocus(Qt::OtherFocusReason);
}

void GuidedTourDialog::skipTour() { reject(); }

void GuidedTourDialog::done(int result) {
    // Every end counts exactly once: Finish on the last step completes; Skip tour, Escape and closing skip.
    if (!ended_) {
        ended_ = true;
        const auto state = mg::shell::stateAfterTour(session_.finished());
        if (store_) store_(state);
        emit tourEnded(state);
    }
    QDialog::done(result);
    if (returnFocus_ && returnFocus_->isVisible()) returnFocus_->setFocus(Qt::OtherFocusReason);
}

}  // namespace mg::gui
