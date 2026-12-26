// MG-4850: see factory_batch_strip.h.
#include "factory_batch_strip.h"

#include <QStatusBar>
#include <QToolButton>

#include "status_bar_fit.h"

namespace mg::gui {

FactoryBatchStrip::FactoryBatchStrip(QStatusBar* bar, const QString& name) : QObject(bar), bar_(bar) {
    auto button = [bar](const QString& objectName) {
        auto* b = new QToolButton(bar);
        b->setObjectName(objectName);
        b->setFocusPolicy(Qt::StrongFocus);
        bar->addPermanentWidget(b);
        b->hide();
        return b;
    };
    show_ = button(QStringLiteral("show") + name);
    stop_ = button(QStringLiteral("stop") + name);
    setStatusBarTexts(stop_, tr("Stop the batch"), tr("Stop batch"));
    show_->setAccessibleName(tr("Show the batch of songs"));
    stop_->setAccessibleName(tr("Stop the batch after the songs that have already started"));
    connect(show_, &QToolButton::clicked, this, [this] {
        if (owner_) batch_.show();
    });
    connect(stop_, &QToolButton::clicked, this, [this] {
        if (!owner_ || !bar_) return;
        batch_.stop();
        const QString note = batch_.note();  // MG-4852: the file of the Stop could not be written; it holds all the same
        bar_->showMessage(tr("The batch stops. %1").arg(batchStartedText(batch_.left().going)) + (note.isEmpty() ? note : QLatin1Char(' ') + note));
    });
}

void FactoryBatchStrip::say(const QString& text) {
    said_ = text;
    bar_->showMessage(text);
}

void FactoryBatchStrip::follow(QObject* owner, Batch batch) {
    if (bar_ && !said_.isEmpty() && bar_->currentMessage() == said_) bar_->clearMessage();  // that batch is given up
    said_.clear();
    owner_ = owner;
    batch_ = std::move(batch);
    shownBefore_ = true;
    if (owner) connect(owner, &QObject::destroyed, this, &FactoryBatchStrip::refresh, Qt::QueuedConnection);
    refresh();
}

void FactoryBatchStrip::refresh() {
    if (!bar_) return;
    const bool visible = !owner_ || batch_.visible();
    const bool making = owner_ && batch_.running();
    const bool hidden = !visible && (making || batch_.unfinished());
    if (hidden) {
        const auto l = batch_.left();
        const QString count = tr("%1 of %2").arg(l.ended).arg(l.total);
        const QString state = batch_.state();
        if (!making && !state.isEmpty()) setStatusBarTexts(show_, tr("Show the batch (%1)").arg(state), tr("Batch: %1").arg(state));
        else if (l.known) setStatusBarTexts(show_, tr("Show the batch (%1 songs)").arg(count), tr("Batch %1").arg(count));
        else setStatusBarTexts(show_, tr("Show the batch"), tr("Batch"));
        if (shownBefore_ && making)  // said once, when the window goes
            say(batch_.stopAsked() ? tr("The batch stops. %1").arg(batchStartedText(l.going))
                : l.held           ? tr("The batch is paused. %1 Show the batch brings it back.").arg(batchStartedText(l.going))
                                   : tr("The batch goes on without its window. Show the batch brings it back."));
        else if (shownBefore_ && !state.isEmpty() && (!batch_.kept || batch_.kept())) say(tr("The batch is kept (%1). Show the batch brings it back.").arg(state));
    }
    shownBefore_ = visible;
    show_->setVisible(hidden);
    stop_->setVisible(hidden && making);
    stop_->setEnabled(making && (!batch_.stopAsked() || !batch_.note().isEmpty()));  // "Try Stop again" can be done here
}

void FactoryBatchStrip::runEnded() {
    if (owner_ && bar_ && !batch_.visible())
        bar_->showMessage(tr("Batch of songs: %1").arg(batch_.status().section(QLatin1Char('\n'), 0, 0)));
    refresh();
}

}  // namespace mg::gui
