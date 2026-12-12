# Status: RP-240 (superseded on main; children RP-333, RP-334, RP-335)

Outcomes: `docs/lab/paper/findings/RP-240-outcomes.tsv` (38 of 38 rows; stays off main).
Rules: `docs/lab/paper/rules/RP-240-plan-vs-direct-notes.md` (18 rules, 5570 bytes).

## Outcome counts

| Outcome | Rows |
|---|---|
| owner | 21 |
| proposed | 6 (three asks) |
| reopened | 3 |
| closed | 8 |

## Proposed asks (new MG items for engineering)

- A. Direct-notes bench arm: `src/evolution/comparative_benchmark.cpp:411-417` (main); PATCH NOTE-only replies,
  engine statements refused, same checks and scorers; offline scripted-reply test (rows 26, 28, 29, 34, 35).
- B. Cell-locality test: `src/mgl/compiler.cpp:415` (main); editing one cell leaves other cells byte-identical; a
  rename changes notes (row 38, outside the children).
- C. Region preservation diff: `studio smf diff --target TRACK:BARS`, `src/cli/studio/studio_music_inputs.cpp:548-563`
  (main); planted in-target edit reports 0 outside, planted bar-7 change is reported (rows 28, 34).

## Owner questions

- Q-A: after ask A passes its gate, may research run the matched plan-vs-direct-notes study with local Qwen only
  (0 USD), or also a Claude arm capped at about 253 USD (k = 8 and 32) or about 63 USD (k = 8 only)? (14 rows)
- Q-B: may that study add draft-then-encode and staged-brief arms under the Q-A budget answer? (4 rows)
- Q-C: after ask C lands, may research run the bounded-edit vs whole-rewrite study with local Qwen only, or also
  Claude under a cap set then? (3 rows)

## Children against their acceptance lines (proposed status; the coordinator records it)

- **RP-333** (acceptance: matched study at k = 8 and 32 reporting per-field validity, metre, length, chords, key per
  arm): not met. No direct-notes arm exists and no matched run is recorded. Design done (research.md section 2).
  Proposed status: **blocked**, blockers "ask A (direct-notes arm)" and "owner Q-A".
- **RP-334** (acceptance: draft-then-encode, flat vs hierarchical and staged arms on matched briefs; extraction
  accuracy on known answers): partly met. Full-versus-flat plan is recorded (E02-r2 S3: 0.5 [0.25, 0.5], exploratory);
  parser extraction is recorded (E42-r2: 0.9708 [0.929, 1]); draft-then-encode, staged and LLM extraction are not.
  The C02 node and manuscript text that call plan-versus-flat untested are reopened (rows 11, 12, 32). Proposed
  status: **blocked**, blockers "owner Q-A, Q-B" and "paper text update for E02 (C02.md:20, :36; manuscript.md:1242;
  candidate-studies.md:990)".
- **RP-335** (acceptance: matched scoped edits vs whole rewrites with a preservation diff, counting mistargets and
  non-target bars changed): not met. Proposed status: **blocked**, blockers "ask C (preservation diff)" and "owner Q-C".

## Quickstart checks (2026-12-12, text tools only)

1. Row match: 38 row_keys, identical to the findings table (diff empty). Pass.
2. Outcomes allowed: closed 8, owner 21, proposed 6, reopened 3. Pass.
3. Evidence present: 0 lines with an empty evidence cell or a wrong column count. Pass.
4. Rules file: 5570 bytes, 18 rules, each with Why and From. Pass.
5. Scope: only this folder, the outcomes file and the rules file changed since d1edcbc51. Pass.

Last commit: see `git log -1 -- specs/rp-240-plan-vs-direct-notes/status.md` (status commit follows the rules commit
64fd068d4).
