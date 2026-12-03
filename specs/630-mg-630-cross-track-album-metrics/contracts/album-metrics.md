# Contract: album metrics (MG-630)

```cpp
namespace mg::album {
inline constexpr const char* kAlbumMetricsSchema = "mg.album.metrics/1";
inline constexpr std::size_t kMinMotifNotes = 3;      // pitched notes needed to search a motif
inline constexpr std::size_t kMaxExampleHits = 8;     // hits kept per motif and track
inline constexpr double kFlatEpsilon = 1e-9;

enum class MotifForm { Prime, Inversion, Retrograde, RetrogradeInversion };
enum class RhythmMatch { Exact, Scaled, Free };
std::string_view motifFormName(MotifForm);    // prime | inversion | retrograde | retrograde_inversion
std::string_view rhythmMatchName(RhythmMatch); // exact | scaled | free

Result<MotifShape> motifShape(const Motif& m);                  // ws.album.bible on an invalid body
struct SearchLine { std::string track; std::vector<const Note*> notes; };
std::vector<SearchLine> searchLines(const Composition& score);  // per non-drum track (role Drums or channel 10 excluded), top note per onset
std::vector<MotifHit> findMotif(const MotifShape& shape, const Composition& score, std::size_t trackIndex);  // PPQ from score.timeMap
AlbumCurve albumCurve(std::string id, std::string units, std::vector<std::optional<double>> values);
// scores parallel to a.tracks (nullptr = no song version); readings parallel to a.tracks (MG-629).
Result<AlbumMetrics> measureAlbum(const Album& a, const std::vector<TrackReadings>& readings,
                                  const std::vector<const Composition*>& scores);  // ws.album.metrics on size mismatch
Json albumMetricsToJson(const AlbumMetrics& m);
const std::vector<AlbumMetricSpec>& albumMetricSpecs();
}
```

## Summary values (`summary`, all guards/descriptors)
| id | kind | definition |
|---|---|---|
| album.motif_track_coverage | guard | tracks with a hit of any bible motif / searched tracks (absent if none searched) |
| album.recurring_motifs | descriptor | number of bible motifs found in >= 2 tracks |
| album.motif_spread.<NAME> | descriptor | tracks with a hit of NAME / searched tracks |
| album.energy_direction_changes | descriptor | direction changes of the energy curve |
| album.tempo_direction_changes | descriptor | same for tempo |
| album.density_direction_changes | descriptor | same for density |
| album.tempo_range | descriptor | max - min tempo (BPM) |

## CLI
`midigenesis_ws album metrics <dir> [--json]` - read-only; refuses like `album check` without an album. JSON:
`{"ok":true,"revision":{...},"metrics":{schema, order, motifs[], curves[], summary[]}}`. Text: one line per motif
(name, tracks with hits, recurring yes/no, per-track forms) and one line per curve.

`peak` and `trough` are 0-based album positions in the JSON.

## Limits
Chromatic matching only; diatonic/tonal answers, ornaments, fragments and octave displacement inside the motif are
not matched. Rhythm is labelled, never required. Values are guards/descriptors, never quality scores.
