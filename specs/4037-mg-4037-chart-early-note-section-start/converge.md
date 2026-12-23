# Converge: MG-4037 (speckit-converge, 2026-12-22, after the tests of 3082541495)

Outcome: converged; tasks.md unchanged (no Convergence phase). Checked 7 FR, 4 SC, 4 acceptance scenarios, the plan's
touch-points and constitution I-VII.

| Item | Met by (code / test) | Evidence | Gap |
|------|----------------------|----------|-----|
| FR-001 | src/mgl/chart_expand.cpp:552-553 (bar 1 for an early note); :34-35, :361, :386 (`early`, `pattern`) | chart.early_note `later`: table rows equal the late=0 twin, bar 1 used with one note per bar; F1 fails it | none |
| FR-002 | Placed.at kept as the pushed time | `later`: 4 notes 24 ticks early, one in section 1 | none |
| FR-003 | chart_expand.cpp:554-556 remark; chart_codes.cpp `chart.note.early_start` (note); note() clamp to 0 | `first`: start 0, one note-level remark naming section, lane, late; F3 fails it; songs 1012 and 508 give it | none |
| FR-004 | chart_expand.cpp:558-561 StopIteration naming lane, pattern, section, tick, bars 1..N; :455 (a negative `later` keeps the parent's push) | `outside`: layer `later=-1` copies refused with lane SYNB, pattern, section, tick -120; `later=1` copy builds; F2 fails it | none |
| FR-005 | early is 0 for every note without a negative late; `written()` and the bar rule act only before the section start | chart.early_note_fixtures_identical: 240/240 exports identical (exit, MIDI sha, stderr sha) to 9a930de72b | none |
| FR-006 | SMF writer same-pitch trim (unchanged) | `later`: soundingClean over every pitch of the SMF | none |
| FR-007 | chart_expand.cpp:410, :414-416 (derive window), mute check by written time; writer and bend code unchanged | `neighbours`: markers, lane events, mute from bar 1, extract + write (TAKE preserve with the early note as a locked boundary note) gives the same notes around section 2; 22/22 chart and chart CLI tests pass | bends with an early note: by reading only (writeBends pairs written and real starts as for any loose note) |
| SC-001 | as FR-001..003 | `later`, `first`; the old binary refused both charts (research.md) | none |
| SC-002 | as FR-005 | 0 differences | none |
| SC-003 | as FR-004 | `outside` | none |
| SC-004 | research.md planted faults | F1, F2, F3 each fail chart.early_note; reverted, clean run passes | none |
| US1 AC1, AC2 | `later` | as FR-001, FR-006 | none |
| US2 AC1 | `first` | as FR-003 | none |
| US3 AC1 | `outside` | as FR-004 | none |
| Constitution II, IV | no network, no randomness change; MIDI read back and checked | as above | none |
