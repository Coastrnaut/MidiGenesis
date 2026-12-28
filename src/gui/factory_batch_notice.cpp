// MG-4850: see factory_batch_notice.h.
#include "factory_batch_notice.h"

#include <QDir>
#include <QMainWindow>
#include <QMessageBox>
#include <QPushButton>
#include <QStatusBar>
#include <QToolButton>

#include "factory_batch_close.h"
#include "midigenesis/core/fs.h"
#include "status_bar_fit.h"

namespace mg::gui {

namespace {
QString keyOf(bool runPage) { return runPage ? QStringLiteral("factory/heldRunPageBatches") : QStringLiteral("factory/heldBatches"); }
}  // namespace

bool rememberHeldBatch(QSettings& settings, const QString& folder, bool runPage) {
    QStringList all = settings.value(keyOf(runPage)).toStringList();
    if (folder.isEmpty() || all.contains(folder)) return false;
    settings.setValue(keyOf(runPage), all << folder);
    settings.sync();
    return true;
}

void forgetHeldBatch(QSettings& settings, const QString& folder, bool runPage) {
    QStringList all = settings.value(keyOf(runPage)).toStringList();
    if (all.removeAll(folder) == 0) return;
    if (all.isEmpty()) settings.remove(keyOf(runPage));
    else settings.setValue(keyOf(runPage), all);
    settings.sync();
}

FactoryBatchNotice::FactoryBatchNotice(QMainWindow* window, Settings settings) : QObject(window), window_(window), settings_(std::move(settings)) {
    auto store = settings_();
    if (!store) return;
    for (const bool runPage : {false, true}) {
        QStringList kept;
        const QStringList all = store->value(keyOf(runPage)).toStringList();
        for (const QString& folder : all) {
            const auto run = pathFromUtf8(folder.toStdString());
            const BatchLeft left = batchLeft(run, 0);
            const int unsent = left.waiting + left.later;
            if (left.known && unsent == 0 && left.heldBack == 0 && left.uncertain == 0 && !left.elsewhere) continue;  // finished since then
            kept << folder;
            QStringList text;
            if (!left.known) text << tr("What is left of this batch can't be read (%1).").arg(left.code);
            else text << tr("Songs never tried: %1 of %2.").arg(unsent).arg(left.total) +
                             (left.without > 0 ? QLatin1Char(' ') + tr("Songs that ended without a song: %1.").arg(left.without) : QString()) +
                             (left.kept > 0 ? QLatin1Char(' ') + tr("Songs that are held (refused by Claude, or the reply isn't complete): %1.").arg(left.kept) : QString());
            if (left.heldBack > 0) text << heldBackText(run, left.heldBack);
            if (left.uncertain > 0) text << tr("Songs that had started and have no certain outcome: %1. They may have cost; they are not sent again by themselves.").arg(left.uncertain);
            if (left.elsewhere) text << elsewhereText();
            else text << (runPage ? tr("To go on, choose its folder in the Song factory, then press Continue and then Start on the Run page.")
                             : tr("The batch window can't go on with this batch.") + QLatin1Char(' ') + (left.onRunPage ? onRunPageText() + QLatin1Char(' ') : QString()) +
                                   tr("The songs made so far stay in its folder."));
            text << tr("Folder: %1").arg(QDir::toNativeSeparators(folder));
            texts_ << text.join(QLatin1Char('\n'));
        }
        if (kept == all) continue;
        if (kept.isEmpty()) store->remove(keyOf(runPage));
        else store->setValue(keyOf(runPage), kept);
    }
    if (texts_.isEmpty()) return;
    button_ = new QToolButton(window_->statusBar());
    button_->setObjectName(QStringLiteral("heldBatchNoticeButton"));
    button_->setFocusPolicy(Qt::StrongFocus);
    button_->setAccessibleName(tr("Show what is left of a batch of songs that isn't finished"));
    window_->statusBar()->addPermanentWidget(button_);
    setStatusBarTexts(button_, tr("A batch of songs isn't finished"), tr("Batch not finished"));
    connect(button_, &QToolButton::clicked, this, &FactoryBatchNotice::open);
}

void FactoryBatchNotice::open() {
    QMessageBox box(QMessageBox::Information, tr("A batch of songs isn't finished"),
                    tr("Windows ended the session before a batch of songs was finished. The studio sends none of these songs by itself."), QMessageBox::NoButton, window_);
    box.setObjectName(QStringLiteral("factoryBatchNoticeBox"));
    box.setInformativeText(texts_.join(QStringLiteral("\n\n")));
    auto* away = box.addButton(tr("Don't show again"), QMessageBox::DestructiveRole);
    auto* back = box.addButton(tr("Back"), QMessageBox::RejectRole);
    box.setDefaultButton(back);
    box.setEscapeButton(back);
    box.exec();
    if (box.clickedButton() != away) return;
    if (auto store = settings_()) {
        for (const bool runPage : {false, true}) store->remove(keyOf(runPage));
        store->sync();
    }
    if (button_) button_->hide();
}

}  // namespace mg::gui
