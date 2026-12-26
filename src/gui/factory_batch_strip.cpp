// MG-4850: see factory_batch_strip.h.
#include "factory_batch_strip.h"

#include <QStatusBar>
#include <QToolButton>

#include "factory_ask_view.h"
#include "status_bar_fit.h"

namespace mg::gui {

FactoryBatchStrip::FactoryBatchStrip(QStatusBar* bar) : QObject(bar), bar_(bar) {
    auto button = [bar](const char* name) {
        auto* b = new QToolButton(bar);
        b->setObjectName(QString::fromLatin1(name));
        b->setFocusPolicy(Qt::StrongFocus);
        bar->addPermanentWidget(b);
        b->hide();
        return b;
    };
    show_ = button("showBatchButton");
    stop_ = button("stopBatchButton");
    setStatusBarTexts(stop_, tr("Stop the batch"), tr("Stop batch"));
    stop_->setAccessibleName(tr("Stop the batch after the songs that have already started"));
    connect(show_, &QToolButton::clicked, this, [this] {
        if (!view_) return;
        view_->show();
        view_->raise();
        view_->activateWindow();
    });
    connect(stop_, &QToolButton::clicked, this, [this] {
        if (!view_ || !bar_) return;
        (void)view_->stop();
        const QString note = view_->askedNote();  // MG-4852: the file of the Stop could not be written
        bar_->showMessage(tr("The batch stops. %1").arg(FactoryAskView::startedText(view_->left().going)) + (note.isEmpty() ? note : QLatin1Char(' ') + note));
    });
}

void FactoryBatchStrip::follow(FactoryAskView* view) {
    if (view_) view_->disconnect(this);
    view_ = view;
    shownBefore_ = true;
    if (view) {
        connect(view, &FactoryAskView::batchChanged, this, &FactoryBatchStrip::refresh);
        connect(view, &FactoryAskView::runFinished, this, &FactoryBatchStrip::runEnded);
        connect(view, &QObject::destroyed, this, &FactoryBatchStrip::refresh, Qt::QueuedConnection);
    }
    refresh();
}

void FactoryBatchStrip::refresh() {
    if (!bar_) return;
    const bool making = view_ && view_->running();
    const bool begun = making || (view_ && !view_->runState().isEmpty() && view_->runState() != QLatin1String("planned"));
    const bool hidden = begun && !view_->isVisible();
    if (view_) {
        const auto l = view_->left();
        const QString count = tr("%1 of %2").arg(l.ended).arg(l.total);
        setStatusBarTexts(show_, tr("Show the batch (%1 songs)").arg(count), tr("Batch %1").arg(count));
        show_->setAccessibleName(tr("Show the batch of songs"));
        if (hidden && shownBefore_ && making && bar_)  // said once, when the window goes
            bar_->showMessage(view_->stopAsked() ? tr("The batch stops. %1").arg(FactoryAskView::startedText(l.going))
                                                 : tr("The batch goes on without its window. Show the batch brings it back."));
        shownBefore_ = view_->isVisible();
    }
    show_->setVisible(hidden);
    stop_->setVisible(hidden && making);
    stop_->setEnabled(making && !view_->stopAsked());
}

void FactoryBatchStrip::runEnded() {
    if (view_ && bar_ && !view_->isVisible()) bar_->showMessage(tr("Batch of songs: %1").arg(view_->statusText().section(QLatin1Char('\n'), 0, 0)));
}

}  // namespace mg::gui
