# MG-3606 · Batch fixed-timing ceilings and term gaps

## Scenarios

The Music session owns the funk title objective (CHART above 0.90). Before spending review time it needs, for every queued title at once, the same conditional fixed-timing ceiling that `midigenesis suggest` reports for one title, plus how far each known term sits below its own maximum. It names a list of titles in a CSV or JSON file and receives one read-only report file. Nothing is generated, edited or adopted.

Given a list with a verified title whose lead line keeps a leap, When the report runs, Then the title's row is `conditional` with its ceilings at the current span, at span 119 and at span 126, and the smallest integer span whose ceiling is strictly above the goal (none when even span 126 is not above it).
Given a title whose leap recovery (or any term the ceiling needs) is unknown, When the report runs, Then its row is `unknown` with a reason and no ceiling number.
Given the same inputs and the same binary, When the report runs twice, Then both report files are byte-identical.

## Requirements

- FR-1. `midigenesis suggest --batch LIST --out REPORT [--require-above G] [--dialect D] [--weights W] [--json]`. LIST is a CSV with columns id, lead and source (or reference), optional midi, credit, version, source_sha256 and midi_sha256, or a JSON object whose titles hold id, lead, version, credit, and source and midi as a path or {path, sha256}. Relative paths resolve against LIST's folder. G defaults to 0.90; D and W default to funk and are recorded in the report.
- FR-2. A title with a MIDI path must rebuild byte-exactly from its source with the MIDI's own credit, as in single-title suggest. A title without one is rebuilt with its credit column, and those bytes are the credited MIDI. Stale digests, a missing credit, a failed check or rebuild, an unknown lead lane or fewer than five lead onsets make that row `unknown` with the reason; other rows continue.
- FR-3. One row per id, sorted by id. Empty or duplicate ids, or more than 4096 titles, refuse the whole batch (exit 5) and write nothing.
- FR-4. Each row holds id, version, lead, source_sha256, credited_midi_sha256, lead_onsets, the known and unknown weighted terms with the known count, score and coverage, each known term's value, normalized weight and gap_points (weight x (1 - fit) x 100), the fixed timing sum R, P5, P95, current span, the ceilings at the current span, at 119 and at 126, minimum_span_for_strict, maximum_p5 and status with reason.
- FR-5. The ceilings, term values and gaps come from the same functions as single-title suggest (pair verification, chart known terms, joint bounds, fixed-timing ceiling). P5 and P95 come from the same rule as expression.velocity_range, and must reproduce the measured span or the row is `unknown`. An `unknown` row has null R, ceilings, minimum span and maximum P5.
- FR-6. Numbers are written with shortest round-trip precision. The report holds no paths, timestamps or durations. The command writes only REPORT and refuses a REPORT that resolves to an input. Without --json it prints a one-line count summary; with --json, the counts as JSON.
- FR-7. No MCP tool. The review stdio server takes inline content and never file paths, and this command reads a list of on-disk files and writes a file. Per-title parity is kept by testing that a batch row equals single-title suggest's fixed_timing and chart terms for the same pair.
- FR-8. An optional forced_non_steps column (a JSON integer in the JSON form) adds a `forced` object to that row: the hook-locked ceilings from the same forced non-step model as suggest's protected_timing. Rows without it carry no `forced` object, so the default report is unchanged.

## Success criteria

SC-1. On synthetic fixtures, a conditional row equals single-title suggest's fixed_timing and chart term values for the same pair to 1e-12.
SC-2. A fixture lead with no leap gives an `unknown` row with no ceiling number, and a stale digest gives an `unknown` row while other rows stay conditional.
SC-3. Two runs give byte-identical reports; refused batches leave no report.
SC-4. The private check (reported, never committed): ids 003 and 124 match the reference CSVs to 1e-9; 14 ids have no span at most 126 and 179 have one; 061 is `unknown`.
SC-5. A forced row's `forced` object equals suggest's protected_timing for the same count with all starts and pitches locked, and its unforced fields equal the plain row.
