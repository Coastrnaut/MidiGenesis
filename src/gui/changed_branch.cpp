#include "changed_branch.h"

#include <QObject>

namespace mg::gui {

SeenVersion shownVersion(const ws::DocumentBridge& bridge) { return {bridge.head().revision.id, bridge.head().envelope}; }

SeenVersion preparedVersion(const ws::StagedMerge& staged) { return {staged.currentRevision, staged.current}; }

QStringList changedSince(const SeenVersion& seen, const ws::StagedMerge& staged) {
    QStringList places;
    if (seen.id != staged.currentRevision)
        for (const std::string& place : ws::changedPlaces(seen.song, staged.current)) places << QString::fromStdString(place);
    return places;
}

QStringList firstPlaces(const QStringList& all) {
    constexpr qsizetype kShown = 12;
    QStringList shown = all.mid(0, kShown);
    if (all.size() > kShown) shown << QObject::tr("and %1 more").arg(all.size() - kShown);
    return shown;
}

// Owner wording, draft.
QString changedBranchText(const QString& branch, const QStringList& places) {
    return QObject::tr("Branch %1 changed since this window last showed it:\n\n%2").arg(branch, firstPlaces(places).join(QLatin1Char('\n')));
}

}  // namespace mg::gui
