#pragma once
// MG-5350: what another writer changed in a branch since the person saw it, for the question before a merge into it.
#include <QString>
#include <QStringList>

#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/selective_merge.h"

namespace mg::gui {

struct SeenVersion {
    ws::RevisionId id;
    ws::RevisionEnvelope song;
};

SeenVersion shownVersion(const ws::DocumentBridge& bridge);       // the version the window shows
SeenVersion preparedVersion(const ws::StagedMerge& staged);       // the version of the target that the merge was prepared on
// The places that changed from `seen` to the prepared version, in plain words (ws::changedPlaces). Empty: the same content.
QStringList changedSince(const SeenVersion& seen, const ws::StagedMerge& staged);
// The first 12 (a question must fit on the screen), then "and N more".
QStringList firstPlaces(const QStringList& all);
QString changedBranchText(const QString& branch, const QStringList& places);

}  // namespace mg::gui
