# Contract: crossing bench (MG-1327)

## Library additions (include/midigenesis/pianoroll/whole_song_bench.h, namespace mg::roll; Qt-free, no I/O)

```cpp
explicit ProductFrameRenderer(const Scene& scene, const ProposalDiff* overlay = nullptr);  // overlay appended per frame

struct HatchedFrameTimes { /* see data-model.md */ };
HatchedFrameTimes measureHatchedFrames(FrameRenderer& renderer, const Viewport& vp, std::string name, int warmFrames = 20,
                                       bool enforceTarget = false);  // only an optimized build enforces it
std::string hatchedFramesLine(const HatchedFrameTimes& t);

std::vector<Viewport> crossingWindows(const Scene& scene, std::size_t count = 16, int zoomFactor = 16);

struct CrossingPresenceReport { /* see data-model.md */ };
CrossingPresenceReport checkCrossingPresence(const DrawList& drawn, const Scene& scene, const LayerOrder& order,
                                             const ProposalDiff* overlay, const Viewport& vp, std::string viewName,
                                             bool requireCrossing);
std::string crossingPresenceLine(const CrossingPresenceReport& r);

Composition withSustainedNotes(const Composition& song, std::size_t count = 16, int bars = 8);
Composition benchProposalCandidate(const Composition& base, std::uint64_t seed, std::size_t added, std::size_t removed,
                                   std::size_t changed);
```

MG-1296's existing declarations keep their signatures and results.

## Output lines

```
hatched <name> notes=<n> view=WxH overlay=<marks> added=<n> removed=<n> changed=<n> cold=<ms> p50=<ms> p95=<ms> max=<ms> frames=<n> 33ms=<met|missed>[(not enforced)][ fail: <codes>]
crossing <view> expected=<n> drawn=<n> marks=<n>/<n> crossing=<n> <pass|fail: codes>
  missing <note|mark> t<track> n<id> <start>..<end>
```

Ends with `whole_song_crossing_check: OK` or `whole_song_crossing_check: FAIL <n>`.

## CTest
`backlog.cap_0041.ac01_whole_song_hatching_crossing_notes` = `mg_core_tests whole_song_crossing_check`; passes only
when both timing rows are printed, the product renderer passes all 17 views, every window has a crossing note, and the
start-only culling plant fails with `bench.missing_crossing`.

No CLI command, MCP tool, schema literal or studio action is added (no interface-index change).
