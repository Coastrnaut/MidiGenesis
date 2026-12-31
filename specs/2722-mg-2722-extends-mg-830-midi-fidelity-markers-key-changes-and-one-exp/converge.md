# Converge MG-2722
Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-05 (outside converge, decision 446, dialogue A, A3; 5b)
Outcome: gaps
Reader: outside converge reader, batch 05

Entry points. CLI `midigenesis validate <file.mid>`: src/cli/main.cpp:3837 -> :944 cmdValidate -> :955 `midi::openSong`
-> src/midi/song_open.cpp:166 openSong -> :183 `smfToComposition` -> src/midi/smf.cpp:1080-1084 (import.duplicate_note)
and :1211-1227 (import.key_untrusted) -> printed by main.cpp:961-965 as "warning [<code>] <message>". Studio File > Import
MIDI: src/gui/mainwindow.cpp:960 importMidiFileCommand -> :2619 -> :2793 importMidiFile (openSong) -> :2865 status line
counts the warnings ("Imported %1: %2 tracks, %3 notes, %4 import warnings."), and the report is kept with the song
(:2861 replaceSong with the ImportReport). Gate tests: backlog.r8_449.ac03 (#676), ac04 (#677), ac05 (#678), ac06 (#679)
and export.smf_contract (#3567) are tier_gate in ctest-fc64-names.tsv and Passed in test-product.log; backlog.r8_449.*
run tests/core_standalone/mg2722_import_trust_check.cpp (tests/core/CMakeLists.txt:3120-3128).

| ID | Entry-point caller (file:line chain) | Gate test (labels, result) | User-facing promise text (checked by) | Gap |
|----|----|----|----|----|
| FR-001 | validate / Import MIDI chain above -> smf.cpp:1080-1084 (warning only; the note is still pushed, :1084) | backlog.r8_449.ac05 (tier_gate, Passed; 2 duplicates, notes unchanged, other-channel and restrike-after-off negatives, test :160-175); export.smf_contract (Passed; t4, t5, g14_plain, g14_running expect "warning import.duplicate_note tick 100") | "pitch N struck again on channel C while it still sounds": code, track, tick and value checked; the message wording is checked by no test | none |
| FR-002 | same chain -> smf.cpp:1212-1227 (only when keyDeclared, C major, no mg:key text, >=16 non-drum onsets, share <70%; key kept) | backlog.r8_449.ac05 (Passed; 42% positive, C major, mg:key, 15 notes, no signature and drums negatives, test :134-157) | "the C major key signature at tick 0 fits only N% of the note onsets; a DAW may have written it by default": value "42" checked, wording checked by no test | none |
| FR-003 | export unchanged; import adds only the two warnings | export.smf_contract (Passed; goldens unchanged, four import expectations gain the warning line), oracle compared without it | - | none |
| FR-004 ac03 | CLI `midigenesis midi-export`: main.cpp:3843 -> :3160 cmdMidiExport -> :3210 exportProductionMidi -> :3217 printMidiExportReport (MG-830 report with the key approximation line) | backlog.r8_449.ac03 (Passed; D dorian approximated, D major contrast) | "midi_key_approximated: ..." checked by backlog.r8_449.ac03 (test :233-242) | none |
| FR-004 ac04 | `midigenesis_ws studio export` with ai_provenance true: src/cli/studio/studio_album_export.cpp:215 cmdExport -> :224 aiRequested -> :285 aiProvenanceMark -> :383 opt.aiProvenance -> :393 exportBundle | backlog.r8_449.ac04 (Passed; marked and unmarked bundles) | - | none |
| FR-004 ac06 | CLI `midigenesis export --plan-marks`: main.cpp:3840 -> :1411 cmdExport -> :1425 bo.planMarks -> :1252 exportBundle; read back by any import (smf.cpp:1210 readPlanMarks) | backlog.r8_449.ac06 (Passed; plan on/off contrast) | - | none |
| FR-004 ac01/ac02 | not built here (spec: moved to the split) | not registered | - | split (see SC-003) |
| FR-005 | core only (smf.cpp in mg_core); fixtures planted in the test | backlog.r8_449.ac03..ac06 (Passed) | - | none |
| SC-001 | as FR-001/FR-002 | backlog.r8_449.ac05 (Passed): 2 positives (the E major tune; duplicate fixture) and 5 negatives for the key, 2 duplicates counted | - | none |
| SC-002 | as FR-003 | export.smf_contract (Passed) | - | none |
| SC-003 | spec Notes "proposed split (part 2 of 2, new ids for the lead to allocate)" name four items (lock guard by event identity, unresolved matches in the merge report, AI mark on production song.mid, every MIDI export surface compared) but give no proposed id; the ledger acceptance of MG-2722 still lists AC1/AC2 (tests backlog.r8_449.ac01/ac02) and AC-2 with no successor id | not testable | - | partial: no new id named for the split items |

## Gaps
1. SC-003: the four split items (ledger AC1 test backlog.r8_449.ac01, AC2 test ac02, the production song.mid AI mark of
   AC4, and ledger AC-2 "every MIDI export surface") are named in spec Notes but no new id is proposed or allocated for
   any of them, and MG-2722's own ledger acceptance still lists them. Recording MG-2722 as pass needs either the ids
   allocated (with the acceptance narrowed by a wording note) or the items built.
Since 2026-12-31 three items have ids: MG-5380, MG-5381 and MG-5382. The fourth, the AI mark on the production export, isn't built (the command
refuses `--ai-provenance` there) and gets a new id; its row is written and not yet allocated (spec Notes). The ledger acceptance is narrowed to ac03
to ac06. The gap closes with that id.
Minor, not counted: the wording of the two new warnings is not checked by any test (codes, tick, track and value are).
