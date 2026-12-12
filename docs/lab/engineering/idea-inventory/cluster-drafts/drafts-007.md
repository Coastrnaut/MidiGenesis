# Cluster drafts 007 (E4): adversarial controls for MG-669 and MG-671, and the MG-1155 dispatch amendment

Three drafts from steer.md 11.7.93 and 11.7.96 (Claude's standing E4 rule: every a(i) credited from a passed item gets
one adversarial control where the obvious wrong implementation must fail). No ids are allocated and there are no
ledger edits. The owner has decided nothing on any of them. Sources: research/paper
`docs/lab/idea-inventory/merged/none-b-review/child-b-older-items.tsv` (rows CX015-0538, R-IDEA-22518) and
`dup-mg1155.md`. Specs and tests read on review/discovery ef9575431.

**DRAFT-669F and DRAFT-671F are each a new id, not an edit to the passed item.** MG-669 and MG-671 have passed, and a
passed item is never reopened or amended (cycle-time rule 8). Each draft adds tests only, under its own new id, and
changes no behaviour, FR or SC of the passed item. AM-1155-DISPATCH is different: it amends MG-1155, which is still
pending (0 attempts), so it goes through the amendment window (pending-a/amendments-001.tsv).

Every acceptance row runs offline (zero outbound connections, 0 USD) on synthetic fixtures written for the test, with
no provider contact and no holdout. Each row has one passing fixture and one failing fixture; the failing fixture is a
planted wrong implementation the test must reject.

| draft | kind | nearest item | AC rows |
|---|---|---|---|
| DRAFT-669F | new id (tests only) | MG-669 (pass) | 3 |
| DRAFT-671F | new id (tests only) | MG-671 (pass), MG-622 bands | 3 |
| AM-1155-DISPATCH | amendment to pending MG-1155 | MG-1155 (pending), MG-677 (pass) | 4 |

## DRAFT-669F: swapped-label control for the originality screen

**Problem.** MG-669's screen test (tests/cli/studio/screen/r6_studio_screen.cmake:44-66 and the golden
tests/fixtures/r6_screen/golden_screen.json) uses three references: `self` (song.mgl), `transposed` (transposed.mgl,
the same line up a fourth) and `unrelated`. The detector is transposition-invariant (FR-006), so both current matches
score overlap 1.0 against the same `LEAD` reference track. The test does tie each label to its file's sha256 in
`sources[]`, and the unrelated reference means that printing the label set alone fails. But nothing tells the two
matches apart: an implementation that attaches match labels by position, or that swaps `self` and `transposed`, gives
the same `matches[]` and passes. This is a weak test of FR-004 ("Every match MUST name the source label, its
provenance ..."), not a defect found in the product.

**Musician action.** Screen a song against declared references and read which reference each match came from.

**Shared fixture `screen-2hit`.** All MGL, written for the test (original material):
- `song.mgl`: the existing 12-note screen song.
- `full.mgl`: the same line transposed +5 (overlap 1.0 by the transposition rule).
- `half.mgl`: the first 6 notes of the song line followed by 6 notes of the unrelated line, so that its overlap is
  strictly between the 0.35 threshold and 1.0. The test computes the exact expected value from the detector rule
  (shared 6-grams / 6-grams of the reference line) and records it beside the fixture.
- `unrelated.mgl`: the existing unrelated line (no match).
- `refs-a.json`: `A` -> full.mgl (provenance `original`), `B` -> half.mgl (provenance `approved:screen-2hit`),
  `C` -> unrelated.mgl.
- `refs-b.json`: the same three files with the labels and provenances of the first two swapped:
  `A` -> half.mgl (`approved:screen-2hit`), `B` -> full.mgl (`original`).

| AC | check | passing fixture | failing fixture (planted) |
|---|---|---|---|
| 669F-1 | With `refs-a.json`, the match whose `source` is `A` has overlap 1.0 and provenance `original`; the match `B` has the recorded fractional overlap and provenance `approved:screen-2hit`; no match names `C`. | the shipped screen | planted screen that assigns match labels in reference-file order after sorting matches by overlap (label ignored): with refs-b it still names the 1.0 match `A`, so 669F-2 fails |
| 669F-2 | Swapped-label control: with `refs-b.json` the overlap follows the file, not the label: `B` now has 1.0 and `original`, `A` has the fractional overlap and `approved:screen-2hit`. For each match, the `sources[]` entry with the same label has the sha256 of the file that produced that overlap. | the shipped screen | planted screen that reads labels from a fixed list (`self`, `transposed`, ...) or from position and ignores the references file's labels: refs-a and refs-b give byte-identical `matches[]`, the row fails |
| 669F-3 | The CLI (`midigenesis_ws` and the Qt-free host) and MCP `score.screen` (inline reference melodies with the same labels) give the same label-to-overlap pairs on both reference files. | the shipped routes | planted MCP route that drops the inline label and numbers the references: labels differ from the CLI, the row fails |

**Scope.** Tests only; no change to the detector, threshold, report schema or golden of MG-669 (the existing golden and
test stay as they are). Out of scope: per-passage attribution (bars or n-gram span per match), which is the separate
residual CX015-0538-residual (b:new, nearest MG-669, MG-743, MG-746).

**Sources.** child-b-older-items.tsv rows R-IDEA-22300, R-IDEA-22424, R-IDEA-21404, R-IDEA-22538 and CX015-0538
(a(i) MG-669); steer.md 11.7.93 item 1 and 11.7.96 item 4; specs/669-mg-669-originality-screen-as-a-product-command/spec.md
FR-003, FR-004, FR-006, SC-002.

## DRAFT-671F: planted-oscillation test for the campaign guards

**Problem.** MG-671 (pass) applies the recurrence ceiling and the hard song-scope bands of the MG-622 melody guards to
every candidate of a plain campaign and of the evolve and refine stages of a staged campaign (FR-003); a flagged
candidate is rejected, listed in `flagged[]` with its evaluation index and codes, and never selected (FR-005); a job
whose best or final result is still flagged fails (`campaign.job_failed`, exit 6) or ends `failed` with `guard_rejected`
(FR-006). The failure that motivated the MG-622 bands is a two-note oscillation (src/evolution/melody_guards.cpp:17,
"B2 became an A4/G4 oscillation"). MG-671's tests (core.r6_recurrence_ceiling, core.r6_campaign_guards,
cli.r6_campaign_guard_flag) have no planted oscillation fixture (child-b-older-items.tsv row R-IDEA-22518), so they do
not show that the guard catches the case it exists for, nor that it catches it every time a search returns to it.

**Operator action.** Run an unattended campaign (plain or staged) with the guard on, and a declared recurrence ceiling.

**Shared fixtures.**
- `osc-line`: a 16-note lead that alternates A4 and G4 in even eighth notes. The test first measures it with the core
  measures and asserts that its exact recurrence is above the ceiling 0.5 and that it is outside the MG-622
  `interval_entropy_floor` reject band (0.5); if the fixture does not meet both, the test fails as a fixture error
  rather than passing.
- `ok-line`: a 16-note lead with varied intervals, measured inside every reject band and at or below the ceiling.
- `osc-campaign`: a seeded campaign with `theme.recurrenceCeiling` 0.5 whose scripted candidate source alternates
  between the two states, `ok-line` at even evaluations and `osc-line` at odd evaluations, for 10 evaluations, with a
  scripted composite that scores `osc-line` higher (0.9) than `ok-line` (0.6), so an unguarded search would select the
  oscillation. A staged variant runs the same alternation through the evolve and the refine stage. An all-oscillation
  variant returns only `osc-line`.

| AC | check | passing fixture | failing fixture (planted) |
|---|---|---|---|
| 671F-1 | Every return to the oscillating state is caught: with the guard on, `flagged[]` lists the 5 odd evaluation indices, each with `evolve.guard.recurrence_over_ceiling` and the interval-entropy reject code, action `rejected`, and the flagged total is 5; the selected candidate is an `ok-line` evaluation. | the shipped guard on `osc-campaign` | planted guard that caches its verdict by candidate hash or checks only the first occurrence: flagged total 1 and a later oscillation selectable, the row fails |
| 671F-2 | The staged campaign applies the same check in both stages: odd evaluations of evolve and of refine are flagged; a staged job whose final result would be the oscillation ends `failed` with `guard_rejected` and is not a finalist. | the shipped guard, staged variant | planted guard wired into evolve only: the refine-stage oscillation is selected, the row fails |
| 671F-3 | Stop rule when nothing passes, and the unguarded arm: the all-oscillation variant fails with `campaign.job_failed` (exit 6) and the message that no candidate passed the guards, with no repair and no fallback selection; with `--guard off` the same campaign selects the 0.9 oscillation and lists all its evaluations as `recorded`. | the shipped guard, both states | planted guard that repairs the line (or falls back to the best flagged candidate) instead of failing: exit 0 with a selected candidate, the row fails |

**Scope.** Tests only; no change to the ceiling measure, the bands, the guard version or the campaign hashes of MG-671
and MG-622. Out of scope: a per-style recurrence floor or a bar-level repeat metric in analyze/critique (R-IDEA-43202,
b:new, nearest MG-082, MG-671).

**Sources.** child-b-older-items.tsv row R-IDEA-22518 (a(i) MG-671, dissent "no planted flat two-note oscillation
fixture"); steer.md 11.7.96 item 3; specs/671-mg-671-recurrence-ceilings-and-guards-on-campaigns/spec.md FR-002..FR-006,
User Story 1 scenarios 1-5; src/evolution/melody_guards.cpp:17,65-78.

## AM-1155-DISPATCH: persist the resolved dispatch values per provider call (amendment to pending MG-1155)

**Owner of the amendment:** codex-wave-009:480 (claude-ledger-crosswalk-codex-009-010.tsv:472). **Shared destination:**
research R-IDEA-20900 (C11.json:1767-1771, RP-180 rse-07, "Engineering task: add the fields to the dispatch record",
recorded as a duplicate of codex-wave-009:480) and R-IDEA-22063 (review-round16-rse.json) ask for the same values at
the same stage, so all three share this one amendment (dup-mg1155.md). Kept apart: R-IDEA-22627 (call duration, a(i)
MG-677) and R-IDEA-21959 (served-model stop check, its own MG-1155 clause).

**Problem.** MG-1155 (pending) fingerprints what a provider and model offer (FR-001: model id, limits, supported
settings, tool schemas) and refuses unsupported settings before send. Its acceptance ("changed model metadata changes
the fingerprint") can pass without any record of the values a call actually used. MG-677 (pass) records the runtime
name, weight format and quantisation, but not the runtime version, a weights checksum or the resolved sampler values.
After a provider or runtime changes its defaults, an old attempt cannot be told apart from a new one.

**Amendment text.** MG-1155 also persists, per provider call, in the dispatch/audit record beside
`capability_fingerprint`: the resolved sampler values (temperature, top_p, top_k, seed), each tagged `requested`,
`provider_default` or `unavailable`; the local weights sha256; and the runtime name and version. A value that is not
available is recorded as `unavailable` with a reason, never omitted, left empty or filled with a current default.

**Shared fixture `dispatch-mock`.** A scripted mock provider and transport spy (no provider contacted, no key read,
mocks never count as real models): run 1 with requested temperature 0.7 and the other sampler values left to the
mock's defaults (top_p 0.95, top_k 40, seed 11); a planted 1 KiB weights file whose sha256 is computed by the test;
runtime `mock-llama` version `1.0.0`. Then the mock's defaults change (top_p 0.9, top_k 20, seed 12, runtime version
`1.1.0`) and run 2 is made. A cloud-style mock that exposes no weights and no runtime version covers `unavailable`.

| AC | check | passing fixture | failing fixture (planted) |
|---|---|---|---|
| AM-1155-1 | Read back after the defaults change: run 1's stored record, read after run 2, still gives top_p 0.95, top_k 40, seed 11 (`provider_default`), temperature 0.7 (`requested`) and runtime version 1.0.0; run 2's record gives the new values. | dispatch-mock | planted record that stores only the fingerprint and fills sampler values from the current defaults at read time: run 1 reads 0.9/20/12/1.1.0, the row fails |
| AM-1155-2 | Field by field: a planted change to exactly one of temperature, top_p, top_k, seed, weights sha256, runtime name or runtime version changes that field alone in the record; the weights sha256 equals the test's sha256 of the planted file. | dispatch-mock, 7 single-field variants | planted record that hashes all values into one field: one change moves the composite, no field-level difference, the row fails |
| AM-1155-3 | Unavailable is explicit: with the cloud-style mock, weights sha256 and runtime version are `unavailable` with a reason, and an unexposed sampler value is `unavailable`, not a number. | cloud-style mock | planted record that omits the fields or writes an empty string or a current default: the row fails |
| AM-1155-4 | Recorded before send, no leak: the values are persisted before the mock send; the record has no credential and no prompt text (MG-677 export rules, MG-1031 boundary scanner); the spy counts 0 real sends. | dispatch-mock | planted writer that records after the response (a send failure leaves no record) or copies the prompt into the record: the row fails |

**Placement.** Amendment window (no mid-stream plan amendments; throughput rule 4). It changes MG-1155's scope and
acceptance before its first attempt, so no gate evidence is affected. Row in pending-a/amendments-001.tsv:
`AM-1155-DISPATCH`.
