"""Round 6 design block A11: claims-code alignment and stable goldens (RP-171 extra scope).

Sources: docs/lab/eng-support/claims-code-delta.md (RP-168), cli-scriptability.md (RP-169) and golden-churn.md (RP-170).
Round 5 was frozen by the owner on 2026-12-03, so the open engineering items of those audits move into Round 6 here.
Folded into existing features instead of new ones: item 1 (album palette, signature, arc templates) into R6-056,
item 3 (default model announced) into R6-044, item 8 (screenOriginality product caller) into R6-008, item 9
(loopback bind) into R6-047; the CLI items U1-U7, `--version --json`, byte-stable workspace JSON, the unified exit
table and the Qt deployment into R6-003, R6-011, R6-012, R6-014, R6-043, R6-061, R6-200 and R6-201. Items 10, 11,
12, 13, 15 and 23 are done or finishing in Round 5 (11/12 in ae422378) and get no feature.
"""
from r6_features import F, PH, THEMES, R
from r6_themes import th, OFF

PH.update({"AE": "Round 6 claims-code alignment and stable goldens"})
THEMES.update({"T32": "Claims-code alignment"})

th("T32", "C10-R1, C11-R2, C13-R1, C16-R1, C18-R1, C19-R1, C20-R1",
   "User-facing statements (README, guides, usage text, header comments, historical spec text) say what the shipped code "
   "does, and a governance check keeps the README status in step with the ledger.",
   "A statement the RP-168 audit listed still differs from the code after the round, or the README status check passes "
   "while the README and the ledger disagree.",
   "The RP-168 audit on origin/main fc24fa1b (items 1, 3, 5, 8, 9 and findings N5, N6, N8, N9, N10) as the baseline list.",
   OFF, "Round 5 is frozen; the remaining claims-code gaps are small and user-visible, and the paper cites several of "
        "these statements.",
   "Support: the paper may quote the README and guides as current. Null: not applicable (alignment features). "
   "Contrary: a statement cannot be aligned and is narrowed in the paper by the research lead.")

F(247, "Claims-code alignment: README, guides and spec text", "AE", [R + "001"], "T32", "research-only", "offline",
  ["C16-R1", "C20-R1", "C10-R1"], [],
  ["README.md", "docs/guides/engines.md", "specs/215-mg-215-genre-specialist/spec.md", "tests/r6/claims_docs/"],
  "Align four user-facing statements with the code, each with a check: (1) README.md:48-52 and :63 still describe "
  "Round 4 as pending with 610 records; update the status paragraph and add governance.r6_readme_status, which "
  "compares the README round name and record count with .autonomy/ledger.json (RP-168 N6); (2) README.md:13-14 says "
  "networking is off until a mode is chosen, while src/qt/local_detect.cpp:33 allows a loopback probe when AI settings "
  "open; the README states 'no outbound connection; opening AI settings checks only this computer' and the check "
  "reads probeAllowed's allowed triggers (RP-168 N8); (3) docs/guides/engines.md:74-77 calls the randomness "
  "'platform-independent' and the MIDI byte-identical, but the generators call std::sin/exp/pow/log; the guide scopes "
  "the claim to the same build (compiler, flags) and points to the E01 census and mismatch item 16 for cross-compiler "
  "results (RP-168 N5); (4) specs/215-mg-215-genre-specialist/spec.md:17 still defines tempo as met or missed by the "
  "hard range while the code is soft (a7b6f391); an amendment note in that spec states the soft ranges with the commit "
  "(RP-168 item 5)",
  ["governance.r6_readme_status", "docs.r6_readme_loopback_wording", "docs.r6_engines_determinism_scope",
   "docs.r6_spec215_soft_tempo"],
  "governance.r6_readme_status fails on a planted README with a stale round or count and passes on the updated one; the "
  "README loopback sentence names only the triggers probeAllowed allows; engines.md no longer says platform-independent "
  "without the same-build scope; spec 215 carries the soft-range amendment with commit a7b6f391; tests named here pass",
  [".autonomy/evidence/<MG>/claims-docs-check.json"],
  "Behaviour: the README, the engine guide and the genre-specialist spec say what main does, and the README status "
  "cannot drift from the ledger unnoticed.",
  "A listed statement still disagrees with the code, or the README status check misses a planted stale count.",
  "The RP-168 audit (docs/lab/eng-support/claims-code-delta.md) and planted README copies.",
  [("Cross-compiler test instead of scoping?", "Scoping now; the cross-compiler hash comparison is mismatch item 16 "
    "and stays with the E01 census, so this feature changes no build."),
   ("Edit a historical spec?", "Only an appended amendment note with the commit; the original text stays readable."),
   ("README wording owner?", "This feature; the paper text is the research lead's.")],
  "Docs plus stdlib governance and docs checks (`python -I`) registered as ctests; no C++ or CMake change, so the "
  "Qt-free core is untouched.")

F(248, "Claims-code alignment: usage text and header comment", "AE", [R + "001"], "T32", "build", "offline",
  ["C18-R1", "C13-R1"], [],
  ["src/cli_ws/ws_cli.cpp", "include/midigenesis/analysis/analysis.h", "tests/r6/claims_code/"],
  "Two small code statements disagree with the code: the top-level `midigenesis_ws` usage (src/cli_ws/ws_cli.cpp:109) "
  "lists album verbs without `metrics`, which :1173 implements and albumUsage lists (RP-168 N9); the comment at "
  "include/midigenesis/analysis/analysis.h:50 says metricCatalog() has at least 30 named metrics, while it has 39 and "
  "the registry holds the rest (RP-168 N10). Fix both and pin them with tests that read the implemented verb list and "
  "the catalogue size",
  ["cli.r6_ws_album_usage_verbs", "core.r6_metric_catalog_comment"],
  "the top-level usage lists every album verb the command implements (compared with albumUsage by a CLI test); the "
  "analysis.h comment states the catalogue size that a core test asserts and names the metric registry; tests named "
  "here pass",
  ["cli.r6_ws_album_usage_verbs log", "core.r6_metric_catalog_comment log"],
  "Behaviour: usage text and header comments list what the code implements.",
  "A usage list omits an implemented verb, or the comment's count differs from the tested size.",
  "The implemented album verbs and metricCatalog().",
  [("Behaviour change?", "None: text only, plus tests."),
   ("Comment test?", "The core test reads the count from the header comment and compares it with metricCatalog().size().")],
  "One Qt-side usage string in cli_ws and one header comment; mg_core code is unchanged and stays Qt-free; the core-"
  "release build proves it.")

F(249, "Stable goldens: structural MCP oracle, one update path, pin classes", "AE", [R + "001"], "T6", "build",
  "offline", ["C20-R1", "C19-R1"], [],
  ["tests/cmake/mcp_stdio_test.cmake", "tests/fixtures/mcp/interop/", "tests/fixtures/pins-manifest.json",
   "scripts/update_goldens.py", "scripts/repin_cause_check.py", "tests/r6/goldens/"],
  "Make golden maintenance cheap without weakening determinism (RP-170 P1-P5): (P1) the MCP stdio interop test keeps "
  "exact checks on protocol shape (ids, jsonrpc, exactly one of result or error, line count, stderr) but compares "
  "`tools/list` as the sorted tool names plus one schema digest per tool, one tool per line, and masks embedded content "
  "hashes as `@VERSION@`-style tokens (`@MODEL_REF_SHA@`, `@SCHEMA_SHA@`) checked against the header constants; (P2) "
  "one `--update-goldens` front end (scripts/update_goldens.py) regenerates every golden class from the built "
  "binaries, needs `--reason`, refuses a dirty tree or a stale build and writes a diff report (old and new hashes, "
  "changed lines or tools, reason); (P3) tests/fixtures/pins-manifest.json labels every pinned hash in tests/ and "
  "include/ as `determinism` or `behaviour`: a determinism pin changes only by adding a new version with a reason "
  "(changing one in place fails), a behaviour pin gets a property or tolerance check beside its hash; (P4) a "
  "governance check fails when a commit modifies a fixture-class file without a product change in the same commit, a "
  "`Re-pin-cause: <sha or MG id>` line or a reason entry in the fixture, with a negative self-test per allowed form; "
  "(P5) derived files read kModelReferenceSha256 (include/midigenesis/mgl/examples.h) at test time instead of copying "
  "it, so a model-reference text edit changes exactly one checked-in hash. Scheduled right after the bootstrap; every "
  "later build feature that edits files under tests/ depends on it",
  ["governance.r6_mcp_interop_structural", "governance.r6_update_goldens_report", "governance.r6_pin_manifest",
   "governance.r6_repin_cause", "governance.r6_model_ref_single_source", "cli.mgl_compile_deterministic_midi",
   "cli.mgl_compile_deterministic_project", "cli.mgl_corpus_reproduce", "cli.reproduce", "core.regression_library"],
  "adding a tool to a planted registry changes exactly one golden line and a planted model-reference text edit changes "
  "exactly one checked-in hash; `update_goldens.py` without `--reason`, on a dirty tree or on a stale build exits "
  "non-zero and with a reason writes the diff report; the manifest lists every hash constant in tests/ and include/ "
  "with its class and an in-place change of a determinism pin fails; the re-pin cause check flags a planted commit "
  "without a cause and accepts each of the three allowed forms; the determinism pins stay exact and unchanged: "
  "cli.mgl_compile_deterministic_midi, cli.mgl_compile_deterministic_project, cli.mgl_corpus_reproduce, cli.reproduce "
  "and core.regression_library pass with tests/fixtures/regression/library_v*.txt, the corpus midi_sha256 pins and the "
  "exact.mgl oracle in oracle.json byte-identical; tests named here pass",
  ["tests/fixtures/pins-manifest.json", ".autonomy/evidence/<MG>/goldens-report.json"],
  "Behaviour: a new tool or a model-reference edit no longer forces lead fix-ups across whole-stdout goldens, every "
  "re-pin has a stated cause, and the determinism pins the paper relies on stay exact.",
  "A determinism pin changes in place, a re-pin without a cause passes, or one tool addition changes more than one "
  "golden line.",
  "The current MCP interop goldens, the regression library, the corpus pins and the exact.mgl oracle; planted registries "
  "and commits in tests/r6/goldens/.",
  [("Weakens determinism?", "No: the listed determinism pins stay byte-exact; only whole-stdout MCP goldens become "
    "structural, and their protocol shape stays exact."),
   ("Which regeneration paths merge?", "The MCP golden refresh script, `regression_tool repin` and "
    "`round5_journeys_check --write-oracles` become classes of the one front end."),
   ("Why first?", "It changes test infrastructure that later features extend; scheduling it after the bootstrap keeps "
    "every later golden on the new rules.")],
  "Test infrastructure only: CMake test script, fixtures, two stdlib scripts (`python -I`) and governance tests; no "
  "product source change, mg_core stays Qt-free; the core-release build and tests prove it.")

F(250, "Process tooling: pre-merge freshness, ledger lint, per-area test lists, spec freeze", "AE", [R + "001"], "T1",
  "build", "offline", ["C20-R3"], [],
  ["scripts/premerge_check.py", "scripts/ledger.py", "scripts/speckit_feature.py", "scripts/agent_slot.ps1",
   "tests/CMakeLists.txt", "docs/lab/engineering/rounds/round6/process-rules.md", "tests/r6/process/"],
  "Engineering process tooling from RP-167 (docs/lab/eng-support/process-friction.md), without P3 (source registers, an "
  "engineering chore): (P1) scripts/premerge_check.py compares each recorded feature's spec, plan and checklist blob "
  "hashes on a branch with those at its ledger `source_revision`, refuses the merge when a gated spec changed, lists "
  "checklists that still contain `- [ ]`, and runs in under 10 s; `agent_slot.ps1 -Release` runs it before a slot is "
  "released, so it is part of the lead's merge step without a manual call; (P2) `ledger.py lint` flags a pass-to-non-"
  "pass transition without a `notes` reason, an attempts increase without a gate run id and a pass feature whose spec "
  "directory changed after `source_revision`, and `speckit_feature.py` writes `started_utc` when it binds a feature; "
  "(P4) tests are registered in per-area `tests/<area>/CMakeLists.txt` files that the top-level tests/CMakeLists.txt "
  "only includes, generated files (the UX inventory, feature evidence, owner review, golden fixtures) are regenerated "
  "after a merge and never resolved by hand, and premerge_check.py prints a batch merge order with golden-touching "
  "branches last; (P5) a gated spec stays byte-identical and later amendments go into "
  "specs/<feature>/amendments/NNN.md, referenced in the ledger notes; the rules are written in "
  "docs/lab/engineering/rounds/round6/process-rules.md. Scheduled in the same early batch as the stable-goldens feature; "
  "every later build feature that edits tests/ registers its tests in a per-area list",
  ["governance.r6_premerge_freshness", "governance.r6_ledger_lint", "governance.r6_test_lists_per_area",
   "governance.r6_generated_files_regenerated", "governance.r6_merge_order", "governance.r6_spec_frozen_at_gate"],
  "premerge_check.py exits non-zero on a replay of `d119dc5bfe^` (an edited gated spec) and on a planted unticked "
  "checklist item, exits 0 on a clean branch and finishes in under 10 s; `ledger.py lint` reports every planted reopen "
  "without a reason and accepts one with a reason, and a newly bound feature has a non-null `started_utc`; after the "
  "split `ctest --preset windows-msvc-release -N` lists exactly the same test names as before and the top-level "
  "tests/CMakeLists.txt holds no add_test line; the generated-files check fails on a hand-edited UX inventory and "
  "passes on the regenerated one; the merge order puts every planted golden-touching branch after the others; a planted "
  "edit of a gated spec fails governance.r6_spec_frozen_at_gate while an amendments/NNN.md file referenced in the notes "
  "passes; tests named here pass",
  ["docs/lab/engineering/rounds/round6/process-rules.md", ".autonomy/evidence/<MG>/process-tooling.json"],
  "Behaviour: stale evidence and checklist second gates are caught before a merge, reopens carry reasons, and test "
  "registration and generated files stop producing merge conflicts.",
  "A merge of an edited gated spec or an unticked checklist passes the check, a reopen without a reason passes the "
  "lint, or a test disappears in the CMake split.",
  "Replays of Round 5 commits named in process-friction.md (d119dc5bfe, a340866519, 127f75a2c7, f15a9bb396) and planted "
  "branches, ledgers and specs in tests/r6/process/.",
  [("Does the feature touch the ledger itself?", "No: it adds the lint and the bind-time field; the lead still writes "
    "ledger records (P2 of the preamble)."),
   ("P3 source registers?", "Out of scope; engineering does it as a chore."),
   ("Why early?", "The per-area test lists change the file every later feature registers tests in, so they must exist "
    "before those features start.")],
  "Scripts (stdlib, `python -I`), the slot script and the CMake test-list split; no product source change, so mg_core "
  "stays Qt-free; the core-release build and tests prove it and the test-name list proves the split lost nothing.")

F(251, "Test hardening: Round 5 requirements without a direct test", "AE", [R + "001"], "T32", "build", "offline",
  ["C20-R1", "C03-R2"], [],
  ["tests/r6/hardening/", "tests/fixtures/r6/hardening/"],
  "Add the direct tests that RP-173 (docs/lab/eng-support/r5-traceability.md, audited at origin/main b6f72f14) found "
  "missing for Round 5 requirements; engineering takes tests 1 and 6 of that report as a Round 5 chore, so this "
  "feature covers the rest: (a) core.lead_rule_idempotent (MG-621 FR-020): applying the lead rule twice gives the "
  "same notes and the result is identical across two runs; (b) governance.round5_journey_record_hygiene (MG-641 "
  "FR-006, SC-005): journey records hold no wall-clock timestamp and no absolute path, and regenerating the oracles "
  "twice gives identical bytes; (c) core.judge_mock_label_everywhere (MG-631 FR-012): every judge output produced by "
  "a mock carries the mock label in each output form; (d) core.theme_recurrence_known_answers (MG-615 FR-005/006): "
  "known-answer cases for `longform.theme_recurrence` (no recurrence, exact recurrence, transposed recurrence); (e) "
  "unit.mcp_mgl_registers_bounds (MG-638 FR-009): the `mgl.registers` MCP tool refuses input over its declared size "
  "limit with its documented error; (f) known-answer tests for src/analysis/metric_expressive.cpp and "
  "metric_groove.cpp on hand-computed fixtures",
  ["core.lead_rule_idempotent", "governance.round5_journey_record_hygiene", "core.judge_mock_label_everywhere",
   "core.theme_recurrence_known_answers", "unit.mcp_mgl_registers_bounds", "core.r6_metric_expressive_known_answers",
   "core.r6_metric_groove_known_answers"],
  "each named test is registered in ctest, fails once on a planted defect of the behaviour it guards (recorded in the "
  "evidence) and passes on main; no product behaviour changes; tests named here pass",
  [".autonomy/evidence/<MG>/planted-defects.md"],
  "Behaviour: Round 5 requirements that had only indirect or no tests get a direct test that fails when the behaviour "
  "breaks.",
  "A named test still passes with its planted defect in place.",
  "Hand-computed fixtures for the metrics and theme recurrence; two regenerations of the journey oracles; a mock judge.",
  [("Why not in Round 5?", "Round 5 scope is frozen (owner, 2026-12-04); tests 1 and 6 of RP-173 go in as a chore."),
   ("How is a direct test shown?", "Each test fails on a planted defect once; the planted diff and the failing output "
    "are kept in the evidence file.")],
  "Tests and fixtures only; no product source change, mg_core stays Qt-free; the core-release build and tests prove it.")
