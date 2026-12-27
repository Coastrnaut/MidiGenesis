# Converge (first look by the group-2 builder; the converge that counts is the lead's named reader, 5b)

Date 2026-12-24. Commit: the group-2 branch after 79590acdb1 (feat/group-2-song-folder). Outcome: first look; code
clean; one test gap (ac01 does not see the original fault).

Entry points: `midigenesis_studio_core studio consent record --project DIR --scope mock --i-agree` and `studio consent
show` (src/cli/studio/studio_provider.cpp:817 cmdConsentRecord, :830 ConsentStoreFile, :831 recordSongConsent; :771
cmdConsentShow; :186 consentRecord, the consent check before a send), the studio window (src/qt/consent.cpp:59) ->
src/workspace/consent_store.cpp:256 load (MG-4201 retry :262-270, refusal :271, damaged :277), :290 update (lock :296-297,
read :298, replace with retry :316-322).

| Item | Code | Registered test (`ctest -N`, labels) |
|---|---|---|
| FR-001 every read retried within the lock wait | consent_store.cpp:262-270 | backlog.mg4201.ac02_held_open_read (tier_gate) |
| FR-002 still unopenable after the wait: ws.consent.store_io | consent_store.cpp:271 | backlog.mg4201.ac03_unreadable_refused (tier_gate) |
| FR-003 damaged store refused at once | consent_store.cpp:277 | backlog.mg4201.ac03_unreadable_refused |
| FR-004 lock, read, change, replace; nothing lost | consent_store.cpp:296-322 | backlog.mg4201.ac04_no_consent_lost (tier_gate); backlog.mg4201.ac01_programs_share_one_store (tier_gate, RUN_SERIAL) |
| FR-005 nothing else changes | | backlog.r8_257.ac01, cli.consent_place, cli.r6_consent_single_store (tier_gate) |
| FR-006 the many-writers run repeatable in CTest | tests/cli/studio/consent/consent.cmake:12-15 | backlog.mg4201.ac01_programs_share_one_store |
| SC-001 0 of 96 runs fail | | ac01 (12 rounds of 8) |
| SC-002 a short hold is read | | ac02 |
| SC-003 a long hold refused after the wait; damaged at once | | ac03 |
| SC-004 every recorded consent is in the store | | ac01 |

Plants (spec-handover/MG-4201-plants-run-2026-12-24/):
- planted-4201-single-attempt.patch (load opens once): ac02 and ac03 red; ac01 and ac04 green. So ac01 does not show the
  original fault (12 rounds of 8 passed with a single attempt); the fault shows in ac02, which holds the file open on purpose.
- planted-4201-g2-no-lock.patch (writers take no lock): ac01 and ac04 red, ac02 and ac03 green; this is the fault ac01's
  "every consent in the store" (SC-004) catches.

Acceptance (research template):

```
PATH   command: midigenesis_studio_core studio consent record --project SONG --scope mock --i-agree (8 programs at once)
INPUT  8 songs, one shared per-user consent store, 12 rounds
SEES   each program exit 0 and "recorded"; none refused with ws.consent.store_io
STORED the store holds every recorded consent (8 x 12)
KILL   n/a in this feature (the replace is a rename of a whole new copy; MG-896)
NOT    a store held open for longer than the wait: ws.consent.store_io after the wait, nothing written
TEST   backlog.mg4201.ac01_programs_share_one_store (gate tier) starts 8 processes of mg_qt_tests that run the studio command
       in process (runStudio), not the released midigenesis_studio_core: a gap against rule 1 of the template
```
