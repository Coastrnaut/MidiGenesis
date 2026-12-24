# Converge MG-4218
Date: 2026-12-24 · Commit: 8d6b3e0d23 · Batch: groups-1378-g7 (outside converge, decision 446, dialogue A, A3; 5b)
Outcome: gaps (1)
Reader: outside converge reader, groups-1378-g7. Re-read on 8d6b3e0d23: consentRecord (studio_provider.cpp:182-196), send refusal (:486-493),
record (:831) re-checked; grep over src/: findSongConsent/songGrant callers are only studio_provider.cpp:187, :831 and the facade
src/qt/consent.cpp:160-183 (no caller). The window's provider grants (consent.cpp:91-125 grantFor/grant) are per person and provider,
not per song (spec line 26), so a copied song carries no song consent in the window either. Tests: cli.consent_place,
cli.r6_consent_single_store, backlog.r8_170.ac01, cli.r6_parity_execute (tier_gate), governance.r6_cli_parity
(generated-staleness;tier_fast;tier_gate): all Passed in join-r1-product.log. The open finding is T019 (Phase 7); not appended again.
T018 (unticked) is in the code (consent_store.h:162 setSongFileStatusForTest; consent_single_store.cpp:601, :617).

Entry points (CLI, `midigenesis_ws`): `studio consent show` -> `src/cli/studio/studio_provider.cpp:775` `consentRecord` :182-196 ->
`ws::songPlaceOf` (`src/workspace/consent_store.cpp:417-437`) -> `ws::findSongConsent`; provider send (`studio provider send`, mock or replay)
-> :488 `consentRecord` -> :491-492 refusal `studio.consent.required`; another sending path -> :640; `studio consent record` -> :827-831
`recordSongConsent`; `place_file` :810. Window facade: `src/qt/consent.cpp:160` `songGrant`, :182 `songGrantInMemory`.
Gate tests (tier_gate, Passed in join-r1-product.log on 8d6b3e0d23; the # numbers are gate 2's): `cli.consent_place` #3421 (tests/cli/studio/consent/consent_place_check.cpp),
`cli.r6_consent_single_store` #3418 (tests/cli/studio/consent/consent_single_store.cpp, modes cross and place), `backlog.r8_170.ac01` #5050,
`governance.r6_cli_parity` #3499 (labels generated-staleness,tier_fast,tier_gate), `cli.r6_parity_execute` #3505.

| ID | Entry-point caller (file:line chain) | Gate test (labels, result) | User-facing promise text (checked by) | Gap |
|----|----|----|----|----|
| FR-001 | record :827-831 -> `recordSongConsent(..., place)`; `SongPlace` = SHA-256 of comparable path and of file identity (`consent_store.cpp:432-435`) | `cli.consent_place` (store holds no path text after every case, T009) (Passed) | - | - |
| FR-002 | `findSongConsent` (placed grant covers only its place) via :187 | `cli.consent_place` C1, C2, C4, C5, C6 (Passed) | - | - |
| FR-003 | `findSongConsent` note `moved`/`copy`; `consentNoteSentence` `consent_store.cpp:439-` | `cli.consent_place` (`expectNoConsent`: note per way, C6 moved) (Passed) | "this song was moved since the consent was given; consent again here" / "this song is a copy, a restored backup or an unpacked archive ..." (checked by `cli.consent_place` through `consentNoteSentence`) | - |
| FR-004 | show :775-782 (`note`, `note_text`); send :488-492 exit 8 | `cli.consent_place` (code 8, `studio.consent.required`, message holds the sentence; refused before the budget) (Passed) | "no consent is recorded for scope 'mock' (<sentence>)" (`cli.consent_place`) | - |
| FR-005 | `recordSongConsent` adds one grant per place; old placeless grant kept (T012) | `cli.consent_place` song H (planted first-build erase) and song U (Passed) | - | - |
| FR-006 | :187 `allowImport = !inv.dryRun && !readOnly` ties a placeless grant | `cli.consent_place` (old grant covers and gets its place; dry run writes none) (Passed) | - | - |
| FR-007 | file identity unchanged by writes; anchor kept | `cli.consent_place` (write and reopen; the writer `midigenesis_ws_mcp` ended mid-draft, then reopened) (Passed) | - | - |
| FR-008 | CLI: `songPlaceOf("")` -> empty place for a song in memory; window: `ConsentStore::songGrant` `src/qt/consent.cpp:160-171` (`ws.consent.place_required`), `songGrantInMemory` :182 — no caller in src/ besides the facade itself | `cli.r6_consent_single_store` mode cross (consent_single_store.cpp:394-398) (Passed) | `ws.consent.place_required` (checked by `cli.r6_consent_single_store`) | not reached: the window check is called only from the test; no studio window action calls `songGrant` |
| FR-009 | `songPlaceOf` error -> `consentStoreError` (:185) = no consent | `cli.r6_consent_single_store` mode place (Passed) | - | - |
| FR-010 | docs/cli/README.md:5224-5242 consent paragraph | by reading (no test reads the page) | the page text | - |
| FR-011 | `ws::oldSongConsentMayCover(scope)` in `findSongConsent` | `cli.r6_consent_single_store` mode place (rejects every scope but mock and replay) (Passed) | - | - |
| FR-012 | `platform::fileIdentity(path, &complete)` (Windows complete; POSIX statx / st_birthtimespec); `place_file` `unknown` :810 | `cli.r6_consent_single_store` mode place via `setSongFileIdentityForTest` (consent_single_store.cpp:567-594) (Passed); the POSIX half runs only on Linux/macOS CI, as SC-007 says | `"place_file": "unknown"` (consent_single_store.cpp:591) | - |
| FR-013 | `songPlaceOf` `consent_store.cpp:421-430` (`ws.consent.place` for any error other than not found, or no identity) -> show/send/record refuse `studio.consent.place` | `cli.r6_consent_single_store` mode place (consent_single_store.cpp:572-577, 601-623: show, send and record refused, store unchanged; missing file no error) (Passed) | "the song's database file cannot be read, so no consent can be shown for it" (code checked) | - |
| SC-001 | as FR-002/FR-003 | `cli.consent_place` (5 ways, originals kept for C1, C2, C4) (Passed) | - | - |
| SC-002 | as FR-004 | `cli.consent_place` (send refused, no reply) (Passed) | - | - |
| SC-003 | as FR-007 | `cli.consent_place` (Passed) | - | - |
| SC-004 | as FR-006 | `cli.consent_place` (grant written as the previous build wrote it) (Passed) | - | - |
| SC-005 | as FR-001 | `cli.consent_place` (Passed) | - | - |
| SC-006 | as FR-005 | `cli.consent_place` songs H and U (Passed) | - | - |
| SC-007 | as FR-011..013 | `cli.r6_consent_single_store` mode place (Passed) | - | - |

## Gaps
1. FR-008 (window part): `ConsentStore::songGrant` with its `ws.consent.place_required` refusal, and `songGrantInMemory`, have no caller
   in the product; only `cli.r6_consent_single_store` reaches them. Appended as T019 (Phase 7: Convergence). The CLI paths, which are
   the ones that check song consents today, are reached and tested.
Record note: tasks.md T018 is unticked; its code (`setSongFileStatusForTest`, `songPlaceOf` error branch) and tests are present and passed.
