# Outside converge: MG-4194
Date: 2026-12-24. Commit: fc642405e1. Batch: batch-03 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: converged
Skill result: converged (tasks.md unchanged)
Replaces the author's converge.md of 2026-12-23 (written before any build); that one stays in Git history.

Chains used below:
- CLI `midigenesis midi-export`: src/cli/main.cpp:3843 -> `cmdMidiExport` :3160 -> `midi::compositionToSmf(..., V3, &midiReport)`
  :3329 -> src/midi/smf.cpp:658 -> `appendKeySignature` :680 (song key), :681 (key changes) -> :649-651 `v3KeySignature` :428
  -> `theory::minorThirdOnly` :440 (src/theory/scales_chords.cpp:45); remark `keyApproxDetail` src/export/package.cpp:1327,
  line "midi_key_approximated: ..." :1384.
- CLI `midigenesis export --dir` (bundle): main.cpp:3840 -> `cmdExport` -> package: MIDI via `compositionToSmf` package.cpp:1540;
  score.musicxml key `fifthsFor` package.cpp:238-249 (`minorThirdOnly` :245, church modes kept); score.abc
  src/export/notation_text.cpp:68-72.
- Import (read back): smf.cpp:948 (mg:key text matched under the new and the before-MG-4194 signature, `v3KeySignatureBefore4194` :447).
- MG Chart declared key: shares `appendKeySignature` smf.cpp:649.

Gate tests (tier_gate, Passed in gate 2): core.mg4194.key_signature (tests/core_standalone/mg4194_key_signature_check.cpp),
cli.mg4194.key_signature (tests/cmake/mg4194_key_signature_cli.cmake, the real `midigenesis`).

| Req | Entry point and caller chain (file:line) | Reached | Gate test (labels) | Gate result | User-visible promise | Promise tested by | Gap |
|-----|------|-----|-----|-----|-----|-----|-----|
| FR-001 | midi-export chain; smf.cpp:440 | yes | core.mg4194.key_signature `rule()` (276 keys, PF-1 :136 exactly five scales); cli.mg4194.key_signature (FF 59 02 00 01, PF-1 FF 59 02 03 00 refused) (tier_gate) | Passed | the file's key signature | both | - |
| FR-002 | smf.cpp:428-445 (major of root otherwise) | yes | core `rule()` (in_sen, chromatic, octatonic_hw among the 276) | Passed | n/a | n/a | - |
| FR-003 | `v3KeySignature` mode offsets, smf.cpp:428-439 | yes | core `rule()` mode branch | Passed | n/a | n/a | - |
| FR-004 | package.cpp:1327, :1384 | yes | core `remark()`; cli (stderr "key A <scale> at bar 1 written as a minor key signature (A minor, no sharps or flats)") | Passed | "midi_key_approximated: key A minor_pentatonic at bar 1 written as a minor key signature (A minor, no sharps or flats); ..." | cli.mg4194.key_signature, core `remark()` | - |
| FR-005 | only the FF 59 choice changes | yes | core `rule()` part tracks equal those of the C major song (PF-2 :137); cli part track equals the A minor song's (PF-2) | Passed | n/a | n/a | - |
| FR-006 | import smf.cpp:948, :447 | yes | core `oldFile()` (three sharps + mg:key reads back; PF-3 without the text A major); cli second midi-export of the written .mid names the key | Passed | "key A minor_pentatonic" on the re-export | cli | - |
| FR-007 | `legacyKeySignature` for V1/V2, smf.cpp:651 | yes | core `rule()` V1/V2 equal the rule before | Passed | n/a | n/a | - |
| FR-008 | research.md R3 (search: no fixture, golden or preset uses the five scales) | n/a (process) | n/a | n/a | n/a | n/a | - |
| FR-009 | bundle chain: package.cpp:238-249, notation_text.cpp:68-72 | yes | core `score()` 276 keys (PF-4 :180); cli bundle: full_composition.mid, score.musicxml `<fifths>0</fifths><mode>minor</mode>`, score.abc K:Am | Passed | the score's key | both | - |
| SC-001 | as FR-001 | yes | cli.mg4194.key_signature | Passed | as FR-004 | cli | - |
| SC-002 | as FR-001..003 | yes | core `rule()` (keys == 276) | Passed | n/a | n/a | - |
| SC-003 | as FR-005 | yes | core `rule()` | Passed | n/a | n/a | - |
| SC-004 | as FR-006 | yes | core `oldFile()` | Passed | n/a | n/a | - |
| SC-005 | research.md R3; no golden in the gated tree changed for the five scales | n/a (process) | the gate's golden tests passed unchanged | Passed | n/a | n/a | - |
| SC-006 | as FR-009 | yes | core `score()`; cli bundle check | Passed | n/a | n/a | - |

## Gaps
None. Note (not a gap of the code): every box of tasks.md is still open; the gate run above is the evidence those boxes
waited for, and ticking them is the batch reader's or lead's step, not this reader's.
