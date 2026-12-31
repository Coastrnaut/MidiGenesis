# Converge: MG-4137 (read by hand, 2026-12-22; not yet built or run, the combined build comes later)

Code at fix/check-faults. "Assertion" is the check that proves the line; the planted fault is the wrong answer the
assertion must refuse.

| Item | Code line | Assertion read | Planted fault caught by |
|---|---|---|---|
| FR-001 names read in the key in force | src/mgl/harmony.cpp:296 `readCadence(prev, last, keyAt(doc, h, bar))`; :192 readCadence; src/theory/harmony.cpp:115 romanOfChord | check ac02 (9 right goals incl. MODULATE, minor leading tone, slash chord, mixed spelling) | ac02 :151-152 starting key gives a half cadence |
| FR-002 same finding, warning for names | src/mgl/harmony.cpp:302-306 (one message via cadencePairText :188, warning if a name) | ac01 sameFinding (code, message after chord swap, hint, path, severity); cli script AC-1 message compare | ac01 :118 numeral-only rule gives no finding |
| FR-003 "as planned" only when goal met | src/mgl/direction_effects.cpp:309 | ac01/ac03 namesGoal (no "as planned", confirmed false) | ac01 :124, ac03 :180 today's heard-only confirmation |
| FR-004 unreadable named, no refusal | harmony.cpp:297 `if (!reading.checked) continue`; direction_effects.cpp:301-302 | ac03 (Bb in C major, no key), cli AC-3 | ac03 :180 |
| FR-005 notes unchanged | only evidence change: src/mgl/compiler.cpp:1531 planKey (not read by any engine) | ac04 compiles the 21 committed plans | ac04 planted moved goal gets the finding |
| FR-006 numerals unchanged | src/theory/harmony.cpp:105 rule moved unchanged, string overload delegates; harmony.cpp:306 else-branch error | ac01 numeral finding is an error with today's wording; ac02 readCadence = classifyCadence(string) | - |
| FR-007 wording and JSON | direction_effects.cpp text `: goal missed|not checked (<reason>)`, :456 `goal`, `goal_reason` | namesGoal text and JSON; cli AC-3 JSON regexes | cli planted "as planned" line refused |
| FR-008 no chord before it | direction_effects.cpp: `!e.approach` -> "no chord before it in its section" | ac03 third case (goal AT BAR 1) | ac03 :180 |
| SC-001 / AC-1 | as FR-002 + effects lists the finding direction_effects.cpp:360 | ac01 (3 pairs), cli AC-1 | ac01 :118, :124; cli planted |
| SC-002 / AC-2 | as FR-001 | ac02, cli AC-2 (4 plans, JSON goal met) | ac02 :151-152 |
| SC-003 / AC-3 | as FR-004/FR-008 | ac03 (3 cases), cli AC-3 | ac03 :180, cli planted |
| SC-004 / AC-4 | as FR-005 | ac04: 21 plans: 19 compile with 0 cadence findings; the 2 format fixtures keep their numeral half-cadence finding (iv -> V7/V) and exit 5, as before | ac04 planted |

Old expectation changed: tests/unit/test_mgl_harmony.cpp cadenceGoals (MG-152 said names are "not checked"); coverage
text src/mgl/coverage.cpp:85 and its generated matrix.

AC-4 base side recorded: tests/fixtures/mgl/mg4137/base-hashes.tsv, made with the gated fb5dd0b012 programs
(MidiGenesis-tmp/studio-fb5dd0b012, `mgl compile <plan> --seed 3`): 19 compile, the two format fixtures are refused there
by a numeral mismatch (iv -> V7/V under HALF) and stay refused. cli.mg4137_cadence_names compares exit and MIDI sha256
for all 21; ac04 expects exactly those two numeral findings and 19 compiles. Run waits for the combined build.
Registry: `mgl.harm.cadence_mismatch` row stays severity error (its census seed uses numerals); the named form warns.

## 2026-12-30, today's lines and the run

Commit read: b40115a3d4, by an agent that built none of this feature. Log: gate MG-1807 run 20261230T071838Z at 28eb1d3d34, test-product.log: cli.mg4137_cadence_names,
mgl.mg4137_cadence_names.ac01 to ac04, core.mgl_tension_cadence and test_mgl_harmony Passed. "Not yet built or run" above no longer holds.

| Item | Code today | Assertion today |
|---|---|---|
| FR-001 | src/mgl/harmony.cpp:192 readCadence, :296 with keyAt(goal bar); src/theory/harmony.cpp:115 romanOfChord | mg4137_cadence_names_check.cpp:130 ac02, planted :144; CLI AC-2 |
| FR-002 | src/mgl/harmony.cpp:299-307: one message (cadencePairText :188), `named` gives a warning, else an error | ac01 :93, planted :114; CLI AC-1 compares the two messages |
| FR-003 | src/mgl/direction_effects.cpp:316 `confirmed` needs goal "met"; text :397 | ac01 planted :119, ac03 planted :175; CLI AC-1 and AC-3 planted |
| FR-004 | src/mgl/harmony.cpp:297 skips an unread chord; direction_effects.cpp:309 reason | ac03 :160; CLI AC-3 |
| FR-005 | src/mgl/compiler.cpp:1704 planKey, only read by effects | CLI AC-4: exit and MIDI hash of 21 plans |
| FR-006 | src/theory/harmony.cpp:99 hands over to :105; src/mgl/harmony.cpp:306 keeps the error | ac01, ac02; test_mgl_harmony |
| FR-007 | direction_effects.cpp:398 text, :465 goal_reason | namesGoal in ac01 and ac03; CLI AC-3 JSON |
| FR-008 | direction_effects.cpp:305-306 | ac03, third case |
| SC-001 to SC-004 | as FR-002, FR-001, FR-004/008, FR-005 | ac01, ac02, ac03, ac04 and CLI AC-1 to AC-4 |

No gap found. The 8 checklist boxes that were open here have been judged and ticked since.

At 25f1369be9 (2026-12-30) the source files of this section's table are unchanged. The seven tests Passed again: gate MG-1807 run 20261230T185651Z,
C:/GIT/MidiGenesis-tmp/evidence-backup-g29/test-product.log, sha256 53407c28ef.
