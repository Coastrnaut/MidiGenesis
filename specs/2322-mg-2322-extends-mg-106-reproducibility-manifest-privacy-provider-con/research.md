# Research: MG-2322

## R1 Declared versus assumed
- Decision: declared = a `CapabilityHints` field that is set (from `hintsFromMetadata(ModelMetadata)`: context tokens,
  max output tokens, tool use, structured output, reasoning, effort levels), source "model metadata". Assumed = the
  value of the adapter's `ProviderCapabilities` for the provider kind (src/ai/provider/provider.cpp:19-40: local
  compatible and Claude both set toolUse, structuredOutput, systemPrompt true), source "provider kind default".
  Offline = declared "none" for every fact. `maxOutputTokens == 0` in the adapter values means unknown, not assumed 0.
- Rationale: provider.h itself says the declared capabilities are "declared, not probed" and the same for every model of
  the kind; for a specific model they are an assumption.
- Alternatives: treat adapter values as declared (hides the difference AC-1 asks for, rejected).

## R2 Observed
- Decision: from real, completed records only. ai::AuditRecord: completed = `responseHash` non-empty and
  `failureCode` empty; ws::ProviderAuditRecord: `outcome == AuditOutcome::Completed`. Tool use observed when `tools` is
  non-empty and the normalized stop reason is `tool_use`; structured output observed when `schemaHash` is non-empty;
  served model observed when the model was reported (`modelReported`; workspace rows: `model` non-empty) with that id,
  and the requested id shown when `requestedModel` differs. Count per fact. `mock == true` records are counted only as
  `mock_calls`.
- Amendment (implement, 2026-12-22, slot 2): the stored schema hash is never empty (it hashes `{output_schema, tools}`
  even when both are absent), so "schemaHash non-empty" would observe structured output on every call. A structure
  counts as requested only on a call that offered no tools and whose schema hash differs from the hash of a request
  with no output schema and no tools. With tools offered the record cannot tell (the tool schemas are not stored), so
  structured output is not observed from that call; observations are positive only, so this can only leave a fact
  assumed, never claim it.
- Rationale: these fields already exist in both record types; nothing new is stored.
- Alternatives: a probe request (forbidden: no probe is ever sent, `capabilityProbe` is always not_probed).

## R3 Conflict
- Decision: `conflict` when the declared (else assumed) value is false and the fact is observed true; the entry keeps
  `value` = observed true and `expected` = the declared or assumed value with its basis.
- Rationale: observations are positive only (Clarifications).

## R4 Where the manifest's observations come from
- Decision: `recordedPlanOf` reads, in one read transaction of `service.store()`, `providerAudit(planOrigin->auditId)`;
  if found, `providerAuditForSession(row.sessionLabel)` filtered to seq <= auditId and the same provider name and model.
  The adapter values come from `providerKind` of the row (`providerKindName` strings offline | local-compatible |
  claude | mock). No hints are available per row, so manifests show assumed or observed, never declared; the record
  says `hints: "not recorded"`. A missing row (older workspace, pruned) leaves `support` unset (old route).
- Rationale: the plan origin's audit id is the only stored link from a song to its calls (MG-1236/MG-3832).

## R5 Binary-level reproduction (AC-2)
- Decision: reference, do not duplicate. MG-1012 (cmake/repro_manifest.cmake) and MG-3064 (cmake/repro_policy.cmake,
  the manual workflow_dispatch job in .github/workflows/windows-ci.yml) already specify and run two clean Release
  builds and compare their manifests. This feature documents the two levels in docs/cli/README.md and asserts the
  song-level command's exit codes.
- Rationale: MG-3064 AC-2 keeps the binary comparison a manual CI job, never in CTest; a second job would contradict it.

## R6 Exit codes of `midigenesis reproduce` (src/cli/main.cpp:1491-1503)
- readText failure → 3; JSON parse failure → 4; `checkBundleFiles` failure (`bundle.changed`) → 4; otherwise prints
  "identical: ..." and 0, or "not reproduced: ..." and 5 (MIDI differs, nondeterministic engines, missing assets, no
  request). The test copies the `cli_bundle` fixture folder (from `cli.export`) into its own work folder before
  changing anything; changing the MIDI hash also rewrites the bundle's manifest.json entry for generation_settings.json
  so `checkBundleFiles` passes and the "not reproduced" path is reached.
