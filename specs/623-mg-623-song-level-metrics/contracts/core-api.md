# Contract: core API (mg_core, `midigenesis/analysis/metric_registry.h`)

```cpp
enum class MetricKind { Descriptor, Conformance, Guard };   // kindName: "descriptor" | "conformance" | "guard"
struct TrackChordFit { std::string track; std::string role; std::size_t notes = 0; double chordToneTime = 0.0;
                       std::optional<double> strongBeatChordTones; double inScaleTime = 0.0; int low = 0; int high = 0; };
std::vector<TrackChordFit> melodyChordFitByTrack(const Composition& c, const HarmonicSettings& s);
struct SongSegment { std::string label; int startBar = 0; int bars = 0; bool declared = false; };
std::vector<SongSegment> songContrastSegments(const Composition& c);
std::vector<MetricValue> computeSongDescriptors(const Composition& c);  // eight, registry order
```

MCP `metrics.catalog` (inspection tools): `kind` filter enum gains `guard`.
