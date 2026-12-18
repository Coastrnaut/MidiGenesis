# Research: MG-3682

## R1. What the reference describes

- **Decision**: The reference describes the product as it is at the branch base (proto/1217, 3f62ca326 lineage). It
  covers the reader (`src/mgl/chart_reader.cpp`), the expansion (`chart_expand.cpp`), the code table
  (`chart_codes.cpp`), the MG-3620 diagnostics (`chart_diagnose.cpp`) and the check (`chart_check.cpp`). The comment
  cut, repeats and tokens come from `chart_text.cpp`.
- **Rationale**: Research's oracle must predict this product's output. Describing intent instead would make the oracle
  wrong wherever the two differ.
- **Alternatives**: Write the format as the guides intend, and fix the product to match. Rejected: that changes product
  behaviour and MIDI bytes (out of scope, FR-008), and it needs new MG ids.

## R2. Directive manifest

- **Decision**: The manifest is `mg::chart::nollm::catalogue()`: 50 distinct ids in 57 rows. `header.swing`,
  `pattern.pat_swing`, `pattern.pat_late` and `section.swing` have one row per dialect.
- **Rationale**: This is the list research's oracle is keyed on, and the ledger acceptance calls it the manifest.

## R3. Codes the reference names

- **Decision**: The codes are the ones `chart check` reports (spec clarification 1). Where the reader's wording has no
  table row, the code is `chart.read.other` (error). This covers every TAKE wording and `TAKE order` refusal, and the
  empty-take refusals. `chart.dialect.funk_only` replaces the generic code on three industrial lines (`O` in a drum row,
  a bracket chord in N, a mark after an M length), and only before CHART 3. `chart.number.plus_sign` covers `name=+N`
  before CHART 3.
- **Check-phase warnings named where a directive triggers them**: `chart.control.outside` (all versions),
  `chart.control.ramp_past_end` (CHART 1 and 2), `chart.clear.open_end` (CHART 3), `chart.mark.short_ignored`,
  `chart.velocity.not_carried` and `chart.velocity.rest_only` (CHART 1 and 2).

## R4. Differences between the prompt guides or FORMAT-v2 and the reader (for research; no change made)

1. **SOUND.** The guides say "you may name a preview sound" and list kits. The reader checks SOUND lines and keeps
   nothing: no program change is written, and the delivered MIDI is the same with or without SOUND.
2. **PROGRAM.** It is accepted in a pattern and only notes `chart.note.program`. No program change is written.
3. **Comments.** The guides say only that "a line starting with # is a comment". The reader also cuts `//`, `;` and
   `#` followed by a space when they follow whitespace in a line, and it skips any line whose first character is `#`.
4. **Header SWING in industrial before CHART 3.** It is a header word only in funk, so in industrial CHART 1 and 2
   `SWING 56` is outside a PAT or SECTION (`chart.syntax.outside`). Inside an industrial section before CHART 3 it is
   read as a place and refused (`chart.syntax.place`). FORMAT-v2 says only "SWING applies to both dialects" in CHART 3.
5. **vel=+10.** The funk guide says never to write `vel=+10`. In PAT and section-use options, `vel=+10` is read as 10
   at every version (integer reading accepts a sign). In `from` and LAYER options before CHART 3, `+` is refused
   (`chart.number.plus_sign`, error). This matches FORMAT-v2 item 7 only for those options.
6. **Drum rows.** Drum rows never move to the next bar. A drum row longer than one bar runs on into the following bars
   from the row's start bar. The guide says "all starting at the pattern's bar 1 (or at the last BAR line)", which
   agrees.
7. **CLEAR a:s.** It clears to the end of the bar at every version. Only CHART 3 warns (`chart.clear.open_end`), as
   FORMAT-v2 item 5 says.

## R5. Test placement

- **Decision**: `tests/core/test_chart_reference.cpp`, registered as `core.chart_reference` in `tests/core/CMakeLists.txt`,
  linking mg_core only. Its arguments are the source path of `docs/mgl/chart.md` and a scratch folder for the planted
  copies.
- **Alternatives**: A CMake-script test that scrapes `nollm generate` output. Rejected: the catalogue is a C++ list, and
  reading it directly avoids a CLI round trip and the manifest format.

## R6. Readability

- **Decision**: The reference uses plain words, tables of values, and placeholder forms such as `<bar>-<bar>:<step>`.
  It uses no regular expressions, as the CLAUDE.md readability rule requires.

## R7. Facts found while writing (recorded in the reference; no product change)

- The funk dialect has no guitar lanes. Funk GTL, GTR and GTS are notes lanes, so a `G` line on them is a notes grid:
  `X` and `x` are loudness letters there, not mutes. `pattern.guitar_grid` says so.
- On N lines, a step below 1 or a length of 0 or less is reported as `chart.syntax.note`. The wording "step or
  length" is caught by the item's own refusal, so `chart.syntax.exact` is never produced. The reference names only
  `chart.syntax.note`.
- A second `PART` line with the same name keeps the lane the first one chose.
- `DROP <drum>` also removes single notes of that drum's pitch in a notes pattern.
- An unknown word in a drum or KIT pattern is read as a drum row, so it gives `chart.instrument.unknown_drum`, not
  `chart.syntax.unknown_word`.
- Spot checks with a built `studio chart check` on dev charts (slot7-bin-3682, t1..t3) matched the reference. They
  covered N step 0, `up=+12` on a derived lane, CHORDS before CHART 2, `vel=+10` on PAT, `@` not carried, CHART 1,
  industrial SWING outside and inside a section, SOUND 200, funk ANVIL, PROGRAM, the five TAKE refusals,
  `CLEAR a:s` in CHART 3, an unknown LAYER section, a KIT pitch that is no drum, and a TAKE past its section's end.
