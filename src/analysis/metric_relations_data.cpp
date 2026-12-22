// MG-712 (R6-138): relation declarations for every registered metric. Contract:
// specs/712-mg-712-relation-declarations-for-every-registered-metri/contracts/metric-relations.md.
//
// For every registered metric and every declared relation (the MG-707 catalogue with time_shift split by variant, plus
// the MG-287 velocity perturbation) one prior expectation: invariant / equivariant with map / known-change with
// direction / undeclared with the doubt. The table below has one row per metric and one column per relation; each cell
// names a reason from the dictionary, which fixes the kind, the map or direction, the tolerance and the one-line
// reason derived from the metric's formula, units and scope (docs/metrics/metric-registry.json). Declarations are on
// the raw value. Doubtful cases are `undeclared`; nothing is guessed. The table is frozen by its sha256 (E41 entry);
// an edit changes the hash and needs a deviation entry there. Basis: Chen et al. 2018, doi:10.1145/3143561; Segura et
// al. 2016, doi:10.1109/TSE.2016.2532875. Qt-free, offline, pure data.
#include <array>
#include <cstdio>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/project.h"
#include "metric_families.h"

namespace mg::analysis {

namespace {

constexpr const char* I = "invariant";
constexpr const char* E = "equivariant";
constexpr const char* K = "known-change";
constexpr const char* U = "undeclared";

struct Reason {
    const char* key;
    const char* kind;
    const char* map;  // equivariant map or known-change direction
    double tolerance;  // invariant only
    const char* text;
};

// Reason dictionary. Keys are referenced by the table; every reason is one line.
const std::vector<Reason>& reasons() {
    static const std::vector<Reason> r = {
        // ---- every relation ----
        {"resp", I, "", 1e-9, "enharmonic respelling changes only MGL note and chord names; the compiled score of record (MIDI numbers) is identical (MG-707 identity case)"},
        {"chan", I, "", 1e-9, "reads the channel only to find drums (channel 10 or drum role); channel_remap keeps channel 10 fixed and moves no track onto it"},
        // ---- transpose ----
        {"relpitch", I, "", 1e-9, "reads only differences between pitches (intervals, spans, distinct-pitch counts); transposition adds k to every pitched note"},
        {"keyrel", I, "", 1e-9, "compares pitch classes with the key tonic, scale or chord map; transposition moves notes, key, key changes and chords by the same k"},
        {"pchist", I, "", 1e-9, "entropy or count over a pitch or pitch-class histogram; transposition permutes the bins without changing the counts"},
        {"eqpat", I, "", 1e-9, "counts equal (position, pitch) patterns; adding k to every pitched note keeps equal patterns equal and unequal ones unequal"},
        {"chordq", I, "", 1e-9, "chord tension from chord quality and intervals above the root; transposition keeps every chord quality"},
        {"notpitch", I, "", 1e-9, "reads no pitch of a pitched note (timing, velocity, counts, sections, or drum pitches on channel 10, which transposition leaves unchanged)"},
        {"fifths", I, "", 1e-9, "circle-of-fifths positions rotate together with the key under transposition; dispersion and centroid distances are rotation-invariant"},
        {"relband_t", I, "", 1e-9, "octave bands are counted from the song's lowest pitched note, which moves with every note; invariant for transpositions that keep every pitched note in 0..127 (pitched lanes only; core.relative_register_metamorphic: +1, +7, +12, -12, -5)"},
        {"ppm_doubt_t", U, "", 0.0, "doubt (research ruling MG-2051): a PPM model over absolute pitches; a transposition renames every symbol, and whether the information content stays equal is not yet settled by a relations result"},
        {"hier_doubt_t", U, "", 0.0, "doubt (research ruling MG-2051): block contents compare (offset, pitch) pairs; whether every level survives a transposition is not yet settled by a relations result"},
        {"octband_t", U, "", 0.0, "doubt: octave bands (pitch div 12) keep their edges while the notes move by k, so band counts may or may not change"},
        {"aud_t_cent", K, "rises for k > 0, falls for k < 0", 0.0, "spectral centroid of the preview render follows the oscillator pitch of the transposed notes"},
        {"aud_t", U, "", 0.0, "doubt: preview level and timing descriptors depend on oscillator pitch in ways the formula does not state"},
        // ---- tempo_scale ----
        {"tick", I, "", 1e-9, "reads ticks, pitches, velocities and the meter map only; tempo_scale changes only the tempo map"},
        {"mg287_tempo", I, "", 1e-9, "reads ticks only, not seconds; MG-287 tested invariance under tempo x1.3 with tolerance 1e-9 (tempo_scale changes only the tempo map)"},
        {"ms", E, "x 1/f", 0.0, "milliseconds between paired onsets scale by 1/f when every tempo of the tempo map is scaled by f"},
        {"tempodev", I, "", 1e-4, "relative tempo deviation is scale-free; integer microsecond rounding of the scaled tempos perturbs it slightly (tolerance 1e-4)"},
        {"aud_s", U, "", 0.0, "doubt: the preview render lasts 1/f as long and note overlaps in seconds change; level descriptors may move either way"},
        {"aud_s_trans", K, "rises for f > 1, falls for f < 1", 0.0, "transients per second: the same note onsets fall in a render 1/f as long"},
        // ---- time_shift:bars ----
        {"bar", I, "", 1e-9, "reads positions relative to the bar, sections or onset sets; a whole-bar shift moves every event, chord, section, key and meter change together"},
        {"b_densecons", K, "falls for a positive shift, rises for a negative shift", 0.0, "onsets per bar over bars 0..last: added empty leading bars raise the coefficient of variation, removed ones lower it"},
        {"b_empty", K, "rises for a positive shift, falls for a negative shift", 0.0, "beats from bar 0 to the end: added leading beats are empty"},
        {"b_poly", K, "falls for a positive shift, rises for a negative shift", 0.0, "beat samples from tick 0: added leading samples count zero sounding notes"},
        {"b_groove", K, "does not rise for a positive shift", 0.0, "consecutive-bar Jaccard mean skips only pairs of two empty bars; an empty bar before the first non-empty bar adds a 0 pair"},
        {"b_activevar", U, "", 0.0, "doubt: added leading beats with no active track move the variance up or down depending on the mean"},
        {"b_arc", U, "", 0.0, "doubt: the sine reference spans bars 0..last onset bar, so leading empty bars shift the arc phase"},
        {"b_form", U, "", 0.0, "doubt: the bar matrix covers bars 0..last pitched onset bar; added or removed empty leading bars enter it as empty material"},
        {"b_compl", U, "", 0.0, "doubt: the slot universe covers bars 0..last onset bar, so added empty bars change the busiest part's empty-slot share"},
        {"b_phase4", U, "", 0.0, "doubt: the 4-bar phase (start mod 4 bars) is kept only by shifts that are multiples of 4 bars"},
        {"b_cad", U, "", 0.0, "doubt: phrase ends every 4 bars are counted across the chord-map span; whether the span starts at bar 0 or the first chord is not stated"},
        {"b_span", U, "", 0.0, "doubt: the chord-map span in bars may count from bar 0 or from the first chord; the formula does not say"},
        {"b_repbal", U, "", 0.0, "doubt: whether empty track-bars count as patterns is not stated by the formula"},
        {"b_block", U, "", 0.0, "doubt: without two declared sections the 8-bar blocks start at bar 0, so a shift that is not a multiple of 8 bars regroups the bars"},
        {"b_shiftref", U, "", 0.0, "doubt: the whole-bar circular shift reference wraps over bars 0..n-1, so added or removed leading bars change which bars a shift pairs"},
        {"b_quarter", U, "", 0.0, "doubt: the first and last quarters are counted in bars from bar 0, so added leading bars move notes between quarters"},
        {"b_tempodev", U, "", 0.0, "doubt: added leading bars at the initial tempo change the tick weights of the tempo segments"},
        {"b_aud_rms", K, "falls for a positive shift", 0.0, "RMS over a render with added leading silence"},
        {"b_aud_sil", K, "rises for a positive shift", 0.0, "silent 10 ms windows: added leading silence"},
        {"b_aud_trans", K, "falls for a positive shift", 0.0, "transients per second: the same transients in a longer render"},
        {"b_aud", U, "", 0.0, "doubt: sample-position rounding of shifted events may change peaks, blocks and windows slightly"},
        // ---- time_shift:ticks ----
        {"pitchdur_t", I, "", 1e-9, "reads pitches, durations, simultaneities or chord overlap only; a sub-beat shift moves every note, control and chord by the same ticks"},
        {"ioi_t", I, "", 1e-9, "reads inter-onset gaps, durations and pitch order only; a sub-beat shift moves every onset by the same ticks"},
        {"t_grid", U, "", 0.0, "doubt: reads positions on the beat or sixteenth grid; a sub-beat shift moves notes on and off the grid"},
        {"t_barwin", U, "", 0.0, "doubt: groups notes by bar; a sub-beat shift moves notes near a bar line into the neighbouring bar"},
        {"t_barseg", U, "", 0.0, "doubt: groups intervals by two-bar segment of the later note; notes near a segment line change segment"},
        {"t_secnote", U, "", 0.0, "doubt: counts notes starting inside each section; section bounds are bars and do not move with a sub-beat shift"},
        {"t_beatsamp", U, "", 0.0, "doubt: samples every beat from tick 0; shifted notes may cover or leave a beat sample"},
        {"t_phase", U, "", 0.0, "doubt: the 4-bar phase of each note moves by the shift"},
        {"t_tempo", U, "", 0.0, "doubt: with tempo changes, onsets move relative to the unshifted tempo map, so paired times in seconds may change"},
        {"t_tempoE", U, "", 0.0, "doubt: the end of the last note moves while the tempo map does not, changing the clipped tempo segments"},
        {"aud_bt", U, "", 0.0, "doubt: the render starts the shifted notes a few milliseconds later; windows and blocks shift against the notes"},
        // ---- track_reorder ----
        {"ord", I, "", 1e-9, "pools tracks or pairs them symmetrically; the track order does not enter the formula"},
        {"ordmel", I, "", 1e-9, "melody line from track roles and mean pitch, top note per onset; track order enters only as a tie-break between tracks of equal mean pitch"},
        {"ord_pair", U, "", 0.0, "doubt: pairs each onset of the earlier track with the nearest onset of the later one, so swapping tracks may change the pairing"},
        {"aud_ord", U, "", 0.0, "doubt: the render mixes tracks in order; floating-point summation order may change the last bit of a sample"},
        // ---- section_reorder (engine-free songs, the relation's applicable domain) ----
        {"x_pool", I, "", 1e-9, "pools per-note pitch, duration or velocity values over the song; reordering sections moves notes by whole bars without changing that multiset (engine-free songs)"},
        {"x_pos", I, "", 1e-9, "pools per-note positions relative to the bar; sections move by whole bars, so the multiset of positions is unchanged (engine-free songs, one meter)"},
        {"x_chordpool", I, "", 1e-9, "pools per-note fit against the chord sounding at the note; a section's notes and chords move together (engine-free songs)"},
        {"x_bars", I, "", 1e-9, "aggregates per-bar values without order (CV, mean, all pairs); reordering sections permutes the bars (engine-free songs)"},
        {"x_persec", I, "", 1e-9, "averages or collects a per-section value; each section keeps its own material (engine-free songs)"},
        {"x_persecpair", I, "", 1e-9, "correlates each section's planned value with its own measured value; both move with the section and the correlation ignores order (engine-free songs)"},
        {"x_seq", U, "", 0.0, "doubt: reads note, chord or bar sequences across section boundaries; boundaries meet different material after reordering"},
        {"x_sim", U, "", 0.0, "doubt: notes sustaining across a section boundary sound against different material after reordering"},
        {"x_seqsec", U, "", 0.0, "doubt: compares consecutive sections or the first section of a type; reordering changes which sections are compared"},
        {"x_last", U, "", 0.0, "doubt: the last chord belongs to the last section, which changes unless the permutation keeps it last"},
        {"x_keymap", U, "", 0.0, "doubt: key changes may not move with the reordered sections"},
        {"x_form", U, "", 0.0, "doubt: bar self-similarity and section boundaries are recomputed on the reordered bars"},
        {"x_phase", U, "", 0.0, "doubt: the 4-bar phase of the moved sections changes unless they move by multiples of 4 bars"},
        {"x_tempo", U, "", 0.0, "doubt: tempo changes may not move with the reordered sections"},
        {"aud_x", U, "", 0.0, "doubt: the render of reordered sections differs at section joins"},
        // ---- velocity_scale (MG-287 velocity x0.82) ----
        {"vel0", I, "", 1e-9, "reads no note velocity; MG-287's velocity scaling x0.82 changes nothing the formula reads"},
        {"mg287_vel", I, "", 1e-9, "reads no note velocity; MG-287 tested invariance under velocity x0.82 with tolerance 1e-9"},
        {"mg287_vel_acc_toward_half", K, "does not move away from 0.5", 0.0, "0.5 + d/64 clamped, d = on-beat minus off-beat mean velocity; MG-287's velocity x0.82 scales each velocity before integer rounding and clamping, so |d| does not grow and |value - 0.5| does not increase; the value moves by up to 0.18 |d| / 64, more than 0.05 once |d| > 17.8 (MG-1058, R12 3.5 fixture A1: 0.875 to 0.796875)"},
        {"v_corr", I, "", 0.02, "a correlation or variance share is scale-free; integer rounding and clamping of the scaled velocities perturb it slightly (tolerance 0.02)"},
        {"v_range", K, "falls", 0.0, "velocity spreads in velocity steps shrink by the factor 0.82"},
        {"v_energy", U, "", 0.0, "doubt: mean velocity / 127 is one of three summed energy terms and the min-max normalised curve is not scale-free"},
        {"v_aud_level", K, "falls", 0.0, "preview level follows note velocity (gain proportional to velocity)"},
        {"v_aud_clip", K, "falls or stays", 0.0, "fewer samples reach full scale at lower velocities"},
        {"v_aud", U, "", 0.0, "doubt: the effect of velocity on silence, transient, crest and centroid descriptors of the render is not stated by the formula"},
    };
    return r;
}

const Reason* findReason(const std::string& key) {
    for (const auto& r : reasons())
        if (key == r.key) return &r;
    return nullptr;
}

// One row per registered metric, registry order; columns in metricRelationKeys() order:
// transpose, tempo_scale, time_shift:bars, time_shift:ticks, track_reorder, channel_remap, enharmonic_respell,
// section_reorder, velocity_scale.
struct Row {
    const char* id;
    std::array<const char*, 9> cells;
};
#define MG_R(id, a, b, c, d, e, f, g, h, i) {id, {a, b, c, d, e, f, g, h, i}}
const std::vector<Row>& table() {
    static const std::vector<Row> t = {
        // baseline (frozen 39)
        MG_R("harmony.scale_alignment", "keyrel", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_pool", "vel0"),
        MG_R("harmony.chord_tone_ratio", "keyrel", "mg287_tempo", "bar", "t_grid", "ord", "chan", "resp", "x_chordpool", "mg287_vel"),
        MG_R("harmony.dissonance_rate", "relpitch", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_sim", "vel0"),
        MG_R("harmony.cadence_strength", "keyrel", "tick", "bar", "t_secnote", "ord", "chan", "resp", "x_persec", "vel0"),
        MG_R("harmony.harmonic_rhythm_regularity", "notpitch", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_seq", "vel0"),
        MG_R("harmony.voice_leading_smoothness", "relpitch", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_seq", "vel0"),
        MG_R("harmony.chromaticism", "keyrel", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_pool", "vel0"),
        MG_R("melody.stepwise_ratio", "relpitch", "tick", "bar", "pitchdur_t", "ordmel", "chan", "resp", "x_seq", "vel0"),
        MG_R("melody.leap_recovery", "relpitch", "mg287_tempo", "bar", "pitchdur_t", "ordmel", "chan", "resp", "x_seq", "mg287_vel"),
        MG_R("melody.motif_recurrence", "relpitch", "tick", "bar", "pitchdur_t", "ordmel", "chan", "resp", "x_seq", "vel0"),
        MG_R("melody.contour_variety", "relpitch", "tick", "bar", "pitchdur_t", "ordmel", "chan", "resp", "x_seq", "vel0"),
        MG_R("melody.range_usage", "relpitch", "tick", "bar", "pitchdur_t", "ordmel", "chan", "resp", "x_pool", "vel0"),
        MG_R("melody.pitch_entropy", "pchist", "tick", "bar", "pitchdur_t", "ordmel", "chan", "resp", "x_pool", "vel0"),
        MG_R("melody.interval_entropy", "relpitch", "tick", "bar", "pitchdur_t", "ordmel", "chan", "resp", "x_seq", "vel0"),
        MG_R("melody.phrase_development", "relpitch", "mg287_tempo", "bar", "t_barseg", "ordmel", "chan", "resp", "x_seq", "mg287_vel"),
        MG_R("rhythm.syncopation", "notpitch", "tick", "bar", "t_grid", "ord", "chan", "resp", "x_pos", "vel0"),
        MG_R("rhythm.meter_coherence", "notpitch", "tick", "bar", "t_grid", "ord", "chan", "resp", "x_pos", "vel0"),
        MG_R("rhythm.diversity", "notpitch", "tick", "bar", "ioi_t", "ord", "chan", "resp", "x_seq", "vel0"),
        MG_R("rhythm.density_consistency", "notpitch", "tick", "b_densecons", "t_barwin", "ord", "chan", "resp", "x_bars", "vel0"),
        MG_R("rhythm.groove_consistency", "notpitch", "tick", "b_groove", "t_grid", "ord", "chan", "resp", "x_seq", "vel0"),
        MG_R("rhythm.accent_alignment", "notpitch", "mg287_tempo", "bar", "t_grid", "ord", "chan", "resp", "x_pos", "mg287_vel_acc_toward_half"),
        MG_R("arrangement.register_collisions", "relpitch", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_sim", "vel0"),
        MG_R("arrangement.role_separation", "relpitch", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_pool", "vel0"),
        MG_R("arrangement.density_balance", "notpitch", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_pool", "vel0"),
        MG_R("arrangement.instrumentation_coverage", "notpitch", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_pool", "vel0"),
        MG_R("arrangement.section_contrast", "notpitch", "tick", "bar", "t_secnote", "ord", "chan", "resp", "x_persec", "vel0"),
        MG_R("arrangement.polyphony", "notpitch", "tick", "b_poly", "t_beatsamp", "ord", "chan", "resp", "x_bars", "vel0"),
        MG_R("longform.energy_arc_fit", "notpitch", "mg287_tempo", "bar", "t_secnote", "ord", "chan", "resp", "x_persecpair", "mg287_vel"),
        MG_R("longform.theme_recurrence", "notpitch", "tick", "bar", "t_secnote", "ord", "chan", "resp", "x_persec", "vel0"),
        MG_R("longform.final_resolution", "keyrel", "mg287_tempo", "bar", "pitchdur_t", "ord", "chan", "resp", "x_last", "mg287_vel"),
        MG_R("longform.repetition_balance", "eqpat", "tick", "b_repbal", "t_grid", "ord", "chan", "resp", "x_bars", "vel0"),
        MG_R("longform.transition_smoothness", "notpitch", "tick", "bar", "t_secnote", "ord", "chan", "resp", "x_seqsec", "vel0"),
        MG_R("longform.tension_resolution", "chordq", "tick", "bar", "t_secnote", "ord", "chan", "resp", "x_persec", "vel0"),
        MG_R("longform.form_balance", "notpitch", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_persec", "vel0"),
        MG_R("expression.velocity_range", "notpitch", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_pool", "v_range"),
        MG_R("expression.velocity_arc", "notpitch", "tick", "b_phase4", "t_phase", "ord", "chan", "resp", "x_phase", "v_corr"),
        MG_R("expression.microtiming", "notpitch", "tick", "bar", "t_grid", "ord", "chan", "resp", "x_pos", "vel0"),
        MG_R("expression.articulation_variety", "notpitch", "tick", "bar", "ioi_t", "ord", "chan", "resp", "x_seq", "vel0"),
        MG_R("expression.dynamic_arc_fit", "notpitch", "tick", "bar", "t_secnote", "ord", "chan", "resp", "x_persecpair", "v_corr"),
        // pitch (MG-258)
        MG_R("pitch.range_semitones", "relpitch", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_pool", "vel0"),
        MG_R("pitch.class_entropy_weighted", "pchist", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_pool", "vel0"),
        MG_R("pitch.class_transition_entropy", "pchist", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_seq", "vel0"),
        MG_R("pitch.unique_count", "pchist", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_pool", "vel0"),
        MG_R("pitch.repeated_ratio", "relpitch", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_seq", "vel0"),
        MG_R("pitch.register_shift_jsd", "octband_t", "tick", "bar", "t_secnote", "ord", "chan", "resp", "x_seqsec", "vel0"),
        // interval (MG-259)
        MG_R("interval.mean_abs", "relpitch", "tick", "bar", "pitchdur_t", "ordmel", "chan", "resp", "x_seq", "vel0"),
        MG_R("interval.leap_ratio", "relpitch", "tick", "bar", "pitchdur_t", "ordmel", "chan", "resp", "x_seq", "vel0"),
        MG_R("interval.contour_reversal_rate", "relpitch", "tick", "bar", "pitchdur_t", "ordmel", "chan", "resp", "x_seq", "vel0"),
        MG_R("interval.longest_repeat", "relpitch", "tick", "bar", "pitchdur_t", "ordmel", "chan", "resp", "x_seq", "vel0"),
        MG_R("interval.gap_fill", "relpitch", "mg287_tempo", "bar", "pitchdur_t", "ordmel", "chan", "resp", "x_seq", "mg287_vel"),
        MG_R("interval.transition_entropy", "relpitch", "tick", "bar", "pitchdur_t", "ordmel", "chan", "resp", "x_seq", "vel0"),
        // harmony.ext (MG-260)
        MG_R("harmony.chord_tone_duration", "keyrel", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_sim", "vel0"),
        MG_R("harmony.accented_nct_resolution", "keyrel", "tick", "bar", "t_grid", "ordmel", "chan", "resp", "x_seq", "vel0"),
        MG_R("harmony.change_rate", "keyrel", "tick", "b_span", "pitchdur_t", "ord", "chan", "resp", "x_seq", "vel0"),
        MG_R("harmony.common_tone_retention", "keyrel", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_seq", "vel0"),
        MG_R("harmony.progression_entropy", "keyrel", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_seq", "vel0"),
        MG_R("harmony.cadence_coverage", "keyrel", "mg287_tempo", "b_cad", "t_barwin", "ord", "chan", "resp", "x_seq", "mg287_vel"),
        // voice (MG-261)
        MG_R("voice.assignment_cost", "relpitch", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_seq", "vel0"),
        MG_R("voice.outer_contrary_motion", "relpitch", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_seq", "vel0"),
        MG_R("voice.crossing_rate", "relpitch", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_sim", "vel0"),
        MG_R("voice.spacing_wide_rate", "relpitch", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_sim", "vel0"),
        MG_R("voice.unresolved_tendency", "keyrel", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_seq", "vel0"),
        MG_R("voice.parallel_perfect_rate", "relpitch", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_seq", "vel0"),
        // tension (MG-262)
        MG_R("tension.pc_dispersion", "fifths", "tick", "bar", "t_barwin", "ord", "chan", "resp", "x_bars", "vel0"),
        MG_R("tension.centroid_motion", "fifths", "tick", "bar", "t_barwin", "ord", "chan", "resp", "x_seq", "vel0"),
        MG_R("tension.key_distance", "fifths", "tick", "bar", "t_barwin", "ord", "chan", "resp", "x_keymap", "vel0"),
        MG_R("tension.curve_correlation", "fifths", "tick", "bar", "t_barwin", "ord", "chan", "resp", "x_keymap", "vel0"),
        MG_R("tension.resolution_lag", "fifths", "tick", "bar", "t_barwin", "ord", "chan", "resp", "x_keymap", "vel0"),
        // rhythm (MG-263)
        MG_R("rhythm.onset_entropy", "notpitch", "tick", "bar", "t_grid", "ord", "chan", "resp", "x_pos", "vel0"),
        MG_R("rhythm.ioi_median", "notpitch", "tick", "bar", "t_grid", "ord", "chan", "resp", "x_seq", "vel0"),
        MG_R("rhythm.duration_entropy", "notpitch", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_pool", "vel0"),
        MG_R("rhythm.lhl_syncopation", "notpitch", "tick", "bar", "t_grid", "ord", "chan", "resp", "x_seq", "vel0"),
        MG_R("rhythm.pattern_similarity", "notpitch", "tick", "bar", "t_grid", "ord", "chan", "resp", "x_bars", "vel0"),
        MG_R("rhythm.metric_accent_alignment", "notpitch", "tick", "bar", "t_grid", "ord", "chan", "resp", "x_pos", "v_corr"),
        // groove (MG-264)
        MG_R("groove.kick_bass_alignment", "notpitch", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_sim", "vel0"),
        MG_R("groove.complementary_coverage", "notpitch", "tick", "b_compl", "t_grid", "ord", "chan", "resp", "x_bars", "vel0"),
        MG_R("groove.accent_agreement", "notpitch", "tick", "bar", "t_grid", "ord", "chan", "resp", "x_pos", "v_corr"),
        MG_R("groove.onset_collision_density", "notpitch", "tick", "bar", "t_grid", "ord", "chan", "resp", "x_pos", "vel0"),
        MG_R("groove.timing_deviation", "notpitch", "ms", "bar", "t_tempo", "ord_pair", "chan", "resp", "x_sim", "vel0"),
        // texture (MG-265)
        MG_R("texture.polyphony_mean", "relpitch", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_sim", "vel0"),
        MG_R("texture.polyphony_variance", "relpitch", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_sim", "vel0"),
        MG_R("texture.empty_beat_rate", "notpitch", "tick", "b_empty", "t_beatsamp", "ord", "chan", "resp", "x_bars", "vel0"),
        MG_R("texture.sustained_overlap", "notpitch", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_sim", "vel0"),
        MG_R("texture.register_occupancy", "octband_t", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_sim", "vel0"),
        MG_R("texture.active_track_variance", "notpitch", "tick", "b_activevar", "t_beatsamp", "ord", "chan", "resp", "x_bars", "vel0"),
        MG_R("texture.density_arc", "notpitch", "tick", "b_arc", "t_barwin", "ord", "chan", "resp", "x_seq", "vel0"),
        // form (MG-266)
        MG_R("form.self_similarity_mean", "relpitch", "tick", "b_form", "t_barwin", "ord", "chan", "resp", "x_form", "vel0"),
        MG_R("form.repeated_block_coverage", "relpitch", "tick", "b_form", "t_barwin", "ord", "chan", "resp", "x_form", "vel0"),
        MG_R("form.section_contrast", "relpitch", "tick", "b_form", "t_barwin", "ord", "chan", "resp", "x_form", "vel0"),
        MG_R("form.motif_recurrence", "relpitch", "tick", "b_form", "t_barwin", "ord", "chan", "resp", "x_form", "vel0"),
        MG_R("form.boundary_novelty", "relpitch", "tick", "b_form", "t_barwin", "ord", "chan", "resp", "x_form", "vel0"),
        MG_R("form.phrase_length_entropy", "notpitch", "tick", "bar", "ioi_t", "ordmel", "chan", "resp", "x_seq", "vel0"),
        // development (MG-267)
        MG_R("development.motif_edit_distance", "relpitch", "tick", "bar", "ioi_t", "ordmel", "chan", "resp", "x_seq", "vel0"),
        MG_R("development.transformation_diversity", "relpitch", "tick", "bar", "ioi_t", "ordmel", "chan", "resp", "x_seq", "vel0"),
        MG_R("development.thematic_return_timing", "relpitch", "tick", "bar", "ioi_t", "ordmel", "chan", "resp", "x_seq", "vel0"),
        MG_R("development.novelty_ratio", "relpitch", "tick", "bar", "ioi_t", "ordmel", "chan", "resp", "x_seq", "vel0"),
        MG_R("development.repetition_balance", "relpitch", "tick", "bar", "ioi_t", "ordmel", "chan", "resp", "x_seq", "vel0"),
        // expressive (MG-268)
        MG_R("expressive.velocity_contour_correlation", "relpitch", "tick", "bar", "pitchdur_t", "ordmel", "chan", "resp", "x_pool", "v_corr"),
        MG_R("expressive.dynamic_range", "notpitch", "tick", "bar", "t_barwin", "ord", "chan", "resp", "x_bars", "v_range"),
        MG_R("expressive.articulation_ratio", "notpitch", "tick", "bar", "ioi_t", "ord", "chan", "resp", "x_seq", "vel0"),
        MG_R("expressive.tempo_deviation", "notpitch", "tempodev", "b_tempodev", "t_tempoE", "ord", "chan", "resp", "x_tempo", "vel0"),
        MG_R("expressive.phrase_end_lengthening", "notpitch", "tick", "bar", "ioi_t", "ordmel", "chan", "resp", "x_seq", "vel0"),
        MG_R("expressive.accent_consistency", "notpitch", "tick", "bar", "t_grid", "ord", "chan", "resp", "x_pos", "v_corr"),
        // audio (MG-269)
        MG_R("audio.rms_dbfs", "aud_t", "aud_s", "b_aud_rms", "aud_bt", "aud_ord", "chan", "resp", "aud_x", "v_aud_level"),
        MG_R("audio.peak_dbfs", "aud_t", "aud_s", "b_aud", "aud_bt", "aud_ord", "chan", "resp", "aud_x", "v_aud_level"),
        MG_R("audio.clipping_ratio", "aud_t", "aud_s", "b_aud", "aud_bt", "aud_ord", "chan", "resp", "aud_x", "v_aud_clip"),
        MG_R("audio.crest_factor_db", "aud_t", "aud_s", "b_aud", "aud_bt", "aud_ord", "chan", "resp", "aud_x", "v_aud"),
        MG_R("audio.silence_fraction", "aud_t", "aud_s", "b_aud_sil", "aud_bt", "aud_ord", "chan", "resp", "aud_x", "v_aud"),
        MG_R("audio.transient_density", "aud_t", "aud_s_trans", "b_aud_trans", "aud_bt", "aud_ord", "chan", "resp", "aud_x", "v_aud"),
        MG_R("audio.spectral_centroid_hz", "aud_t_cent", "aud_s", "b_aud", "aud_bt", "aud_ord", "chan", "resp", "aud_x", "v_aud"),
        // song (MG-623)
        MG_R("song.hook_recurrence", "relpitch", "tick", "bar", "t_secnote", "ordmel", "chan", "resp", "x_seqsec", "vel0"),
        MG_R("song.hook_distinctiveness", "relpitch", "tick", "bar", "t_secnote", "ordmel", "chan", "resp", "x_seqsec", "vel0"),
        MG_R("song.melody_chord_tone_time", "keyrel", "tick", "bar", "pitchdur_t", "ordmel", "chan", "resp", "x_chordpool", "vel0"),
        MG_R("song.melody_strong_beat_chord_tones", "keyrel", "tick", "bar", "t_grid", "ordmel", "chan", "resp", "x_chordpool", "vel0"),
        MG_R("song.melody_in_scale_time", "keyrel", "tick", "bar", "pitchdur_t", "ordmel", "chan", "resp", "x_pool", "vel0"),
        MG_R("song.melody_fit_section_min", "keyrel", "tick", "bar", "t_secnote", "ordmel", "chan", "resp", "x_persec", "vel0"),
        MG_R("song.section_contrast", "relpitch", "tick", "b_block", "t_secnote", "ord", "chan", "resp", "x_seqsec", "vel0"),
        MG_R("song.energy_curve_fit", "notpitch", "tick", "bar", "t_secnote", "ord", "chan", "resp", "x_persecpair", "v_energy"),
        // MG-756 seam family (section boundaries; reordering sections changes which material meets at each boundary)
        MG_R("seam.pitch_jump", "relpitch", "tick", "bar", "t_secnote", "ordmel", "chan", "resp", "x_seq", "vel0"),
        MG_R("seam.density_step", "notpitch", "tick", "bar", "t_barwin", "ord", "chan", "resp", "x_seq", "vel0"),
        MG_R("seam.harmonic_continuity", "pchist", "tick", "bar", "t_secnote", "ord", "chan", "resp", "x_seq", "vel0"),
        MG_R("seam.cadence_at_boundary", "keyrel", "tick", "bar", "t_secnote", "ord", "chan", "resp", "x_seq", "vel0"),
        MG_R("seam.closing_long_note", "relpitch", "tick", "bar", "t_secnote", "ordmel", "chan", "resp", "x_seq", "vel0"),
        MG_R("seam.closing_tonic", "keyrel", "tick", "bar", "t_secnote", "ordmel", "chan", "resp", "x_seq", "vel0"),
        // MG-1248..MG-1253 literature family
        MG_R("harmony.melody_onset_chord_tone_ratio", "keyrel", "tick", "bar", "pitchdur_t", "ordmel", "chan", "resp", "x_chordpool", "vel0"),
        MG_R("harmony.melodic_anchoring_index", "keyrel", "tick", "bar", "t_grid", "ordmel", "chan", "resp", "x_chordpool", "vel0"),
        MG_R("form.structureness_short", "pchist", "tick", "b_form", "t_barwin", "ord", "chan", "resp", "x_form", "vel0"),
        MG_R("form.structureness_mid", "pchist", "tick", "b_form", "t_barwin", "ord", "chan", "resp", "x_form", "vel0"),
        MG_R("form.structureness_long", "pchist", "tick", "b_form", "t_barwin", "ord", "chan", "resp", "x_form", "vel0"),
        MG_R("rhythm.cross_track_beat_sync", "notpitch", "tick", "bar", "t_grid", "ord", "chan", "resp", "x_sim", "vel0"),
        MG_R("rhythm.cross_track_beat_dispersion", "notpitch", "tick", "bar", "t_grid", "ord", "chan", "resp", "x_sim", "vel0"),
        MG_R("rhythm.measured_swing_ratio", "notpitch", "tick", "bar", "t_grid", "ord", "chan", "resp", "x_seq", "vel0"),
        MG_R("form.section_exact_repeat_share", "relpitch", "tick", "bar", "t_secnote", "ord", "chan", "resp", "x_seqsec", "vel0"),
        // MG-1485 relative_register family (the old rows with the key-relative band reason)
        MG_R("pitch.relative_register_shift_jsd", "relband_t", "tick", "bar", "t_secnote", "ord", "chan", "resp", "x_seqsec", "vel0"),
        MG_R("texture.relative_register_occupancy", "relband_t", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_sim", "vel0"),
        // MG-2051 coordination family (surprise and hierarchy depth: doubt descriptors)
        MG_R("texture.onset_alignment_excess", "notpitch", "tick", "b_shiftref", "t_barwin", "ord", "chan", "resp", "x_sim", "vel0"),
        MG_R("texture.pitch_range_overlap", "relpitch", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_pool", "vel0"),
        MG_R("melody.late_song_surprise", "ppm_doubt_t", "tick", "b_quarter", "t_barwin", "ordmel", "chan", "resp", "x_seq", "vel0"),
        MG_R("form.hierarchy_depth", "hier_doubt_t", "tick", "b_block", "t_barwin", "ord", "chan", "resp", "x_form", "vel0"),
        // MG-2063, MG-2074 versioned family: the old ids' rows; reasons that cite MG-287's tests of the old id use their
        // untested equivalents (tick, vel0), and the accent velocity row keeps its formula-level direction
        MG_R("voice.parallel_perfect_rate_v2", "relpitch", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_seq", "vel0"),
        MG_R("harmony.cadence_strength_v2", "keyrel", "tick", "bar", "t_secnote", "ord", "chan", "resp", "x_persec", "vel0"),
        MG_R("longform.final_resolution_v2", "keyrel", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_last", "vel0"),
        MG_R("melody.stepwise_ratio_v2", "relpitch", "tick", "bar", "pitchdur_t", "ordmel", "chan", "resp", "x_seq", "vel0"),
        MG_R("melody.leap_recovery_v2", "relpitch", "tick", "bar", "pitchdur_t", "ordmel", "chan", "resp", "x_seq", "vel0"),
        MG_R("melody.motif_recurrence_v2", "relpitch", "tick", "bar", "pitchdur_t", "ordmel", "chan", "resp", "x_seq", "vel0"),
        MG_R("melody.contour_variety_v2", "relpitch", "tick", "bar", "pitchdur_t", "ordmel", "chan", "resp", "x_seq", "vel0"),
        MG_R("melody.range_usage_v2", "relpitch", "tick", "bar", "pitchdur_t", "ordmel", "chan", "resp", "x_pool", "vel0"),
        MG_R("melody.pitch_entropy_v2", "pchist", "tick", "bar", "pitchdur_t", "ordmel", "chan", "resp", "x_pool", "vel0"),
        MG_R("melody.interval_entropy_v2", "relpitch", "tick", "bar", "pitchdur_t", "ordmel", "chan", "resp", "x_seq", "vel0"),
        MG_R("melody.phrase_development_v2", "relpitch", "tick", "bar", "t_barseg", "ordmel", "chan", "resp", "x_seq", "vel0"),
        MG_R("harmony.chromaticism_weighted", "keyrel", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_pool", "vel0"),
        MG_R("rhythm.accent_alignment_v2", "notpitch", "tick", "bar", "t_grid", "ord", "chan", "resp", "x_pos", "mg287_vel_acc_toward_half"),
        MG_R("groove.kick_bass_alignment_v2", "notpitch", "tick", "bar", "pitchdur_t", "ord", "chan", "resp", "x_sim", "vel0"),  // MG-1687: as v1
    };
    return t;
}
#undef MG_R

std::string fmtTol(double v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.17g", v);
    return buf;
}

std::string cell(const MetricRelation& r) {
    std::string s = r.kind;
    if (!r.map.empty()) s += " (" + r.map + ")";
    if (r.kind == "invariant" && r.tolerance != kDefaultInvariantTolerance) s += " tol " + fmtTol(r.tolerance);
    return s;
}

std::string mdCell(std::string s) {
    for (auto& c : s)
        if (c == '|' || c == '\n') c = '/';
    return s;
}

}  // namespace

const std::vector<std::string>& metricRelationKeys() {
    static const std::vector<std::string> k = {"transpose",     "tempo_scale",   "time_shift:bars",    "time_shift:ticks", "track_reorder",
                                               "channel_remap", "enharmonic_respell", "section_reorder", "velocity_scale"};
    return k;
}

std::vector<MetricRelationRow> metricRelationRows() {
    std::vector<MetricRelationRow> out;
    const auto& keys = metricRelationKeys();
    for (const auto& row : table()) {
        for (std::size_t k = 0; k < keys.size(); ++k) {
            MetricRelationRow r;
            r.id = row.id;
            r.decl.relation = keys[k];
            if (const Reason* why = findReason(row.cells[k])) {
                r.decl.kind = why->kind;
                r.decl.map = why->map;
                r.decl.tolerance = why->tolerance;
                r.decl.reason = why->text;
            } else {
                r.decl.kind = std::string("unknown reason key ") + row.cells[k];  // refused by validation
            }
            out.push_back(std::move(r));
        }
    }
    return out;
}

namespace detail {
// Declarations of one metric id in key order (empty when the table has no row); used by the registry build.
std::vector<MetricRelation> metricRelationsFor(const std::string& id) {
    std::vector<MetricRelation> out;
    for (auto& r : metricRelationRows())
        if (r.id == id) out.push_back(std::move(r.decl));
    return out;
}
}  // namespace detail

std::vector<std::string> validateMetricRelationRows(const std::vector<MetricRelationRow>& rows) {
    std::vector<std::string> out;
    const auto& keys = metricRelationKeys();
    const std::set<std::string> keySet(keys.begin(), keys.end());
    std::set<std::pair<std::string, std::string>> seen;
    for (const auto& r : rows) {
        const std::string at = r.id + "/" + r.decl.relation + ": ";
        if (!findMetricSpec(r.id)) out.push_back(at + "unknown metric id");
        if (!keySet.count(r.decl.relation)) out.push_back(at + "unknown relation");
        const auto& k = r.decl.kind;
        if (k != "invariant" && k != "equivariant" && k != "known-change" && k != "undeclared") out.push_back(at + "unknown kind " + k);
        if (k == "equivariant" && r.decl.map.empty()) out.push_back(at + "equivariant without map");
        if (k == "known-change" && r.decl.map.empty()) out.push_back(at + "known-change without direction");
        if (r.decl.reason.empty()) out.push_back(at + "missing reason");
        if (r.decl.tolerance < 0.0) out.push_back(at + "negative tolerance");
        if (!seen.insert({r.id, r.decl.relation}).second) out.push_back(at + "duplicate declaration");
    }
    for (const auto& s : metricRegistry())
        for (const auto& key : keys)
            if (!seen.count({s.id, key})) out.push_back(s.id + "/" + key + ": missing declaration");
    return out;
}

std::string metricRelationsCanonical(const std::vector<MetricRelationRow>& rows) {
    std::string out;
    for (const auto& r : rows)
        out += r.id + "|" + r.decl.relation + "|" + r.decl.kind + "|" + r.decl.map + "|" + fmtTol(r.decl.tolerance) + "|" + r.decl.reason + "\n";
    return out;
}

std::string metricRelationsSha256() { return sha256Hex(metricRelationsCanonical(metricRelationRows())); }

Json metricRelationsJson(const MetricCard& card) {
    Json arr = Json::array();
    for (const auto& r : card.relations) {
        Json e = Json::object();
        e[std::string("relation")] = r.relation;
        e[std::string("kind")] = r.kind;
        e[std::string("map")] = r.map;
        e[std::string("tolerance")] = r.tolerance;
        e[std::string("reason")] = r.reason;
        arr.mutArray().push_back(std::move(e));
    }
    return arr;
}

std::string metricRelationsMarkdown() {
    const auto rows = metricRelationRows();
    const auto& keys = metricRelationKeys();
    std::map<std::string, int> perKind;
    std::map<std::string, std::map<std::string, int>> perRelation;
    for (const auto& r : rows) {
        ++perKind[r.decl.kind];
        ++perRelation[r.decl.relation][r.decl.kind];
    }
    const char* kinds[] = {"invariant", "equivariant", "known-change", "undeclared"};
    std::ostringstream o;
    o << "# Metric relation declarations (MG-712, R6-138)\n\n"
      << "Generated by `mg_core_tests r6_metric_relation_declarations_check --write <repo root>` from "
         "`src/analysis/metric_relations_data.cpp`; `core.r6_metric_relation_declarations` fails when this file is stale.\n\n"
      << "Schema: `" << kMetricRelationsSchema << "`. Table sha256: `" << metricRelationsSha256()
      << "` (canonical text `id|relation|kind|map|tolerance|reason`, registry then relation order). The E41 entry freezes "
         "this hash; a later edit changes it and needs a deviation entry there.\n\n"
      << "Hash chain: `61adeeaae33647f3554ee9e200054e58fa53874692f8bea3d58be05e84b4fcb0` (E41 freeze) -> "
         "`fbb14729409eecda0176825d2ab27e3c9bc5e3299802395bc1f615d07b075155` (MG-1058, accent_alignment declaration fix; "
         "research rulings 2026-12-10) -> `dbace90dc1c7c08ea409428ffebc68a4c4c944900eac19c1f3efaa4393d0a478` (MG-1248..MG-1252, "
         "eight literature metrics appended, the 124 earlier ids unchanged, "
         "proof in the MG-1248 evidence file relations-unchanged.txt; research rulings "
         "§170, research/paper 4c72ce0a8: MG-1058 treatment, no deviations.md item) -> "
         "`28294001af452a482ff0f7c16c66deab817f8d6311d156b2cff4ab928858c487` (MG-1253, form.section_exact_repeat_share appended, the 132 earlier ids unchanged; handled as MG-1248..MG-1252 per the MG-1253 spec) -> "
         "`63b0d1afa527e92b25b3b860b9a6f58d5e29706f9f695ded1342e39cf4193a62` (MG-1485, MG-2051, MG-2063, MG-2074: 19 catalogue "
         "ids appended (relative_register, coordination and versioned families), the 133 earlier ids unchanged; research rulings of "
         "2026-12-19 on MG-1485 and g019, handled as MG-1248..MG-1252).\n\n"
      << "Each metric states, before any metamorphic test runs, what should happen to its raw value under each relation: "
         "`invariant` (unchanged within the absolute tolerance, default 1e-9), `equivariant` (moves by the map), "
         "`known-change` (changes in the stated direction) or `undeclared` (no claim; the reason states the doubt). "
         "Relations: the MG-707 catalogue (time_shift split into whole bars and sub-beat ticks; section_reorder claims hold "
         "for engine-free songs) plus `velocity_scale`, the MG-287 velocity perturbation (x0.82). Declarations are prior "
         "claims, not results; metric values are diagnostics, not quality.\n\n"
      << "Registered metrics: " << metricCount() << "; relations: " << keys.size() << "; declarations: " << rows.size() << ".\n\n"
      << "| kind | declarations |\n|---|---|\n";
    for (const char* k : kinds) o << "| " << k << " | " << perKind[k] << " |\n";
    o << "\n| relation | invariant | equivariant | known-change | undeclared |\n|---|---|---|---|---|\n";
    for (const auto& key : keys) {
        o << "| " << key;
        for (const char* k : kinds) o << " | " << perRelation[key][k];
        o << " |\n";
    }
    o << "\n## Declarations\n\n| id |";
    for (const auto& key : keys) o << " " << key << " |";
    o << "\n|---|";
    for (std::size_t i = 0; i < keys.size(); ++i) o << "---|";
    o << "\n";
    for (const auto& row : table()) {
        o << "| `" << row.id << "` |";
        for (std::size_t k = 0; k < keys.size(); ++k) {
            const Reason* why = findReason(row.cells[k]);
            MetricRelation m;
            if (why) {
                m.kind = why->kind;
                m.map = why->map;
                m.tolerance = why->tolerance;
            }
            o << " " << mdCell(why ? cell(m) : std::string("?")) << " [" << row.cells[k] << "] |";
        }
        o << "\n";
    }
    o << "\n## Reasons\n\n| key | kind | map or direction | tolerance | reason |\n|---|---|---|---|---|\n";
    for (const auto& r : reasons())
        o << "| `" << r.key << "` | " << r.kind << " | " << mdCell(r.map) << " | " << (std::string(r.kind) == "invariant" ? fmtTol(r.tolerance) : "")
          << " | " << mdCell(r.text) << " |\n";
    return o.str();
}

}  // namespace mg::analysis
