#include "accessible_alerts.h"

#include <QAccessible>
#include <QApplication>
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

QString rollRefusalNextStep(const QString& code, const QString& message) {
    if (code == QLatin1String("pianoroll.track_locked"))
        return QObject::tr("Unlock the track in Track controls, or choose another track with Alt+Down.");
    // MG-2522 (review 2026-12-22): a region lock is removed in the Region locks panel, not on the note.
    if (code == QLatin1String("pianoroll.region_locked") || message.contains(QLatin1String("region:")) ||
        message.contains(QLatin1String("region lock")))
        return QObject::tr("Remove the region lock in the Region locks panel, or choose a note outside it with Ctrl+Right.");
    if (code == QLatin1String("pianoroll.note_locked") || code.startsWith(QLatin1String("lock.")))
        return QObject::tr("Unlock it first, or choose another note with Ctrl+Right.");
    if (code == QLatin1String("pianoroll.out_of_scope") || code == QLatin1String("pianoroll.no_edit_scope") ||
        code == QLatin1String("pianoroll.scope_changed"))
        return QObject::tr("Choose an editable track with Alt+Down.");
    return QObject::tr("Choose another note with Ctrl+Right, or press Esc to clear the selection.");
}

QString rollRefusalAnnouncement(const QString& code, const QString& message, const QString& noteWords) {
    QString t = message.trimmed();
    if (!t.isEmpty() && !t.endsWith(QLatin1Char('.'))) t += QLatin1Char('.');
    if (!noteWords.isEmpty()) t += QObject::tr(" Selected: %1.").arg(noteWords);
    return (t + QLatin1Char(' ') + rollRefusalNextStep(code, message)).trimmed();
}

void announce(QWidget* source, AlertLevel level, const QString& text) {
    if (text.isEmpty() || !QAccessible::isActive()) return;
    if (!source || !source->isVisible()) {  // the window in use; when another program is in front, any window of the studio that shows
        QWidget* hidden = source;
        source = QApplication::activeWindow();
        const QWidgetList all = QApplication::topLevelWidgets();
        for (qsizetype i = 0; !source && i < all.size(); ++i)
            if (all[i]->isVisible() && (all[i]->windowType() == Qt::Window || all[i]->windowType() == Qt::Dialog)) source = all[i];
        if (!source) source = hidden;
    }
    if (!source) return;
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    QAccessibleAnnouncementEvent ev(source, text);
    ev.setPoliteness(level == AlertLevel::Assertive ? QAccessible::AnnouncementPoliteness::Assertive
                                                    : QAccessible::AnnouncementPoliteness::Polite);
    QAccessible::updateAccessibility(&ev);
#else
    source->setAccessibleName(text);  // raises NameChanged
#endif
}

AlertCenter::AlertCenter(QWidget* source, std::function<void(const QString&)> showStatus, QObject* parent)
    : QObject(parent), source_(source), show_(std::move(showStatus)) {}

bool AlertCenter::post(AlertKind kind, AlertLevel level, const QString& text, bool show) {
    QString& last = last_[int(kind)];
    if (kind == AlertKind::AiChange || kind == AlertKind::Edit) last.clear();  // MG-2430/MG-2522: every outcome is announced
    if (text.isEmpty() || text == last) return false;
    last = text;
    history_.push_back({kind, level, text, QDateTime::currentDateTime()});
    while (history_.size() > kAlertHistory) history_.pop_front();
    if (show && show_) show_(text);  // visible status text; never focus, never a window
    if (source_) announce(source_, level, text);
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

void AlertCenter::onComposer(const QString& status, const QString& providerNotice, int awaitingApproval, int refusals,
                             const QString& refusal) {
    // Each source is announced when it changes (a later refresh with the same text stays quiet).
    if (providerNotice != lastNotice_) {
        lastNotice_ = providerNotice;
        if (!providerNotice.isEmpty()) post(AlertKind::Provider, AlertLevel::Assertive, providerNotice);
    }
    if (refusals > lastRefusals_) {  // MG-4866: also when the words are those of the refusal before
        lastRefusals_ = refusals;
        lastStatus_ = status;
        last_[int(AlertKind::Provider)].clear();
        post(AlertKind::Provider, AlertLevel::Assertive, refusal.isEmpty() ? status : refusal);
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
