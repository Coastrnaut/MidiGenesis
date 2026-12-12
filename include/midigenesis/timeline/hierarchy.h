#pragma once
// Arrangement timeline: section / track / clip hierarchy (MG-432). Qt-free, part of mg_core.
// Contract: specs/432-mg-432-timeline-hierarchy/contracts/hierarchy-contract.md.
// The timeline is a derived read model of one Composition snapshot: sections come from Composition::sections with
// exact bar ticks from the song's TimeMap, clips are a track's notes grouped by region (section or unsectioned gap),
// and the stored MGL plan only annotates where sections came from. Building or querying never mutates the song, the
// model is never persisted and it has no mutation API: after any song change the caller builds a new one. It is not
// an editing authority; edits go through the document/workspace path.
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/core/time.h"
#include "midigenesis/pianoroll/scene.h"

namespace mg::tl {

inline constexpr std::size_t kNoSection = static_cast<std::size_t>(-1);
inline constexpr std::size_t kNoRegion = static_cast<std::size_t>(-1);

enum class PlanStatus : std::uint8_t { None, Matched, Detached, Unloadable };
enum class SectionSource : std::uint8_t { Score, Plan };
enum class RegionKind : std::uint8_t { Section, Gap };

std::string_view planStatusName(PlanStatus s);       // "none", "matched", "detached", "unloadable"
std::string_view sectionSourceName(SectionSource s);  // "score", "plan"

struct SectionEntry {
    std::size_t index = 0;  // index in Composition::sections
    std::string key;        // "sec1/<index>/<startBar>/<label>" (sections have no stored ID)
    std::string label;
    std::string type;
    int startBar = 0;
    int bars = 0;
    Tick begin = 0;  // barToTick(startBar)
    Tick end = 0;    // barToTick(startBar + bars)
    bool locked = false;
    SectionSource source = SectionSource::Score;
    bool overlaps = false;  // intersects another section
    bool operator==(const SectionEntry&) const = default;
};

struct Region {  // half-open [begin, end); regions tile [0, endTick) without overlap
    RegionKind kind = RegionKind::Gap;
    std::size_t section = kNoSection;  // owning section for RegionKind::Section
    Tick begin = 0;
    Tick end = 0;
    int firstBar = 0;  // bar containing begin
    int endBar = 0;    // bar containing end - 1, plus one
    bool operator==(const Region&) const = default;
};

struct Clip {
    StableId trackId = 0;
    std::size_t region = 0;
    Tick begin = 0;  // region bounds
    Tick end = 0;
    std::size_t noteCount = 0;
    std::size_t lockedNotes = 0;  // note lock or track lock
    Tick firstStart = 0;
    Tick lastEnd = 0;
    bool operator==(const Clip&) const = default;
};

struct TrackLane {
    StableId trackId = 0;
    std::string name;
    TrackRole role = TrackRole::Other;
    bool muted = false;
    bool solo = false;
    bool locked = false;
    std::size_t noteCount = 0;  // valid notes
    std::vector<Clip> clips;    // ascending by region
    bool operator==(const TrackLane&) const = default;
};

std::string songFingerprint(const Composition& song);  // SHA-256 hex of toJson(song).dump()
std::string sectionKey(std::size_t index, const Section& s);

class Timeline {
public:
    // Errors: timeline.duplicate_track_id, timeline.section_range, timeline.too_many_notes.
    // Notes with duration <= 0, pitch outside 0..127, start < 0 or end > roll::kMaxTick are skipped (rejected()).
    static Result<Timeline> build(const Composition& song, std::size_t maxNotes = roll::kMaxSceneNotes);

    const std::vector<SectionEntry>& sections() const { return sections_; }
    const std::vector<Region>& regions() const { return regions_; }
    const std::vector<TrackLane>& lanes() const { return lanes_; }
    const TrackLane* lane(StableId trackId) const;
    std::size_t regionAt(Tick t) const;  // kNoRegion outside [0, endTick)
    Tick endTick() const { return endTick_; }  // bar-rounded end of notes and sections
    int endBar() const { return endBar_; }
    PlanStatus planStatus() const { return planStatus_; }
    bool hasOverlaps() const { return overlaps_; }
    std::size_t rejected() const { return rejected_; }
    std::size_t noteCount() const { return noteCount_; }
    const TimeMap& timeMap() const { return timeMap_; }
    const std::string& fingerprint() const { return fingerprint_; }
    bool isCurrentFor(const Composition& song) const { return songFingerprint(song) == fingerprint_; }

private:
    friend Result<Timeline> timeCopy(const Timeline& tl);  // MG-1386, time_axis.h
    Timeline() = default;  // only build() constructs
    std::vector<SectionEntry> sections_;
    std::vector<Region> regions_;
    std::vector<TrackLane> lanes_;
    Tick endTick_ = 0;
    int endBar_ = 0;
    PlanStatus planStatus_ = PlanStatus::None;
    bool overlaps_ = false;
    std::size_t rejected_ = 0;
    std::size_t noteCount_ = 0;
    TimeMap timeMap_{480};
    std::string fingerprint_;
};

}  // namespace mg::tl
