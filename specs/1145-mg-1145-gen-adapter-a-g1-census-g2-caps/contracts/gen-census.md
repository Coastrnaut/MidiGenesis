# Contract: `real_validation gen-census` and the GEN request gate

## Command

```text
real_validation gen-census --out PATH [MG-1133 arm options: tool subset, --tool-turns N, form, prompt template]
                           [--tool-result-bytes N] [--model ID]
```

- Runs in process (`mgrv::run`) and through `mg_real_run gen-census`. Strict option row: any other option, including
  `--key-file`, `--share`, `--key-ring-ledger`, `--provider`, `--mock`, `--dry-run`, exits 2 with
  `real.unknown_option`. It is not a mode of `fullsong`.
- Never reads a key file, never builds a provider chain, never constructs a transport: every `TransportSpyCounts`
  field stays 0.
- Before anything is written: the quiet-window marker file `.claude/worktrees/build-tokens/quiet-window` exists in
  the main checkout (the parent of `git rev-parse --git-common-dir`) -> stderr
  `gen.quiet_window: <marker path>; nothing was run`, exit 7; `--out` or the executable under a protected root ->
  `gen.protected_path`, exit 7. Protected roots are the absolute paths listed one per line in the marker file or in
  the sibling `.claude/worktrees/build-tokens/protected-roots.txt` (blank lines and `#` lines ignored).
- Test overrides only (never set by lanes or operators): `MG_QUIET_WINDOW` non-empty counts as an active quiet window;
  `MG_PROTECTED_ROOTS` (`;`-separated) replaces the protected-root list.
- Writes exactly one file at `--out` (data-model.md "Census"); exit 0 when `failed_conditions` is empty, exit 5
  otherwise (the file is still written so research can read the failure).
- Exit codes (MG-1023 table): 0 pass, 5 fail (failed condition), 7 refusal, 2 usage, 3 io, 1 internal error only.

## Request gate (GEN route only)

- Inserted inside the wire guard when the fullsong run selects the T arm through MG-1133's tool-subset option; absent
  otherwise (no byte changes).
- For each request: serialize with `qt::buildMessagesBody`, parse, call
  `ai::checkGenRequest(body, caps, role, stage, requestIndex)`; on a failure return `ai::failedResponse` with the code
  and do not call the inner provider (spy adapterSends unchanged).
- A `gen.cap_exceeded` before the first send of a run stops the run with exit 7 and the code; no retry, no narrowed set.
- `gen.turn_bound` and the request-byte refusal stop the attempt; they are recorded as the attempt's stop reason.

## Tool loop option

- `ToolLoopOptions::resultBoundBytes` (default 0 = unchanged behaviour). When > 0 and a handler's content is longer
  (UTF-8 bytes), the tool_result is `{is_error: true, content: "gen.result_too_large: <size> bytes > bound <B>"}`, the
  event note is `result_too_large`, and the loop continues.

## Tests (names are product-facing)

| Test | Covers |
|---|---|
| `gen.census_digests` | US1 scenarios 1-4, FR-001..005, FR-009, SC-001, SC-002, quiet window and protected path refusals |
| `gen.serialized_caps` | US2 scenarios 1-5, FR-006..008, FR-011, SC-003, SC-004, options-absent identity (FR-010) |
