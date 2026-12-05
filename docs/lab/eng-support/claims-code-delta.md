# Claims-versus-code delta audit (RP-168)

Audited commit: origin/main `1e7fa69446d241f07b2dabace0690ef746113fcc` (fetched 2026-12-03 with `git fetch`; every file
read with `MSYS_NO_PATHCONV=1 git show 1e7fa694:<path>` or `git grep`). All path:line references are on that commit.
Local binaries were not used as evidence: the main checkout's Release build (20:33) includes an uncommitted staged
merge (for example `src/cli/adherence_cli.cpp`, a new `midigenesis adherence` command) that is not on 1e7fa694.
Spec: `specs/rp-168-claims-code-delta/`. The lead merges these rows into `docs/lab/round6/paper-code-mismatches.md`.

## Part 1. Open and partly fixed items of the mismatch list

| # | Node | State | Evidence (path:line on 1e7fa694) | Remaining |
|---|---|---|---|---|
| 1 | C18 | open (scope note) | `src/composer/album.cpp:266-284` validates the harmonic signature and palette; `src/composer/album_metrics.cpp` never reads them; `album.cpp:254` accepts only `classic-v1` | Palette and signature not checked; one arc template; no duplication screen |
| 2 | C12-R3 | fixed | `src/workspace/retry_policy.cpp:60-66` puts 500/502/503 in Ambiguous, and `:93` maps Ambiguous to AskPerson; `src/ai/resilience.cpp:30,52-53` resends rate limits only (35851691) | none; `runWithRetryPolicy` (`retry_policy.cpp:422`) still has no caller in `src/` |
| 3 | C11 | partly fixed | pin option `src/ai/claude_connect.cpp:270-290,416-422`; requested-vs-served recorded `src/ai/audit.cpp:203` | The default is still the newest Opus (`claude_connect.cpp:229-243`); the paper should say "pinned when set, otherwise newest Opus, served id recorded" |
| 5 | C16 | partly fixed | code soft (872a6615) | `specs/215-mg-215-genre-specialist/spec.md:17` still defines tempo as met/missed by the hard range |
| 6 | C14 | fixed (docs) | caps unchanged `src/mcp/evolution_tools.cpp:1139-1141`, stated in the tool description `:1149` | none |
| 8 | C19-R1 | partly fixed | per-revision engine version `include/midigenesis/workspace/store.h:73-75`, migration 0009 | `screenOriginality` (`src/analysis/analysis.cpp:623`) still has no product caller; `ReferenceCorpus::add` keeps the source, not the provenance (`include/midigenesis/analysis/analysis.h:84-86`); the report has no detector id |
| 9 | C10 | partly fixed | tool results redacted (6a3fe843) | Still no check that a "local" server binds to loopback (`src/ai/consent_policy.cpp:22` trusts the profile kind) |
| 10 | C08 | partly fixed | MusicXML now lists every drop (`src/export/package.cpp:209-263`, 82c12f2a); the structure check also runs in bundles (`package.cpp:597`) | SMF v2 still rewrites same-pitch overlaps with no notice (`src/midi/smf.cpp:231-249`, `:317`) |
| 11 | C01-R4/C17 | partly fixed | NotesOnly key estimate (b95cdac8) | `promptAdherence`/`evaluateStructureAdherence` are called only from `tests/tools/hybrid_run_lib.cpp:172,178` and `metric_tool.cpp:276`; plan TEMPO/METER still replace the brief without comparison (`src/orchestration/llm_song_plan.cpp:414-421`) |
| 12 | C06 | partly fixed (docs) | reviser is still seeded regeneration (`src/orchestration/revision_specialist.cpp:195-197`) | `DurableCritiqueLoop` is reached only through `runFullSongWorkflow` (`full_song_workflow.cpp:434`), whose only caller is `tests/tools/real_validation.cpp:1491`; the critic copies constraints but does not use them (`independent_critic.cpp:59`) |
| 13 | C13 | open | CLI `analyze` emits the 39 `metricCatalog()` metrics plus 8 song descriptors (`src/cli/main.cpp:208-226`; `analysis.cpp:165-205`); the registry has 118 (`docs/metrics/README.md:5`) | `campaign` scores on the composite without guards (`src/evolution/campaign.cpp:160`); the four unknown-value rules are unchanged |
| 14 | C17-R4 | fixed | `src/mgl/compiler.cpp:147,395-396` (5189a7a7) | none |
| 15 | C03-R2 | open | `src/generators/catalog.cpp:181-182` ("read as 2") and `:247` `static_cast<int>`; drum energy thresholds at 0.5/0.6/0.8 only (`src/generators/rhythm_arrangement.cpp:112-131`) | Fractional density is silently truncated; energy below 0.5 has no effect |
| 16 | C20/C03 | partly fixed | compiler version recorded `src/export/package.cpp:478-479` (`_MSC_FULL_VER`) | No cross-compiler result is reported (paper-side) |
| 17 | credit | fixed | `.autonomy/ledger.json`: Round 5 has 28 pass, 3 pending, 1 in progress | none |
| 19 | C11-R2 | open (paper already right) | `src/ai/provider.cpp:185` "never measured by a probe request" | none in code |
| 23 | MGL grammar | partly fixed | `docs/mgl/grammar.md` complete (a68a277c) | `docs/mgl/model-reference.md` still has no BPM, CLEAR, LOCK or TENSION (0 grep hits) |

## Part 2. New findings (paper-relevant first; N1-N10 are the top 10)

**N1. Runnable roles: 14, not 9** (paper-relevant). Claim: `docs/lab/paper/manuscript.md:126,237,282,1273` "9 run".
Code: `src/orchestration/coordinator.cpp:33-43` lists 14 runnable roles (MG-614 added 5 specialists). Fix: qualify as
"pinned build: 9; current main: 14". Acceptance: `coordinatorRoles().size()` named in the text matches a core test.

**N2. Metric counts drifted** (paper-relevant). Claim: manuscript `:254,288,1297,2079` "110 metrics, 39 by CLI".
Code: the registry has 118 (`README.md:24`, `docs/metrics/README.md:5`); `analyze` emits 47 (`src/cli/main.cpp:208-226`).
Fix: cite the pinned values with the current 118/47. Acceptance: the `docs.counts` marker equals the cited value.

**N3. Construct and preset counts drifted** (paper-relevant). Claim: manuscript `:205,1203,2098` "126 constructs, 52
presets". Code: `docs/mgl/coverage-matrix.md:3` lists 129 constructs; `README.md:21` and `docs/catalog/README.md:5`
list 57 presets. Fix: label these counts as pinned-build values. Acceptance: the paper's counts table names the commit.

**N4. Per-role tool cap is 16, not 20** (paper-relevant). Claim: manuscript `:237` "at most 20 strict MCP tools" per
role. Code: `include/midigenesis/orchestration/role_tools.h:26` sets `kMaxRoleTools = 16`; 20 is the per-request
cap (`docs/guides/ai-composer.md:297,300`). Fix: say "at most 16 per role (20 per request)". Acceptance: the text
matches both constants.

**N5. "Platform-independent" determinism leans on libm** (paper-relevant for the Round 6 cross-compiler work). Claim:
`docs/guides/engines.md:74-77` "platform-independent" randomness and byte-identical MIDI. Code: the generators call
`std::sin/exp/pow/log` (`src/generators/catalog.cpp:157,694,814,822`; also `dynamical_systems.cpp`, `math_engines.cpp`),
whose results can differ between compilers. Fix: scope the claim to the same build, or add a cross-compiler hash test.
Acceptance: CI on VS 2022 and VS 2026 produces the same pinned MIDI hashes.

**N6. README round status is stale** (user-visible). Claim: `README.md:48-52,63` "Round 4 plan ... 610 cumulative ...
Round 4 pending". Code (ledger and CLAUDE.md on 1e7fa694): 611 records (MG-611), Round 5 MG-612..643 is active and 28 of 32 pass. Fix: update the
paragraph. Acceptance: a docs check compares README with the ledger's round counts.

**N7. The SMF overlap rewrite is not reported** (user-visible; extends item 10). Claim: `src/export/package.cpp:203,361`, the export lists what it could not
write (C08 "differences are enumerable"). Code: `src/midi/smf.cpp:317` calls
`resolveSameKeyOverlaps` with no warning, while MusicXML lists its drops (`package.cpp:361`). Fix: count the rewritten
notes in the export report. Acceptance: a fixture with one same-pitch overlap reports 1.

**N8. Loopback probe on opening AI settings** (user-visible, wording). Claim: `README.md:13-14` "networking is off
until you choose a mode". Code: `src/qt/local_detect.cpp:33` allows the loopback probe on `AiSettingsOpened` before any
acceptance. The privacy guide says "outbound", which a loopback probe does not breach. Fix: README says "no outbound
connection; opening AI settings checks only this computer". Acceptance: the text matches `probeAllowed`.

**N9. `album metrics` is missing from the top-level usage** (cosmetic). Claim: `src/cli_ws/ws_cli.cpp:109` lists
`show|set|add-track|sequence|check|history|export`. Code: `:1173` implements `metrics`, and `albumUsage` lists it
(`:999`). Fix: add it. Acceptance: a CLI test compares the verb lists.

**N10. A stale header comment** (cosmetic). Claim: `include/midigenesis/analysis/analysis.h:50` "metricCatalog() >= 30
named metrics". Code: it has 39 entries; the 118 metrics live in the registry. Fix: "39 legacy CLI metrics; see
metric_registry.h". Acceptance: the comment states the size tested by a core test.

## Area coverage

| Area | Findings |
|---|---|
| docs outside docs/lab (mgl, metrics, orchestration, guides) | N5, N8, item 23 |
| Round 5 contracts MG-612..643 | none new (album contracts match the code; item 1 is a scope note) |
| CLI help and usage | N9, item 13 |
| MCP tool descriptions and schemas | none (evolve.search caps match the schema; evaluate.metrics returns the registry) |
| 20 role profiles | N1, N4 |
| Metric and strategy counts (>=250 strategies: 292; >=100 metrics: 118) | N2, N3, N10 |
| README | N6, N8 |

Note: one read-only `gh run list` was run during the audit; no finding depends on it.
