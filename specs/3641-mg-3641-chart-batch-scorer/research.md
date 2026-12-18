# Research: MG-3641

## R1 — Host program

- Decision: `midigenesis suggest --score-batch`.
- Rationale: `suggest --json` includes `reader.executable_sha256`, the sha256 of the running program, and single acceptance
  pins `reader_sha256` to `midigenesis.exe`. Only the same program can give byte-identical scorer objects (AC-2). The chart
  analysis part is the core call `studio chart analyze` makes, so it is identical from either program.
- Alternatives: `studio chart score-batch` in mg_studio_cli (would need suggest.cpp moved into the library and would report
  another reader sha); an MCP tool (MCP tools never take paths).

## R2 — Guards

- Decision: keep the guards in review_evidence.py and run them in the acceptance script's batch mode.
- Rationale: one implementation keeps guard results identical by construction; the guards are pure Python on MIDI bytes
  (milliseconds per candidate), while the time sink is program starts (two per candidate, about 0.5-1 s each).
- Alternatives: a C++ port (register, harmony drift, legato, length, silent; about 600 lines) needs its own equivalence
  proof and does not fit this feature's 4-6 h budget; it can be a later id.

## R3 — Verdict mapping

- RG7: `register.blocking` → fail; codes without blocking → report_only; else pass.
- HD1, pcset30, bass_line (harmony_drift.rules) and legato, held_ratio (legato.rules): `blocking` → fail; codes → report_only;
  else pass.
- length: `refused` → pending (needs a receipt, decision 141); codes not refused → report_only; else pass.
- silent: no key map → not_measured; `refused` → pending (decision 140); codes not refused → report_only; else pass.
- Only `fail` refuses (`refused_by`); `pending` is not a refusal, as in single acceptance where it gives verdict pending.

## R4 — Timing method

- The test times one batch of 50 dev candidates (wall clock around the one `accept.py --batch` run) and 5 single `suggest`
  runs, prints both and the projected 50 single runs, and asserts the batch is faster than that projection.
