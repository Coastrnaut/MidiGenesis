# Outside converge: MG-3909

- date 2026-12-24
- commit fc642405e1
- batch batch-01
- outcome gaps (gaps 1)

Entry chains (CLI `midigenesis_ws factory ...`; the `midigenesis` host gets mock routes only, src/cli/main.cpp:3701-3706):
- E1 plan/run/rerun: src/cli_ws/ws_cli.cpp:2758 -> src/cli/factory_batch_cli.cpp:275 `runFactoryCommand` -> :499-596 (plan/run/rerun; alias line :596 / :149, text :84-85) -> `runFactory` src/ai/factory/factory_run.cpp (arm from `parseArm` src/ai/factory/factory_spec.cpp:105-108).
- E2 send: runFactory -> src/cli_ws/factory_host.cpp:88 `makeCheckedFactoryCliRoute` -> src/qt/factory_cli_route.cpp:58 (`allowModelAlias = true`) -> src/qt/claude_cli_provider.cpp:96-108 -> `buildCliArgs` src/ai/provider/claude_cli_args.cpp:125-127 and `parseCliStream` src/ai/provider/claude_cli_stream.cpp:405-416.
- E3 consent: factory_batch_cli.cpp:341-347 -> `writeConsent` factory_run.cpp:617-639 -> `acceptModelBoundaries` :213-235.
- E4 interleave: factory_batch_cli.cpp:309 -> :198 `interleaveCommand` -> `runInterleave` src/ai/factory/factory_interleave.cpp:174 -> `runFactory` :323.
- E5 models: factory_batch_cli.cpp:310-318 -> `findCliPackage` / `scanCliPackage` src/ai/factory/factory_models.cpp:94-223.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 | E1: factory_spec.cpp:105 (cli route and exactly opus/sonnet/haiku); other text refused at send E2 args.cpp:126-127 `cli.model_invalid` | core.factory_model_alias; tier_gate; Passed (arm cases, "opus-latest", "m") | "the CLI backend needs a full model id starting with claude- (no alias)"; code checked | no |
| FR-002 | E2: args.cpp:125 `inv.allowModelAlias && isCliModelAlias` (:43); opt-in only factory_cli_route.cpp:58; studio `ClaudeCodeCliConfig::allowModelAlias=false` include/midigenesis/qt/claude_cli.h:125 | core.factory_model_alias; Passed (refused without opt-in; "Opus", "", "opus --bare" refused with it) | as FR-001 | no |
| FR-003 | E1: factory_spec.cpp:107 pins `model_alias` (label input); plan text factory_batch_cli.cpp:84-85, :149, :596 | core.factory_model_alias (label differs; fixed id label = sha of old pinned arm; spoofed model_alias refused); cli.factory_model_alias; tier_gate; Passed | "model: alias: opus (the CLI resolves it at send time; each cell records the model that answered)"; checked (test_factory_model_alias.cpp:110) | no |
| FR-004 | E1/E2: factory_run.cpp:1421-1425 (`model_served`, `model_pinned`; alias only: `model_alias`, `model_resolved`) | core.factory_model_alias; cli.factory_model_alias; Passed (records of cells 1-3; fixed-id record has no alias fields) | record fields; checked | no |
| FR-005 | E2: claude_cli_stream.cpp:405-416 (family prefix; one model per cell); fixed-id rule :405-406 unchanged | core.factory_model_alias (family, two models, fixed id); cli.factory_model_alias (sonnet answer to opus arm -> `cli.model_swap`, :158); Passed | "the CLI resolved the alias opus to ..., outside its family"; code checked | no |
| FR-006 | E1: factory_run.cpp:975-979 (load/create model-resolved.json), :1426-1453 (first model, boundary {from,to,cell,attempt,at}, `model_boundary` flag, event, pause `factory.model.resolved_changed`) | core.factory_model_alias; cli.factory_model_alias; Passed (exit 4, 2 sends, cell 3 absent) | "cell N was answered by ..., not ... (alias opus); the run pauses; nothing is resent; ..."; code and exit checked, text not | no |
| FR-007 | E1/E4: gate factory_run.cpp:997-1003 before any send; run, rerun and interleave all pass through `runFactory` | core.factory_model_alias (run and rerun refused, sends stay 2); cli.factory_model_alias (new start sends nothing, :139); interleave covered by the shared gate only (no interleave case); Passed | "the CLI now answers the alias ... ; read the cells and approve again with `factory consent ...`; nothing was sent"; code checked | no |
| FR-008 | E3: factory_run.cpp:213-235 (accepted_at, model = newest `to`), :636-637 (`model_boundaries_accepted` only when pending); CLI prints :345-347 | core.factory_model_alias (field absent on first and on no-pending consent); cli.factory_model_alias; Passed | "model boundary accepted: claude-opus-5-5 -> claude-opus-5-6 at cell 2"; checked (:143) | no |
| FR-009 | E1: flagged cell kept `replied` (:1433), no resend path added | core.factory_model_alias (sendsPerCell 1/1/1); cli.factory_model_alias (no attempt-2, :149); Passed | - | no |
| FR-010 | E5: factory_models.cpp:94-120 (cap `kModelsScanCap` 512 MiB include/midigenesis/ai/factory.h:599, 8 MiB chunks :22), PATH file lookup only :163-185; no process start or network in the file | core.factory_model_alias (planted native and npm installs, chunk edge); cli.factory_model_alias (fake never started, unreadable path exits 0); Passed | "factory models: nothing was sent and no program was started", "the CLI resolves the alias at send time; each cell records the model that answered"; checked (:169-179) | no |
| FR-011 | E5: factory_models.cpp:129-158 (versions folder, same-size sibling, package.json), likely :80-92 (dated ids skipped) | core.factory_model_alias; cli.factory_model_alias ("cli version 2.1.355", "alias opus: likely claude-opus-5-6"); Passed | checked | no |
| FR-012 | E1: fixed-id path untouched (factory_spec.cpp:105 guard; :1423 alias-only fields; consent field only when pending :637) | core.factory_model_alias (fixed label byte-identical; fixed run writes no model-resolved.json); all 73 factory/cli_send/cli_args/cli_usage/mg3769/mg3773 tests Passed | - | no |
| FR-013 | help: factory_batch_cli.cpp:66 usage line names `factory models`. Interface index tests/resources/generated/reference/interfaces/interface-index.json holds the schemas mg.factory.models/1 and mg.factory.model_resolved/1 (:5509) but not the `factory models` command nor the codes `factory.model.resolved_changed` (tasks T020 unticked; the index lists no factory batch commands or codes at all) | governance.interface_index; generated-staleness,tier_fast,tier_gate; Passed (staleness only, does not require these names) | usage text not checked by a test | yes (partial) |
| FR-014 | E1: model-resolved.json persists in the run folder (:976 load each start); alias only for cli arms (factory_spec.cpp:105) | core.factory_model_alias (mock arm keeps a label; rerun case); Passed | - | no |
| SC-001 | E1+E2 | cli.factory_model_alias; Passed (`--model opus` seen by the fake, :124; every record names its model) | - | no |
| SC-002 | E1 | core.factory_model_alias, cli.factory_model_alias; Passed (0 sends after change until consent; 0 resends) | - | no |
| SC-003 | E5 | cli.factory_model_alias, core.factory_model_alias; Passed | - | no |
| SC-004 | - | 73 of 73 matching factory|cli_send|cli_args|cli_usage|mg3769|mg3773 tests Passed in the gate | - | no |

## Gaps

1. FR-013 (partial): the interface index does not name the `factory models` command or the new code
   `factory.model.resolved_changed` (only the two schemas); T020 is unticked. Appended T022 in `## Phase 7: Convergence`.

Observations (not gaps, consent/record related, for the lead):
- `writeConsent` marks boundaries accepted in model-resolved.json (factory_run.cpp:636 -> :232) before it saves
  consent.json (:638); if that last save fails, the boundary is accepted without the new consent.json being written,
  so the next start runs under the previous consent. A disk-failure-only window.
- The boundary save after a reply is `(void)saveJson(...)` (:1432, :1444): if it fails, the pause still happens in this
  invocation and the next start redraws the boundary from the old model, so it is not silent.
- No test drives `factory interleave` with a pending boundary (FR-007 holds by the shared gate in `runFactory`).
- tasks.md T001, T019, T020, T021 are unticked.
