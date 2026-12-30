#pragma once
// MG-2704 (extends MG-746): controls for the album near-duplicate guard, opt-in beside its report. Palette rows per
// album pair, a within-collection baseline with the margin of every flag over it, robustness probes (planted
// transposed, time-scaled and mode-changed copies of each measured song judged by the unchanged MG-746 guard, with a
// miss rate per kind) and the specificity of the motif mask (removed notes equal the notes inside declared uses; an
// unrelated copy outside the masked spans is still caught). Every comparison goes through albumDuplicates and the
// MG-746 mask; this unit adds no comparison of its own. Advice only: it changes no song and no order. Qt-free,
// offline, deterministic. Contract:
// specs/2704-mg-2704-extends-mg-746-album-near-duplicate-guard-with-intended-reus/contracts/album-duplicate-controls.md.
#include <array>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/album_duplicates.h"
#include "midigenesis/analysis/album_motif_map.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kAlbumDupControlsSchema = "mg.album.duplicates.controls/1";
inline constexpr const char* kAlbumDupControlsVersion = "mg-2704/1";

enum class DupProbeKind { Transpose, TimeScale, ModeChange };
const char* dupProbeKindName(DupProbeKind k);  // transpose | time_scale | mode_change

// The planted copy of `song` for one probe kind: transpose +5 semitones (pitched tracks, clamped 0..127); time_scale
// every onset and duration (notes, controls, chords) doubled and declared sections and key changes doubled in bar,
// tempo and meter unchanged; mode_change by the initial key: in major (or ionian) the pitch classes of the major third,
// sixth and seventh one semitone down, otherwise those of the minor third, sixth and seventh one semitone up (pitched
// tracks only).
Composition dupProbe(const Composition& song, DupProbeKind kind);

struct DupPaletteRow {
    std::string a, b;
    std::vector<int> shared, onlyA, onlyB;  // GM programs of pitched tracks with notes, ascending
    bool drumsA = false, drumsB = false;
    std::optional<double> overlap;          // shared / union; none when the union is empty
};

struct DupBaselineRepr {
    std::size_t count = 0;
    std::optional<double> median, max;
};

struct DupFlagMargin {
    std::string a, b, kind;
    SimRepr repr = SimRepr::Interval;
    double value = 0.0;
    std::optional<double> margin;  // value - baseline max of its representation; none when the baseline is empty
};

struct DupBaseline {
    std::array<DupBaselineRepr, 3> reprs;  // interval, contour, onset
    std::vector<DupFlagMargin> margins;
};

struct DupProbeRow {
    std::string song;
    DupProbeKind kind = DupProbeKind::Transpose;
    std::string outcome;  // caught | missed | probe_unchanged | not_applicable
    std::vector<std::pair<std::string, SimRepr>> flags;  // flag kind and representation, as the guard raised them
    std::string reason;
};

struct DupMissRate {
    std::size_t count = 0, missed = 0;  // probe_unchanged counts as missed; not_applicable is left out
    std::optional<double> rate;
};

struct DupMaskRow {
    std::string song;
    std::size_t removed = 0, inside = 0;
    bool exact = true;
};

struct DupUnrelatedCopy {
    // caught: the guard flags the copied notes, or it flags a pair that was clear before the copy. A flag the pair had
    // already says nothing about the copy and does not count.
    std::string outcome;       // caught | missed | not_applicable
    std::string priorVerdict;  // the pair's verdict before the copy: flagged | clear (empty when not_applicable)
    std::string source, target, track, label;
    int bar = 0, barLast = 0;
    std::string reason;
};

struct DupControlsReport {
    std::vector<DupPaletteRow> palette;
    DupBaseline baseline;
    std::vector<DupProbeRow> probes;
    std::array<DupMissRate, 3> missRates;  // transpose, time_scale, mode_change
    std::vector<DupMaskRow> mask;
    DupUnrelatedCopy unrelatedCopy;
};

// Parts, exposed for the planted-fault checks.
DupBaseline dupBaseline(const AlbumDupReport& report);
// Notes removed (song minus masked) against the distinct notes of `song` inside the whole uses in `occurrences`.
DupMaskRow dupMaskRow(const std::string& songId, const Composition& song, const Composition& masked,
                      const std::vector<AlbumMotifOccurrence>& occurrences);
// The probe row of one source song and its planted copy (the guard runs on {source, probe}, no motifs).
Result<DupProbeRow> dupProbeRow(const std::string& songId, const Composition& song, const Composition& probe,
                                DupProbeKind kind);

// `report` is the MG-746 report of the same songs and motifs. Errors: those of albumDuplicates and albumMotifMap.
Result<DupControlsReport> albumDuplicateControls(const std::vector<AlbumSongInput>& songs,
                                                 const std::vector<AlbumMotifInput>& bibleMotifs,
                                                 const AlbumDupReport& report);

Json albumDuplicateControlsJson(const DupControlsReport& controls);

}  // namespace mg::analysis
