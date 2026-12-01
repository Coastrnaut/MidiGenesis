# Contract: region locks (MG-443)

`include/midigenesis/core/region_locks.h` (namespace `mg`, core):

```cpp
enum class RegionLockKind : std::uint8_t { Notes = 1, Controls = 2, Chords = 4 };
struct RegionLock { std::string id; Tick start = 0, end = 0; std::vector<StableId> tracks; std::uint8_t kinds = 7;
                    std::string reason; std::string scope = "range"; };
inline constexpr const char* kRegionLocksKey = "locks.regions";
inline constexpr std::size_t kMaxRegionLocks = 256, kMaxRegionLockReason = 200;
Status validateRegionLock(const RegionLock&);                         // region.bad_range, region.bad_kinds, region.bad_reason, region.bad_id, region.bad_tracks
Result<std::vector<RegionLock>> regionLocksOf(const Composition&);    // region.malformed; empty when absent
Status setRegionLocks(Composition&, std::vector<RegionLock>);         // validates, sorts, erases the key when empty; region.too_many, region.duplicate
std::string regionLockDigest(const RegionLock&);
bool regionLockCovers(const RegionLock&, StableId trackId);
std::vector<std::string> regionLockViolations(const Composition& before, const Composition& after, const std::vector<std::string>& exempt);
std::vector<std::string> regionLockSummaryKeys(const Composition&);  // "<id>#<digest>" or "malformed#<hex>"
```

`orch::LockSummary::regions` (vector<string>), filled by `lockSummaryOf`, emitted by `lockSummaryToJson` only when
non-empty; `orch::lockViolations` appends `regionLockViolations(before, after, exempt)`.

`include/midigenesis/arrange/region_locks.h` (namespace `mg::arrange`):

```cpp
enum class RegionScope { Section, Track, Chord, Note, Range };
struct RegionLockRequest { RegionScope scope; std::size_t section = 0; int startBar = 0, endBar = 0; /* exclusive */
                           std::vector<StableId> tracks; std::string reason; };
Result<RegionLock> regionLockFor(const Composition&, const RegionLockRequest&);  // region.bad_section, region.bad_range + validate
Status addRegionLock(Composition&, const RegionLockRequest&);                    // allocates "rl<n>"
Status removeRegionLock(Composition&, std::string_view id);                       // region.unknown
std::string regionLockText(const Composition&, const RegionLock&);               // range bars.beats, tracks, kinds, reason
std::string explainViolations(const Composition& before, const std::vector<std::string>& violations);  // reasons of region:<id>
```

Qt `RegionLockPanel(StudioDocument*)`: object names `regionLockPanel`, `regionLockList`, `regionLockScope`,
`regionLockSection`, `regionLockStartBar`, `regionLockEndBar`, `regionLockTrack`, `regionLockReason`, `regionLockAdd`,
`regionLockRemove`, `regionLockStatus`. Add/remove via `StudioDocument::apply` (one undo step).
