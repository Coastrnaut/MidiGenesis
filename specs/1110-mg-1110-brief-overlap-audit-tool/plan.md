# Implementation Plan: Brief overlap-audit tool, counts only (MG-1110)

**Branch**: `round8/mg-1042-1110-expkit` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1110-mg-1110-brief-overlap-audit-tool/spec.md`

## Summary

Add an `audit` command family to `mg_evidence` (Qt-free, offline, deterministic): `audit measure` (one pair, values),
`audit overlap` (a brief set against itself, its sources and optional corpus fingerprint folders; a counts-only report
and an optional custodian flag log) and `audit fingerprint` (MusicXML, MIDI or note-list melodies to keyed
fingerprint files). Every command first checks the rules file against `--rules-sha256`. The text measures T1-T5 and
the motif measures M2a-8, M2a-7, M2b-10, M2c-12 and M2-corpus follow research's RULES rev 2026-12-09b; thresholds,
mask steps and run lengths come from the rules file. Keyed hashes are HMAC-SHA256 with a custodian key read from a
file outside every git working tree. Goldens are research's published cases, pinned as fixtures.

## Technical Context

**Language/Version**: C++20 (standard library only; the tooling-portable rule of tools/evidence).

**Primary Dependencies**: mg_core (mg::Json, `mg::midi::readSmf`), mg_evidence_lib (CLI table, `parseJson`, `dumps`,
`sha256`, `readBytes`, `atomicWrite`). No new third-party code. No XML library: a small MusicXML subset reader.

**Storage**: files only: rules JSON, brief-set JSON, corpus inputs, fingerprint folder, report JSON, flag log (JSON
lines).

**Testing**: CTest `cmake -P` drivers under tests/evidence/audit/ calling the built `mg_evidence` on pinned fixtures
(the tests/evidence pattern), labels `evidence`.

**Target Platform**: Windows x64 (record), Linux and macOS (development); byte-identical output (LF, sorted keys).

**Project Type**: CLI tool command (repository tooling, never installed).

**Performance Goals**: none measured (quiet-window rule: no timing). Pairwise cost is O(n^2) briefs x set sizes; 210
briefs and a few hundred sources finish well inside the CTest timeout; no measurement is claimed.

**Constraints**: Qt-free and network-free (`mg_assert_qt_free(mg_evidence)` and governance.r7_evidence_no_qt); no
process start; the key never written; the report holds no text; dev fixtures only; never out/r6-holdout.

**Scale/Scope**: about 1,500 lines of C++ in 5 new files plus 3 one-line registrations; 1 test driver, about 10
fixture files.

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I Native toolchains | builds in the existing presets; standard C++ only; no platform `#ifdef` | pass |
| II Offline, deterministic | no network, no process, no clock in outputs; sorted sets; integer fractions | pass |
| III Modular, safe | lives in mg_evidence (tooling), not in mg_core or the product; no download | pass |
| IV MIDI correctness | the SMF reader is mg_core's bounded `readSmf`; malformed input refused with a typed code | pass |
| V Test-first evidence | each FR maps to a CTest case on pinned goldens; pending goldens are listed, never counted as passes | pass |
| VI Honest quality | the tool reports overlap counts, never an originality guarantee; the report says the screen is not a proof | pass |
| VII Privacy | no brief text in the report; key never logged; keyed hashes only in the custodian log | pass |

Post-design re-check: unchanged (pass); no violation to justify.

## Project Structure

### Documentation (this feature)

```text
specs/1110-mg-1110-brief-overlap-audit-tool/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/cli.md
├── checklists/
└── tasks.md            (/speckit-tasks)
```

### Source Code (repository root)

```text
tools/evidence/audit/                 (new; MG-1110 owns the folder)
├── audit.h                           shared types: Rules, NoteList, Fraction, measure results
├── audit_rules.cpp                   rules load and sha256 check, key file, HMAC-SHA256
├── audit_text.cpp                    normalise (NFKC table), mask steps, T1-T5
├── audit_melody.cpp                  chains, tokens, exemptions, M2a/M2b/M2c, canonical token strings
├── audit_readers.cpp                 note list, MusicXML subset, SMF skyline
└── audit_commands.cpp                audit measure | overlap | fingerprint
tools/evidence/CMakeLists.txt         +5 sources (S9: one contiguous block at the end of the list)
tools/evidence/commands.h, commands.cpp  +1 declaration, +1 line in builtinCommands()
tests/evidence/audit/                 (new) audit.cmake driver and fixtures
tests/evidence/CMakeLists.txt         +1 block registering evidence.r8_audit_* tests
tests/fixtures/pins-manifest.json     +1 rule: tests/evidence/audit/** class input (research source pins)
```

**Structure Decision**: a new subfolder keeps MG-1110's files disjoint from the other S9 writers (MG-1023, MG-1027,
MG-1022, MG-1019, MG-1017, MG-1042..1046); the three shared files get one short block each, at the end, so merges stay
trivial. MG-1110 is not in the S9 order of allocation-draft §3 (it was added later); divergence note: it writes S9
before MG-1042 on this branch, touching only those three registration lines.

## Phase 0 and Phase 1 outputs

- [research.md](research.md): decisions R1-R10.
- [data-model.md](data-model.md): rules, brief set, note list, tokens, report, flag log, fingerprint folder.
- [contracts/cli.md](contracts/cli.md): the three commands, options, outputs, exit codes and diagnostic codes.
- [quickstart.md](quickstart.md): validation scenarios.

## Test plan (names the tests per acceptance item)

| Acceptance | Test (CTest) | Cases |
|---|---|---|
| FB-076 OA-1..OA-7 written values | `evidence.r8_audit_text` | OA-1, OA-2, OA-5, OA-7 (rev b and 88ef63c85 rules), mask example; OA-3/4/6 listed pending |
| FB-076 three motif pairs | `evidence.r8_audit_motif` | transposed (AR-M2a), one note changed (6 positions), scale run exempt; plus AR-M2b/c/d/f/w and the 3/4 bar |
| report names rules sha256 + version; no text | `evidence.r8_audit_report` | planted set; scan for every 4-word run of every text and every field value |
| key never leaks; in-tree key refused | `evidence.r8_audit_key` | all commands with a planted key; key in a planted git tree |
| rules by sha256 | `evidence.r8_audit_rules` | wrong sha, tampered byte, bad field |
| one canonical token string | `evidence.r8_audit_corpus` | one melody as note list, MusicXML, MIDI: identical files; planted corpus match |

## Complexity Tracking

No constitution violation. The scope is larger than the 3-4 h estimate only by the corpus readers the fold register
added; the plan measures (M1, M3-M5) are split out (spec Out of scope).
