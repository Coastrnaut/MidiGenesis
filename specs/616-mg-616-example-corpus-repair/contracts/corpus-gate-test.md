# Contract: corpus gate and lead-range test (MG-616)

Test binary `test_mgl_corpus` (Release suite; QtTest, so not in the Qt-free core build), new slots:

## `everyPlanPassesGateAndLeadsStayInTwoOctaves`

For every manifest entry (songs and exercises), compiled at its manifest seed:

- `analysis::hardGate(composition, GateConfig{})` returns `passed == true`; on failure the message names the file and
  every gate diagnostic (`formatDiagnostics`).
- For every track with role `Lead` and at least one note: `max(pitch) - min(pitch) <= 24`; on failure the message
  names the file, the track name and the span `lo..hi`.
- Constant `kMaxLeadSpan = 24` (compared with `static_assert` where constant).

## `preRepairPopCopyIsPinned`

- Reads `tests/fixtures/round5/pre-repair/pre_repair.json` (version 1).
- For each entry: the plan text (CR removed) hashes to `text_sha256`; it compiles at `seed` with no errors to an SMF
  whose SHA-256 equals `midi_sha256`.
- The pre-repair pop copy is expected to FAIL the 24-semitone lead rule (its LEAD spans 36..96); the slot asserts this
  so the fixture keeps the defect MG-620 and the evidence refer to (negative oracle for the range check).

## Existing slots kept

`everyPlanCompilesAndReproducesItsPin` reads the updated pins; `originalityGuards` ignores the copy because it lies
outside `fixtures/mgl`.
