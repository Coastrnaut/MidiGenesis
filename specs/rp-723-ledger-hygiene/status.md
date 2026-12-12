# Status: RP-723 ledger hygiene (RP-723, RP-591, RP-388, RP-485, RP-385)

Branch `research/clean-a`, started from 130dbf97c. Doc-only. The ledger file was not edited; the coordinator records
statuses and applies the text fixes below.

## Proposed status per item

| Item | Proposed status | What is left |
|---|---|---|
| RP-723 | pending | Owner ruling D-10 on ledger count, home and Spec Kit profile (decide card 5); then engineering asks E1 and E2. Schema, checks and checklist items are written. |
| RP-591 | pending | Coordinator applies ledger text fixes L1-L7; engineering asks E3 and E4; the C18 argument node gets a dated note that the album layer shipped (RQ18 in the frozen preregistration is not edited). Answer codes and wording rule are written. |
| RP-388 | pending | Engineering ask E3 (builder flags, `supersedes` column, `review_note`, no truncation); then old rows are cleaned in a dated item. Conventions are written. |
| RP-385 | pending | E3 part 6 (builder knows `internal_evidence`); then research moves X7 in `C14.json` to `internal_evidence` and rebuilds the registers. Convention is written. |
| RP-485 | pending | Rule written (10 rules, one per finding). Spot check: 3 of 5 pass; the two failures close when the coordinator applies L1 (RP-094 title) and L8 (RP-164 evidence note). Then re-run the spot check; no other work. |

## Evidence per requirement

| FR | Evidence |
|---|---|
| FR-001, FR-002, FR-003, FR-004, FR-005, FR-017 | `docs/lab/paper/rules/RP-723-ledger-schema.md` sections 2-4, 7, 8, 9, 10 |
| FR-006, FR-007 | `docs/lab/paper/rules/RP-388-register-conventions.md` sections 1-9 |
| FR-008, FR-010 | `docs/lab/paper/rules/RP-485-record-correction.md` rules 1-10, "Dated corrections" |
| FR-009 | Spot check below |
| FR-011 | Ledger text fixes below |
| FR-012 | Engineering asks below |
| FR-013, FR-018 | This file |
| FR-014, FR-016 | Forbidden-path check below |
| FR-015 | All new text; no pattern syntax needed to read it |

All files are on branch `research/clean-a`; the last commit is named in the lane's final report.

## Finding map (32 findings)

| Item | Finding | Answered in |
|---|---|---|
| RP-723 | i43955, i44130 (separate ledgers, eight skills, lighter profile only by amendment) | ledger-schema.md section 9 |
| RP-723 | i10516 (v2 fields, move out of docs, keep v1) | ledger-schema.md section 7; move is owner question Q1 |
| RP-723 | NA-0158, NA-0199 (`.autonomy/research-ledger.json`) | ledger-schema.md section 9; owner question Q1 |
| RP-723 | i10517 (one read-only check, fails on planted copies) | ledger-schema.md section 8; ask E1 |
| RP-723 | i10518 (`source: RP-NNN` note form and lint) | ledger-schema.md sections 7, 8 (C10); ask E2 |
| RP-723 | i10519 (nine checklist items) | ledger-schema.md section 10 |
| RP-723 | i13020 (spec-folder retirement) | ledger-schema.md section 9 (points to the existing CLAUDE.md rule) |
| RP-591 | i22263 (RP-094 title, RP-094..097 acceptance, RP-132 claim) | ledger fixes L1-L5, L6; ledger-schema.md W2, W4 |
| RP-591 | i22274 (RP-105 title) | ledger fix L7; ledger-schema.md W3 |
| RP-591 | i22279 (C18 node, RQ18, RP-135 title) | ledger fix L6b; C18 node note left to research (see status) |
| RP-591 | i22313 (one key per work) | register-conventions.md section 1; ask E3 flag 1 |
| RP-591 | i22323 (dropped counted links) | register-conventions.md section 8 item 7; ask E3 |
| RP-591 | i22341 (answer codes a-d) | register-conventions.md section 4 |
| RP-591 | i22503 (wording proposals checked) | register-conventions.md section 9; ask E4 |
| RP-591 | i22513 (verdict_proposed) | register-conventions.md section 8 item 9; ask E3 |
| RP-388 | i41802 (duplicate contrary sources per scope) | register-conventions.md section 2; ask E3 flag 2 |
| RP-388 | i7658 (fixed review_status codes, no truncation) | register-conventions.md section 3; ask E3 |
| RP-388 | i41903 (screening supersedes link) | register-conventions.md section 5; ask E3 |
| RP-388 | i41904 (directness agreement) | register-conventions.md section 6; ask E3 flag 5 |
| RP-388 | i42412 (why C01-R2 supports link is uncounted) | register-conventions.md section 8 item 8; ask E3 |
| RP-388 | c96 (0 links without review) | register-conventions.md section 8 item 10 (now 10); ask E3 |
| RP-385 | i41205, i41804, i42107, i7659 (X7 in the literature register) | register-conventions.md section 7; ask E3 part 6 |
| RP-485 | i44250 (blob sha256 line) | rules file rule 1 and "Dated corrections" |
| RP-485 | i41760 (done reads as done) | rules file rule 2; ledger-schema.md W1 |
| RP-485 | i42343, i42350 (raw-run counts) | rules file rule 3 |
| RP-485 | i10429 (counts from ledger entry) | rules file rule 4 |
| RP-485 | i10609 (deviation numbering, wording, rulings) | rules file rule 5 |
| RP-485 | i11204 (history locator table) | rules file rule 6 |
| RP-485 | i41336 (verification reports in the repository) | rules file rule 7; ledger fix L8 |
| RP-485 | i42854 (ledger option C) | rules file rule 8; ledger-schema.md sections 7-9 |
| RP-485 | i7609 (carry deviation items at each merge) | rules file rule 9 (standing, research lead) |
| RP-485 | i6514 (resume paused reviews) | rules file rule 10 (standing, research lead, after the owner lifts the pause) |

Rows that share one ledger finding are counted once: 7 + 8 + 6 + 1 + 10 = 32 findings, 0 without an answer place.

## Engineering asks (no MG id written by research)

- **E1 (RP-723), read-only research-ledger check.** What: a read-only command (for example a `mg_evidence` or
  `mg_ledger` subcommand) that runs checks C1-C8 of `docs/lab/paper/rules/RP-723-ledger-schema.md` section 8 now and C9 once v2 is
  in force; it prints every failure and exits non-zero on any. Where: the existing C++ evidence or ledger tool, with a
  governance CTest. Acceptance: each of the ten planted bad copies in section 8 fails with its named check; on the
  ledger at 130dbf97c it reports exactly the known items (RP-094 title, RP-164 scratchpad evidence) and nothing it
  cannot explain. Timing: after owner ruling D-10 (decide card 5).
- **E2 (RP-723), `source: RP-NNN` lint.** What: `mg_ledger lint` reports an MG note that mentions an RP id in any form
  other than one line `source: RP-NNN`, or names an RP id that is not in the research ledger. Where: `mg_ledger lint`.
  Acceptance: planted notes `source RP-12` and `source: RP-99999` both fail; a well-formed note passes.
- **E3 (RP-388, RP-591, RP-385), register checks and builder fields.** What: (1) the ten report items of
  `register-conventions.md` section 8, as warnings in the validation report; (2) a `supersedes` column in screening
  output; (3) a `review_note` field shown beside `review_status` with no 80-character cut (today
  `docs/lab/paper/tools/integrate.py` line 260 cuts it); (4) read `internal_evidence` from claim records and keep it
  out of `sources.*`, the bibliography, contrary lists and literature counts. Where: the paper register builder or
  its C++ replacement under the experiment-tooling move; the owner of that tool decides which. Acceptance: one
  planted claim-record fixture per report item makes its warning appear; a fixture with `midigenesis:x7` in
  `internal_evidence` yields no `sources.csv` row and no contrary tally.
- **E4 (RP-591), wording-proposal check.** What: a read-only command that takes a proposal (target file, text to
  replace, new text) and fails when the text to replace is not found word for word in the target at the given
  commit. Where: the C++ evidence tool. Acceptance: a planted proposal whose old text is absent fails; one whose old
  text is present passes. Recounting numbers stays a written rule (section 9), not a tool.

## Proposed ledger text fixes (for the coordinator)

Each fix keeps the item's status. Old text stays in history through Git.

- **L1 RP-094 title**: "Evidence C15-R1: explicit chord context defines chord-relative pitch measures".
- **L2 RP-095 title**: "Evidence C15-R2: motif and theme conditioning with development operations produce measurable recurrence".
- **L3 RP-096 title**: "Evidence C15-R3: phrase- and section-level repetition and variation are measurable".
- **L4 RP-097 title**: "Evidence C15-R4: per-part pitch ranges are an enforceable constraint".
- **L5 RP-094..RP-097 acceptance**: append "(Dated note 2026-12-12: the baseline already met this target, so the line
  tested nothing; the C15 review recorded RP-094 5 verified/5 direct, RP-095 3/3, RP-096 4/3, RP-097 3/1.)".
- **L6 RP-132 title**: "Argument C15: harmonic context and motif plans make melody-structure measures settable and
  checkable (guards, not quality scores)"; acceptance gets the note "the node lives in argument-nodes/C15.md".
- **L6b RP-135 title**: "Argument C18: a shared album plan as a design proposal for checkable cross-track constraints
  (album layer shipped later, not evaluated)".
- **L7 RP-105 title**: "Evidence C17-R4: a tonal-tension contour can be targeted per bar for a section of fixed length".
- **L8 RP-164 evidence**: replace the third entry with "independent verification report was kept in a scratchpad and
  is not in the repository (dated note 2026-12-12, RP-485 rule 7); byte-identical reruns are recorded in
  specs/rp-164-x8-recorded-plans/status.md lines 13-15".

## Spot check of five records (RP-485)

| Record | Rules checked | Result | Note |
|---|---|---|---|
| Ledger RP-164 (done) | 2, 7 | fail | Evidence names "scratchpad x8-verify.md"; fix L8 |
| Ledger RP-094 (done) | 2 | fail | Title "Evidence C15-R1: same"; fix L1 |
| Ledger RP-251 (superseded) | 2 | pass | `superseded_by` set, no progress text. Separately: its children RP-495..RP-500 are still pending with empty evidence, although RP-251's status.md proposed done; that is a coordinator update, not a rule break |
| `docs/lab/paper/v2/reproduction-rules.md` line 75 (registered) | 1 | pass | Dated correction in the rules file; file unchanged (last commit 01c45bfe0, before this branch); values rechecked at 130dbf97c |
| `docs/lab/research-review-audit/rev04-x8-disclosure.md` | 3 | pass | Labels each number as committed record, derived, from Git or raw only, and names the committed hashes that would verify a restore |

## Owner questions

- **Q1 (RP-723, D-10)**: decide card 5: one or two ledgers, file home (`docs/lab/paper/` or
  `.autonomy/research-ledger.json`), and whether a lighter doc-only Spec Kit profile is wanted. Research recommends
  option A of the card.
- **Q2 (RP-723, lead or owner)**: confirm that "specs" in CLAUDE.md's research section means MG specs, so research
  keeps `specs/rp-*` (b29 D-10).

## Checks run (quickstart)

1. Keys: the ledger has 9 top-level keys and 22 item keys at 130dbf97c; all are in ledger-schema.md sections 2-3
   (0 undefined).
2. Finding map: 32 findings, 0 without an answer place.
3. Rules file: 10 `Why:` and 10 `From:` lines; "Dated corrections" present; 5.1 KB.
4. Changed paths since 130dbf97c: the three new documents (ledger-schema.md, register-conventions.md,
   rules/RP-485-record-correction.md) and this spec folder only; 0 forbidden paths. No holdout path opened; no paid
   call; no outcome file read (FR-016).
5. Unticked checklist items: 0.

## Converge report (2026-12-12)

Result: converged; no tasks appended. FR-001..FR-018 and SC-001..SC-005 each met by a named file section above; 0
missing, 0 partial, 0 contradicting, 0 unrequested. What stays open belongs to the items, not to this feature:
the owner ruling (Q1, Q2), engineering asks E1-E4, coordinator fixes L1-L8 and the X7 move after E3.
