# MG-333 Legacy import: research note

Feature: import v1 `.mgproj`, MIDI, MGL plans and MG-122 recovery journals into a new song workspace. Spec:
specs/333-mg-333-legacy-import/. Decision context: ADR R3-0001 (imports create new revisions; originals never
overwritten).

| Source | Claim used (paraphrase) | Decision | Test |
|---|---|---|---|
| S592 RFC 6901 JSON Pointer, sections 3-4 | Paths are slash-separated reference tokens with `~0`/`~1` escaping; array tokens are decimal indices | Every project field the v1 score model does not read is reported by its JSON Pointer path | tests/core_standalone/workspace_legacy_import_check.cpp checkDroppedPaths, checkProjectUnknownFieldsAndCorruption |

Internal evidence used as oracles (no external source): the legacy readers themselves (`loadProject`, `readSmf` +
`smfToComposition` with its ImportReport counters, `mgl::parseAny` + `mgl::compile`, `RecoveryJournal::recoverLatest`).
Equality of the workspace score content hash with the hash of the legacy-read score is the roundtrip criterion.

Limits: a key the serializer omits only because it holds a default value would be reported as dropped although its
value is preserved (the v1 serializer writes every field, so canonical files are unaffected). MIDI content beyond the
importer's counters (for example controller detail the importer folds) is reported only as the importer's warnings.
No claim about files written by other applications beyond the fixtures.

Untested path (converge note): the cleanup after a failure that happens once the target workspace was created (store or
service error during the import commit) has no fault-injection test; source-level failures are all detected before the
target is touched and are tested.
