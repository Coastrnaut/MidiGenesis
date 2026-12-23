# Converge: MG-4194 (fix/export-key-muted, written 2026-12-23, not yet built or run)

Outcome: converged on the written code; no task appended. Updated 2026-12-23 after the independent reading (the score,
T011-T013). Open: T001-T008 and T011-T012 stay unticked until the combined drop has built and passed them; T009 (the run
from the drop and the list of changed files), T010 and T013 (red with the planted patch). Checklists midi-key.md (16)
and requirements.md (16) are open for the reviewer.

What changes for a person: songs exported in minor_pentatonic, blues, hungarian_minor, hirajoshi or octatonic_wh (song
key, key change or MG Chart declared key) get a different key signature; their notes do not change. AC-1 waits for the
lead's ledger amendment (church modes keep their parent signature), see spec.md.

| Item | Where it is met | Test (planted fault) |
|---|---|---|
| FR-001 minor third only: root's minor signature; major third: root's major | src/midi/smf.cpp:391 minorThirdOnly, :417 | core.mg4194.key_signature rule() (PF-1: the rule before fails on exactly the five scales, :133) |
| FR-002 neither or both thirds: major | src/midi/smf.cpp:418 | rule() (chromatic, octatonic_hw, in_sen among the 276 keys) |
| FR-003 church modes keep F3-03 | src/midi/smf.cpp v3KeySignature offsets (unchanged) | rule() expected() mode branch |
| FR-004 remark names the written key; mg:key text kept | src/export/package.cpp keyApproxDetail (unchanged; reads the new fields) | remark() exact lines for A minor_pentatonic and A blues; cli.mg4194.key_signature (stderr, key text bytes) |
| FR-005 no other event changes | only the FF 59 choice changed | rule() part tracks equal those of the C major song for all 276 keys (PF-2 a moved note, :134) |
| FR-006 old and new files read back | src/midi/smf.cpp:424 v3KeySignatureBefore4194, :863 two queues, used texts skipped | oldFile() (PF-3 without the text: A major, :200); cli.mg4194.key_signature second midi-export |
| FR-007 versions 1 and 2 unchanged | legacyKeySignature (unchanged) | rule() V1/V2 signatures equal the rule before |
| FR-008 changed files listed, recorded-run goldens untouched | research.md R3 (search at f3f04ea67e: none) | T009 from the drop (open) |
| FR-009 score.musicxml by the same rule, church modes as before | src/export/package.cpp:238-246 fifthsFor with theory::minorThirdOnly (include/midigenesis/theory/theory.h, src/theory/scales_chords.cpp); also src/midi/smf.cpp:410 and src/export/notation_text.cpp | core score() over 276 keys (PF-4 :180); cli.mg4194.key_signature bundle: full_composition.mid, score.musicxml, score.abc (PF-4 old score refused); planted patch planted-4194-score-four-names.patch |
| SC-001 A minor_pentatonic, A blues: 0, minor | as FR-001 | cli.mg4194.key_signature (FF 59 02 00 01; PF-1 FF 59 02 03 00 refused) |
| SC-002 276 keys follow the rule | as FR-001..003 | rule() keys == 276 |
| SC-003 notes identical | as FR-005 | rule() |
| SC-004 old file reads back | as FR-006 | oldFile() |
| SC-005 no recorded-run golden changes | research.md R3 | T009 (open) |
| SC-006 the score for 276 keys; one bundle names one key | as FR-009 | score(); cli bundle check |
| AC-1 rule for each scale, remark names it [planted: the present choice] | as FR-001..004, FR-009 | rule() PF-1, score() PF-4, remark(), cli PF-1 and PF-4 |
| AC-2 no note changes | as FR-005 | rule() PF-2; cli.mg4194.key_signature: song.mid's part track equals the one of the A minor song (PF-2, planted-4194-notes-moved) |
| AC-3 changed files listed; recorded-run goldens untouched | research.md R3 | T009 (open) |
| Edge: key changes, MG Chart declared key | appendKeySignature (shared) | changesAndChart(): E hirajoshi at bar 2 is 1 sharp, minor; appendKeySignature bytes 00 01 |

## Regex

`^core\.mg4194\.|^cli\.mg4194\.|^core\.midi_|^cli\.midi_export|^cli\.export|^core\.musicxml|^core\.smf_modal_key_signature$|^export\.musicxml_xsd$|^backlog\.cap_0173\.ac03_|^backlog\.cap_0220\.ac04_|^backlog\.cap_0174\.ac02_|^backlog\.cap_0500b\.ac01_|^governance\.r6_test_honesty$|^docs\.jargon_check$|^docs\.soundfont_limits`

Other writers that still differ (church modes in the score, unknown scale names): research.md R4.

A new configure is needed (two new tests in tests/core/CMakeLists.txt and tests/generators/CMakeLists.txt).
