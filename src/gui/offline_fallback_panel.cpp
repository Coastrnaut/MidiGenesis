// MG-462 offline fallback panel. See offline_fallback_panel.h.
#include "offline_fallback_panel.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

namespace mg::gui {

namespace {
QString qs(const std::string& s) { return QString::fromStdString(s); }

QString rowText(const mg::orch::OfflineFallbackOffer& o) {
    QString who = o.task ? QObject::tr("Task %1 (%2)").arg(qs(o.role), qs(o.providerProfile))
                         : QObject::tr("Paused request %1 (%2)").arg(qs(o.role), qs(o.providerProfile));
    QString t = (o.blocked ? QObject::tr("Blocked: ") : QString()) + who + QStringLiteral(" - ") + qs(o.failure);
    return t;
}
}  // namespace

OfflineFallbackPanel::OfflineFallbackPanel(StoreSource source, QWidget* parent) : QWidget(parent), source_(std::move(source)) {
    setObjectName(QStringLiteral("offlineFallbackPanel"));
    setAccessibleName(tr("Offline fallback"));
    auto* layout = new QVBoxLayout(this);
    intro_ = new QLabel(tr("Work whose AI provider failed can continue offline with native algorithms. This happens only when "
                           "you choose it; nothing is sent and earlier candidates are kept."),
                        this);
    intro_->setWordWrap(true);
    intro_->setTextFormat(Qt::PlainText);
    intro_->setObjectName(QStringLiteral("offlineFallbackIntro"));
    layout->addWidget(intro_);

    auto* listLabel = new QLabel(tr("Failed provider &work:"), this);
    layout->addWidget(listLabel);
    list_ = new QListWidget(this);
    list_->setObjectName(QStringLiteral("offlineFallbackList"));
    list_->setAccessibleName(tr("Failed provider work"));
    list_->setAccessibleDescription(tr("Each row names the task or paused request, its provider and what happened"));
    listLabel->setBuddy(list_);
    layout->addWidget(list_);

    details_ = new QLabel(this);
    details_->setWordWrap(true);
    details_->setTextFormat(Qt::PlainText);
    details_->setObjectName(QStringLiteral("offlineFallbackDetails"));
    details_->setAccessibleName(tr("Offer details"));
    layout->addWidget(details_);

    auto* buttons = new QHBoxLayout();
    continue_ = new QPushButton(tr("&Continue offline"), this);
    continue_->setObjectName(QStringLiteral("offlineFallbackContinue"));
    continue_->setAccessibleName(tr("Continue offline with native algorithms"));
    continue_->setAccessibleDescription(tr("Moves the selected work to the offline provider. Nothing is sent; earlier candidates are kept"));
    notNow_ = new QPushButton(tr("N&ot now"), this);
    notNow_->setObjectName(QStringLiteral("offlineFallbackNotNow"));
    notNow_->setAccessibleName(tr("Not now"));
    notNow_->setAccessibleDescription(tr("Keeps the work with its provider; nothing is changed"));
    handoff_ = new QPushButton(tr("Han&d off..."), this);
    handoff_->setObjectName(QStringLiteral("offlineFallbackHandoff"));
    handoff_->setAccessibleName(tr("Hand off the session's unfinished work"));
    refresh_ = new QPushButton(tr("&Refresh"), this);
    refresh_->setObjectName(QStringLiteral("offlineFallbackRefresh"));
    refresh_->setAccessibleName(tr("Refresh failed provider work"));
    buttons->addWidget(continue_);
    buttons->addWidget(handoff_);
    buttons->addWidget(notNow_);
    buttons->addWidget(refresh_);
    buttons->addStretch(1);
    layout->addLayout(buttons);

    status_ = new QLabel(this);
    status_->setWordWrap(true);
    status_->setTextFormat(Qt::PlainText);
    status_->setObjectName(QStringLiteral("offlineFallbackStatus"));
    status_->setAccessibleName(tr("Offline fallback status"));
    layout->addWidget(status_);

    setTabOrder(list_, continue_);
    setTabOrder(continue_, handoff_);
    setTabOrder(handoff_, notNow_);
    setTabOrder(notNow_, refresh_);

    connect(list_, &QListWidget::currentRowChanged, this, [this](int) { updateDetails(); });
    connect(continue_, &QPushButton::clicked, this, [this] { continueOffline(); });
    connect(handoff_, &QPushButton::clicked, this, [this] { openHandoff(); });
    connect(notNow_, &QPushButton::clicked, this, [this] { notNow(); });
    connect(refresh_, &QPushButton::clicked, this, [this] { refresh(); });
    refresh();
}

void OfflineFallbackPanel::showEvent(QShowEvent* e) {
    QWidget::showEvent(e);
    refresh();
}

QString OfflineFallbackPanel::statusText() const { return status_->text(); }
QString OfflineFallbackPanel::detailsText() const { return details_->text(); }

void OfflineFallbackPanel::setStatus(const QString& s) {
    status_->setText(s);
    status_->setAccessibleDescription(s);
}

int OfflineFallbackPanel::refresh() {
    const QString keep = list_->currentRow() >= 0 && list_->currentRow() < int(offers_.size()) ? qs(offers_[std::size_t(list_->currentRow())].key) : QString();
    offers_.clear();
    list_->clear();
    auto* store = source_ ? source_() : nullptr;
    if (!store) {
        setStatus(tr("No song workspace is open; there is no provider work to continue offline."));
        updateDetails();
        return 0;
    }
    auto r = mg::orch::offlineFallbackOffers(*store);
    if (!r.ok()) {
        setStatus(tr("Could not list failed provider work (%1): %2").arg(qs(r.error().code), qs(r.error().message)));
        updateDetails();
        return 0;
    }
    offers_ = std::move(r).take();
    int select = -1;
    for (std::size_t i = 0; i < offers_.size(); ++i) {
        auto* item = new QListWidgetItem(rowText(offers_[i]), list_);
        item->setToolTip(qs(offers_[i].blocked ? offers_[i].blockedReason : offers_[i].consequence));
        if (qs(offers_[i].key) == keep) select = int(i);
    }
    list_->setCurrentRow(select);  // -1 clears: nothing is chosen until the person selects a row
    if (offers_.empty()) setStatus(tr("No failed provider work. Nothing to continue offline."));
    else setStatus(tr("%n item(s) of failed provider work. Select one and choose Continue offline, or Not now.", nullptr, int(offers_.size())));
    updateDetails();
    return int(offers_.size());
}

void OfflineFallbackPanel::updateDetails() {
    const int row = list_->currentRow();
    const bool valid = row >= 0 && row < int(offers_.size());
    continue_->setEnabled(valid && !offers_[std::size_t(row)].blocked);
    notNow_->setEnabled(valid);
    // MG-1289: the handoff needs the offer's session and the studio's opener; the reason is told in text.
    handoff_->setEnabled(valid && offers_[std::size_t(row)].session && opener_);
    handoff_->setAccessibleDescription(!opener_ ? tr("The handoff is not available here.")
                                                : tr("Opens the handoff for the session of the selected work: every role, "
                                                     "offline first. You see what moves before anything changes"));
    if (!valid) {
        details_->setText(tr("Select an item to see what continuing offline does."));
        return;
    }
    const auto& o = offers_[std::size_t(row)];
    QString t = qs(o.label) + QStringLiteral(". ") + tr("What happened: %1.").arg(qs(o.failure)) + QLatin1Char(' ') + qs(o.consequence);
    if (o.blocked) t += QLatin1Char(' ') + tr("Blocked: %1").arg(qs(o.blockedReason));
    details_->setText(t);
    details_->setAccessibleDescription(t);
}

bool OfflineFallbackPanel::continueOffline() {
    const int row = list_->currentRow();
    if (row < 0 || row >= int(offers_.size())) {
        setStatus(tr("Select the work to continue offline first; nothing was changed."));
        emit statusPosted(statusText(), true);
        return false;
    }
    auto* store = source_ ? source_() : nullptr;
    if (!store) {
        setStatus(tr("No song workspace is open; nothing was changed."));
        emit statusPosted(statusText(), true);
        return false;
    }
    const auto key = offers_[std::size_t(row)].key;
    const auto role = offers_[std::size_t(row)].role;
    mg::orch::OfflineFallback fallback(*store);
    auto r = fallback.chooseOffline(key, mg::ws::Actor::user());
    if (!r.ok()) {
        refresh();
        setStatus(tr("Not changed (%1): %2").arg(qs(r.error().code), qs(r.error().message)));
        emit statusPosted(statusText(), true);
        return false;
    }
    const int pauses = int(r.value().resolvedPauses.size());
    refresh();
    QString s = r.value().assignment ? tr("The %1 task now uses the offline provider (native algorithms). Nothing was sent; earlier "
                                          "candidates are kept. It runs offline the next time you run or resume the session.")
                                           .arg(qs(role))
                                     : tr("The paused %1 request is closed as continue offline. Nothing was sent.").arg(qs(role));
    if (pauses > 0) s += QLatin1Char(' ') + tr("%n paused request(s) closed as continue offline.", nullptr, pauses);
    setStatus(s);
    emit statusPosted(s, false);
    emit offlineChosen(qs(key));
    return true;
}

void OfflineFallbackPanel::setHandoffOpener(HandoffOpener opener) {
    opener_ = std::move(opener);
    updateDetails();
}

bool OfflineFallbackPanel::openHandoff() {
    const int row = list_->currentRow();
    QString why;
    if (row < 0 || row >= int(offers_.size())) why = tr("Select the work to hand off first; nothing was changed.");
    else if (!offers_[std::size_t(row)].session) why = tr("This item has no song session to hand off; nothing was changed.");
    else if (!opener_) why = tr("The handoff is not available here; nothing was changed.");
    if (!why.isEmpty()) {
        setStatus(why);
        emit statusPosted(why, true);
        return false;
    }
    const auto& o = offers_[std::size_t(row)];
    if (!opener_(*o.session, qs(o.role))) {
        setStatus(tr("The handoff could not be opened (no song workspace is open); nothing was changed."));
        emit statusPosted(statusText(), true);
        return false;
    }
    setStatus(tr("Handoff opened for the session of the %1 task: every role, offline first. Nothing changes until you hand off.")
                  .arg(qs(o.role)));
    return true;
}

void OfflineFallbackPanel::notNow() {
    list_->setCurrentRow(-1);
    list_->clearSelection();
    updateDetails();
    setStatus(tr("Not now: the work keeps its provider; nothing was changed."));
}

}  // namespace mg::gui
