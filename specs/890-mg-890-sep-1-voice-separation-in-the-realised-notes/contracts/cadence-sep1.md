# Contract: cadence checker voice separation `sep/1` (MG-890)

Extends `docs/lab/engineering/rounds/round6/contracts/cadence-checker.md` (MG-753) and MG-885's quantisation guard
option. Qt-free, no I/O, deterministic.

## Option

`CadenceOptions` gains a voice-separation field: none (default) or `sep/1`. Both reports of one run use it.

## Rule (theory definitions version 2 V7; readings RD-V2-6, R-890-1, R-890-2)

1. Voice tracks: as MG-753 (non-percussion, R30). A voice track is separated when two of its positive-duration notes
   overlap in time; otherwise it is left as it is.
2. Line of a note n: 1 + the number of the track's positive-duration notes sounding at n.onset (onset <= n.onset <
   end) that rank above n: a higher pitch, or the same pitch earlier in the track's note list.
3. Within a line, notes sorted by onset; each ends at min(own end, next onset in the line).
4. Voice order: MG-753's order (declared, or mean pitch on unseparated tracks); each separated track is replaced in
   place by its lines 1..K. Line names `<track name>.<k>`.
5. Every reading of both modes (realised harmonic spans and labeller, bass with R28 tolerance, top, section 11 table,
   chord-map bass and top, not-applicable reasons) runs on that voice set under version 1 definitions.
6. Quantisation guard (V1 or V2) reads the input notes, before separation.

## Report (only with sep/1)

`voice_separation: "sep/1"`, `separated_tracks` (ascending source indexes), `voices` with line names,
`polyphonic_tracks: []`, no `diagnostic_polyphonic` in `scope_flags`; scope `declared_voices` | `monophonic_tracks` |
`diagnostic_unquantised` (guard precedence unchanged). Finding evidence: `separation: "sep/1"` when the highest or
lowest voice is a line, together with `composition_tracks` [highest source, lowest source]; findings without a line keep
MG-753 evidence byte for byte.

## Invariants (tests)

| id | invariant | test |
|---|---|---|
| I1 | default options: report bytes equal explicit none, no new field | core.r6_theory_cadence_sep1 |
| I2 | MG-753 suites unchanged | core.r6_theory_cadence_checker, _modes, chord_labeller |
| I3 | no overlapping voice track: findings and not-applicable entries byte-identical between none and sep/1 | core.r6_theory_cadence_sep1 (dev fixtures and the R6-004 songs without overlap) |
| I4 | line assignment micro-fixtures (held note, re-struck, equal pitches, thinning chord) | core.r6_theory_cadence_sep1 |
| I5 | R6-004 default mode, sep/1 + guard V2: 0 songs `diagnostic_polyphonic`; the 14 census songs name their chord tracks in `separated_tracks` | core.r6_theory_cadence_sep1 |
| I6 | the I4 micro-fixtures' expected lines are written by hand from the V7 text (and agree with the MG-875 reference `separate()` reading RD-V2-6); a monophonic track is never renamed | core.r6_theory_cadence_sep1 |
| I7 | seam report carries `cadence_voice_separation: "sep/1"` | core.r6_seam_metrics |

## Out of scope

Pop severity rules of V7 for spacing, crossing and the leading tone (MG-877); any CLI option; theory version 2 cadence
rules other than the separation step.
