#include "transport_status.h"

#include <QAccessible>

#include "status_bar_fit.h"

namespace mg::gui {

using transport::PlayState;
using transport::TransportOwner;

TransportStatusLabel::TransportStatusLabel(qt::TransportService* transport, StudioDocument* doc, TrackFn activeTrack, QWidget* parent)
    : QLabel(parent), transport_(transport), doc_(doc), activeTrack_(std::move(activeTrack)) {
    setObjectName("transportStatus");
    setFocusPolicy(Qt::NoFocus);  // a status message never receives focus (S608)
    setAccessibleDescription(tr("Transport status"));
    mono_.start();
    timer_.setInterval(kRefreshMs);
    connect(&timer_, &QTimer::timeout, this, &TransportStatusLabel::refresh);
    connect(transport_, &qt::TransportService::stateChanged, this, &TransportStatusLabel::refresh);
    connect(doc_, &StudioDocument::changed, this, &TransportStatusLabel::refresh);
    timer_.start();
    refresh();
}

QString TransportStatusLabel::compose() {
    const Composition& c = doc_->comp();
    QString track = tr("no track");
    const StableId id = activeTrack_ ? activeTrack_() : 0;
    for (const auto& t : c.tracks)
        if (t.id == id) track = QString::fromStdString(t.name.empty() ? roleName(t.role) : t.name);
    const auto s = transport_->snapshot();
    const QString state = s.stale ? tr("Out of date")
                        : s.state == PlayState::Playing ? tr("Playing")
                        : s.state == PlayState::Paused ? tr("Paused")
                                                       : tr("Stopped");
    const QString sep = QStringLiteral(" · ");
    if (s.owner == TransportOwner::None || s.owner == TransportOwner::Song) {
        bool any = false;
        for (const auto& t : c.tracks) any = any || !t.notes.empty();
        if (!any) return tr("Stopped") + sep + tr("nothing to play");
        const auto p = transport_->musicalPosition();  // 0-based; shown 1-based in words (S608: plain status text)
        return state + sep + tr("bar %1, beat %2 of %3").arg(p.bar + 1).arg(p.beat + 1).arg(c.totalBars()) + sep + tr("track %1").arg(track);
    }
    QString who = QString::fromLatin1(transport::ownerName(s.owner)).replace('_', ' ');
    return state + sep + who + sep + tr("track %1").arg(track);
}

void TransportStatusLabel::showStatus(const QString& full) {
    if (full == full_) return;
    full_ = full;
    setStatusBarStepsAside(this, 2);  // MG-5359: last, and only for a notice
    // MG-536 follow-up: while the status bar is crowded (large text) its last part (the track) is left out of the shown text; the
    // whole status is then the accessible name.
    const int cut = int(full.lastIndexOf(QStringLiteral(" · ")));  // the last part (track, or "nothing to play")
    setStatusBarSpokenTexts(this, full, cut > 0 ? full.left(cut) : full);
}

void TransportStatusLabel::announce() {
    ++announcements_;
    lastAnnounced_ = full_;
    lastAnnounceMs_ = now();
    if (QAccessible::isActive()) {  // notify only when a client listens (S609); never touches focus
        QAccessibleEvent ev(this, QAccessible::NameChanged);
        QAccessible::updateAccessibility(&ev);
    }
}

void TransportStatusLabel::refresh() {
    showStatus(compose());  // updating the text never moves focus
    const int state = static_cast<int>(transport_->snapshot().state);
    if (full_ == lastAnnounced_) {
        lastState_ = state;
        return;
    }
    const bool stateChanged = state != lastState_;
    if (stateChanged || now() - lastAnnounceMs_ >= kMinAnnounceIntervalMs) announce();
    lastState_ = state;
}

void TransportStatusLabel::announceNow() {
    showStatus(compose());
    lastState_ = static_cast<int>(transport_->snapshot().state);
    announce();
}

}  // namespace mg::gui
