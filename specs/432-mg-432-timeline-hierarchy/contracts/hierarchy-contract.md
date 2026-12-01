# Contract: `include/midigenesis/timeline/hierarchy.h` (MG-432)

```cpp
namespace mg::tl {
inline constexpr std::size_t kNoSection = static_cast<std::size_t>(-1);
inline constexpr std::size_t kNoRegion  = static_cast<std::size_t>(-1);

enum class PlanStatus : std::uint8_t { None, Matched, Detached, Unloadable };
enum class SectionSource : std::uint8_t { Score, Plan };
enum class RegionKind : std::uint8_t { Section, Gap };
std::string_view planStatusName(PlanStatus);      // "none", "matched", "detached", "unloadable"
std::string_view sectionSourceName(SectionSource); // "score", "plan"

struct SectionEntry { std::size_t index; std::string key, label, type; int startBar, bars; Tick begin, end;
                      bool locked; SectionSource source; bool overlaps; };
struct Region { RegionKind kind; std::size_t section; Tick begin, end; int firstBar, endBar; };
struct Clip { StableId trackId; std::size_t region; Tick begin, end; std::size_t noteCount, lockedNotes;
              Tick firstStart, lastEnd; };
struct TrackLane { StableId trackId; std::string name; TrackRole role; bool muted, solo, locked;
                   std::size_t noteCount; std::vector<Clip> clips; };

std::string songFingerprint(const Composition& song);  // SHA-256 hex of toJson(song).dump()
std::string sectionKey(std::size_t index, const Section& s);

class Timeline {
public:
    static Result<Timeline> build(const Composition& song, std::size_t maxNotes = roll::kMaxSceneNotes);
    const std::vector<SectionEntry>& sections() const;
    const std::vector<Region>& regions() const;
    const std::vector<TrackLane>& lanes() const;
    const TrackLane* lane(StableId trackId) const;       // nullptr if unknown
    std::size_t regionAt(Tick t) const;                  // kNoRegion outside [0, endTick)
    Tick endTick() const; int endBar() const;
    PlanStatus planStatus() const;
    bool hasOverlaps() const;
    std::size_t rejected() const;
    const TimeMap& timeMap() const;
    const std::string& fingerprint() const;
    bool isCurrentFor(const Composition& song) const;    // fingerprint equality
private:
    Timeline() = default;                                // only build() constructs
};
}
```

Guarantees: `build` never modifies `song`; output is deterministic; no public non-const member function exists.
