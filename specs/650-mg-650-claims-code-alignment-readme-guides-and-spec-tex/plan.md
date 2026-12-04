# Implementation Plan: MG-650 Claims-code alignment: README, guides and spec text

**Branch**: `feat/mg-650-claims-alignment` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/650-mg-650-claims-code-alignment-readme-guides-and-spec-tex/spec.md`
(R6-247, kind research-only, theme T32; RP-168 audit `docs/lab/eng-support/claims-code-delta.md`).

## Summary

Correct four user-facing statements that the RP-168 audit found out of step with main, and add one stdlib Python check
per statement, registered as a CTest in the Release suite:

| # | Audit row | Statement | File | Check (CTest) |
|---|---|---|---|---|
| 1 | N6 | README status: Round 4 pending, 610 records (README.md:48-52, :63) | README.md | `governance.r6_readme_status` |
| 2 | N8 | "networking is off until you choose a mode" vs the loopback probe on `AiSettingsOpened` (src/qt/local_detect.cpp:33) | README.md | `docs.r6_readme_loopback_wording` |
| 3 | N5 | "platform-independent" randomness and byte-identical MIDI vs `std::sin/exp/pow/log` in src/generators | docs/guides/engines.md | `docs.r6_engines_determinism_scope` |
| 4 | item 5 | MG-215 spec.md:17 hard tempo range vs soft ranges since a7b6f391 | specs/215-mg-215-genre-specialist/amendments/001.md | `docs.r6_spec215_soft_tempo` |

No C++, no product CMake target, no src/ change: the Qt-free core is untouched.

## Technical Context

**Language/Version**: Python 3.10+ stdlib only, run as `python -I`; Markdown docs.
**Primary Dependencies**: none (json, re, hashlib, subprocess, tempfile, shutil, pathlib).
**Storage**: reads `.autonomy/ledger.json`, README.md, docs/guides/engines.md, src/qt/local_detect.cpp,
include/midigenesis/generators/song.h, src/generators/*.cpp, specs/215-mg-215-genre-specialist/{spec.md,amendments/001.md}.
**Testing**: CTest (Release preset) runs one script with four subcommands; each subcommand runs the real check and its
planted negative self-test, and prints one OK line matched by `PASS_REGULAR_EXPRESSION`.
**Target Platform**: Windows x64 (Git Bash / PowerShell); the script is path-portable.
**Project Type**: governance/docs checks in a native C++ repository.
**Performance Goals**: each subcommand under 10 s (no repository walk; fixed file list).
**Constraints**: offline, read-only on the repository (planted copies go to a temp dir), no provider, 0 USD, no build
configuration change, no edit of docs/lab/paper/, no ledger/evidence-index/owner-review write.
**Scale/Scope**: 4 statements, 4 CTests, 17+ planted negative cases.

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: no toolchain change; CTest registration only (re-run `cmake --preset windows-msvc`). |
| II Local-first, offline, deterministic core | Pass: offline checks; the README text now states the loopback probe accurately. mg_core untouched. |
| III Modular engines, safe integrations | Pass: no integration change. |
| IV MIDI correctness | Pass: no MIDI change; the guide scopes the determinism claim honestly. |
| V Test-first evidence | Pass: each check is written and seen failing on the old text (red) before the doc edit (green); evidence JSON records command, exit code, log sha256, revision. |
| VI Honest claims | Pass: this feature exists to remove unsupported claims. |
| VII Provenance, privacy, license | Pass: no credentials, no personal data; MIT unchanged; no attribution lines. |

Post-design re-check: unchanged (Pass).

## Design

### Shared script

`tests/r6/claims_docs/check_claims_docs.py` (stdlib, `python -I`). Subcommands, each with `--root DIR` (default: the
repository root two levels above the script's folder) and the file overrides listed below:

- `readme-status [--readme P] [--ledger P]`
- `loopback [--readme P] [--policy P]`
- `engines [--guide P] [--generators DIR]`
- `spec215 [--spec P] [--amendment P] [--constants P]`
- Every subcommand without overrides runs the real check and then its planted self-test; with any override it runs
  only the check on the given files (used by the self-test and for manual use).
- `evidence --out P`: runs the four subcommands as child processes, writes the evidence JSON (FR-012).

Output contract: see [contracts/claims-docs-checks.md](contracts/claims-docs-checks.md). Exit 0 = pass, 1 = check
failure (each failure printed as `ERROR <code>: <message>`), 2 = usage or unreadable input.

### (1) README status (N6)

README markers: `<!--status:round-->Round 5` and `<!--status:records-->643` inside the Status paragraph, followed by
the per-round breakdown "136 Round 1, 165 Round 2, 280 Round 3, 30 Round 4 (29 plan features and the owner amendment
MG-611), 32 Round 5". Expected values from the ledger: round = max N over top-level keys `round<N>` (1 when none);
records = `len(features)`. The breakdown is also checked: Round 1 = `round2.baseline_count` (or the count when no
round2), Round K>=2 = `round<K+1>.baseline_count - round<K>.baseline_count` for K below the latest, and the latest =
`records - round<latest>.baseline_count`; the Status section of the README (from `## Status` to the next `## ` heading) must contain `<n> Round <K>` for
every K. Only the marked
values and the breakdown are compared, so historical mentions of earlier rounds never fail.
Self-test (planted, temp copies): stale round "Round 4" (RS1), stale count 610 (RS2), markers removed (RS3), ledger
with an added `round6` section and one extra record (RS4), breakdown count wrong (RS5), ledger without round keys so Round 1 is expected (RS7, reports RS1), plus the two committed
fixtures `fixtures/readme_status_round4_unmarked.txt` (the old paragraph, verbatim) and
`fixtures/readme_status_stale_count.txt` (marked, count 610). The "not done" table row "Still being implemented"
(README.md:63) is rewritten to Round 5 complete / Round 6 planned; check code RS6 fails if a row still says the Round 4
features are being implemented.

### (2) README loopback wording (N8)

Policy source: `src/qt/local_detect.cpp`, function `probeAllowed(ProbeTrigger, ...)`. The check extracts the function
body by brace matching and classifies each `case ProbeTrigger::X: return E;`: `false` -> never, `true` -> always,
anything else -> after_acceptance. The enum values listed by `probeTriggerName` must equal the classified set
(otherwise LW4, a trigger the check cannot classify). README phrase table:

| Trigger | Class claimed | README phrase |
|---|---|---|
| PlainLaunch | never | "a plain launch contacts nothing" |
| AiSettingsOpened | always | "opening AI settings checks only this computer" |
| AiAccepted | after_acceptance | "after you accept AI generation" |

Failures: stale phrase "networking is off until you choose a mode" present (LW1); "no outbound connection" absent
(LW2); a trigger whose policy class differs from the claimed class (LW3); a trigger in the source without a README
phrase (LW4); a phrase missing from README (LW5). Self-test: stale sentence restored, "no outbound connection" removed,
PlainLaunch returns true, a new enum value `AutoStart` added, AiSettingsOpened phrase removed.

README sentence (replaces README.md:13-15): "Nothing is downloaded and, by default, no outbound connection is made: a
plain launch contacts nothing, opening AI settings checks only this computer (a loopback probe for a local model
server such as LM Studio), and remote providers are contacted only after you accept AI generation and choose an
explicitly allowlisted HTTPS provider such as the Claude API." The loopback probe after acceptance stays loopback.

### (3) Engines determinism scope (N5)

Guide section `## Determinism, seeds and reproduction` of docs/guides/engines.md. The check: count generator files in
`src/generators/*.cpp` containing `std::(sin|cos|exp|pow|log|tan|sqrt)\(`; when > 0, (ED1) no bullet of the section
contains "platform-independent" unless the same bullet contains "same build"; (ED2) the bullet containing
"byte-identical" also contains "same build" and names the compiler and flags (`compiler`, `flags`); (ED3) the section
names "E01" and "mismatch item 16". Self-test: original bullets restored (ED1, ED2), E01 removed, item 16 removed.
New text keeps the RNG facts (xoshiro256**, SplitMix64, integer ticks) and scopes byte-identity: "with the same build
(the same compiler version, compiler flags and floating-point mode)", naming the library functions and pointing to
the Round 6 E01 census (docs/lab/round6/experiments-r6.md) and mismatch item 16 (docs/lab/round6/paper-code-mismatches.md).

### (4) Spec 215 soft tempo amendment (item 5)

Round 6 process rule (R6-250 / lead instruction): a gated spec stays byte-identical, amendments go into
`specs/<feature>/amendments/NNN.md`. So `specs/215-mg-215-genre-specialist/spec.md` is not edited; the amendment is
`specs/215-mg-215-genre-specialist/amendments/001.md` (title, date 2026-12-04, amends spec.md Clarifications Q1 tempo
and harmonic rhythm definitions, commit a7b6f391, soft-range definitions: deviation formula, penalty
min(1, deviation / 0.25), info up to 10% and warning beyond, ranking score (met + sum(1 - penalty)) / (met + missed),
0.01% bound tolerance, reference docs/orchestration/genre-specialist.md "Soft ranges").
The check: (SA1) amendment exists; (SA2) names `a7b6f391`; (SA3) states the full-penalty deviation equal to
`kSoftRangeFullDeviation` and (SA4) the warning band equal to `kSoftRangeWarnDeviation`, both read from
include/midigenesis/generators/song.h (written as "25%" / "0.25" and "10%" / "0.10"); (SA5) spec.md still contains the
original tempo definition substring "every tempo of the score's tempo map lies in [tempoMin, tempoMax]" (historical
text readable) and (SA6) the amendment names "soft". Self-test: commit removed, 25% changed to 30%, 10% changed to 15%,
original spec line rewritten, amendment deleted.

### Registration

`tests/r6/claims_docs/claims_docs.cmake` holds the four `add_test` lines with `PASS_REGULAR_EXPRESSION` and
`TIMEOUT 60`; tests/CMakeLists.txt includes it once inside the existing `if(Python3_EXECUTABLE)` docs block (next to
round5_research.cmake), compatible with R6-250's per-area test lists.

### Evidence

`.autonomy/evidence/MG-650/claims-docs-check.json`: per check {name, command, exit_code, log_sha256, ok_line}, plus
revision (`git rev-parse HEAD`), date, and the logs under `.autonomy/evidence/MG-650/logs/*.log`; plus the CTest
logs of the count check and the named-test run.

## Project Structure

### Documentation (this feature)

```text
specs/650-mg-650-claims-code-alignment-readme-guides-and-spec-tex/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/claims-docs-checks.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
README.md                                         # status paragraph, not-done row, network sentence
docs/guides/engines.md                            # determinism section
specs/215-mg-215-genre-specialist/amendments/001.md  # new amendment (spec.md unchanged)
tests/r6/claims_docs/check_claims_docs.py         # four checks + self-tests + evidence writer
tests/r6/claims_docs/claims_docs.cmake            # four CTests
tests/r6/claims_docs/fixtures/*.txt               # planted README status copies
tests/CMakeLists.txt                              # one include line
.autonomy/evidence/MG-650/claims-docs-check.json  # evidence (plus logs/*.log and the ctest logs)
```

**Structure Decision**: one script, one include file, two fixtures; no product code.

## Assumptions

- The latest declared round is the highest top-level `round<N>` ledger key; Round 6 is not declared until MG-644.
- When MG-644 declares Round 6 it must update the README status (round name and 827 records); the check makes that
  visible (intended).
- `probeAllowed` keeps the `case ProbeTrigger::X: return <expr>;` shape; a different shape fails LW4 loudly rather
  than passing silently.
- "Same build" means same compiler version, compiler flags and floating-point mode (the E01 census dimensions).
- The amendment file is referenced from the ledger notes by the lead when recording (R6-250 rule); this feature does
  not touch the ledger.

## Known issues

- MG-644 (Round 6 bootstrap) and any later round activation must update the README status markers in the same change,
  or `governance.r6_readme_status` fails; lead to note in the MG-644 merge.
- Analyze round 1 LOW: FR-013/FR-014 are boundary constraints without a dedicated check; T020 confirms them by diff.
- The loopback check parses C++ text with regular expressions; it is deliberately strict (unclassifiable shape fails).

## Complexity Tracking

None.
