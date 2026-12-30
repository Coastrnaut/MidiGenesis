#include "storage_status.h"

#include <QDate>
#include <QDateTime>
#include <QStorageInfo>

#include "document.h"
#include "status_bar_fit.h"
#include "midigenesis/workspace/health.h"

namespace mg::gui {

StorageStatusLabel::StorageStatusLabel(StudioDocument* doc, QWidget* parent, SpaceProbe probe)
    : QLabel(parent), doc_(doc), probe_(std::move(probe)) {
    setObjectName("storageStatusLabel");
    setFocusPolicy(Qt::TabFocus);
    setStatusBarCompactRank(this, -1);  // the widest text on the bar is shortened first
    if (!probe_) {
        probe_ = [](const QString& folder) -> std::optional<std::uint64_t> {
            QStorageInfo info(folder);
            if (!info.isValid() || !info.isReady() || info.bytesAvailable() < 0) return std::nullopt;
            return static_cast<std::uint64_t>(info.bytesAvailable());
        };
    }
    connect(doc_, &StudioDocument::saveStateChanged, this, &StorageStatusLabel::refresh);
    connect(doc_, &StudioDocument::changed, this, &StorageStatusLabel::refresh);
    timer_.setInterval(60000);
    connect(&timer_, &QTimer::timeout, this, &StorageStatusLabel::refresh);
    timer_.start();
    refresh();
}

void StorageStatusLabel::refresh() {
    ws::WorkspaceService* svc = doc_->attached() ? doc_->workspaceService() : nullptr;
    if (!svc) {
        setVisible(false);
        low_ = false;
        return;
    }
    const ws::HealthReport health = ws::assessHealth(svc, ws::HealthFacts{});  // reads the newest version only
    std::optional<ws::SavedAt> last;
    if (health.lastCommit) {
        const QDateTime at = QDateTime::fromMSecsSinceEpoch(health.lastCommit->at.ms).toLocalTime();
        const QString when = at.date() == QDate::currentDate() ? at.toString("HH:mm") : at.toString("yyyy-MM-dd HH:mm");
        last = ws::SavedAt{health.lastCommit->sequence, when.toStdString()};
    }
    const ws::StorageStatus st = ws::describeStorage(probe_(doc_->workspaceFolder()), ws::kDefaultMinFreeBytes, last);
    const QString text = QString::fromStdString(st.text);
    // On a crowded status bar the free space alone (with the warning words when low) shows first; the sentence stays the
    // tooltip and the accessible description, and the accessible name below keeps every fact.
    const int cut = text.indexOf(st.low ? QStringLiteral(" (needs") : QStringLiteral(","));
    setStatusBarTexts(this, text, cut > 0 ? text.left(cut) : text);
    setStatusBarStepsAside(this, st.low ? -1 : 1);  // MG-5359: the warning stays in sight
    setAccessibleName(QString::fromStdString(st.accessible));
    setVisible(true);
    const bool becameLow = st.low && !low_;
    low_ = st.low;
    if (becameLow) emit lowSpace(text);
}

}  // namespace mg::gui
