#include "accessible_alerts.h"

#include <QAccessible>
#include <QWidget>

namespace mg::gui {

std::optional<AlertLevel> composerAlertLevel(const QString& status) {
    static const char* const kErrors[] = {"Failed:", "Cannot start:", "Offline: provider unavailable",
                                          "Offline: network use was not allowed", "Offline: provider use needs consent",
                                          "Offline: no provider is configured"};
    for (const char* p : kErrors)
        if (status.startsWith(QLatin1String(p))) return AlertLevel::Assertive;
    return std::nullopt;
}

AlertCenter::AlertCenter(QWidget* source, std::function<void(const QString&)> showStatus, QObject* parent)
    : QObject(parent), source_(source), show_(std::move(showStatus)) {}

bool AlertCenter::post(AlertKind kind, AlertLevel level, const QString& text) {
    QString& last = last_[int(kind)];
    if (kind == AlertKind::AiChange) last.clear();  // MG-2430: every decision is announced
    if (text.isEmpty() || text == last) return false;
    last = text;
    history_.push_back({kind, level, text, QDateTime::currentDateTime()});
    while (history_.size() > kAlertHistory) history_.pop_front();
    if (show_) show_(text);  // visible status text; never focus, never a window
    if (source_ && QAccessible::isActive()) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
        QAccessibleAnnouncementEvent ev(source_, text);
        ev.setPoliteness(level == AlertLevel::Assertive ? QAccessible::AnnouncementPoliteness::Assertive
                                                        : QAccessible::AnnouncementPoliteness::Polite);
        QAccessible::updateAccessibility(&ev);
#else
        source_->setAccessibleName(text);  // raises NameChanged
#endif
    }
    return true;
}

void AlertCenter::onSaveBadge(const mg::ws::SaveBadge& badge) {
    const auto before = lastBadge_;
    lastBadge_ = badge.state;
    const QString text = QString::fromStdString(badge.text);
    if (badge.state == mg::ws::BadgeState::Failed) {
        if (before != mg::ws::BadgeState::Failed)
            last_[int(AlertKind::Save)].clear();  // a new failure is announced even with the same wording
        post(AlertKind::Save, AlertLevel::Assertive, tr("%1. Choose Edit > Retry save to try again.").arg(text));
    } else if (badge.state == mg::ws::BadgeState::Saved && before == mg::ws::BadgeState::Failed) {
        post(AlertKind::Save, AlertLevel::Polite,
             badge.version ? tr("Saved again (version %1).").arg(qulonglong(*badge.version)) : tr("Saved again."));
    } else if (badge.state == mg::ws::BadgeState::Saving || badge.state == mg::ws::BadgeState::Pending) {
        lastBadge_ = before == mg::ws::BadgeState::Failed ? before : badge.state;  // keep "after a failure" across retries
    }
}

void AlertCenter::onComposer(const QString& status, const QString& providerNotice, int awaitingApproval) {
    // Each source is announced when it changes (a later refresh with the same text stays quiet).
    if (providerNotice != lastNotice_) {
        lastNotice_ = providerNotice;
        if (!providerNotice.isEmpty()) post(AlertKind::Provider, AlertLevel::Assertive, providerNotice);
    }
    if (status != lastStatus_) {
        lastStatus_ = status;
        if (const auto level = composerAlertLevel(status)) post(AlertKind::Provider, *level, status);
    }
    if (awaitingApproval != lastAwaiting_) {
        lastAwaiting_ = awaitingApproval;
        post(AlertKind::Approval, AlertLevel::Polite,
             awaitingApproval > 0 ? tr("%n change(s) wait for your approval.", "", awaitingApproval)
                                  : tr("No changes wait for your approval."));
    }
}

}  // namespace mg::gui
