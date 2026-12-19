# Phase 0 Research: MG-3706

All rules come from research-lakh.md (sha256 4478ee85f546857cac1aff453ad07ec7f602c4f42c8c50c44d925c0f412d1c91) and
quality-metrics/research.md (sha256 bc0ba35f…); both stay in MidiGenesis-tmp/steer-dialogue and are cited by hash.

## R1. Where the operators live

- **Decision**: a Qt-free core unit `edit_operators` in this feature; MG-3707 reuses it.
- **Rationale**: the metric screen (3.5) needs C1-C10 before the profile exists; the gate (MG-3707) needs the same
  operators on the composite. One implementation keeps them identical.
- **Alternatives**: research's r7i_ops.py (Python; barred, and it edits charts through chart-write, not MIDI); a copy in
  each feature (drift risk).

## R2. Random draws

- **Decision**: a counter-based generator: block i = sha256("mg3706|<file sha256>|<op>|<seed>|" + i), consumed as
  64-bit words; choice of k items = word mod k (rejection sampling above the largest multiple of k); permutation by
  Fisher-Yates with the same choice.
- **Rationale**: platform-independent and byte-stable (std distributions differ across standard libraries).
- **Alternatives**: std::mt19937 + std::uniform_int_distribution (distribution is implementation-defined); reproducing
  Python's random (not needed: the definitions, not the draws, are frozen).

## R3. Operator details where research is silent

- C1: one ±12 choice per variant; notes that would leave 0..127 are kept unchanged (counted as unchanged).
- C2: permutation of the lane's distinct pitch classes; octave kept; out-of-range results kept unchanged.
- C6: one direction per variant; a note at tick 0 moving earlier is kept (as r7i).
- C7: the bar grid is the file's meter map; deleted notes are those whose onset lies in [bar(b0), bar(b0+4)).
- C8: "sounding" = pitch classes of notes in other pitched, non-drum tracks with onset <= t < offset at the note's
  onset t; candidates p within ±7, p != pitch, 0..127, p mod 12 sounding; draw uniformly; none → kept.
- C9: P5 and P95 of the lane's velocities by the same type-7 quantile as MG-3683; notes with v <= P5 get v-10, notes with
  v >= P95 get v+10, clamped 1..127 (a note satisfying both, when P5 = P95, is left unchanged: the lane has one velocity
  level and widening needs a spread; recorded as not eligible when nothing changes).
- C10: m = lane median pitch (type 7), G from statistics, shift = round-half-away-from-zero((G - m)/2); notes leaving
  0..127 kept.
- **Rationale**: smallest faithful reading of op_notes and research.md 4.4; each choice is stated in the variant list
  header so research can check it.

## R4. Lead lane rule (3.7)

- **Decision** (wording note, ownership change 2026-12-18): reuse MG-3704's shared Qt-free function, rule name
  `mg3706-highest-median-30pct-v1`: the highest-median pitched track with at least 30% bar coverage; ties go to the
  lower index; no candidate → "no lead lane". The details of coverage and median (drum tracks excluded, quantile rule)
  are MG-3704's; MG-3706 adds none.
- **Rationale**: one rule for the Lakh scoring, the screen, the profile and the operators, so the funk and industrial
  charts are measured like the Lakh files (section 3.7).

## R5. Range profile inside WeightProfile

- **Decision**: add `sides` (lower/upper), `bounds` and `widths` maps; `rangeProfile(p)` = `!p.sides.empty()`.
  `termFit` and `compositeScore` take a new branch only for range profiles; unknown → 0 and listed.
- **Rationale**: keeps one profile lookup (`weightProfileFor`) and one composite report while leaving other profiles'
  arithmetic untouched (migration test).
- **Alternatives**: a separate scorer outside WeightProfile (duplicates the chart analysis plumbing and the profile
  version reporting).

## R6. Statistics input

- **Decision**: a reader for MG-3705's file that extracts exactly the FR-002 fields for rotation 0 (fitting folds 1-4);
  missing fields → `range.statistics_field` naming the field. The rotation and quantile rule are copied into the profile.
- **Rationale**: MG-3705's schema is not yet written (its branch holds templates only); pinning the needed fields here
  gives MG-3705 a concrete consumer contract (contracts/documents.md "statistics fields consumed").

## R7. Declared-before-seen proof

- **Decision**: `declared_utc` in the declaration must be strictly earlier than `computed_utc` in the statistics; the
  declaration's sha256 must match the manifest. The ledger note records both shas when the profile is built.
- **Rationale**: machine-checkable, and Git history additionally shows the declaration's commit before the statistics'.
- **Alternatives**: reading Git history in a test (history checks are being removed in slim-down phase 2).

## R8. Licence of derived bounds

- **Decision**: profiles carry the attribution; range resources are listed in the release packaging exclusion until
  research confirms the CD2C terms allow shipping derived aggregate bounds.
- **Rationale**: constitution VII; conservative option where a licence rule is involved.

## R9. Screen inputs that need per-file data

- **Decision**: the screen reads only aggregates: the statistics file (unknown share, IQR, mode share, Spearman) and a
  scored variant table of the check sets (funk 200 and 200 Lakh fold-0 files), which the screen reduces to per-metric
  shares; only the reduced shares enter the committed screen record. The determinism record is a two-run comparison
  produced by MG-3703's batch command on 20 files.
- **Rationale**: no per-file Lakh row enters the repository; the variant table stays in MidiGenesis-tmp.

## R10. Unknown-share base and the 5% denominators

- **Decision**: denominators are eligible files (operator changed at least one note and the original metric is known);
  shares are printed as count/denominator and as a decimal with 6 places.
- **Rationale**: research's "eligible titles" wording; exact fractions avoid rounding disputes at 5%.
