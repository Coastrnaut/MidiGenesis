# Research: MG-264 Cross-track groove descriptors

| Requested | Closest existing metric | Decision |
|---|---|---|
| kick-bass alignment | none | `groove.kick_bass_alignment`: symmetric matched-onset share within a thirty-second note |
| complementary onset coverage | `rhythm.onset_entropy` / `rhythm.groove_consistency` (whole texture) | `groove.complementary_coverage`: share of the busiest part's empty sixteenth slots filled by other parts |
| accent agreement | `rhythm.accent_alignment`, `rhythm.metric_accent_alignment` (texture vs meter) | `groove.accent_agreement`: mean pairwise Pearson of per-part bar-position velocity profiles |
| onset collision density | `arrangement.register_collisions` (pitch proximity) | `groove.onset_collision_density`: share of occupied slots hit by >= 2 parts |
| intertrack timing deviation | `expression.microtiming` (share of off-grid onsets, single stream) | `groove.timing_deviation`: mean absolute ms between near-coincident onsets of different parts |

Decisions:

- **Shared pulse, not density** — the register decision for S025 (Janata et al. 2012) asks for a cross-track descriptor of inter-track onset alignment rather than raw density; alignment, collision and timing deviation implement that.
- **Tolerance** — ppq / 8 ticks (a thirty-second note), inclusive: tempo invariant, wide enough for humanized timing, narrower than a sixteenth so distinct grid positions never match.
- **Timing in milliseconds** — microtiming feel is perceived in absolute time; the tempo map converts ticks.
- **Kick detection** — GM bass drum pitches 35/36 on drum tracks (role drums/percussion or channel 10). Other kits are out of scope (documented).
- **Genre targets** — uncalibrated documented conventions: house/trance-style four-on-the-floor locks kick and bass and keeps offsets tight; funk interlocks (lower collisions, higher complementarity); hip-hop tolerates laid-back offsets; rock in between. Ranges are for interpretation only (Witek 2014, S020: groove responses are style dependent and inverted-U for syncopation).
