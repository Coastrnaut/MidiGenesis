# Contract: `mg_evidence entry` for E13, E60 and E14 (MG-947)

Commands (shared, entry.h): `entry describe --entry E13|E60|E14`, `entry analyze --entry ... --run DIR --mode
dry|registered [--test-overrides FILE]`, `entry step --entry ... --step NAME --run DIR --mode ...`, `entry check-result`.

## Steps

| Entry | Step | Answer |
|---|---|---|
| E13 | `sources` | `{absent: [path, ...]}` in source-list order |
| E60 | `cases` | `{ok: bool, cases: [...] }` (frozen set equal to the ported make_cases) |
| E60 | `plan` | for the last case in steps.json: `{status}` or `{intervening: ops or null, target: ops}` |
| E14 | `grid` | `{adapter, check: [step, status, detail] or null, scripts: {fault: text}, cells: [{cell, args}]}` |

## Constants (describe; overridable in test mode only)

- E13: AUDIT_FIXTURE, AUDIT_FIELDS, TOO_FEW, MALFORMED_REASONS, MALFORMED_STATUS, CAP_STOPS (none overridable).
- E60: SONGS, SONG_IDS*, CLASSES, PER_CLASS*, SEED, DEVIATIONS.
- E14: FAULTS, POLICIES, REPEATS*, FAULT_OF_CODE, AUTO_RESENDABLE, SAME_COLUMNS.

## Studio keys read (condition 10)

- E13 `corpus read`: result.records (required); per record the loader's fields (always written by the loader's
  `blank`). `corpus census`: result.sources, result.output_caps, result.basis, result.records.total (required).
  `audit export`: result.calls (optional: old default []; the old code reads `.get("calls") or []`).
- E60 `info`: result.head.revision (optional: old default None leads to not observed). `edit apply`: ok and
  error.code (optional, old `.get`). Snapshot file: tracks[].locked, notes[i][0], [4], [6] (old `.get` defaults kept).
- E14 run manifest keys (outcome, error_code, attempt.state, provider_class, provider_calls, form_check): optional by
  the old design (a missing one marks the cell unobservable with the old status text), cited in equivalence/e14.md.
