# Research: MG-172 Provider settings

Official Anthropic documentation re-verified on **2026-11-30** (living document; re-verify at MG-181/MG-298).

| Page | URL | What was verified |
|---|---|---|
| API overview | https://platform.claude.com/docs/en/api/overview.md (accessed 2026-11-30) | Request header table: `anthropic-workspace-id` = "ID of the workspace the request runs in (for example, `wrkspc_01JwQvzr7rXLA5AGx3HKfFUJ`)"; required "with an API key that isn't scoped to a workspace", optional for other API keys; "A key created for a single workspace runs in that workspace when you omit the header"; not used with Workload Identity Federation tokens. Response header `anthropic-workspace-id` is "The `wrkspc_`-prefixed ID of the workspace". `Authorization: Bearer` primary, `x-api-key` legacy fallback, `anthropic-version` required (example `2026-10-21`). |

## R1 Workspace id format

- Decision: accept `wrkspc_` followed by 1..64 ASCII letters/digits; trim surrounding whitespace; reject
  everything else (`workspace.invalid`).
- Rationale: the docs give the prefix and a 26-character ULID-style example; a strict character class
  prevents header injection (CR/LF, `:`) and keeps the value loggable without escaping.
- Alternatives: exact 26-character ULID (rejected: the docs do not promise the length); free text
  (rejected: header-injection risk).

## R2 Where settings live

- Decision: per-user QSettings group `providers/` with `providers/version = 1`; keys never stored there
  (MG-169 Credential Manager only).
- Alternatives: project file (rejected: projects are shareable); JSON file next to the executable
  (rejected: per-machine, not per-user).

## R3 No built-in model id

- Decision: empty default model; a source-scan test forbids Claude model id literals in `src/` and
  `include/`. Model ids are free text validated by shape only, so new model generations need no code change.
- Alternatives: shipping a default model (rejected: hardcoded version, silent spend).

## R4 Secure migration

- Decision: see plan "Migration". Secrets are detected by key name and by the MG-169 `redactSecrets()`
  rule; moved only when valid and no key is stored (never overwrite a user's current key); always erased;
  report lists counts and key names, never values.
- Alternatives: refuse to start with a secret in settings (rejected: leaves the secret on disk).

## R5 Consent in the studio

- Decision: a replaceable `ConsentPrompter` (default: MG-171 `requestConsent` dialog) runs on the UI
  thread before the job; the job's consent check is a revocation counter captured at grant time, so a
  revocation during the job makes the next adapter check fail (`consent.required`) and nothing more is sent.
- Alternatives: calling the dialog from the worker thread (rejected: Qt widgets are UI-thread only).

## R6 Limits ranges

- Decision: max output tokens 1..64000, timeout 1..600 s, max requests per session 0..10000 (0 = no
  limit). Rationale: bounded, user-controlled; budgets/rates proper are MG-176. Defaults 1024 / 60 / 0.
