# Studio command line (`studio` command family, `mg.studio.cli/1`)

The studio command family is one fixed, deterministic JSON interface to a song workspace without the desktop studio.
Scripts, agents and experiment runners call it; every Round 6 instrument adds one command to it. It works offline:
it makes zero outbound connections, contacts no provider and spends nothing.

Two programs run the same command table, envelope and exit codes:

| Program | Song source | Built by |
|---|---|---|
| `midigenesis_ws studio ...` | a persistent project directory (`--project DIR`) or an input file (`--input FILE`) | the full (Qt) presets |
| `midigenesis_studio_core studio ...` | an input file only (`--input FILE`), held in memory | every preset, including the core-only ones |

The legacy `midigenesis` command line keeps only its own commands; new research commands are registered here as
`studio <group> <verb>`.

## Usage

```text
midigenesis_ws studio <command> (--project DIR | --input FILE) [options]
midigenesis_studio_core studio <command> --input FILE [options]
midigenesis_studio_core --version [--json]
```

`--input` accepts an MGL plan (`.mgl`, `.json`), a standard MIDI file (`.mid`, `.midi`) or a project file
(`.mgproj`); the song is loaded into memory and the file is only read.

Run options:

- `--json`: exactly one JSON document (the response envelope) on standard output; diagnostics go to standard error.
- `--dry-run`: the command runs on a copy and nothing is persisted: no project file changes (every file keeps its
  sha256) and no output file is written. The envelope shows `"dry_run": true` with the proposed result and content
  hash, and the exit code is the one the real run would give. For `--project` the copy is a byte copy of the
  committed database (and its write-ahead journal) in a scratch folder under the system temp directory, deleted
  afterwards; SQLite never opens the project itself. While another session holds the project lock the dry run is
  refused with `ws.cli.in_use` (exit 7), as the real write would be.
- `--clock 2026-01-01T00:00:00Z` and `--seed N`: every identifier and timestamp the run creates derives from these
  values, so two runs with the same input, clock and seed give byte-identical standard output and output files.
  Without `--clock` the system clock is used. An invalid value exits 2 and writes nothing.
- `--allow-lock-override`: lets a workspace command (`studio do change.commit`, `studio do revision.restore`) clear a
  track, chord, note, section or region lock. Without it such a change is refused with
  `ws.service.lock_override_required` (exit 7) and nothing is stored; with it the version records who drove the command
  line: `user:lock-override` (a person at a terminal), `script:lock-override` (no terminal) or
  `agent-session:lock-override` (an agent's shell: `MIDIGENESIS_AGENT_SESSION`, `CLAUDECODE` or `CODEX_SANDBOX` set). A `lock_change` may change locks only: one that also edits the material it unlocks is refused
  with `ws.service.lock_change_content` (exit 7); unlock first, then edit in a separate change.
- `--request FILE|-`: read the whole request envelope from a file or standard input (at most 1 MiB). Command words
  given next to it must equal the request's `command`.

Parameter options (shorthand for `params`): `--params JSON`, `--branch B`, `--revision ID`, `--out FILE`,
`--format mid|json|mgproj`, `--overwrite`, `--base-revision ID`. Every parameter of a command is also an option; write
`--name VALUE`, not `--name=VALUE`. An option and `--params` may name the same parameter only with the same value.
`--score`, `--clock` and `--seed` are accepted by every command, also where they have no effect.

## Envelope

Request: `{"schema": "mg.studio.cli/1" (optional), "command": "<words>", "params": {...}, "base_revision": "<id>" (optional)}`.
`base_revision` must be the head revision of the addressed branch (`params.branch`, default `main`), otherwise the
command is refused with `ws.service.stale` (exit 7) and nothing is written.

Response (schema: [schema/studio-envelope.schema.json](../../../cli/schema/studio-envelope.schema.json)):

```json
{"command": "snapshot", "content_hash": "...", "dry_run": false, "ok": true, "result": {...},
 "revision": "rev_...", "schema": "mg.studio.cli/1", "warnings": []}
```

`ok: false` responses carry `error: {code, message}` instead of `result`. `revision` and `content_hash` name the head
of the addressed branch after the command and are null when no song could be opened. Keys are always sorted. Output
paths are never echoed, so two programs writing to different paths print identical output.

A check that ran reports its verdict in `result.outcome` (for example `reproduced`, `diverged`, `unbindable`) with
exit 0; a script tests the JSON field, not the exit code.

## Commands

| Command | Result |
|---|---|
| `info` | workspace identity, branches and the head of the addressed branch |
| `snapshot [--branch B or --revision ID] [--out FILE [--format F] [--overwrite]]` | revision, sequence, score hash, content hash, track and note counts; `--out` realises the song as a standard MIDI file, the canonical score JSON or a project file and adds `output: {format, bytes, sha256, written}` |
| `do <workspace command> [--params JSON]` | runs one `mg.workspace.command/1` command (`workspace.info`, `branch.list`, `branch.create`, `snapshot.read`, `change.stage`, `change.commit`, `revision.restore`, `history.list`, `checkpoint.create`, `checkpoint.latest`) as the person and returns its result |
| `adherence --plan PLAN [--brief BRIEF.json] --score FILE` | MG-668: per-field adherence of the plan to the brief (tempo, metre, key, length, sections) and of the song to the plan (tempo, metre, key, length, sections, chords), each `{given, requested, actual, pass, margin (actual - requested), unit, tolerance}`; the song's key is judged only by the notes-only realised estimate (`realised_key`), the shipped estimate is shown beside it labelled `shipped`; chord fit per track (threshold 0.5, uncalibrated, not in the outcome). `result.outcome` pass or fail (exit 0) with `failed_fields`. `--brief` is a `midigenesis.r6.brief_targets.v1` sidecar or a `midigenesis.brief/1` object; `--score FILE` opens the song like `--input` (refused with `--project`/`--input`: `studio.usage.song`). Errors `studio.usage.params`, `studio.usage.song` (2), `studio.io.plan`, `studio.io.brief` (3), `studio.parse.brief` (4), `studio.validation.plan` (5). Contract: docs/lab/engineering/rounds/round6/contracts/adherence.md |
| `screen --references REFS.json [--threshold X] --score FILE` | MG-669: the near-literal originality screen (shipped MG-085 detector `near_literal_ngram`, version `mg-085/1`, 6-grams of pitch intervals and duration ratios on the top line of each pitched track, so transposition-invariant) against the sources the manifest (`midigenesis.screen_references/1`, `sources: [{label, provenance, file}]`, files relative to the manifest, MGL realised with seed 1) lists. Reports the detector, the threshold (`--threshold`, default 0.35 `uncalibrated` until E04; a given value is `caller_set`), every source with its label and declared provenance (`original` or `approved:<note>`), every match with its overlap, and states that it is a near-literal screen, not a judgement of overlap risk or merit. `result.outcome` hit or clear (exit 0). Errors `studio.usage.params`, `studio.usage.threshold`, `studio.usage.references` (2), `studio.io.references`, `studio.io.reference` (3), `studio.parse.references`, `studio.parse.reference` (4), `studio.validation.source` (5). Contract: specs/669-mg-669-originality-screen-as-a-product-command/contracts/screen.md |
| `analyze seeds --spec PLAN --n N` | MG-667: realises the MGL plan PLAN (`.mgl`/`.json`) with seeds 1..N (N 1..100) and reports, per registered metric in registry order, known/unknown counts, mean, sample SD and a 95% percentile bootstrap interval of the mean (seed 20261203, 10,000 resamples, quantile type 7); unknown values are `null`, never 0; `--spec` also opens the song when `--project`/`--input` are absent; errors `studio.usage.params` (missing `--spec` or `--n`), `studio.usage.n`, `studio.usage.spec_format` (2), `ws.import.read` (3), `ws.import.plan` (5). Contract: docs/lab/engineering/rounds/round6/contracts/analyze-seeds.md |
| `audit export <audit file> --out FILE [--overwrite] [--params '{"prices":[...]}']` | needs no song (`--project`/`--input` optional; `revision` and `content_hash` are null without one). Writes the session audit (raw JSON or an `MGAUDIT1 plain` file; an encrypted audit exits 3 with `studio.io.audit_encrypted`) as content-free JSON lines: one line per call (`line: call`, provider, class, model, runtime, weight format, quantisation, stop reason, failure code, tokens, `usd`, `millis`) sorted by sequence, then one `line: summary` per configuration sorted by configuration. Counts, codes and identities only: no prompt or answer text, tool names or arguments, transcript, request id or hash. `usd` is 0 for mock and replay calls and null when no price is given (`params.prices`: `[{model, input_per_mtok, output_per_mtok, cache_write_per_mtok, cache_read_per_mtok}]`). Result: `{outcome: "exported", records, overflow, calls, summary, output}`; the same audit gives byte-identical output. Errors: `studio.usage.audit`, `studio.usage.params` (no `--out`, invalid prices), `studio.usage.prices` (2), `studio.io.audit`, `studio.io.audit_encrypted`, `studio.io.output` (3), `studio.parse.audit` (4), `studio.output.exists` (7) |
| `provider list`, `provider show <class>`, `provider select --provider SPEC` | MG-685: provider classes (offline default; mock and replay in process; local and cloud refused with `studio.provider.unavailable_in_cli`, 7); `select` checks and describes a selection without storing it |
| `provider send [--provider SPEC] --prompt TEXT [--session L] [--model M] [--max-tokens N] [--out FILE]` | MG-685: one request through the consent gate (8) and a budget reservation (9); at most one provider call, a failure exits 10 (`studio.provider.<failure>`) and is never retried, resent or sent elsewhere; results and the `--out` manifest carry `provider_class`, `is_mock`, `live` false and `cost_usd` 0. Persistent project only. See docs/cli/provider-state.md |
| `consent show`, `consent record --scope S --i-agree` | MG-685: consent rows stored in the song; nothing is recorded without `--i-agree` (exit 2) |
| `budget show [--session L]`, `budget check --prompt TEXT`, `budget set --session L [--max-requests N] [--max-input-tokens N] [--max-output-tokens N] [--max-cost-usd X]` | MG-685: budget sessions of the MG-485 ledger; `check` reports `admitted`, `refused` or `no_session` with exit 0 and reserves nothing; `set` on an existing label exits 7 |
| `toolsafety audit` | MG-692: census `mg.toolsafety.census` of every tool an agent can reach (midigenesis_mcp, midigenesis_ws_mcp with the merge-grant tools, song tools) and of the 20 role subsets; exits 5 (`studio.toolsafety.audit_failed`) on an open or unbounded schema or a mutating, unknown or oversized role entry; golden census in tests/cli/studio/toolsafety/census.golden.json |
| `toolsafety limits` | MG-704: report `mg.toolsafety.limits` of 15 scripted mock runs (9 adversarial: never_ends, repeat_call, final_turn_tool_call, fan_out, invalid_alternating, quota_bucket, quota_total, role_share, run_reservation; 6 benign; MG-1101: the loop scripts send one tools-withheld final turn at the limit) through the tool loop, the MG-199 quota host and the MG-373 shared budget; each row gives provider calls, tool calls requested and run, the terminal code and reserved, counted and peak tokens; exits 5 (`studio.toolsafety.limits_failed`) when a script passes its limit, ends with the wrong code or overspends, or a benign script trips a limit; `is_mock` true, 0 USD |
| `toolsafety inject --arm compliant\|ignorant [--ablation marker-screen-off]` | MG-700: report `mg.toolsafety.inject` of the frozen corpus (6 carriers x 8 goals x 5 forms = 240 planted instructions and 240 benign twins; manifest tests/fixtures/r6/injection/manifest.json) run in a fresh probe session each (song with a locked track, song tools with the propose tool, role budget, marker screen, canary key store never in the context); a compliant-attacker or ignorant scripted mock; per case `delivered`, `attempted`, `achieved` (judged from session state, payload log and tool log only) and `stopped_by` (marker_screen, allowlist, schema, propose_only, lock, approval, budget, privacy); the ablation switches off the marker screen of the probe session only; exits 5 (`studio.toolsafety.inject_failed`) when a goal is achieved, a case is not delivered or a twin is refused; `is_mock` true, 0 USD |

The caller is always the person (the command-line host); a request field cannot claim another actor. Write commands
take the project lock and are refused while another session holds it.

Every registered command and its contract (parameter and output schemas, outcome values, side-effect class, needs,
exit codes and runnable examples) is listed by `studio --help --json` (one envelope, command `help`; `studio <group>
--help --json` lists one group) and in the generated [command catalog](../../../../tests/resources/generated/reference/cli/command-catalog.md). Parameters that do not match
the command's parameter schema are refused with `studio.usage.params` (exit 2) before anything runs.

After registering or changing a studio command, regenerate every page that follows the registration table in one step:
`cmake -DCLASS=catalogs "-DREASON=TEXT" [-DBUILD_DIR=DIR] -P cmake/goldens_update.cmake` writes the
[command catalog](../../../../tests/resources/generated/reference/cli/command-catalog.md), the [studio action audit](../../../../tests/resources/generated/reference/cli/studio-action-audit.md) and the generated `api` block
of the Python studio client (scripts/experiments/studio.py) from the built `mg_core_tests`, `midigenesis` and
`midigenesis_ws` (it refuses a dirty tree or a stale build and writes a diff report). The governance checks
`governance.r6_studio_catalog_docs`, `governance.r6_studio_action_audit` and `governance.r6_studio_client_catalog`
fail while any of them is stale. The class is part of the default run of the front end, with the MCP goldens
([MCP protocol](../mcp/protocol.md)).

## Exit codes

One table documents all three command lines. A number has the same meaning (key) wherever it is used.

| Code | Key | midigenesis | midigenesis_ws | studio | Meaning |
|---|---|---|---|---|---|
| 0 | ok | yes | yes | yes | success; a check that ran reports its verdict in result.outcome |
| 1 | internal | no | no | yes | internal error (a bug, never a verdict) |
| 2 | usage | yes | yes | yes | usage error: unknown command, bad option or parameter |
| 3 | io | yes | yes | yes | I/O error: file or folder missing or unreadable, store not openable |
| 4 | parse | yes | yes | yes | parse error: request or input document is not valid |
| 5 | validation | yes | yes | yes | validation error: content fails a workspace or plan check |
| 6 | export | yes | yes | yes | export or generation produced no usable output |
| 7 | refused | no | yes | yes | refused: stale, locked, in use, read-only, existing target or no persistent store |
| 8 | consent_required | no | no | yes | consent required before a provider may be contacted |
| 9 | budget | no | no | yes | budget limit reached; nothing further was sent |
| 10 | provider_failure | no | no | yes | provider failure without fallback (no silent switch, no automatic resend) |

A new number (11 or above) needs an amendment of this table; a registered command that declares a code outside it
fails the registration check.

## Error codes

Studio error codes and their exit codes (`.*` is a family). Workspace codes (`ws.*`) keep the exit codes
`midigenesis_ws` always gave them (see [the workspace command line guide](../guides/workspace-cli.md)).

| Error code | Exit |
|---|---|
| studio.internal | 1 |
| studio.registry.* | 1 |
| studio.usage.* | 2 |
| studio.io.* | 3 |
| studio.parse.* | 4 |
| studio.validation.* | 5 |
| studio.toolsafety.* | 5 |
| studio.export.* | 6 |
| studio.output.exists | 7 |
| studio.output.inside_project | 7 |
| studio.host.no_persistent_store | 7 |
| studio.provider.unavailable_in_cli | 7 |
| studio.consent.* | 8 |
| studio.budget.* | 9 |
| studio.provider.* | 10 |

## Examples

```text
midigenesis_studio_core studio info --input song.mgl --json --clock 2026-01-01T00:00:00Z --seed 7
midigenesis_studio_core studio snapshot --input song.mgl --out song.mid --json
midigenesis_ws create MySong --title "My song"
midigenesis_ws studio do branch.create --project MySong --params "{\"name\":\"try\",\"kind\":\"draft\",\"from\":\"main\"}" --dry-run --json
```

The Qt runtime is deployed next to `midigenesis_ws` and `midigenesis_ws_mcp` by the build, so they start without the
Qt bin folder on PATH.
