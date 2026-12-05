# Implementation Plan: Reference theory checkers built from the frozen definitions spec

**Branch**: `feat/mg-728-theory-checkers` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/728-mg-728-reference-theory-checkers-built-from-the-frozen/spec.md`

## Summary

A clean-room, standard-library Python reference of the nine theory rules and the key-finding procedure of the frozen
definitions (docs/lab/engineering/rounds/round6/contracts/theory-definitions.md, sha256 `c89e75d8...`), written only
from that document, the fixture contract and the cited sources. It reads the plain note list `mg.theory.notes/1` and
writes `mg.theory.finding/1` findings. Two files under tests/r6/theory/reference/: `theory_reference.py` (the rules, the
key procedure and a `check` command) and `test_theory_reference.py` (three modes: `selftest` on the hand-worked examples,
`dev` on the 415 development passages, `frozen` on the hash list and clean-room scan). The protocol
docs/lab/engineering/rounds/round6/contracts/theory-reference-protocol.md records author, date, sources read, files not
read, the reading decisions and the frozen sha256 list. Three CTests in tests/governance/CMakeLists.txt.

## Technical Context

**Language/Version**: Python 3.10+ standard library only, run as `python -I` (CPython 3.12 on the slot).

**Primary Dependencies**: none beyond the standard library (`json`, `hashlib`, `math`, `argparse`, `pathlib`,
`tempfile`, `shutil`).

**Storage**: input files under tests/r6/theory/fixtures/dev/ (read only); the protocol under docs/lab (frozen list).
Nothing is written into the repository at run time; the frozen self-test copies the directory into a temporary folder.

**Testing**: CTest `governance.r6_theory_reference_selftest`, `governance.r6_theory_reference`,
`governance.r6_theory_reference_frozen` (label governance, PASS_REGULAR_EXPRESSION on the OK line, TIMEOUT 300).

**Target Platform**: Windows x64 (the Release preset runs the CTests); the Python is platform-neutral.

**Project Type**: test-side reference implementation plus governance checks.

**Performance Goals**: the 415 development passages checked in under 30 s; each mode under 60 s.

**Constraints**: offline, 0 USD, no provider; no `src/` change (Qt-free core untouched); clean-room rule (FR-005);
deterministic output; stdlib only. Two side changes outside the reference directory: the `mg_repo_check
no-python-tooling` allowlist gains a permanent entry for tests/r6/theory/reference/ (tools/repo_check, C++), and the
pins manifest gains a rule for the definitions hash literal in the reference (class `input`).

**Boundary note (lead decision, reversible)**: the prompts' "no C++ or CMake" means no product code and no new build
target: the three `add_test` lines and the one allowlist entry in the existing `mg_repo_check` tool are the tooling
consequences of placing Python under tests/, not product changes; `src/` is untouched.

**Evidence**: the slot's full Release ctest log and the batch gate log hold the three tests; the `dev` mode prints one
line per rule (passages checked, mismatches) and per key profile (correct of total) into the CTest log.

**Scale/Scope**: 10 procedures, 31 worked-example passages plus 4 key examples, 415 development passages.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| principle | status |
|---|---|
| I. Native Windows toolchain | Pass: no build-system change beyond test registration and one allowlist entry in an existing C++ tool. |
| II. Local-first, offline, deterministic core | Pass: no network, no provider; core untouched; deterministic output. |
| III. Modular engines, safe optional integrations | Pass: reference lives on the test side; no runtime path uses it. |
| IV. Verified MIDI correctness | Pass: reads the plain note lists that MG-725 pinned; no MIDI writing. |
| V. Test-first, evidence-backed | Pass: the three named tests are written before the rules; negative self-tests (planted defects) first. |
| VI. Honest, measurable quality | Pass: agreement with the product is inter-implementation agreement, never accuracy (spec assumptions). |
| VII. Provenance, privacy, licence | Pass: profile values from the definitions text; no code copied from any library; MIT preserved. |
| CLAUDE.md Python rule | Pass with a recorded allowlist entry: Python here is the experiment-pipeline reference of E51 (Q1); brief, two files. |

No violations; Complexity Tracking is empty.

## Project Structure

### Documentation (this feature)

```text
specs/728-mg-728-reference-theory-checkers-built-from-the-frozen/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   └── reference-cli.md     # check command, result object, not-applicable entries, scoring rules
└── tasks.md
```

### Source Code (repository root)

```text
tests/r6/theory/reference/
├── theory_reference.py         # rules 3-11, key procedure 12, `check NOTES.json [--profile kk|temperley|as]`
└── test_theory_reference.py    # selftest | dev | frozen
docs/lab/engineering/rounds/round6/contracts/theory-reference-protocol.md   # clean-room record + frozen hashes
tests/governance/CMakeLists.txt                                             # three add_test entries
tools/repo_check/checks/no_python_tooling.cpp                               # permanent allowlist entry
tests/fixtures/pins-manifest.json                                           # rule for the reference (class input)
.gitattributes                                                              # tests/r6/theory/reference/** text eol=lf
```

**Structure Decision**: two Python files (implementation, tests) under the directory named by the plan entry; the frozen
list lives in the protocol outside the frozen directory so the check cannot certify itself by editing one file.

## Design

- **Reading the definitions**: each rule is a function `rule(passage) -> (findings, not_applicable)`. Pair onsets
  E(i, j), transitions (D5), motion classes, chord-span merging, the boundary procedure of sections 9-10 and the
  classification table of section 11 follow the definitions literally; every reading choice is listed in the protocol
  section "Reading decisions" (R1..Rn).
- **Rule-level not applicable**: `vl.unresolved_leading_tone`, `vl.unresolved_seventh`, `cad.type` with no chord map:
  `no_chord_map`; no key: `no_key`; `cad.type` with no phrase ends: `no_phrase_end`. Location-level: `unknown_chord`
  with its tick.
- **Key**: duration-weighted pitch-class vector in beats; 24 rotations; Pearson (kk, temperley) or Euclidean on
  normalised vectors (as); ties by absolute 1e-9; tie-break lowest tonic, major first; null with `empty` or
  `flat_distribution`.
- **Scoring (dev mode)**: per label kind as spec User Story 2; matching key (rule_id, subtype, voices, tick, and for
  `cad.type` iac_reason, none_reason).
- **Frozen mode**: sha256 of each file under the reference directory (skipping `__pycache__`), compared with the fenced
  block of the protocol section "Frozen hashes" (`<sha256>  <relative path>` lines and `set <sha256>` over the sorted
  lines); negative self-tests on a temporary copy (changed byte, added file, removed file, planted forbidden path);
  clean-room scan of the reference sources for forbidden path fragments.
- **Blind first (red-team B2)**: v1 of theory_reference.py was written from the definitions text and checked by the
  selftest before the first dev run; its bytes are archived as `blind-v1/theory_reference.py.txt` in this spec
  directory (sha256 in the protocol), and the first dev run's per-rule counts are the independence measure. Every later
  change has an adjudication or fold-in row in the protocol; dev passes with 0 mismatches outside the
  known-label-defects list.
- **Red-team fold-in**: integer-tick key vector, input validation with exit 5 and exit 1 for an internal error, D7
  ranking as its own function, synthetic selftest cases, a cross-check of the typed worked examples with the we-* note
  lists, a wider clean-room scan, and the reading decisions RD1-RD15 of the spec.
- **Bytecode**: the test sets `sys.dont_write_bytecode = True` before importing, so no cache appears in the directory.
- **Line endings**: `.gitattributes` marks the reference `text eol=lf` so hashes are the same on every checkout.

## Complexity Tracking

None.
