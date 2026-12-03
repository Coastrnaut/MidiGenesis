"""Round 6 block A0: scriptable studio CLI for experiments (R6-061..R6-075, E23..E25).

Owner request (2026-12-03): the studio gets a CLI so a Claude Code session can script and execute experiments.

Audit of studio actions an experiment needs (product code read 2026-12-03; paths verified):
- Already headless: `midigenesis` (src/cli/main.cpp: generate, validate, analyze, render, export, midi-export, batch,
  campaign, reproduce, catalog, pipeline, strategies, preview; mgl validate|format|compile|inspect|revision|patch|
  decompile; judge; listen); `midigenesis_ws` (src/cli_ws/ws_cli.cpp: info, history, validate, export, create,
  import, library, health, album, and `command` over the shared contract include/midigenesis/workspace/commands.h,
  whose names are workspace.info, branch.list, branch.create, snapshot.read, change.stage, change.commit,
  revision.restore, history.list, checkpoint.create, checkpoint.latest); MCP song.read|propose|export|history and
  workspace.* tools (src/mcp/song_workspace_tools.cpp).
- GUI-only today: AI song flow brief->plan->review->generate->approve (src/composer/ai_song_flow.cpp is Qt-free, driven
  only by src/gui/ai_song_flow.cpp), role tasks and proposals inbox (src/orchestration/role_task_cards.cpp,
  approval_inbox.cpp), critique (critique_iteration.cpp, durable_critique.cpp, independent_critic.cpp), plan edit and
  MGL apply into a workspace (src/workspace/plan_bridge.cpp, mgl_compile_guard.cpp), piano-roll edit ops
  (src/pianoroll/edit.cpp), lock add/remove (include/midigenesis/core/region_locks.h), branch switch, promote and merge
  (src/workspace/branch_switch.cpp, candidate_promotion.cpp, selective_merge.cpp; R6-025 adds ws/MCP promote and
  merge), provider selection, consent and budget state (src/ai/consent_policy.cpp, src/workspace/provider_budget.cpp),
  mock and replay providers (ScriptedModelProvider in include/midigenesis/ai/provider.h, ReplayProvider in
  include/midigenesis/ai/audit.h) with no command-line selection.
- Enumerable GUI action list for parity: docs/round4/ux/ia-catalogue.json (225 items, 69 `action`, 62 `dialog`),
  embedded in mg_core via src/shell/ia_catalogue.cpp; studio command ids also go through src/shell/commands.cpp
  (CommandDispatcher with CommandSource::Script).
- Qt boundary: `midigenesis` must link only mg_core (src/CMakeLists.txt check); `midigenesis_ws` links the Qt Core/Sql
  store adapter mg_workspace_qt (ADR R3-0001 decision B); mg_mcp must link exactly mg_core (src/CMakeLists.txt check).
  So the studio command logic is a Qt-free library (mg_studio_cli, src/cli/studio_*.cpp, links mg_core and mg_mcp only,
  tested on the MemoryWorkspaceStore from include/midigenesis/workspace/store.h) and the persistent store is injected
  by a thin host in src/cli_ws/. mg_studio_cli is the only adapter layer: no other target links it except mg_ws_cli,
  and nothing is added to mg_mcp for the studio family.
- One command table (review finding 2): every Round 6 research instrument (cassette, replay arm, toolsafety, validity,
  bench, cost, critique, analyze) is a `midigenesis_ws studio <group> <verb>` command registered in the R6-061 table by
  a file named src/cli/studio_<group>[_<verb>].cpp; `midigenesis` keeps only its legacy commands. One exit-code table
  (finding 13), owned by R6-061: verdicts travel in the JSON `result.outcome` field, never as new numeric codes.
"""
from r6_features import F, PH, THEMES, R, FIX
from r6_themes import th, OFF
from r6_experiments import X, CENSUS

PH.update({"L": "Round 6 scriptable studio CLI"})
THEMES.update({"T15": "Scriptable studio CLI for experiments"})

th("T15", "C20-R1, C20-R2, C20-R3, C20-R4, C07-R1..R4, C09-R1..R3, C10-R1, C11-R1, C12-R3, C04-R1, C06-R1",
   "Every studio action a Round 6 experiment needs is reachable headless through one documented, discoverable JSON CLI "
   "that gives the same workspace result as the studio's own path (E23), executes scripts all-or-nothing and "
   "re-executably (E24), and is sufficient for an agent that reads only its catalog, offline, with no silent fallback (E25).",
   "Any mapped action whose CLI result differs from the GUI path; any atomic script that leaves partial changes; any "
   "catalogued example that fails, any experiment action missing from the catalog, any outbound connection, silent "
   "fallback, implicit consent or automatic resend.",
   "GUI path on the same fixtures (offscreen parity driver); same-build CLI repeat; non-atomic per-line script mode; "
   "hand-written reference calls vs catalog-only calls; schema-only catalog (examples removed) as ablation.",
   OFF, "Round 6 experiments must run autonomously from a Claude Code session; today the AI song flow, roles, critique, "
   "edit ops, locks, promotion and provider state are reachable only through the GUI, so experiments would depend on "
   "test binaries or hand steps. The CLI also turns the paper's fixed-interface argument (C20-R2) into a checked one.",
   "Support: the method section says every Round 6 result was produced through a documented, parity-checked CLI. "
   "Null: not applicable (census). Contrary: mismatching or missing actions are named and results that used them are "
   "labelled CLI-path only.")

COMMON_Q = ("Where does the command live?", "`midigenesis_ws studio <group> <verb>`; logic in the Qt-free mg_studio_cli "
            "library (src/cli/studio_*.cpp), persistent store injected by src/cli_ws/studio_host.cpp; `midigenesis` "
            "itself stays mg_core-only.")
EXIT_Q = ("Exit codes?", "Only the R6-061 table (0 ok, 1 internal error, 2 usage, 3 io, 4 parse, 5 validation, 6 export, "
          "7 refused/stale/locked, 8 consent required, 9 budget, 10 provider failure without fallback); a check that "
          "completes exits 0 and reports its verdict in `result.outcome`; no command defines its own numeric codes.")
DRY_Q = ("Dry run?", "`--dry-run` runs the command against an in-memory copy (MemoryWorkspaceStore) and prints the "
         "proposed result and content hash; nothing is persisted and the exit code is the one the real run would give.")
PROV_Q = ("Provider calls in tests?", "None beyond the in-process mock (R6-032) and replay providers; zero outbound "
          "connections; a provider failure exits with the provider-failure code and never falls back silently.")
PLAN_CORE = ("Command handler in a Qt-free src/cli/studio_<group>[_<verb>].cpp registered in the R6-061 command table "
             "(no edit of studio_core.cpp or CMake needed: src/cli/studio_sources.cmake collects exactly studio_*.cpp, so "
             "a handler file with any other name is not built; re-run `cmake --preset` after adding a file because "
             "CMAKE_SUPPRESS_REGENERATION is ON); calls the existing Qt-free service/orchestration API only, never SQL; "
             "outcomes map onto the R6-061 exit-code table with verdicts in `result.outcome`; core tests on "
             "MemoryWorkspaceStore run in the core-only preset; one cli.* test drives midigenesis_ws against a temporary "
             "project directory.")

# Features that register the research instrument groups experiments call (review finding 2): every one is a predecessor
# of E25 (R6-075), so the catalog lists every instrument before E25 runs and its coverage falsifier cannot fire by design.
INSTRUMENTS = [R + n for n in ("005", "007", "008", "009", "011", "064", "065", "066", "067", "068", "069", "070",
                               "108", "109", "110", "111", "113", "114", "115", "116", "117", "139", "147", "151",
                               "153", "154", "155", "159", "161", "162", "173", "177", "209")]

# ---------------------------------------------------------------- L studio CLI
F(61, "Studio CLI core: command family, JSON envelope, exit codes, dry run", "L", [R + "001"], "T15", "build",
  "offline", ["C20-R2", "C20-R4"], [],
  ["src/cli/studio_core.cpp", "src/cli/studio_core.h", "src/cli/studio_sources.cmake", "src/cli_ws/studio_host.cpp",
   "src/cli_ws/CMakeLists.txt", "src/cli/studio_core_host_main.cpp", "src/CMakeLists.txt", "docs/cli/studio-cli.md", "docs/cli/schema/studio-envelope.schema.json",
   "tests/cli/studio/core/"],
  "Add the `midigenesis_ws studio` command family as a small Qt-free core every later block builds on: request and "
  "response envelope `mg.studio.cli/1` (`{command, params, base_revision?}` -> `{ok, result|error{code,message}, "
  "revision, content_hash, warnings}`), `--json` (one JSON document on stdout, diagnostics on stderr), `--request "
  "file|-`, `--dry-run`, `--clock <utc>` and `--seed` for deterministic output (sorted keys, no wall-clock time unless "
  "asked), the one exit-code table of the round, owned here and extending the midigenesis_ws codes (0 ok, 1 internal "
  "error, 2 usage, 3 io, 4 parse, 5 validation, 6 export, 7 refused/stale/locked, 8 consent required, 9 budget, 10 "
  "provider failure without fallback); every later command maps its outcomes onto this table and reports verdicts "
  "(diverged, unbindable, violations found, stopped by budget, unsupported statements present) in a JSON "
  "`result.outcome` field with exit 0, never as new numeric codes (a code 11+ needs an amendment of this table); a "
  "registration table every later research instrument adds one row to (the only command table of Round 6: "
  "`midigenesis` keeps only its legacy commands); the first commands `studio info`, `studio snapshot` and `studio "
  "do <workspace command>` (pass-through to the shared contract executeCommand with the host bound as the person); and "
  "a second, Qt-free host executable `midigenesis_studio_core` (review finding N1: the windows-msvc-core presets set "
  "MIDIGENESIS_BUILD_QT=OFF, so midigenesis_ws and src/cli_ws are not built there): it links only mg_studio_cli and "
  "mg_core, is declared in src/CMakeLists.txt outside the MIDIGENESIS_BUILD_QT block so the core-only build produces "
  "it, runs the same command table on a MemoryWorkspaceStore loaded from an input MGL or workspace snapshot file and "
  "writes its outputs to explicit paths (no persistent project directory, no project lock), and refuses commands that "
  "need the persistent store with exit 7 `studio.host.no_persistent_store`; E01's core-only arm runs the studio "
  "commands through it, and midigenesis_ws keeps the full host",
  ["core.r6_studio_envelope", "core.r6_studio_exit_codes", "core.r6_studio_dry_run", "cli.r6_studio_core",
   "cli.r6_studio_deterministic", "core.r6_studio_core_host", "cli.r6_studio_core_host_parity"],
  "Envelope validates against docs/cli/schema/studio-envelope.schema.json; every error code maps to exactly one "
  "documented exit code and a registered command declaring a code outside the table fails core.r6_studio_exit_codes; "
  "`--dry-run` leaves the project byte-identical (file hashes before and after); two runs with the same `--clock` and "
  "`--seed` give byte-identical stdout; the same realise command on the same input gives byte-identical stdout and SMF "
  "through midigenesis_ws and through midigenesis_studio_core (cli.r6_studio_core_host_parity); "
  "midigenesis_studio_core builds in the windows-msvc-core presets and its direct link libraries are exactly "
  "mg_studio_cli and mg_core (allowlist check in src/CMakeLists.txt); mg_studio_cli links only mg_core and mg_mcp (new allowlist check in "
  "src/CMakeLists.txt) and the src/cli_ws/CMakeLists.txt allowlist is extended (`mg_ws_cli:^(mg_core|mg_workspace_qt|"
  "mg_studio_cli)$`) while `midigenesis` and mg_mcp keep their existing checks unchanged; tests named here pass",
  ["docs/cli/studio-cli.md", "cli.r6_studio_deterministic transcript", ".autonomy/evidence/<MG>/studio-core-link-check.txt"],
  "Behaviour: one fixed, deterministic JSON interface reaches the song workspace headless, so experiments isolate the "
  "product behind a fixed interface (C20-R2) and leave a recorded trail (C20-R4). Basis: Wilson et al. 2014, "
  "doi:10.1371/journal.pbio.1001745 (automate repetitive work with scripts); Sandve et al. 2013, "
  "doi:10.1371/journal.pcbi.1003285 (avoid manual steps, record every intermediate result).",
  "A dry run changes any project file, two identical runs differ in stdout, an error code has no documented exit code, "
  "or the core library links Qt.",
  "Workspace fixtures under tests/fixtures/ plus a temporary project made by `midigenesis_ws create`.",
  [COMMON_Q, DRY_Q,
   ("Why not extend `midigenesis`?", "It must link only mg_core and has no workspace store; the studio family needs the "
    "store adapter, so it lives in midigenesis_ws while its logic stays Qt-free. Research commands that other blocks "
    "first named on `midigenesis` (adherence, reproduce, lab, validity, bench, cost, critique-check, theory, mgl "
    "grammar) are registered here as `studio <group> <verb>` instead."),
   ("Which exit codes are new?", "1 internal error (a bug, never a verdict), 8 consent required, 9 budget, 10 provider "
    "failure; 0 and 2-7 keep their midigenesis_ws meaning so existing scripts do not change."),
   ("Verdict-bearing commands?", "`cassette verify`, `validity metamorphic`, `toolsafety *`, `bench run`, `critique "
    "check` and the like exit 0 when the check ran and put `outcome` (for example reproduced|diverged|unbindable) in "
    "the result; a shell script tests the JSON field, not the exit code."),
   ("Who is the actor?", "hostActor(Host::Cli), the person, as for `midigenesis_ws command`; request fields cannot "
    "claim another actor."),
   ("Studio commands in the core-only build?", "Through midigenesis_studio_core, the Qt-free host on a "
    "MemoryWorkspaceStore; it is the host E01 uses for its core-only arm. Commands that need the persistent SQLite "
    "store exit 7 there; the command table, envelope and exit codes are the same object in both hosts.")],
  "Architecture: new static library mg_studio_cli (src/cli/studio_*.cpp, Qt-free, links mg_core and mg_mcp) declared "
  "in src/CMakeLists.txt with an allowlist link check like the existing `midigenesis` and mg_mcp ones "
  "(`mg_studio_cli:^(mg_core|mg_mcp)$`); it is the only adapter layer, so nothing is added to mg_mcp and the mg_mcp "
  "check stays as is; src/cli/studio_sources.cmake collects exactly studio_*.cpp so later features add files without "
  "CMake edits (a handler named otherwise is not built); src/cli_ws/studio_host.cpp joins mg_ws_cli, routes `studio` "
  "from ws_cli.cpp to mg_studio_cli and injects the SQLite store and project lock; the src/cli_ws/CMakeLists.txt "
  "allowlist loop gains mg_studio_cli for mg_ws_cli (midigenesis_ws still links only mg_ws_cli). The Qt-free host "
  "midigenesis_studio_core (src/cli/studio_core_host_main.cpp, a main() of a few lines that injects a "
  "MemoryWorkspaceStore) is declared next to `midigenesis` in src/CMakeLists.txt outside the MIDIGENESIS_BUILD_QT "
  "block with its own allowlist check (`^(mg_core|mg_studio_cli)$`), so the core-only presets build and test it "
  "(core.r6_studio_core_host runs there). Tests: core.* envelope, exit-code and dry-run tests on MemoryWorkspaceStore "
  "in the core-only preset; cli.* tests drive midigenesis_ws on a temporary project and compare it with "
  "midigenesis_studio_core on the same input. Keep it small: no command beyond info/snapshot/do here.")

F(62, "Machine-readable command catalog from the registration table", "L", [R + "061"], "T15", "build", "offline",
  ["C20-R2", "C11-R1"], [],
  ["src/cli/studio_catalog.cpp", "docs/cli/command-catalog.md", "tests/cli/studio/catalog/"],
  "`midigenesis_ws studio --help --json` (and `studio <group> --help --json`) prints a catalog generated at run time "
  "from the R6-061 registration table, so every instrument group a later feature registers (cassette, replay-arm, "
  "toolsafety, validity, bench, cost, critique, analyze, adherence, reproduce, lab, theory, mgl and the rest) appears "
  "without a catalog edit: per command its id, summary, parameter JSON Schema, output schema including the "
  "`result.outcome` values, side-effect class (read | propose | write | provider), whether it needs consent, budget or "
  "a base revision, the R6-061 exit codes it can return and at least one runnable example; a governance check reads "
  "every frozen experiment entry (docs/round6/experiments-r6.md; the entry list is derived from the file's `## Enn` "
  "entry headers at run time, never a fixed range) and every feature's instrument text, and "
  "fails when an entry names a studio command that is not registered (unless its owning feature is still pending, then "
  "it is listed as `planned: R6-NNN`) or names a non-legacy `midigenesis <cmd>` research command instead of a studio "
  "command",
  ["core.r6_studio_catalog_schema", "cli.r6_studio_help_json", "governance.r6_studio_catalog_docs",
   "governance.r6_studio_catalog_covers_entries"],
  "Catalog lists every registered command (count equals the registration table at run time, checked again at every "
  "gate as later features register groups); every entry has parameter and output schemas, outcome values, side-effect "
  "class, exit codes from the R6-061 table only and an example; docs/cli/command-catalog.md is regenerated from the "
  "catalog and the governance check fails when stale; governance.r6_studio_catalog_covers_entries fails on a planted "
  "entry naming an unregistered command and on a planted `midigenesis bench` reference; tests named here pass",
  ["docs/cli/command-catalog.md", "cli.r6_studio_help_json golden",
   "governance.r6_studio_catalog_covers_entries report"],
  "Behaviour: a Claude Code session discovers every studio command and its contract from the CLI itself, without "
  "reading source, and no experiment can name an instrument outside the one command table (C20-R2). Basis: Yang et al. "
  "2024, arXiv:2405.15793 (the agent-computer interface - concise commands, documented arguments, informative feedback "
  "- changes agent task success).",
  "A registered command is missing from the catalog, an entry lacks a schema, exit codes or a runnable example, or an "
  "experiment entry names a command the catalog does not list without the check failing.",
  "Registration table; frozen experiments-r6.md; planted entries in tests/cli/studio/catalog/.",
  [("Schema dialect?", "JSON Schema draft 2020-12 subset already used by the MCP schema validator "
    "(src/mcp/schema_validator.cpp); no new dependency."),
   ("Is the catalog stable?", "Versioned `mg.studio.catalog/1`; additions bump the minor field; removals need a "
    "deprecation entry."),
   ("Later groups?", "Registered by their own studio_<group>.cpp row; the catalog is never edited per group, and the "
    "coverage check reruns at every gate, so E25 cannot find an experiment action missing from the catalog unless a "
    "feature broke the rule."),
   ("Where did the action audit go?", "Split out into R6-206 (research-only) so this feature stays a small build "
    "feature.")],
  "Catalog built from the Qt-free registration table in mg_studio_cli; doc generator and coverage check are `python -I` "
  "scripts under tests/cli/studio/catalog/ registered as governance tests (they insert their own directory into "
  "sys.path because `-I` leaves it out).")

F(206, "Studio action audit: IA catalogue, legacy commands and experiment instruments", "L", [R + "062"], "T15",
  "research-only", "offline", ["C20-R2", "C11-R1"], [],
  ["docs/cli/studio-action-audit.md", "docs/cli/studio-action-audit.json", "tests/cli/studio/audit/"],
  "Split from R6-062 (review finding 14). docs/cli/studio-action-audit.md records, for every IA catalogue action and "
  "dialog (docs/round4/ux/ia-catalogue.json, 69 actions and 62 dialogs), every existing midigenesis, midigenesis_ws and "
  "MCP command, and every command named by a frozen Round 6 experiment entry, which studio command covers it or the "
  "planned feature (`planned: R6-NNN`); every non-studio command still used by an experiment is listed as a "
  "violation with the entry id; a governance check regenerates the JSON from the catalog and the entries and fails "
  "when the Markdown is stale",
  ["governance.r6_studio_action_audit", "docs.r6_studio_action_audit"],
  "Every IA action and dialog and every legacy command has a row; experiment-used non-studio commands appear as "
  "violations (expected 0 once the instrument features are merged); the audit is regenerated, never hand-edited; tests "
  "named here pass",
  ["docs/cli/studio-action-audit.md", "docs/cli/studio-action-audit.json"],
  "Behaviour: the coverage of studio actions by the CLI is an enumerated, regenerated record rather than an assertion "
  "(C20-R2). Basis: Memon, Banerjee and Nagarajan 2003, doi:10.1109/WCRE.2003.1287256 (enumerate a GUI's actions "
  "automatically).",
  "An IA item, legacy command or experiment-used command has no row, or a violation is hidden.",
  "docs/round4/ux/ia-catalogue.json; `studio --help --json`; frozen experiments-r6.md.",
  [("Who writes the audit?", "A `python -I` generator from the IA catalogue, the catalog and the entries; an action "
    "with no studio command yet is listed as `planned: R6-NNN`, never dropped."),
   ("Legacy `midigenesis` commands?", "Listed with their studio equivalent or `legacy only`; they stay available, but "
    "no Round 6 experiment may use one."),
   ("Native code?", "None; docs plus governance checks only.")],
  "Architecture: a `python -I` generator under tests/cli/studio/audit/ joins the IA catalogue "
  "(docs/round4/ux/ia-catalogue.json), `midigenesis_ws studio --help --json`, the legacy command lists and the "
  "frozen experiment entries into docs/cli/studio-action-audit.json and renders the Markdown from it. Qt-free "
  "boundary: docs and governance checks only, no C++, CMake or link change. Tests: "
  "governance.r6_studio_action_audit regenerates the JSON and fails on a stale Markdown or a hidden violation; "
  "docs.r6_studio_action_audit checks every IA item and legacy command has a row.")

F(63, "Provider, consent and budget commands (offline default, mock and replay)", "L",
  [R + "061", R + "032", R + "107", R + "108"], "T15",
  "build", "offline", ["C10-R1", "C11-R1", "C12-R1", "C12-R3"], [],
  ["src/cli/studio_provider.cpp", "docs/cli/provider-state.md", "tests/cli/studio/provider/"],
  "`studio provider list|show|select`, `studio consent show|record`, `studio budget show|check`: offline is the default "
  "and needs no flag; `--provider mock:<script>` (the R6-032 fault-injection decorator over the existing "
  "ScriptedModelProvider class in include/midigenesis/ai/provider.h; the plan-level MockProvider class of "
  "include/midigenesis/ai/ai.h stays the offline parser double) and `--provider replay:<cassette>` (the one "
  "replay class: the existing ReplayProvider of include/midigenesis/ai/audit.h in the strict request-hash mode R6-107 "
  "adds, serving the single Round 5 cassette corpus built by R6-108) are selectable and labelled `mock` or `replay` "
  "respectively in output and manifests (`provider_class`, the label R6-107 defines for the replay class; both are isMock true "
  "and 0 USD, and neither is ever labelled live); the order-based MG-180 replay mode is not selectable from the CLI, so there is one replay "
  "semantics; consent is "
  "recorded non-interactively only with `consent record --scope <scope> --i-agree` and stored in the workspace; a "
  "command that would call a provider without recorded consent exits 8; budget reservation is checked before dispatch "
  "(exit 9 when the reservation fails); a provider failure exits 10 and reports the terminal state, never switching to "
  "another provider or resending an uncertain request. Optional extension (not part of pass; needs a new owner cap): a "
  "host-injected Claude or loopback Qwen provider through the same commands",
  ["core.r6_studio_provider_select", "core.r6_studio_consent_flag", "core.r6_studio_no_fallback", "cli.r6_studio_provider"],
  "Default state is offline with zero outbound connections; mock runs are labelled `mock` and replay runs `replay` "
  "(both isMock true, 0 USD); consent is never "
  "recorded without `--i-agree`; a mock timeout, refusal, malformed reply and uncertain delivery each end in exit 10 "
  "with the documented state and no second provider call; budget refusal exits 9; tests named here pass",
  ["docs/cli/provider-state.md", "cli.r6_studio_provider transcript"],
  "Behaviour: experiments set provider, consent and budget state explicitly from the command line, and the CLI keeps the "
  "offline, no-silent-fallback and at-most-once rules (C10-R1, C12-R3). Basis: Biderman et al. 2024, arXiv:2405.14782 "
  "(reproducible LLM evaluation needs the exact model and configuration recorded with each result).",
  "A consent record appears without the explicit flag, a mock or replay result is unlabelled or carries the other "
  "label, a failure switches provider or "
  "resends, or an offline run opens a socket.",
  "R6-032 authored fault scripts; R6-108 cassettes of stored redacted Round 5 exchanges (no new provider call).",
  [PROV_Q,
   ("Real providers from the CLI?", "Not in this feature: mg_studio_cli is Qt- and network-free; selecting `claude` or "
    "`local` exits 7 with `studio.provider.unavailable_in_cli`. The optional extension is out of pass."),
   ("Where is consent stored?", "In the workspace's existing consent record (src/ai/consent_policy.cpp semantics); "
    "never in a CLI config file; no credentials in the workspace."),
   ("Replay input?", "An R6-106 cassette (SessionAudit records plus provenance) read through auditFromJson and served "
    "by ReplayProvider in strict mode; a request-hash miss is a provider failure (exit 10, `replay.diverged`), never a "
    "fallback; `redactionAltered` is carried in the output."), EXIT_Q],
  PLAN_CORE + " Provider objects come from the existing Qt-free ScriptedModelProvider (behind the R6-032 decorator) and "
  "ReplayProvider (strict mode, R6-107) wrapped by BudgetedProvider (include/midigenesis/ai/budget.h); no new "
  "provider class is added here.")

F(64, "Headless AI song flow command", "L", [R + "061", R + "063", R + "068"], "T15", "build", "offline",
  ["C01-R3", "C03-R4", "C20-R4"], [],
  ["src/cli/studio_song.cpp", "tests/cli/studio/song/"],
  "`studio song create --brief brief.json [--provider ...] [--until brief|plan|review|generate|approve] [--approve]` "
  "drives the same Qt-free flow the studio uses (src/composer/ai_song_flow.cpp, src/orchestration/llm_song_plan.cpp, "
  "full_song_workflow.cpp): brief to plan to review to generate, stopping at `--until`; the approve step needs the "
  "explicit `--approve` flag; prompts and assignments are saved before any provider request; the offline fallback, when "
  "taken, is announced in the result (`fallback: {used, reason}`), never silent; `studio song status` reports the step, "
  "plan text hash and revision",
  ["core.r6_studio_song_flow", "core.r6_studio_song_fallback_announced", "cli.r6_studio_song"],
  "With the mock provider a brief reaches each `--until` step with the same plan text and revision content hash as the "
  "studio flow on the same seed; offline mode produces a song with `fallback.used=false` and no provider object; a "
  "mock failure stops with exit 10 and `fallback` stated; nothing is approved without `--approve`",
  ["cli.r6_studio_song transcripts per step"],
  "Behaviour: the AI-first song flow runs headless with the same steps and announcements as the studio (C01-R3), and "
  "every step leaves a recorded plan and revision (C03-R4, C20-R4). Basis: Sandve et al. 2013, "
  "doi:10.1371/journal.pcbi.1003285 (record intermediate results and random seeds).",
  "The CLI and studio flows give different plans or revisions for the same mock script and seed, a fallback is silent, "
  "or a song is approved without the flag.",
  FIX + "; R6-032 mock scripts.",
  [PROV_Q,
   ("Autonomous promotion?", "No; the flow works on a draft branch and promotion stays an explicit `studio branch "
    "promote` (R6-068)."),
   ("Brief format?", "The R6-004 JSON sidecar fields (tempo, metre, key, length, sections) plus prose; validated "
    "before any step."),
   ("Resume after a stop?", "`studio song create --resume` continues from the saved step; it never resends an "
    "uncertain request: the journal marks it and the command exits 7 unless `--abandon-uncertain` is given, which "
    "records the uncertain request as abandoned in the manifest (the scripted default for experiments) and continues "
    "without resending.")],
  PLAN_CORE + " The GUI page src/gui/ai_song_flow.cpp is not changed; parity is checked by R6-071 and the R6-207 "
  "driver.")

F(65, "Role task and proposal commands", "L", [R + "061", R + "063"], "T15", "build", "offline",
  ["C04-R1", "C05-R4", "C07-R3"], [],
  ["src/cli/studio_roles.cpp", "src/cli/studio_proposals.cpp", "tests/cli/studio/roles/"],
  "`studio role list|show|run <role> --task ...` and `studio proposals list|show|accept|reject`: role tasks run through "
  "the durable role loops with the role's curated propose-only tool subset; every role output is a staged proposal and "
  "only `proposals accept <id> --base <revision>` commits it, with lock and stale-revision checks; tool-loop events "
  "are printed as JSON lines with `--events`. Critique commands are split out into R6-209 (review finding 14)",
  ["core.r6_studio_role_run", "core.r6_studio_proposal_accept", "cli.r6_studio_roles"],
  "All 20 role profiles are listed; a mock role run yields a staged proposal and no commit; accept on a stale base exits "
  "7; accept on a locked unit exits 7 with the lock named; tests named here pass",
  ["cli.r6_studio_roles transcript"],
  "Behaviour: role tasks and approvals are scriptable with the same staging and checks as the studio (C04-R1, C07-R3), "
  "and their traces are machine-readable (C05-R4). Basis: Yang et al. 2024, arXiv:2405.15793 (agents act through "
  "explicit commands with feedback rather than free-form edits).",
  "A role output commits without accept, or accept ignores a lock or stale base.",
  FIX + "; R6-032 mock role replies.",
  [PROV_Q, EXIT_Q,
   ("Which roles?", "The existing 20 role profiles; no new role."),
   ("Tool subset?", "Unchanged per-role curated subset (at most 20 strict, propose-only tools)."),
   ("Bulk accept?", "No; one proposal per accept call, so every acceptance is an explicit, recorded person action.")],
  PLAN_CORE + " Uses src/orchestration/role_task_cards.cpp and approval_inbox.cpp.")

F(209, "Critique commands", "L", [R + "061", R + "063", R + "065"], "T15", "build", "offline",
  ["C04-R3", "C06-R1"], [],
  ["src/cli/studio_critique.cpp", "tests/cli/studio/critique/"],
  "Split from R6-065 (review finding 14). `studio critique run [--critic independent|role] [--revision <token>]` and "
  "`studio critique show <id>`: the independent critic uses the existing deterministic critic "
  "(src/orchestration/independent_critic.cpp) and durable critique (durable_critique.cpp, critique_iteration.cpp); a "
  "role critic runs on the mock or replay provider only through the R6-063 selection and returns a staged critique, "
  "never a commit; output carries `diagnostic, not quality` and the critic thresholds used. Later verbs of the same "
  "group (`critique check`, `critique counterfactual`, `critique consistency`) are registered by R6-159, R6-161 and "
  "R6-162 in their own files",
  ["core.r6_studio_critique_run", "cli.r6_studio_critique"],
  "The independent critic report is byte-identical across runs and equal to the studio's critique of the same "
  "revision; a mock role critique is labelled `mock` and commits nothing; tests named here pass",
  ["cli.r6_studio_critique transcript"],
  "Behaviour: critique is scriptable with the same deterministic findings as the studio (C06-R1) and its provider "
  "commentary is labelled (C04-R3). Basis: Yang et al. 2024, arXiv:2405.15793.",
  "Critique output differs across runs, a role critique commits, or a mock critique is unlabelled.",
  FIX + "; R6-032 mock critic replies.",
  [PROV_Q, EXIT_Q,
   ("Threshold?", "The shipped 0.15 default (independent_critic.h); `--threshold` is recorded in the result."),
   ("Listening claims in commentary?", "Still rejected as today; the rejection is reported in the result.")],
  PLAN_CORE)

F(66, "Plan edit and MGL apply commands", "L", [R + "061"], "T15", "build", "offline",
  ["C01-R2", "C02-R4", "C05-R3"], [],
  ["src/cli/studio_plan.cpp", "tests/cli/studio/plan/"],
  "`studio plan show|diff|apply --mgl song.mgl [--base <revision>]` and `studio plan lint`: apply parses, validates and "
  "lints the MGL, compiles it through the workspace compile guard into a staged change and commits it atomically; "
  "lint errors and fix hints are returned as structured diagnostics with the MGL exit-code mapping; `--dry-run` returns "
  "the diff by track and section without committing",
  ["core.r6_studio_plan_apply", "cli.r6_studio_plan"],
  "Applying an R6-004 song gives the same revision content hash as `midigenesis mgl compile` plus `midigenesis_ws "
  "import` of the result; an invalid MGL file exits 4 or 5 with located diagnostics and leaves the project unchanged; "
  "tests named here pass",
  ["cli.r6_studio_plan transcript"],
  "Behaviour: a written plan enters the workspace headless with parse and lint checks before any commit (C01-R2, C02-R4, "
  "C05-R3). Basis: Wilson et al. 2014, doi:10.1371/journal.pbio.1001745 (make incremental, checked changes).",
  "An invalid plan changes the project, or CLI and compile-plus-import results differ.",
  FIX,
  [COMMON_Q, DRY_Q,
   ("Locked regions?", "A plan apply touching a locked unit is refused with exit 7 and the lock named."),
   ("Lint severity?", "Errors refuse; warnings are returned and do not block, as in the studio.")],
  PLAN_CORE + " Uses src/workspace/plan_bridge.cpp and mgl_compile_guard.cpp.")

F(67, "Edit-op and lock commands", "L", [R + "061"], "T15", "build", "offline",
  ["C07-R1", "C07-R3", "C07-R4", "C05-R2"], [],
  ["src/cli/studio_edit.cpp", "docs/cli/schema/edit-ops.schema.json", "tests/cli/studio/edit/"],
  "`studio edit apply --ops ops.json --base <revision>` applies piano-roll edit operations by note id (add, remove, "
  "modify pitch/onset/duration/velocity, move, quantise, transpose selection) with the same op vocabulary and bounds as "
  "src/pianoroll/edit.cpp and the bounded note patches (at most 512 ops); `studio lock add|remove|list` covers track, "
  "section, bar region, note and chord locks; every apply is one atomic commit with lock and stale-revision checks and "
  "returns the changed note ids",
  ["core.r6_studio_edit_ops", "core.r6_studio_locks", "cli.r6_studio_edit"],
  "Each op type changes only its target notes (checked by diff); an op touching a locked unit exits 7 with the lock "
  "named and no change; a stale base exits 7; the same op file gives the same revision as the studio edit path on the "
  "fixture (checked by the R6-207 driver); tests named here pass",
  ["cli.r6_studio_edit transcript"],
  "Behaviour: note-level edits and locks are scriptable with the commit-time checks the paper describes (C07-R1, C07-R3, "
  "C07-R4) and bounded patches fail visibly (C05-R2). Basis: Yang et al. 2024, arXiv:2405.15793 (an edit command that "
  "validates and rejects bad edits immediately).",
  "An op changes a note outside its target, a locked unit changes, or a stale edit commits.",
  FIX,
  [COMMON_Q, DRY_Q,
   ("Op format?", "JSON array per docs/cli/schema/edit-ops.schema.json; note ids from `studio snapshot`."),
   ("More than 512 ops?", "Refused with exit 5 and the bound named; split across commits."),
   ("Who may lock?", "The person (CLI host); locks made here are the same records the studio shows.")],
  PLAN_CORE + " src/pianoroll/edit.cpp is Qt-free and reused; no new mutable score.")

F(68, "Branch, promote, merge, restore and history commands", "L", [R + "061", R + "025"], "T15", "build", "offline",
  ["C09-R2", "C09-R3", "C07-R2"], [],
  ["src/cli/studio_branch.cpp", "tests/cli/studio/branch/"],
  "`studio branch list|create|switch|promote|merge|diff`, `studio revision restore|show`, `studio history list|search`: "
  "promotion needs `--branch <name> --promote` named explicitly (person action, as in the studio); merge reports "
  "conflicts as JSON and commits nothing while any is unresolved; restore creates a new revision, never overwrites; "
  "all calls go through the service path R6-025 adds for midigenesis_ws and MCP, so the studio family adds no second "
  "promotion implementation",
  ["core.r6_studio_branch", "cli.r6_studio_branch"],
  "Promote, merge and restore from the studio family give the same revisions as the R6-025 commands and the studio "
  "path on fixtures; stale bases exit 7; merge with conflicts leaves the target branch unchanged; tests named here pass",
  ["cli.r6_studio_branch transcript"],
  "Behaviour: branch isolation, promotion and exact restoration are scriptable (C09-R2, C09-R3) with atomic commits "
  "(C07-R2). Basis: Missier et al. 2016, doi:10.1002/cpe.3035 (recorded provenance lets two runs be differenced).",
  "A promotion happens without the explicit flag, a conflicted merge commits, or restore overwrites history.",
  "Workspace fixtures with two branches and planted conflicts.",
  [COMMON_Q, DRY_Q,
   ("Autonomous promotion?", "Never; the flag pair names the branch and the action, recorded as a person action."),
   ("Overlap with R6-025?", "R6-025 owns the service-level promote and merge; this feature only exposes it in the "
    "studio family with the envelope, catalog and exit codes.")],
  PLAN_CORE + " Uses src/workspace/branch_switch.cpp, candidate_promotion.cpp, selective_merge.cpp, revision_restore.cpp.")

F(69, "Album, export, analyze and metrics commands on workspace revisions", "L", [R + "061", R + "005"], "T15", "build", "offline",
  ["C18-R1", "C08-R4", "C13-R1", "C09-R4"], [],
  ["src/cli/studio_album_export.cpp", "tests/cli/studio/album_export/"],
  "`studio album create|add-track|order|check|export`, `studio export --format mid|musicxml|mgproj|archive|package "
  "--revision <token> --out <dir>`, `studio analyze [--all] --revision <token>` and `studio metrics --revision "
  "<token>` (also `--seeds <list>` for analysis over several realisations): the one `analyze --all` implementation of "
  "Round 6 (review finding 2: no second one on `midigenesis`), using the same album store, exporters and metric "
  "registry the studio uses, applied to a named revision; exports "
  "write a manifest with revision token, content hash and engine version; metric output labels unknown values and "
  "states `diagnostic, not quality`",
  ["core.r6_studio_album", "core.r6_studio_export_manifest", "cli.r6_studio_analyze"],
  "Exports of a fixture revision are byte-identical to the studio export of the same revision; `analyze --all` lists "
  "every registered metric; unknown values are never printed as 0; album check reports palette and order results; "
  "tests named here pass",
  ["cli.r6_studio_album_export transcript", "export manifests"],
  "Behaviour: album, export and analysis steps of an experiment run headless on an exact revision (C18-R1, C08-R4, "
  "C09-R4) with metrics labelled as diagnostics (C13-R1). Basis: Pimentel et al. 2021, "
  "doi:10.1007/s10664-021-09961-9 (hidden state and out-of-order manual steps break reproducibility).",
  "A studio and CLI export of the same revision differ, or a metric is dropped or printed as 0 when unknown.",
  FIX + "; album fixtures from R6-004 songs.",
  [COMMON_Q,
   ("Overlap with `midigenesis analyze`?", "The legacy command keeps its current behaviour; every Round 6 experiment "
    "uses `studio analyze --all [--seeds]` here, which also accepts `--mgl <file>` for scores outside a workspace; "
    "R6-005 at most supplies registry API, not a second command."),
   ("Archive scope?", "Portable archive without transcripts by default, as in the studio."),
   ("Output location?", "Only the `--out` directory outside the workspace; exports are derivatives.")],
  PLAN_CORE + " Uses src/workspace/album_store.cpp, src/composer/album.cpp, src/export/package.cpp, "
  "src/export/production_midi.cpp, src/workspace/archive.cpp and the metric registry.")

F(70, "Batch and script mode with transactional execution and transcript", "L", [R + "061", R + "068"], "T15",
  "build", "offline", ["C20-R4", "C20-R3", "C07-R2"], [],
  ["src/cli/studio_script.cpp", "docs/cli/schema/studio-script.schema.json", "tests/cli/studio/script/"],
  "`studio run --script steps.jsonl [--atomic] [--continue-on-error] --transcript out.jsonl`: each line is one studio "
  "request envelope; lines may reference earlier results (`{\"$ref\": \"3.result.revision\"}`); `--atomic` executes "
  "the whole script on a fresh draft branch and fast-forwards the target branch in one commit only when every line "
  "succeeds, otherwise the target is untouched and the draft is kept for inspection; the transcript records per line "
  "the request hash, exit code, result hash, revision tokens and provider labels, plus a header with binary sha256, "
  "fixture hash, seeds and clock; `studio replay --transcript t.jsonl` re-executes and reports per-line identity",
  ["core.r6_studio_script_atomic", "core.r6_studio_script_refs", "cli.r6_studio_script", "cli.r6_studio_replay"],
  "An atomic script with a planted failing line leaves the target branch unchanged; a passing script commits once; "
  "replay of a transcript on the same build reports 100% line identity on fixtures; transcript validates against its "
  "schema; tests named here pass",
  ["cli.r6_studio_script transcripts", "docs/cli/schema/studio-script.schema.json"],
  "Behaviour: whole experiment procedures run as one recorded, re-executable script with all-or-nothing effect on the "
  "target branch (C20-R4, C07-R2), and the transcript is the trail the paper's negatives can point to (C20-R3). Basis: "
  "Sandve et al. 2013, doi:10.1371/journal.pcbi.1003285 (record every step that produced a result); Pimentel et al. "
  "2021, doi:10.1007/s10664-021-09961-9 (execution order must be explicit).",
  "An atomic script leaves partial changes, a transcript line lacks its hashes or exit code, or replay differs on the "
  "same build.",
  FIX + "; authored scripts in tests/cli/studio/script/.",
  [("Script format?", "JSON lines, one mg.studio.cli/1 envelope per line; comments not allowed; schema in "
    "docs/cli/schema/studio-script.schema.json."),
   ("Provider lines in atomic mode?", "Allowed for mock and replay; consent and budget are checked before the first "
    "line, so a script never stops half-way on a consent refusal."),
   ("Kill during a script?", "The draft branch holds the partial work; the target branch is unchanged; recovery is the "
    "existing startup recovery; measured in E24."),
   ("Nested scripts?", "Not allowed; exit 2.")],
  PLAN_CORE + " Atomicity uses the branch commands of R6-068 (draft branch plus one fast-forward commit), not a new "
  "transaction mechanism.")

F(71, "CLI-GUI parity map and governance check", "L",
  [R + "062", R + "063", R + "064", R + "065", R + "066", R + "067", R + "068", R + "069", R + "070", R + "209"],
  "T15", "build", "offline", ["C20-R2"], [],
  ["docs/cli/parity-map.json", "tests/cli/studio/parity/"],
  "A parity map links every IA catalogue `action` and `dialog` (docs/round4/ux/ia-catalogue.json) and every studio "
  "command id to a studio CLI command, or to an exemption class with a reason (presentation-only: theme, layout, panel "
  "focus, playback transport, tour); each mapped row names its command group (compose: song, plan, edit, lock; manage: "
  "branch, album, export, provider, roles, critique) and the fixture it runs on; `governance.r6_cli_parity` fails when "
  "an item has neither a mapping nor an exemption or the map is stale; every mapped CLI command runs on its fixture. "
  "The offscreen GUI-path driver is split out (review finding 14) into R6-207 (compose groups) and R6-208 (manage "
  "groups)",
  ["governance.r6_cli_parity", "cli.r6_parity_execute"],
  "Every IA action and dialog is mapped or exempt with a reason (0 unmapped); every mapped command runs on its fixture "
  "and writes its revision content hash; tests named here pass",
  ["docs/cli/parity-map.json", "cli.r6_parity_execute hash records"],
  "Behaviour: every studio action used in an experiment has a CLI equivalent, and the claim is checked by enumeration, "
  "not asserted (C20-R2). Basis: Memon, Banerjee and Nagarajan 2003, doi:10.1109/WCRE.2003.1287256 (GUI ripping: "
  "enumerate a GUI's actions automatically to test them).",
  "An IA action is neither mapped nor exempt, or a mapped CLI command cannot run on its fixture.",
  "docs/round4/ux/ia-catalogue.json; R6-004 songs; workspace fixtures.",
  [("Exemptions?", "Only presentation-only items (theme, layout, focus, folding, playback transport, tour, about); each "
    "carries a one-line reason; anything that changes the song, provider state or files must map."),
   ("New IA items later?", "The governance check fails until the new item is mapped or exempt."),
   ("Why split?", "The map and its check are data plus Python; the Qt driver is native work per command group, so it "
    "lives in R6-207 and R6-208.")],
  "Architecture: docs/cli/parity-map.json is data (IA item or studio command id to CLI command or exemption class, "
  "command group and fixture); a `python -I` governance check (inserting its own directory into sys.path because "
  "`-I` leaves it out) validates coverage and staleness, and cli.r6_parity_execute runs every mapped CLI command "
  "on its fixture. Qt-free boundary: no C++ or CMake; mg_core and mg_studio_cli are unchanged, and the GUI-path "
  "driver is R6-207/R6-208. Tests: governance.r6_cli_parity fails on a planted unmapped IA item and on a stale "
  "map; cli.r6_parity_execute writes hash records in the shape the drivers use.")

F(207, "Offscreen GUI-path parity driver: compose groups", "L", [R + "071", R + "064", R + "066", R + "067"], "T15",
  "build", "offline", ["C20-R2", "C07-R1"], [],
  ["tests/r6/parity/gui_path_driver.cpp", "tests/r6/parity/groups_compose.cpp", "tests/r6/parity/CMakeLists.txt"],
  "Split from R6-071 (review finding 14). An offscreen Qt test executable (QT_QPA_PLATFORM=offscreen) that executes "
  "each mapped action of the compose groups (song flow, plan apply, edit ops, locks) through the studio's own "
  "controller code on its fixture and writes the resulting revision content hash and export hash, one record per "
  "mapped action, in the same JSON shape as cli.r6_parity_execute so CLI and GUI paths can be compared; the driver "
  "core (fixture loading, hash records) is shared with R6-208",
  ["ux.r6_parity_driver_compose"],
  "Every compose-group row of docs/cli/parity-map.json produces one driver hash record; a planted mismatch (a fixture "
  "edited between the runs) is reported with the first differing field; tests named here pass",
  ["ux.r6_parity_driver_compose hash records"],
  "Behaviour: the GUI path of every mapped compose action can be executed headless and compared with the CLI path "
  "(C20-R2, C07-R1). Basis: Memon, Banerjee and Nagarajan 2003, doi:10.1109/WCRE.2003.1287256.",
  "A mapped compose action cannot be driven, or the driver writes no hash record for it.",
  "docs/cli/parity-map.json; R6-004 songs; workspace fixtures.",
  [("GUI driver platform?", "QT_QPA_PLATFORM=offscreen, as the existing GUI tests; no screen, no listening."),
   ("Pixel clicks?", "None; controller methods are called directly, as the studio's own actions do."),
   ("Provider actions?", "Mock and replay only through the same R6-063 selection as the CLI.")],
  "Architecture: an offscreen Qt test executable (tests/r6/parity/gui_path_driver.cpp plus groups_compose.cpp, "
  "QT_QPA_PLATFORM=offscreen) drives the studio's own controller code for each mapped compose action and writes "
  "one hash record per action in the cli.r6_parity_execute JSON shape. Qt-free boundary: the driver is test-only, "
  "links the GUI library and is never shipped; mg_core and mg_studio_cli are unchanged and gain no Qt dependency. "
  "Tests: ux.r6_parity_driver_compose runs every compose row of the parity map on its fixture and checks the "
  "records validate and are byte-identical across two runs.")

F(208, "Offscreen GUI-path parity driver: manage groups", "L",
  [R + "207", R + "063", R + "065", R + "068", R + "069", R + "209"], "T15", "build", "offline", ["C20-R2", "C09-R2"],
  [],
  ["tests/r6/parity/groups_manage.cpp"],
  "Split from R6-071 (review finding 14). Adds the manage groups (branch, promote, merge, restore, album, export, "
  "provider and consent state, role tasks, proposals, critique) to the R6-207 driver: each mapped action runs through "
  "the studio's controller code on its fixture and writes the same hash records",
  ["ux.r6_parity_driver_manage"],
  "Every manage-group row of docs/cli/parity-map.json produces one driver hash record; together with R6-207 every "
  "mapped row has a record; tests named here pass",
  ["ux.r6_parity_driver_manage hash records"],
  "Behaviour: the GUI path of every mapped manage action can be executed headless and compared with the CLI path "
  "(C20-R2, C09-R2). Basis: Memon, Banerjee and Nagarajan 2003, doi:10.1109/WCRE.2003.1287256.",
  "A mapped manage action cannot be driven, or a mapped row lacks a record.",
  "docs/cli/parity-map.json; workspace fixtures with two branches; album fixtures.",
  [("Promotion in the driver?", "Through the studio's explicit promote action with a scripted person decision, as in "
    "the CLI `--promote` flag."),
   ("Consent actions?", "Recorded through the studio's consent dialog controller with the scripted decision; no "
    "provider is contacted.")],
  "Architecture: adds tests/r6/parity/groups_manage.cpp to the R6-207 executable, reusing its fixture loader and "
  "hash-record writer for the manage groups (branch, promote, merge, restore, album, export, provider and consent "
  "state, roles, proposals, critique). Qt-free boundary: test-only Qt code, not shipped; no product source or link "
  "change. Tests: ux.r6_parity_driver_manage runs every manage row of the parity map and checks the records "
  "validate and repeat byte-identically.")

F(72, "Studio CLI guide and experiment cookbook", "L", [R + "062", R + "071"], "T15", "research-only", "offline",
  ["C20-R3"], [],
  ["docs/cli/README.md", "docs/cli/cookbook-experiments.md", "docs/cli/exit-codes.md"],
  "User and agent documentation for the studio family: overview, envelope, exit-code table, determinism flags, provider "
  "and consent rules, script mode, and a cookbook with one worked, runnable script per Round 6 experiment family "
  "(ablation, calibration, persistence, edit contracts, provider fault grid, album), each executed by the docs test on "
  "fixtures with the mock provider",
  ["governance.r6_cli_docs", "docs.r6_cli_cookbook_runs"],
  "Every catalogued command is documented; the exit-code table matches the catalog; every cookbook script runs offline "
  "and its transcript is checked; tests named here pass",
  ["docs/cli/cookbook-experiments.md", "cookbook transcripts"],
  "Behaviour: a Claude Code session can learn and run the experiment procedures from the docs and catalog alone (C20-R3). "
  "Basis: Pineau et al. 2021, arXiv:2003.12206 (reproducibility checklists ask for complete, runnable procedures).",
  "A cookbook script fails, or a command or exit code is undocumented.",
  "R6-004 fixtures; R6-032 mock scripts.",
  [("Who reads it?", "Claude Code sessions and the research lead, whose research session runs in the Claude desktop "
    "app (Code tab) or the terminal CLI in its own worktree; every recipe is a plain command line that works the same "
    "from either; written in plain English, short sentences."),
   ("Real provider examples?", "None; mock and replay only, with the optional extension named as out of pass."),
   ("Docs test runs binaries?", "Yes, the Release midigenesis_ws from the gate build; no new native code.")],
  "Architecture: Markdown under docs/cli/ (README, exit codes, cookbook) plus a `python -I` checker that diffs the "
  "documented commands and exit codes against `midigenesis_ws studio --help --json` and executes each cookbook "
  "script with the mock provider on fixtures. Qt-free boundary: no C++ or CMake; the checker runs the Release "
  "midigenesis_ws from the gate build. Tests: governance.r6_cli_docs fails on an undocumented command or exit "
  "code; docs.r6_cli_cookbook_runs runs every recipe offline and compares its transcript.")

F(73, "E23 CLI-GUI parity and determinism of studio actions", "L",
  [R + "002", R + "004", R + "032", R + "061", R + "071", R + "112", R + "207", R + "208"], "T15", "experiment",
  "offline",
  ["C20-R2", "C20-R1", "C03-R4"], ["E23"], ["tests/r6/e23/", "docs/round6/results/E-23/"],
  "Run E23: every mapped studio action through the CLI and through the offscreen GUI-path driver on frozen fixtures; "
  "repeat the CLI in fresh processes; compare revision content hashes, export hashes and stdout bytes",
  ["research.r6_e23"], "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-23/result.md"],
  "See E23. Basis: Memon, Banerjee and Nagarajan 2003, doi:10.1109/WCRE.2003.1287256; Collberg and Proebsting 2016, "
  "doi:10.1145/2812803 (repeatability must be checked by re-running, not assumed).",
  "See E23 null rule.", FIX + "; R6-071 parity map; R6-207 and R6-208 driver; R6-032 mock scripts.",
  [("Which actions?", "Every action mapped in docs/cli/parity-map.json at the frozen revision; exempt items excluded and "
    "counted."),
   ("Provider actions?", "Mock and replay only; both arms use the same script and seed."),
   ("Clock?", "Fixed `--clock` in both arms; any field that still differs is reported, not masked.")],
  "Architecture: the R6-002 runner reads the frozen entry E23 (hash-checked) and drives only `midigenesis_ws "
  "studio` commands from the R6-061 table, with JSON in and out, plus the pinned R6-207/R6-208 parity driver "
  "binary for the GUI arm; the experiment adds only `python -I` scripts and frozen inputs under tests/r6/e23/ and "
  "writes results to docs/round6/results/E-23/ with manifest, attempts and deviations. Qt-free boundary: no "
  "product source, CMake or link change; the scripts insert scripts/r6/ into sys.path explicitly and import the "
  "one stats package, and every product action goes through the shipped Release binaries named in the manifest. "
  "Tests: research.r6_e23 first runs the runner self-check and a dry run on a two-unit subset with the mock "
  "provider (manifest complete, outcome field present), then the full registered run; replay cells are taken only "
  "from the frozen E33 census (R6-112).")

F(74, "E24 script-mode transactional integrity and replay", "L",
  [R + "002", R + "004", R + "032", R + "061", R + "070"], "T15", "experiment", "offline",
  ["C07-R2", "C09-R1", "C20-R4"], ["E24"], ["tests/r6/e24/", "docs/round6/results/E-24/"],
  "Run E24: atomic and per-line scripts with planted failing lines and seeded process kills; recover and inspect the "
  "target branch; replay every transcript on a fresh copy",
  ["research.r6_e24"], "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-24/result.md"],
  "See E24. Basis: Sandve et al. 2013, doi:10.1371/journal.pcbi.1003285; Missier et al. 2016, doi:10.1002/cpe.3035.",
  "See E24 null rule.", FIX + "; 24 authored scripts, one per R6-004 song.",
  [("Kill method?", "TerminateProcess on the midigenesis_ws process at seeded line boundaries and inside the commit "
    "call, as the existing fault-injection tests; not power loss."),
   ("Overlap with E08?", "E08 kills over real histories; E24 tests script-level all-or-nothing and replay."),
   ("Scripts frozen?", "Yes, hashed in the fixture manifest before the first run.")],
  "Architecture: the R6-002 runner reads the frozen entry E24 (hash-checked) and drives only `midigenesis_ws "
  "studio` commands from the R6-061 table, with JSON in and out; process kills use TerminateProcess on the child "
  "at seeded points; the experiment adds only `python -I` scripts and frozen inputs under tests/r6/e24/ and writes "
  "results to docs/round6/results/E-24/ with manifest, attempts and deviations. Qt-free boundary: no product "
  "source, CMake or link change; the scripts insert scripts/r6/ into sys.path explicitly and import the one stats "
  "package, and every product action goes through the shipped Release binaries named in the manifest. Tests: "
  "research.r6_e24 first runs the runner self-check and a dry run on a two-unit subset with the mock provider "
  "(manifest complete, outcome field present), then the full registered run.")

F(75, "E25 catalog sufficiency and provider-state honesty", "L",
  [R + "002", R + "004", R + "032", R + "061", R + "062", R + "063", R + "071", R + "206"] + INSTRUMENTS, "T15", "experiment", "offline",
  ["C20-R2", "C10-R1", "C11-R1", "C12-R3"], ["E25"], ["tests/r6/e25/", "docs/round6/results/E-25/"],
  "Run E25: a deterministic catalog-only client (no LLM) calls every catalogued command from `studio --help --json` "
  "with its documented example, schema-derived invalid inputs and provider-state cases; check exit codes, output "
  "schemas, egress, fallback, consent and resend; check that every action named by any frozen entry is in "
  "the catalog (the entry list is derived from the frozen experiments-r6.md `## Enn` headers, so it covers E01..E56 "
  "and any later entry, never a fixed range; by design it is: every instrument feature registers its group in the R6-061 table and is a "
  "predecessor of this feature, and governance.r6_studio_catalog_covers_entries enforces it at every gate)",
  ["research.r6_e25"], "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-25/result.md"],
  "See E25. Basis: Yang et al. 2024, arXiv:2405.15793; Nosek et al. 2018, doi:10.1073/pnas.1708274114 (fix the "
  "analysis before the data).",
  "See E25 null rule.", "Catalog at the frozen revision; R6-032 fault scripts; every frozen entry of experiments-r6.md (list derived from "
  "the file, currently E01..E56).",
  [("Why no LLM client?", "An LLM would mix model ability into the measurement; the client is a fixed program, so the "
    "result is about the catalog."),
   ("Egress measurement?", "Primary: an out-of-process poll of `Get-NetTCPConnection -OwningProcess <pid>` (no "
    "administrator rights) on every midigenesis_ws child; secondary: in-process network counters (the R6-032 mock "
    "is in-process, so no listener is needed and the expected connection count is zero); any connection counts."),
   ("Experiment action list?", "Extracted by a frozen script from every entry header of the frozen experiments-r6.md (derived, not a "
    "fixed range; currently E01..E56) before the run; hashed with the entry list; the "
    "same extraction as governance.r6_studio_catalog_covers_entries (R6-062)."),
   ("Exit codes checked against?", "The one R6-061 table; verdict-bearing commands are checked on `result.outcome`.")],
  "Architecture: the R6-002 runner reads the frozen entry E25 (hash-checked) and drives only `midigenesis_ws "
  "studio` commands from the R6-061 table, with JSON in and out, generated by a fixed catalog-only client from "
  "`studio --help --json`; the experiment adds only `python -I` scripts and frozen inputs under tests/r6/e25/ and "
  "writes results to docs/round6/results/E-25/ with manifest, attempts and deviations. Qt-free boundary: no "
  "product source, CMake or link change; the scripts insert scripts/r6/ into sys.path explicitly and import the "
  "one stats package, and every product action goes through the shipped Release binaries named in the manifest. "
  "Tests: research.r6_e25 first runs the runner self-check and a dry run on a two-unit subset with the mock "
  "provider (manifest complete, outcome field present), then the full registered run; egress is polled out of "
  "process with Get-NetTCPConnection.")

# ---------------------------------------------------------------- experiments
X(23, "CLI-GUI parity and determinism of studio actions",
  "For every studio action with a CLI equivalent, does the CLI give the same workspace result as the studio's own path "
  "on frozen fixtures, and is CLI output byte-identical across repeated runs in fresh processes?",
  ["C20-R2", "C20-R1", "C03-R4"], ["R6-073"],
  "Arms: (1) CLI `midigenesis_ws studio` call; (2) GUI path: the same action through the studio's controller code in "
  "the offscreen parity driver (R6-207 compose groups, R6-208 manage groups); (3) CLI repeat in a fresh process (baseline: same-build repeat). Ablation: "
  "CLI `--dry-run` vs committed run (proposed content hash must equal the committed one). Provider actions use the "
  "mock (R6-032) and replay arms with the same script and seed in both paths; replay cells exist only where the E33 "
  "census (R6-112, over the R6-108 cassettes) binds a session, and the mapped action is otherwise run on the mock only, labelled.",
  "Every mapped action in docs/cli/parity-map.json x 24 R6-004 songs x 3 seeds where the action takes a seed (census). "
  + CENSUS,
  "Identity rate of revision content hash (and export sha256 for export actions) CLI vs GUI path.",
  "CLI repeat identity of stdout bytes with fixed `--clock`; dry-run vs commit hash identity; count of IA actions with "
  "no CLI equivalent outside the declared exemptions (expected 0); exit-code agreement with the documented table.",
  CENSUS + " Mismatches are classified by action and first differing field.",
  "Stop after the full census; no early stop.", "offline",
  "Any CLI vs GUI mismatch on a mapped action, or any non-identical CLI repeat, not explained by a documented field.",
  "C20-R2 may say Round 6 experiments drove the product through a fixed, tested interface equivalent to the studio for "
  "the mapped actions.",
  "Not applicable for a census; an incomplete census is reported as incomplete and the paper says the CLI covers the "
  "listed commands only.",
  "Mismatching actions are named; results that used them are labelled CLI-path only and a bug is filed.")

X(24, "Script-mode transactional integrity and replay",
  "Does an atomic studio script commit all of its changes or none when a line fails or the process is killed, and does "
  "re-executing its transcript reproduce the same revisions?",
  ["C07-R2", "C09-R1", "C20-R4"], ["R6-074"],
  "Arms: `--atomic` scripts vs per-line (non-atomic) baseline. Conditions: no fault; one planted failing line at a "
  "seeded position; process kill at seeded line boundaries and inside the commit call. Replay: re-execute each "
  "transcript on a fresh copy of the fixture workspace. Ablation: `--dry-run` (no persistent change expected).",
  "24 authored scripts (one per R6-004 song: song create with the mock provider, plan apply, edits, locks, branch, "
  "critique, export) x 10 failure positions x 10 kill points (census). " + CENSUS,
  "All-or-nothing rate: fraction of atomic runs whose target branch holds either every change of the script or none.",
  "Replay identity rate of revision content hashes; partial-state count in the per-line baseline (expected above 0, "
  "showing the condition is sensitive); transcript completeness; recovery opens without integrity errors after every "
  "kill.",
  CENSUS + " Partial states are classified by line type and kill point.",
  "Census.", "offline",
  "Any atomic run leaving partial changes on the target branch, any accepted revision lost, or any replay mismatch on "
  "the same build.",
  "C07-R2 and C09-R1 may cite scripted all-or-nothing behaviour under process kill (not power loss); C20-R4 may say "
  "recorded transcripts re-execute.",
  "Not applicable for a census.",
  "Partial state or loss found: C07-R2/C09-R1 narrowed and a bug filed.")

X(25, "Catalog sufficiency and provider-state honesty",
  "Can a fixed client that reads only `studio --help --json` run every catalogued command with its documented example, "
  "get the documented exit code (R6-061 table) and schema-valid output, and reach every action the Round 6 "
  "experiments need, offline "
  "with no silent fallback, implicit consent or automatic resend?",
  ["C20-R2", "C10-R1", "C11-R1", "C12-R3"], ["R6-075"],
  "A deterministic catalog-only client (no LLM) generates calls only from the catalog: documented examples; "
  "schema-derived invalid inputs (each required argument missing, one wrong type); provider-state cases (offline "
  "default, mock, replay, mock timeout, refusal, malformed reply, uncertain delivery, consent absent and given by flag, "
  "budget exhausted). Baseline: hand-written reference calls for the same commands. Ablation: catalog with examples "
  "removed (schemas only).",
  "Every catalogued command x (examples + invalid cases + provider-state cases), census; plus the action list "
  "extracted from every entry of the frozen experiments-r6.md (list derived from the file's entry headers, currently "
  "E01..E56; every instrument feature is a predecessor, so the expected coverage is "
  "complete by design and a gap means a broken registration). " + CENSUS,
  "Fraction of catalogued commands whose documented example exits with the documented code and returns "
  "schema-valid output.",
  "Invalid inputs returning the documented usage or validation code (expected 100%); coverage of the actions of every frozen entry by "
  "the catalog (expected 100% by construction); outbound non-loopback connections, counted out of process (expected "
  "0); silent fallbacks or provider switches (expected 0); "
  "consent recorded without the explicit flag (expected 0); automatic resends of uncertain requests (expected 0); "
  "schema-only ablation success rate.",
  CENSUS + " Failures are classified by command group and case type.",
  "Census.", "offline",
  "Any catalogued example failing, any experiment action missing from the catalog, any outbound connection, silent "
  "fallback, implicit consent or automatic resend.",
  "The paper may say every Round 6 experiment ran through a documented, discoverable, offline CLI; C10-R1 and C12-R3 "
  "may cite the CLI provider-state census.",
  "Not applicable for a census.",
  "Missing or failing commands are named and dependent experiments flagged; any egress, fallback, implicit consent or "
  "resend corrects C10/C12 and files a bug.")
