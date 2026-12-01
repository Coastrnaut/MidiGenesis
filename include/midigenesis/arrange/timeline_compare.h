#pragma once
// MG-445 timeline comparison (Qt-free, module `arrange`). Contract:
// specs/445-mg-445-timeline-comparison/contracts/timeline-compare.md.
//
// Compares two versions of a song ("before" and "after") for display side by side or overlaid on the arrangement
// timeline. A read model only: it never writes, and loading versions from a workspace uses read snapshots
// (WorkspaceService::snapshotAt / snapshot), so no branch head, checkpoint or version is created or moved.
// Tracks are matched by stable id and notes by stable id within their track; a cell is (track, bar range of a section of
// the "after" version; "before"-only sections are reported separately). Counts are exact.
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/workspace/service.h"

namespace mg::arrange {

enum class TrackPresence { Both, BeforeOnly, AfterOnly };

struct CompareTrack {
    StableId id = 0;
    std::string name;
    TrackPresence presence = TrackPresence::Both;
    bool propertiesChanged = false;  // name, role, channel, program, mute/solo/lock
    int added = 0, removed = 0, changed = 0, unchanged = 0;
};

struct CompareCell {
    std::size_t track = 0;  // index into TimelineComparison::tracks
    int startBar = 0, endBar = 0;  // [startBar, endBar)
    std::string label;             // section label, or "bars a-b" outside sections
    int added = 0, removed = 0, changed = 0;
};

struct SectionChange {
    std::string label;
    std::string what;  // "added", "removed", "moved bars a-b -> c-d", "resized ...", "energy 0.50 -> 0.80"
};

struct TimelineComparison {
    std::string beforeLabel, afterLabel;  // e.g. "main @ w1-5-...", "template/pop-5 @ w1-7-..."
    std::string beforeFingerprint, afterFingerprint;
    std::vector<CompareTrack> tracks;    // before order, then after-only tracks
    std::vector<CompareCell> cells;      // only cells with differences
    std::vector<SectionChange> sections;
    int chordsAdded = 0, chordsRemoved = 0;
    bool keyChanged = false, tempoChanged = false, meterChanged = false;
    int beforeBars = 0, afterBars = 0;
    bool identical() const;
    std::string text() const;  // readable "before -> after" listing for the panel and screen readers
};

TimelineComparison compareTimelines(const Composition& before, const Composition& after, std::string beforeLabel = "before",
                                    std::string afterLabel = "after");

struct VersionRef {
    std::string ref;    // branch name/id (its head) or revision id
    std::string label;  // display
    std::string token;
    Composition score;
};
// Reads one version without writing anything: a "rev_" id is read with snapshotAt, anything else as a branch head.
Result<VersionRef> readVersion(ws::WorkspaceService& service, std::string_view ref);
// readVersion twice + compareTimelines.
Result<TimelineComparison> compareVersions(ws::WorkspaceService& service, std::string_view beforeRef, std::string_view afterRef);

}  // namespace mg::arrange
