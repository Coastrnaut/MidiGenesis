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
