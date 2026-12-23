# Contract: plan length fit (MG-1978)

## Notice text (core flow note, CLI studio JSON `length_fit`)

`The plan lasts m:ss; your brief asked for m:ss (allowed m:ss to m:ss).` Values rounded to the nearest second.

## Diagnostic (mgl validate --brief)

- code `mgl.sem.brief_duration_mismatch`, name "plan length differs from the brief", severity warning
- message: `plan lasts m:ss; the brief asks for m:ss (allowed m:ss to m:ss)`; position: the first SECTION line
- exit code unchanged by the warning; shown in text and `--json` output like the other diagnostics

## Unchanged

Plans that fit, briefs with no `duration_seconds` / `targetSeconds` 0, old stored events, the repair prompt text.
