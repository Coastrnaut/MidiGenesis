# Implementation Plan: MG-1290 Rights answer record apart from send consent

**Branch**: `feat/spec-ahead-3` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Add a third record list `rights_answers` to the per-user consent store (include/midigenesis/workspace/consent_store.h,
src/workspace/consent_store.cpp), bound like song grants to the song's project id and consent anchor plus its import
source. `serialize` (consent_store.cpp:107) writes the list only when it is not empty, so older files keep their bytes.
The studio CLI gains `studio consent rights` (record or clear) beside `consent record` (studio_provider.cpp:593, rows
883-900) and `consent show` (line 561) gains a `rights` block apart from `consents` and `provider_grants`. The import
source is read from the song head by `ai::sendrights::materialOf` (src/ai/consent/send_rights.cpp:11), never from a flag.
The Qt facade (include/midigenesis/qt/consent.h) gains read/record calls; the AI verbs
panel (src/gui/ai_verb_panel.cpp, `confirmSend`), which already asks the question of MG-3449, keeps the answer through a
recorder that the studio shell (src/gui/studio_shell.cpp) connects to that facade.

## Technical Context

**Language**: C++20. **Libraries**: mg_core (workspace store, Qt-free, no network), mg_studio_cli, mg_qt (facade),
mg_gui. **Storage**: consent-store.json (schema mg.consent.store/1, unchanged id; the new list is optional).
**Testing**: new `tests/cli/studio/consent/rights_answer_check.cpp` registered in tests/cli/studio/consent/consent.cmake
beside `cli.r6_consent_single_store` (same Qt-build guard and scratch-store pattern, lines 4-10); `backlog.r8_257.ac01`
(MG-2530) and `cli.r6_consent_single_store` unchanged; a parity script `consent-rights.jsonl` for the new seam command in
tests/cli/studio/parity/scripts/scripts.json (refusal path exit 7 `studio.rights.not_imported`: the seed song is not imported) for `cli.r6_parity_execute`; `governance.interface_index` for the new command.
**Constraints**: offline; store with planted paths (`MIDIGENESIS_CONSENT_STORE` set to a temp file); no credentials.

## Constitution Check

Qt-free core (store stays in mg_core; the CLI reads the source, so workspace does not link ai): PASS. Offline, consent
before any call unchanged, no silent fallback: PASS. Stored projects and old store files unchanged: PASS. No registry
rows: PASS. Post-design: PASS.

## Design

- `struct RightsAnswer {project, anchor, origin, answer ("yes"|"no"), statement (kConsentRightsStatement), actor,
  recordedAt}`; `ConsentSnapshot::rightsAnswers`.
- `load`: reads `rights_answers` when present (an array; a malformed entry is skipped as grants are); absent = empty.
- `serialize`: writes `rights_answers` (sorted by project, anchor, origin) only when not empty.
- `recordRightsAnswer(store, song, origin, yes, actor, at)`: refuses empty origin (`ws.consent.not_imported`); the answer
  is a yes/no value, so there is no third one to refuse; makes the anchor like `recordSongConsent`; replaces the one
  record for project, anchor and origin; touches no grant.
- `clearRightsAnswer(store, song, origin)` and `findRightsAnswer(store, song, origin)` (no anchor: nullopt, nothing
  written).
- `revokeAll` (consent_store.cpp:329) and `revokeProvider` keep `rightsAnswers` as they are.
- CLI `studio consent rights (--answer yes|no | --clear) [--dry-run] --json`: origin from `materialOf(head)`; own
  material: `studio.rights.not_imported`, exit 7 (an exact entry in the studio_core.cpp code table, so it
  is never read as `studio.consent.*`, exit 8, missing send consent); result `{outcome: recorded|cleared, origin, answer, statement,
  actor: cli, recorded_at}`.
- `consent show` adds `rights: {imported: bool, origin, answer: "yes"|"no"|"not_answered"|null (own material),
  statement, actor, recorded_at, note}`; `note` = "A rights answer is not permission to send; send consent is listed
  under consents and provider_grants." The `consents` and `provider_grants` entries are unchanged.
- Qt facade: `ConsentStore::rightsAnswer(song, origin)` and `recordRightsAnswer(song, origin, answer)` forwarding to the
  core calls.
- Window: `AiVerbPanel::setRightsRecorder`; `confirmSend` records the answer before the No branch and before the send;
  a failed record sends nothing. The question text gains one sentence that says the answer is kept (only with a
  recorder). The new-song window has no recorder: its song is made there and never imported.

## Project Structure

```text
include/midigenesis/workspace/consent_store.h, src/workspace/consent_store.cpp
src/cli/studio/studio_provider.cpp (cmdConsentRights, cmdConsentShow, rows)
include/midigenesis/qt/consent.h, src/qt/consent.cpp (facade calls)
tests/cli/studio/consent/rights_answer_check.cpp, tests/cli/studio/consent/consent.cmake
tests/cli/studio/parity/scripts/consent-rights.jsonl, scripts.json
tests/resources/generated/reference/interfaces/interface-index.json (regenerated)
src/gui/ai_verb_panel.h/.cpp, src/gui/studio_shell.cpp (the answer to the send question is kept)
tests/gui/test_send_rights.cpp (theAnswerIsKeptApartFromSendConsent)
```

## Complexity Tracking

An older build that rewrites the store drops `rights_answers` (it keeps only the lists it knows). Recorded as a known
limit; no schema bump, so older builds still read every grant.
