# Engine cookbook (offline sweep, 2026-12-02)

A shortlist of generator engines (the program's note writers) per role and genre preset. It is for an AI (or a person) writing a plan in MGL, the program's text language for songs, or
choosing `--strategy ROLE=ID`. A role is the job of a track, such as bass or lead. **These are symbolic-metric rankings (computed from the notes, not from sound), not judgements of musical quality**; no one has
listened to these results yet. Use the shortlist to pick 2-3 engines to try, then listen. Special terms are explained in the [list at the end](#short-forms-and-terms).

**How to read the tables (note of 2026-12-12).** The sweep (one run over all engines) ran once, on the 2026-12-02 build, with three seeds per
engine, and was not repeated on a later build. A seed is the start number for the random choices. Engines have changed since (for example `chord_snap`, MG-621), so treat
the numbers as a starting point. Many differences are below 0.01, which three seeds cannot separate from seed noise.
"Avoid" lists engines that failed in some seed and then the lowest scores; a low score is not a fault. Four guitar rows had only one
engine in the sweep, so they compare nothing; they are marked "one engine only".

## Method

- 15 presets were used. For each role present in the preset, every engine registered for that role ran with seeds 1-3:
  `midigenesis generate --preset P --seed S --strategy ROLE=ENGINE --project X.mgproj`, then `midigenesis analyze`.
  10,926 generations, 221 errors, 0 hard-gate failures. Release build, offline, no provider.
- The score is the mean of two numbers. (a) The song composite with the preset's weight profile (as in `src/analysis/analysis.cpp`);
  presets without a profile use the common weights, bossa_nova borrows `jazz`, house borrows `techno`. (b) A
  role score from metrics that matter for the role. Δ is the difference from the preset's own default engines at the same seeds.
- Scripts: [cookbook/sweep.py](cookbook/sweep.py), [cookbook/score.py](cookbook/score.py) (reproducible; ~10 min
  with 4 processes).

## Findings worth acting on

1. **Melody metrics can be gamed.** When they were scored as "more is better", the top melodies were L-system and cellular-automaton
   engines, two kinds of rule-based pattern makers (`lsys_dragon_turns` +0.20). They had motif recurrence 0.96 and stepwise 0.95, but interval entropy 0.31 and half
   the range. That is repetitive stepwise noodling. Lead scores below use target bands (a rule of thumb, not calibrated);
   even so `contour_flat` ranks high. Rankings by metric need a listening check before they become advice. This
   supports Round 5 proposal R5-E (song-level metrics) and calibrated melody bands.
2. **The lead engine is where choice matters most**: lead Δ vs preset defaults reaches +0.06 to +0.19, other roles
   rarely +0.05. Motif recurrence averages 0.58 for preset defaults against 0.87 for `antecedent_consequent` and
   0.81 for `motif_sequence_up` (`phrase_sentence` 0.55). Choosing a phrase- or motif-structured lead engine is the
   cheapest improvement an AI can make today.
3. **Some engines fail inside whole songs.** Algorithmic form engines (names that start with af_, written `af_*`) need sections of at least 5 bars and
   fail on short intros (39 errors). `cpx_contrary_motion`, `vl_register_aware`, `vl_contrary_outer`,
   `cnf_fugal_exposition` and `expect_phrase_arch` found no notes or no chord spacing within their limits in some sections. An AI should
   avoid them on short sections or give them longer ones. Candidate fix: use another engine for that section, with an announced
   note instead of failing the whole song.
4. **Bass and harmony gains are small** (mostly under +0.05); drums barely move the scores at all. The current
   metrics don't separate drum grooves well.

## Shortlists

Lead scores use target bands set by rule of thumb (stepwise 0.65, motif recurrence 0.7, interval entropy 0.65, range 0.75, contour variety 0.5, phrase development 0.7), not "more is better".

Runs: 10926 generations (221 failed), seeds 1-3, Release build of the command-line program (CLI), main at the commit of this file.

### progressive_trance

Weight profile: `progressive_trance`. Preset defaults composite 0.730.

| role | top engines (score, Δ vs preset default) | avoid (generation errors, then lowest) |
|---|---|---|
| arpeggio | `ax_alternating_inversion` 0.747 (+0.010), `ax_pendulum_skip` 0.742 (+0.004), `arp_down` 0.742 (+0.004) | `ax_rhythmic_mask`, `ax_interleaved_sets` |
| bass | `bi_contrary_to_lead` 0.773 (+0.014), `bi_delayed_root` 0.768 (+0.009), `tresillo_bass` 0.766 (+0.007) | `bass_syncopated`, `bi_chromatic_walk` |
| drums | `drums_four_on_floor` 0.651 (+0.000), `euclid_drum_layers` 0.646 (-0.005), `drums_broken_beat` 0.636 (-0.015) | `drums_ambient_pulse`, `pc_call_response` |
| lead | `phrase_sentence` 0.775 (+0.121), `phrase_compound_period` 0.775 (+0.121), `motif_pitch_rotation` 0.773 (+0.119) | `af_passacaglia`, `chord_tone_weighted` |
| pad | `pad_evolving_sparse` 0.738 (+0.000), `pad_voice_led` 0.735 (-0.003), `vl_contrary_outer` 0.734 (-0.004) | `ca_rule90_texture`, `hp_chromatic_approach` |
| piano | `comp_comping` 0.744 (+0.007), `vl_register_aware` 0.742 (+0.005), `vl_contrary_outer` 0.741 (+0.003) | `cpx_fourth_species`, `cpx_second_species`, `vl_common_tone`, `cnf_stretto`, `hp_chromatic_approach` (3 fail to generate in some seed) |
| strings | `vl_common_tone` 0.737 (-0.001), `vl_contrary_outer` 0.737 (-0.001), `vl_assignment_motion` 0.737 (-0.001) | `cnf_stretto`, `cpx_fourth_species`, `tm_sequential_modulation`, `tm_direct_modulation` (2 fail to generate in some seed) |

### techno

Weight profile: `techno`. Preset defaults composite 0.669.

| role | top engines (score, Δ vs preset default) | avoid (generation errors, then lowest) |
|---|---|---|
| arpeggio | `arp_downup` 0.739 (+0.005), `arp_diverge` 0.738 (+0.004), `ax_phase_shift` 0.738 (+0.004) | `ax_alternating_inversion`, `ax_interleaved_sets` |
| bass | `bi_contrary_to_lead` 0.776 (+0.013), `bass_octave` 0.775 (+0.012), `bi_delayed_root` 0.772 (+0.010) | `bi_chromatic_walk`, `bass_walking` |
| drums | `drums_four_on_floor` 0.690 (+0.000), `euclid_drum_layers` 0.690 (-0.000), `pc_brush_accents` 0.688 (-0.002) | `drums_ambient_pulse`, `pc_call_response` |
| lead | `af_sonata` 0.731 (+0.060), `motif_interval_contraction` 0.720 (+0.049), `contour_flat` 0.718 (+0.047) | `expect_implication_realization`, `expect_leap_compensation`, `expect_phrase_arch`, `af_passacaglia`, `hocket` (3 fail to generate in some seed) |
| pad | `pad_evolving_sparse` 0.734 (+0.000), `drone_fifths` 0.734 (+0.000), `gc_chord_graph` 0.731 (-0.003) | `vl_common_tone`, `ca_rule90_texture`, `tm_direct_modulation` (1 fail to generate in some seed) |

### ambient

Weight profile: `ambient`. Preset defaults composite 0.856.

| role | top engines (score, Δ vs preset default) | avoid (generation errors, then lowest) |
|---|---|---|
| bass | `bass_pedal` 0.815 (+0.045), `bi_contrary_to_lead` 0.812 (+0.042), `bass_arpeggiated` 0.809 (+0.038) | `bi_chromatic_walk`, `bi_call_response` |
| lead | `contour_flat` 0.812 (+0.028), `af_variation_set` 0.803 (+0.018), `sp_weighted_grammar` 0.793 (+0.008) | `expect_phrase_arch`, `is_stern_brocot_polyrhythm`, `af_passacaglia` (1 fail to generate in some seed) |
| pad | `pad_voice_led` 0.796 (+0.012), `vl_assignment_motion` 0.796 (+0.012), `vl_shortest_path` 0.796 (+0.012) | `ca_rule90_texture`, `hp_ascending_fifths` |
| piano | `comp_block` 0.808 (+0.023), `comp_comping` 0.806 (+0.022), `at_sparse_comping_response` 0.801 (+0.017) | `cnf_fugal_exposition`, `cpx_contrary_motion`, `ii_piano_hands`, `tm_tonicization` (2 fail to generate in some seed) |
| strings | `vl_register_aware` 0.799 (+0.015), `hp_pedal_point` 0.799 (+0.015), `vl_shortest_path` 0.794 (+0.010) | `cpx_rhythmic_imitation`, `hp_ascending_fifths`, `hp_descending_thirds` (1 fail to generate in some seed) |

### synthwave

Weight profile: `synthwave`. Preset defaults composite 0.662.

| role | top engines (score, Δ vs preset default) | avoid (generation errors, then lowest) |
|---|---|---|
| arpeggio | `arp_evolving` 0.730 (+0.001), `arp_up` 0.730 (+0.000), `arp_updown` 0.729 (-0.001) | `ax_rhythmic_mask`, `ax_alternating_inversion` |
| bass | `bass_pedal` 0.780 (+0.030), `bi_contrary_to_lead` 0.768 (+0.018), `bi_delayed_root` 0.762 (+0.012) | `bass_syncopated`, `bass_arpeggiated` |
| chords | `comp_ostinato` 0.747 (+0.017), `comp_alberti` 0.743 (+0.013), `at_ostinato_development` 0.742 (+0.012) | `tm_sequential_modulation`, `tm_direct_modulation` |
| drums | `drums_four_on_floor` 0.640 (+0.014), `euclid_drum_layers` 0.637 (+0.010), `drums_broken_beat` 0.627 (+0.000) | `drums_ambient_pulse`, `pc_call_response` |
| lead | `motif_interpolation` 0.773 (+0.191), `motif_interval_contraction` 0.762 (+0.180), `af_sonata` 0.761 (+0.179) | `hocket`, `af_passacaglia` |
| pad | `pad_voice_led` 0.730 (+0.000), `pad_evolving_sparse` 0.730 (-0.000), `vl_shortest_path` 0.729 (-0.000) | `vl_common_tone`, `vl_contrary_outer`, `ca_rule90_texture`, `tm_direct_modulation` (2 fail to generate in some seed) |

### classical

Weight profile: `classical`. Preset defaults composite 0.628.

| role | top engines (score, Δ vs preset default) | avoid (generation errors, then lowest) |
|---|---|---|
| bass | `bass_octave` 0.731 (+0.035), `bass_pedal` 0.730 (+0.035), `bass_arpeggiated` 0.730 (+0.035) | `bi_chromatic_walk`, `bass_root_fifth` |
| lead | `motif_interval_contraction` 0.752 (+0.054), `motif_interpolation` 0.742 (+0.045), `search_cadence_target` 0.739 (+0.042) | `expect_phrase_arch`, `hocket`, `af_passacaglia` (1 fail to generate in some seed) |
| piano | `comp_comping` 0.719 (+0.043), `at_ostinato_development` 0.714 (+0.038), `gv_ghost_variation` 0.710 (+0.034) | `cpx_rhythmic_imitation`, `tm_direct_modulation`, `cnf_stretto` (1 fail to generate in some seed) |
| strings | `ot_melody_foreground` 0.687 (+0.011), `vl_register_aware` 0.687 (+0.011), `vl_spacing_targets` 0.677 (+0.001) | `cnf_fugal_exposition`, `cnf_stretto`, `tm_direct_modulation` (1 fail to generate in some seed) |

### cinematic

Weight profile: `cinematic`. Preset defaults composite 0.732.

| role | top engines (score, Δ vs preset default) | avoid (generation errors, then lowest) |
|---|---|---|
| bass | `bass_pedal` 0.745 (+0.000), `bi_pedal_to_walking` 0.730 (-0.014), `bi_contrary_to_lead` 0.723 (-0.022) | `bi_chromatic_walk`, `bass_walking` |
| drums | `drums_four_on_floor` 0.679 (+0.040), `euclid_drum_layers` 0.671 (+0.032), `drums_broken_beat` 0.658 (+0.020) | `drums_ambient_pulse`, `pc_call_response` |
| lead | `contour_flat` 0.753 (+0.038), `motif_interpolation` 0.750 (+0.035), `motif_interval_contraction` 0.750 (+0.034) | `expect_phrase_arch`, `thue_morse_rhythm`, `af_passacaglia` (1 fail to generate in some seed) |
| pad | `vl_assignment_motion` 0.724 (+0.007), `vl_contrary_outer` 0.724 (+0.007), `vl_shortest_path` 0.723 (+0.006) | `vl_common_tone`, `ca_rule90_texture`, `hp_ascending_fifths` (1 fail to generate in some seed) |
| strings | `hp_pedal_point` 0.732 (+0.015), `ot_melody_foreground` 0.730 (+0.013), `vl_register_aware` 0.720 (+0.003) | `cnf_fugal_exposition`, `cpx_contrary_motion`, `cpx_rhythmic_imitation`, `hp_ascending_fifths`, `cnf_stretto` (3 fail to generate in some seed) |

### jazz

Weight profile: `jazz`. Preset defaults composite 0.719.

| role | top engines (score, Δ vs preset default) | avoid (generation errors, then lowest) |
|---|---|---|
| bass | `bass_arpeggiated` 0.827 (+0.030), `bass_octave` 0.825 (+0.029), `bi_contrary_to_lead` 0.819 (+0.023) | `bi_chromatic_walk`, `af_ground_bass` |
| drums | `euclid_drum_layers` 0.712 (+0.071), `drums_four_on_floor` 0.707 (+0.065), `drums_broken_beat` 0.699 (+0.057) | `drums_ambient_pulse`, `pc_call_response` |
| lead | `contour_flat` 0.796 (+0.132), `search_cadence_target` 0.781 (+0.116), `sp_weighted_grammar` 0.780 (+0.116) | `expect_implication_realization`, `expect_phrase_arch`, `af_passacaglia`, `ne_piecewise_target` (2 fail to generate in some seed) |
| piano | `gv_laid_back_bass` 0.790 (+0.021), `gv_ghost_variation` 0.786 (+0.017), `comp_broken` 0.782 (+0.014) | `tm_direct_modulation`, `tm_common_tone_modulation` |

### progressive_rock

Weight profile: `progressive_rock`. Preset defaults composite 0.771.

| role | top engines (score, Δ vs preset default) | avoid (generation errors, then lowest) |
|---|---|---|
| bass | `bi_pedal_to_walking` 0.807 (+0.015), `bass_pedal` 0.807 (+0.015), `bi_delayed_root` 0.795 (+0.002) | `bass_syncopated`, `bass_root_fifth` |
| chords | `comp_ostinato` 0.795 (+0.020), `comp_alberti` 0.788 (+0.014), `comp_broken` 0.788 (+0.013) | `tm_direct_modulation`, `tm_common_tone_modulation` |
| drums | `drums_four_on_floor` 0.714 (+0.023), `euclid_drum_layers` 0.714 (+0.022), `drums_broken_beat` 0.701 (+0.009) | `drums_ambient_pulse`, `pc_call_response` |
| guitar | `ii_guitar_voicing` 0.758 (-0.016) | one engine only, no comparison |
| lead | `af_sonata` 0.809 (+0.072), `contour_flat` 0.796 (+0.059), `gc_spanning_tree_form` 0.785 (+0.048) | `expect_implication_realization`, `expect_leap_compensation`, `expect_phrase_arch`, `af_passacaglia`, `hocket` (3 fail to generate in some seed) |

### piano_solo

Weight profile: `piano_solo`. Preset defaults composite 0.524.

| role | top engines (score, Δ vs preset default) | avoid (generation errors, then lowest) |
|---|---|---|
| lead | `phrase_compound_period` 0.732 (+0.178), `motif_rational_diminution` 0.724 (+0.170), `contour_flat` 0.724 (+0.169) | `expect_phrase_arch`, `hocket`, `af_passacaglia` (1 fail to generate in some seed) |
| piano | `vl_register_aware` 0.729 (+0.095), `gv_push_pull` 0.714 (+0.080), `comp_comping` 0.708 (+0.074) | `cpx_contrary_motion`, `tm_direct_modulation`, `cnf_interval_canon` (1 fail to generate in some seed) |

### house

Weight profile: `techno`. Preset defaults composite 0.626.

| role | top engines (score, Δ vs preset default) | avoid (generation errors, then lowest) |
|---|---|---|
| bass | `tresillo_bass` 0.761 (+0.045), `bass_octave` 0.757 (+0.041), `bass_pedal` 0.755 (+0.039) | `bass_walking`, `bi_chromatic_walk` |
| chords | `at_ostinato_development` 0.747 (+0.036), `comp_ostinato` 0.712 (+0.000), `comp_broken` 0.694 (-0.017) | `vl_common_tone`, `hp_deceptive_cadence`, `tm_direct_modulation` (1 fail to generate in some seed) |
| drums | `pc_brush_accents` 0.705 (+0.026), `euclid_drum_layers` 0.702 (+0.024), `drums_four_on_floor` 0.679 (+0.000) | `pc_call_response`, `drums_ambient_pulse` |
| pad | `hp_pedal_point` 0.715 (+0.003), `drone_fifths` 0.713 (+0.002), `vl_shortest_path` 0.713 (+0.001) | `vl_common_tone`, `hp_circle_of_fifths`, `hp_ascending_fifths` (1 fail to generate in some seed) |

### downtempo

Weight profile: `common`. Preset defaults composite 0.781.

| role | top engines (score, Δ vs preset default) | avoid (generation errors, then lowest) |
|---|---|---|
| bass | `tresillo_bass` 0.835 (+0.002), `bi_contrary_to_lead` 0.835 (+0.002), `bass_octave` 0.835 (+0.001) | `bi_chromatic_walk`, `af_ground_bass` |
| drums | `pc_brush_accents` 0.724 (+0.053), `euclid_drum_layers` 0.679 (+0.008), `drums_broken_beat` 0.675 (+0.004) | `drums_four_on_floor`, `pc_breakbeat_variation` |
| lead | `af_sonata` 0.811 (+0.036), `contour_flat` 0.803 (+0.028), `antecedent_consequent` 0.792 (+0.017) | `expect_phrase_arch`, `hocket`, `af_passacaglia` (1 fail to generate in some seed) |
| piano | `gv_ghost_variation` 0.850 (+0.017), `gv_swing_curve` 0.840 (+0.007), `gv_accent_redistribution` 0.839 (+0.006) | `cpx_contrary_motion`, `vl_contrary_outer`, `hp_circle_of_fifths`, `tm_direct_modulation` (2 fail to generate in some seed) |

### boom_bap

Weight profile: `common`. Preset defaults composite 0.750.

| role | top engines (score, Δ vs preset default) | avoid (generation errors, then lowest) |
|---|---|---|
| bass | `bass_arpeggiated` 0.828 (+0.047), `bass_pedal` 0.818 (+0.037), `bi_syncopated_anticipation` 0.812 (+0.031) | `bass_root_fifth`, `bass_walking` |
| drums | `euclid_drum_layers` 0.717 (+0.043), `pc_brush_accents` 0.713 (+0.039), `drums_four_on_floor` 0.700 (+0.026) | `drums_ambient_pulse`, `pc_call_response` |
| lead | `contour_flat` 0.783 (+0.064), `af_sonata` 0.775 (+0.056), `sp_weighted_grammar` 0.769 (+0.050) | `expect_implication_realization`, `expect_leap_compensation`, `af_passacaglia`, `hocket` (2 fail to generate in some seed) |
| piano | `comp_alberti` 0.776 (+0.039), `gv_ghost_variation` 0.772 (+0.036), `comp_ostinato` 0.771 (+0.034) | `cpx_rhythmic_imitation`, `hp_chromatic_approach`, `hp_deceptive_cadence` (1 fail to generate in some seed) |

### singer_songwriter

Weight profile: `common`. Preset defaults composite 0.776.

| role | top engines (score, Δ vs preset default) | avoid (generation errors, then lowest) |
|---|---|---|
| bass | `bi_contrary_to_lead` 0.841 (+0.041), `bass_pedal` 0.834 (+0.034), `bi_pedal_to_walking` 0.832 (+0.032) | `bi_chromatic_walk`, `bass_syncopated` |
| drums | `euclid_drum_layers` 0.687 (+0.033), `drums_four_on_floor` 0.686 (+0.032), `drums_broken_beat` 0.674 (+0.020) | `drums_ambient_pulse`, `pc_call_response` |
| guitar | `ii_guitar_voicing` 0.817 (+0.012) | one engine only, no comparison |
| lead | `motif_interval_contraction` 0.802 (+0.043), `motif_metric_reinterpretation` 0.790 (+0.031), `motif_recombination` 0.787 (+0.028) | `expect_phrase_arch`, `hocket`, `thue_morse_rhythm` (1 fail to generate in some seed) |

### funk

Weight profile: `common`. Preset defaults composite 0.734.

| role | top engines (score, Δ vs preset default) | avoid (generation errors, then lowest) |
|---|---|---|
| bass | `bass_pedal` 0.849 (+0.053), `bi_contrary_to_lead` 0.816 (+0.020), `bi_syncopated_anticipation` 0.813 (+0.017) | `bass_walking`, `bi_chromatic_walk` |
| drums | `euclid_drum_layers` 0.735 (+0.023), `drums_four_on_floor` 0.735 (+0.023), `drums_broken_beat` 0.723 (+0.011) | `drums_ambient_pulse`, `pc_call_response` |
| guitar | `ii_guitar_voicing` 0.729 (-0.066) | one engine only, no comparison |

### bossa_nova

Weight profile: `jazz`. Preset defaults composite 0.746.

| role | top engines (score, Δ vs preset default) | avoid (generation errors, then lowest) |
|---|---|---|
| bass | `bass_arpeggiated` 0.868 (+0.005), `bi_contrary_to_lead` 0.865 (+0.003), `bi_delayed_root` 0.863 (+0.001) | `bi_chromatic_walk`, `bass_walking` |
| drums | `euclid_drum_layers` 0.734 (+0.010), `drums_four_on_floor` 0.730 (+0.006), `pc_brush_accents` 0.724 (+0.000) | `drums_ambient_pulse`, `pc_call_response` |
| guitar | `ii_guitar_voicing` 0.834 (+0.012) | one engine only, no comparison |
| lead | `gc_spanning_tree_form` 0.785 (+0.062), `contour_flat` 0.785 (+0.062), `motif_interpolation` 0.780 (+0.057) | `expect_phrase_arch`, `hocket`, `thue_morse_rhythm` (1 fail to generate in some seed) |

## Short forms and terms

This list was added on 2026-12-22. The definitions of the metrics follow `src/analysis/metric_registry.cpp`.

| Term | Meaning |
|---|---|
| composite | one number for a song: the weighted mean of several metrics |
| weight profile | how much each metric counts for a genre |
| preset | a named set of start values for one genre |
| hard gate | the checks a song must pass, for example notes inside the instrument range |
| stepwise | the share of melody moves of one or two semitones |
| motif recurrence | the share of short melody patterns (four moves in a row) that occur more than once |
| interval entropy | how varied the sizes of the melody moves are; low means that a few sizes repeat |
| contour variety | how often the melody turns from up to down or back |
| phrase development | how often one two-bar piece of melody is similar to the piece before it but not the same |
| MG-621, R5-E | an engineering feature; a proposal for a later work period of the project |
