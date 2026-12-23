# Research: Taught chart marks have an effect or a remark (MG-4187)

Source of the cases: research R30, `docs/lab/research-review-audit/sheet-marks-audit.md` on research/paper 0f0beba2be (read-only
copy at MidiGenesis-tmp/agent-alias-scratch/marks-audit.md). The code facts below were read at origin/integ/w1-batch-q 4d1ab6e34c.

## R1. Where the KIT-over remark is made

- Decision: in `Builder::doSection` (src/mgl/chart_expand.cpp), in the `if (u.over)` branch that erases placed notes on the lanes
  `covers("KIT")`. Before the erase, count the placed notes it will remove whose source pattern's part is not KIT (Placed keeps
  `pattern`), grouped by pattern and lane; when the count is above 0, `say(u.line, "note: KIT over removes ...")`.
- Rationale: only the expander knows which notes fall inside the use's bars and steps (step-limited uses, loops, starts), so the
  count is exact (spec edge case "the count is of the notes really removed"). `say()` only records text; the notes are erased as
  before, so the MIDI cannot change.
- Alternatives: recompute from the read chart in the reader diagnostics: rejected, it would duplicate the placement rules and
  could disagree with the real removal.

## R2. How the expander's note becomes a finding

- Decision: two new kExpand rows in src/mgl/chart_codes.cpp, placed before the generic `{Prefix, "note: ", chart.note.overlap}`
  row (first match wins): `"note: KIT over removes "` → `chart.note.over_kit` (note) and `"note: LAYER "` →
  `chart.note.layer_skipped` (note).
- Rationale: the table is the one place codes and severities are set; the existing overlap note shows the pattern.
- Alternatives: a new diagnostic channel: rejected as larger than needed.

## R3. LAYER left out

- Decision: in the layer jobs loop of `doSection`, where `go = !own.count(l.derive.to)` is false, `say(l.line, "note: LAYER into
  <lane> is left out of section <name>: pattern <p> already plays on <lane> there")`, naming the first pattern found on the lane.
- Rationale: the same condition that skips the LAYER makes the remark, so remark and behaviour cannot drift apart.

## R4. The five no-effect notes and where they hold (notes since 23 December, R5)

- Decision: in `readerDiagnostics` (src/mgl/chart_diagnose.cpp), placed before the CHART 3 `continue` for the cases that CHART 3
  keeps (N marks, `len=`, copies, SWING), and after it for the late `@` (version 1 and 2 only, as `chart.velocity.not_carried`):
  - N lines: `Reader::exact` writes the velocity and length from the N fields; marks are kept only for ornaments, so `!` and `'`
    change nothing (chart_reader.cpp, exact). Code `chart.mark.exact_ignored`.
  - `len=`: `p.length` is read only for G hits and S lines (chart_reader.cpp: the grid path when ring is 0 and S lines); M lines
    use their own lengths and drum rows their own. Note on a PAT with `len=` whose lines are none of these two. Code
    `chart.option.len_unused`.
  - Copies: `PAT b = a vel=... len=...` copies a's events, already put with a's values; `p.vel` and `p.length` reach only lines
    the copy adds. Note on a copy with `vel=` or `len=` and no lines of its own. Code `chart.option.copy_unused`.
  - SWING: the expander sets swing to 50 when the pattern's metre is n/8 with n a multiple of 3 (chart_expand.cpp, the `sw`
    rule). Note on a SWING header or section line, or `swing=` on a PAT, whose metre is 6/8, 9/8 or 12/8. Code
    `chart.swing.compound_metre`.
  - Late `@`: the M-line scan takes the first `@` anywhere in the line as the line's own, so `chart.velocity.not_carried` never
    lists such a line. When that `@` comes after the line's first note, after an earlier `@` at least 10 away from 100, the line is
    listed in a note of its own. Code `chart.velocity.late_at`.
- Rationale: each condition is the exact condition under which the reader or expander ignores the mark; each is checked by a
  with/without MIDI comparison in the tests (the MIDI is the same, the remark differs).
- Each case is verified per version in the tests before it is relied on; where a case turns out to work in a version, the remark
  is left out there (the test then shows a MIDI difference instead).

## R5. Unplayed authored controls (revised 23 December)

- Decision: all seven remarks are notes and none joins `unplayedControlCodes()` (spec FR-012, lead's decision 1 after research's
  MG-4221 ruling: a new remark on existing charts is a note, never a warning or an error). The late-`@` case is the note
  `chart.velocity.late_at`; `chart.velocity.not_carried` stays as on main.
- Consequence: `--strict-warnings`, the exit codes and the counts of errors and warnings are the same for every existing chart
  (tested on every chart of the test data, SC-006). Superseded: the first plan had four new warnings in that list, so
  `--strict-warnings` would have refused charts that pass today.

## R6. Rules versions (revised 23 December)

- Decision: one table of twelve versions (lead's decision 2): `/3`, `/4`, `/6` and MG-4253's `/7`, `/8`, `/9` (filled row)
  before MG-4187; `/10`, `/11`, `/12` and `/13`, `/14`, `/15` (filled row) with it. Built on MG-4253 (round2/factory-2
  35f57f9111). Whether a version fills drum rows is read from the table, never by comparing strings.
- Rationale: chart_codes.cpp: "A code or severity change is a new check rules version". The first plan renamed `/3`, `/4`, `/6`
  to `/7`, `/8`, `/9`, the ids MG-4253 gives filled-row checks; merged, `rulesFillDrumRows()` would have read every MG-4187
  check as a filled row (factory_reprove.cpp:559 would re-prove with the lenient reading, factory_rebuild.cpp:86 would treat the
  song as from one reply). Stored records keep their version (AC-3): `factory reprove` re-proves each by its own version
  (`PostOptions::checkMarks` off for `/3` to `/9`) and refuses an unknown id by name.

## R7. The MIDI byte guard

- Decision: the core test exports each test chart and compares its SHA-256 with a value recorded from the base revision
  (the read-only drop build-proto-1996e5c352, whose chart code is the base's), and the existing chart corpus hash tests stay
  green. A planted variant that drops the over-removed notes from the count but also keeps them in the song shows a byte change.
- Alternatives: run two builds in one test: not possible in one binary.

## R8. The taught-mark comparison (ledger AC-1)

- Decision: a table in the core test, one row per mark and option of R30's format table: chart with, chart without, in funk
  without a version line. A row passes when the MIDI differs or the check of the "with" chart holds the row's code. Planted
  fault: the reader diagnostics without `chart.mark.short_ignored` (the `'` on a G line in version 1); the row fails.

## R9. Size

- The seven cases fit one feature (each is a few lines in one of three files). If implementation shows otherwise, LAYER and the
  late `@` are split first to a new id, as the spec's assumptions say.
