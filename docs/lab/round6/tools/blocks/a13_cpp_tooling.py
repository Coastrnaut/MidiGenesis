"""Round 6 design block A13: portable C++/CMake tooling consolidation (2026-12-04).

Source: docs/lab/process/scripts-consolidation-plan.md (research plan, portable version, commit 51d73805) and the
per-file inventory docs/lab/process/cleanup-2026-12/scripts-inventory.md (115 files under scripts/, callers with CTest
names and file:line). Owner direction, quoted in the plan: the repository stays primarily C++, Python is reserved for
experiments and for build steps that truly need it, everything else runs through standard CMake commands, and the
tooling uses no Windows APIs so the build can move to Linux later. Owner placement (engineering session, 2026-12-04):
"round 6, start it imediately, try to implement it and save time by doing so". Engineering appends these entries
with amend-round6 (MG-836 onward, no renumbering).

Split rule: every feature is estimated under 3 hours; a check batch that runs over is split by check, never extended.
Order: foundations first (R6-260..R6-267), then the largest batches first; the owner decision (R6-291), the
portability guard (R6-292) and the close (R6-293) come last.
"""
from r6_features import F, PH, THEMES, R, FEATURES
from r6_themes import th, OFF

PH.update({"AG": "Round 6 portable C++ tooling (scripts consolidation)"})
THEMES.update({"T34": "Portable C++ tooling"})

PLAN = "docs/lab/process/scripts-consolidation-plan.md"
INV = "docs/lab/process/cleanup-2026-12/scripts-inventory.md"
RC = "tools/repo_check/"
LG = "tools/ledger/"
SK = R + "260"   # mg_repo_check skeleton and helper layer
LB = R + "261"   # mg_ledger library, validate and differential harness
GOLD = R + "249"  # stable goldens (pending): its scripts are ported only after it passes
PROC = R + "250"  # process tooling (passed): premerge, ledger lint, speckit binding

PORTABLE = ("Portable rule (owner, " + PLAN + "): standard C++20 plus CMake and CTest only; no windows.h, COM, .NET, "
            "Win32 calls, `cmd` or `powershell` in the new code or its CMake; running programs, timeouts, logs and hashes "
            "go through CMake (`execute_process`, `file(SHA256)`, `string(JSON)`) and CTest (`TIMEOUT`, fixtures, "
            "`WILL_FAIL`, `PASS_REGULAR_EXPRESSION`, `SKIP_RETURN_CODE`); Qt-free, offline, no download.")
PARITY = ("Parity before deletion: before a Python or PowerShell file is deleted, its C++ or CMake replacement is run "
          "beside it on the current tree and on every planted negative fixture of its tests, and both verdicts (exit "
          "code and the defect lines) are recorded in .autonomy/evidence/<MG>/parity.md; the old file is deleted in the "
          "same commit that switches its CTest registration; `ctest --preset windows-msvc-release -N` lists exactly the "
          "same test names before and after (the list diff is recorded).")
HARNESS = ("The Python harnesses under tests/scripts/ that drive the ported checks (the 'via harness' column of " + INV +
           ") are folded in: a negative case becomes a fixture file plus a `WILL_FAIL` or `PASS_REGULAR_EXPRESSION` "
           "test, a multi-step case becomes a `cmake -P` driver; no harness stays in Python.")


def batch_scope(checks, extra=""):
    return ("Port these checks to `mg_repo_check` subcommands (one subcommand per script, same options where the tests "
            "pass them, same defect wording where a test or a guide matches it) and switch their CTest registrations to "
            "the subcommand under the same test names: " + checks + ". " + extra + HARNESS + " " + PARITY + " " +
            PORTABLE)


def batch_accept(n):
    return ("every listed CTest name still exists and passes on main, each negative test still fails on its planted "
            "defect, the parity record shows identical verdicts for all %d ported scripts, `git ls-files` no longer "
            "lists them or their harnesses, and governance.r6_repo_check_batch_parity passes; tests named here pass" % n)


th("T34", "C20-R3",
   "Every repository check and engineering tool runs as portable C++ built by CMake and registered with CTest, so a "
   "developer needs only cmake --preset, cmake --build, ctest and cmake --workflow, plus mg_ledger for bookkeeping.",
   "A ported check gives a different verdict from the script it replaces on the current tree or on a planted defect, "
   "a test name disappears, or the new tooling uses a Windows API.",
   "The inventory at research/paper 51d73805 (main bf9b838a): 96 Python and 15 PowerShell files under scripts/, about "
   "24,000 lines of Python under tests/, every CTest name listed by ctest -N.",
   OFF, "The owner asked for fewer scripts and a C++ repository with standard CMake commands, portable to Linux later "
        "(2026-12-04), and placed the work in Round 6 to start at once.",
   "Support: not a paper claim; the paper's methods section may say the checks are C++ CTest tests. Null: not "
   "applicable (tooling features). Contrary: a check cannot be ported without a Windows API and stays an owner tool.")

# ------------------------------------------------------------------ foundations
F(260, "mg_repo_check skeleton, portable helper layer and the first three checks", "AG", [R + "001", PROC], "T34",
  "build", "offline", ["C20-R3"], [],
  [RC, "tools/CMakeLists.txt", "CMakeLists.txt", "cmake/MidiGenesisRepoCheck.cmake", "tests/repo_check/",
   "scripts/scope_check.py", "scripts/edit_paths_check.py", "scripts/artwork_check.py", "scripts/repo_files.py"],
  "Create the Qt-free C++20 program `mg_repo_check` in tools/repo_check/ (a new top-level tools/ folder added with "
  "add_subdirectory; development tool, not installed) with a helper layer every later batch uses: repository-root "
  "discovery (walk up to CMakePresets.json; replaces the 76 `parent.parent` lookups), a tracked-file walk (`git ls-files` "
  "output passed in by the CTest driver, or a filesystem walk honouring .gitignore patterns used by repo_files.py), "
  "Markdown link, heading-anchor and table parsing, JSON through mg_core's Qt-free reader (include/midigenesis/core/"
  "json.h), a defect reporter that prints one `DEFECT <file>:<line> <text>` line per defect and exits 1, and a "
  "`--self-test` hook for planted cases. A CMake function `mg_add_repo_check(NAME <ctest name> CHECK <subcommand> "
  "[ARGS ...] [WILL_FAIL] [FIXTURE <dir>])` in cmake/MidiGenesisRepoCheck.cmake registers a check. Port scope_check.py, "
  "edit_paths_check.py and artwork_check.py as the first subcommands (keeping governance.active_scope, "
  "governance.edit_paths and docs.artwork). Lead convention from this merge: a new repository check is a "
  "mg_repo_check subcommand, never a new scripts/*.py; engineering amends the briefs of pending features that name a "
  "new non-experiment Python check (for example the end-user test-honesty check) to use a subcommand. `scripts/experiments/**` (the "
  "Round 6 experiment and paper-evidence pipeline) stays Python under the owner's experiments exception. " + PARITY +
  " " + PORTABLE,
  ["governance.active_scope", "governance.edit_paths", "docs.artwork", "governance.r6_repo_check_helpers",
   "governance.r6_repo_check_batch_parity"],
  "mg_repo_check builds in the Release preset and the core preset is unaffected; the helper self-tests pass (root "
  "found from a nested folder, links and anchors parsed from a fixture page, a planted broken link reported with its "
  "line); the three ported checks keep their names and verdicts (parity record); governance.r6_repo_check_batch_parity "
  "compares the recorded parity files of every batch with the current registrations; tests named here pass",
  [".autonomy/evidence/<MG>/parity.md", ".autonomy/evidence/<MG>/ctest-names.diff"],
  "Behaviour: one C++ program hosts the repository checks with shared, tested helpers.",
  "A ported check gives a different verdict, or a test name is lost.",
  "The current tree; planted broken links, out-of-scope paths and an artwork file as fixtures.",
  [("Does mg_repo_check link Qt?", "No: it links only mg_core (for JSON) and the standard library."),
   ("Where does the file list come from?", "From `git ls-files` run by the CTest driver with execute_process and "
    "passed as a file, so the C++ code starts no process.")],
  "New tools/ tree and CMake; no product source change; mg_core stays Qt-free.")

F(261, "mg_ledger library, validate and the byte-for-byte differential harness", "AG", [R + "001", PROC], "T34",
  "build", "offline", ["C20-R3"], [],
  [LG, "tools/CMakeLists.txt", "cmake/MidiGenesisLedger.cmake", "tests/ledger_cpp/"],
  "Create the Qt-free C++20 program `mg_ledger` in tools/ledger/ with a ledger library: load .autonomy/ledger.json, "
  "keep key order, and write it back byte-identical to scripts/ledger.py's writer (same indentation, separators, "
  "escaping and trailing newline). Port `ledger.py validate` (every rule, same messages). Add the differential "
  "harness the later mg_ledger features use: a `cmake -P` driver that copies the ledger and fixtures to a scratch folder, runs a "
  "command with ledger.py and with mg_ledger on separate copies, and compares the written files byte for byte and "
  "stdout line for line. ledger.py stays the live tool until R6-264 switches; nothing in CLAUDE.md changes here. "
  + PORTABLE,
  ["governance.r6_ledger_cpp_roundtrip", "governance.r6_ledger_cpp_validate_diff", "governance.r6_ledger_cpp_negative"],
  "load-then-save of the real ledger and of the three historical ledger fixtures is byte-identical; `mg_ledger "
  "validate` and `ledger.py validate` give the same exit code and messages on the real ledger and on every planted "
  "invalid fixture of the existing ledger tests; tests named here pass",
  [".autonomy/evidence/<MG>/ledger-diff.md"],
  "Behaviour: the ledger can be read, validated and written by C++ without changing a byte.",
  "A round trip changes a byte, or a planted invalid ledger passes one validator and fails the other.",
  "The real ledger at the feature's base commit; the planted invalid ledgers of the existing ledger tests.",
  [("Why byte-identical?", "Every gate, agent and generated report reads the ledger; any formatting change would "
    "create diffs and merge conflicts across all slots.")],
  "New tools/ledger tree and CMake; no product source change; mg_core stays Qt-free.")

F(262, "mg_ledger record, set, extend, wording and lint", "AG", [LB], "T34", "build", "offline", ["C20-R3"], [],
  [LG, "tests/ledger_cpp/"],
  "Port the writing commands of scripts/ledger.py to mg_ledger: record (reads the gate manifest; same schema), set "
  "(including the refusal of unticked checklists), extend, wording and lint (the R6-250 rules: reopen without reason, "
  "attempts without a run id, a pass feature whose spec changed). Each command is proven with the R6-261 differential "
  "harness on copies of the real ledger and the existing planted cases. ledger.py stays live until the cutover feature. " + PORTABLE,
  ["governance.r6_ledger_cpp_record_diff", "governance.r6_ledger_cpp_set_diff", "governance.r6_ledger_cpp_lint_diff"],
  "for record, set, extend, wording and lint the written ledger copies are byte-identical and the messages equal "
  "between ledger.py and mg_ledger on the real ledger, on a recorded gate manifest and on every planted case; tests "
  "named here pass",
  [".autonomy/evidence/<MG>/ledger-diff.md"],
  "Behaviour: the C++ ledger writes exactly what the Python ledger writes.",
  "Any written byte or message differs.",
  "Copies of the real ledger; one recorded gate manifest; the planted lint and set cases of the R6-250 tests.",
  [("Is the manifest schema changed?", "No: record reads the manifest the gate writes today, and the CMake gate keeps that schema.")],
  "tools/ledger only; no product source change.")

F(263, "mg_ledger evidence, owner-review, baseline and CI evidence", "AG", [LB], "T34", "build", "offline", ["C20-R3"],
  [], [LG, "tests/ledger_cpp/", "scripts/feature_evidence.py", "scripts/baseline_check.py", "scripts/ci_evidence.py"],
  "Port scripts/feature_evidence.py (`mg_ledger evidence`, writes docs/lab/engineering/reports/feature-evidence.md), "
  "`ledger.py owner-review --write` (writes the owner-review page), scripts/baseline_check.py (governance."
  "baseline_integrity, governance.baseline_report) and scripts/ci_evidence.py (`mg_ledger ci-evidence`; it reads a "
  "file the owner exports with `gh`, mg_ledger itself makes no network call). The generated pages are byte-identical "
  "to the Python output (differential harness). " + HARNESS + " " + PARITY + " " + PORTABLE,
  ["governance.owner_review", "governance.baseline_integrity", "governance.baseline_report", "governance.ci_evidence",
   "governance.r6_ledger_cpp_evidence_diff"],
  "feature-evidence.md and owner-review.md written by mg_ledger are byte-identical to the Python output on the real "
  "ledger; the baseline and CI-evidence tests keep their names and verdicts; tests named here pass",
  [".autonomy/evidence/<MG>/ledger-diff.md", ".autonomy/evidence/<MG>/parity.md"],
  "Behaviour: the generated reports come from C++ and do not change.",
  "A generated report differs by a byte, or a baseline test changes verdict.",
  "The real ledger and reports at the base commit.",
  [("Does ci-evidence call GitHub?", "No: the owner's `gh` export is its input file; the tool is offline.")],
  "tools/ledger and test registrations; no product source change.")

F(264, "mg_ledger bind, premerge, generated files, round bootstrap and the cutover", "AG",
  [LB, R + "262", R + "263"], "T34", "build", "offline", ["C20-R3"], [],
  [LG, "tests/ledger_cpp/", "tests/r6/process/", "scripts/speckit_feature.py", "scripts/premerge_check.py",
   "scripts/generated_files.py", "scripts/round6_bootstrap.py", "scripts/ledger.py", "CLAUDE.md",
   "CONTRIBUTING.md", "docs/guides/build.md"],
  "Port scripts/speckit_feature.py (`mg_ledger bind MG-NNN`), scripts/premerge_check.py (`mg_ledger premerge`, the "
  "R6-250 freshness, unticked-checklist and merge-order rules, under 10 s), scripts/generated_files.py and "
  "scripts/round6_bootstrap.py including the amend mode (`mg_ledger round bootstrap|amend`). Port the R6-250 tests "
  "under tests/r6/process/ to CTest fixtures. Then cut over: delete scripts/ledger.py and the ported scripts, and "
  "change the commands in CLAUDE.md (engineering-owned sections: the ledger, evidence, owner-review and Spec Kit "
  "binding lines, wording only, no rule change), CONTRIBUTING.md and docs/guides/build.md in the same commit, with "
  "the docs.* checks that assert those paths. The cutover lands between scheduled gates. " + HARNESS + " " + PARITY +
  " " + PORTABLE,
  ["governance.r6_premerge_freshness", "governance.r6_merge_order", "governance.r6_ledger_lint",
   "governance.r6_generated_files_regenerated", "governance.round6_bootstrap", "governance.ledger_extend_negative",
   "governance.r6_ledger_cpp_bind_diff"],
  "bind, premerge, generated-files and round bootstrap/amend give byte-identical output to the Python tools on copies "
  "(differential harness); after the cutover no file under scripts/ is named in CLAUDE.md's ledger lines, the "
  "R6-250 tests keep their names and verdicts, premerge finishes in under 10 s on a clean branch; tests named here pass",
  [".autonomy/evidence/<MG>/ledger-diff.md", ".autonomy/evidence/<MG>/parity.md"],
  "Behaviour: the whole ledger workflow runs on mg_ledger, and the docs name it.",
  "A ledger command differs from its Python output, or a doc still names a deleted script.",
  "Copies of the real ledger, the R6-250 planted branches and an amendment fixture.",
  [("Who edits CLAUDE.md?", "Engineering, in its own sections, command names only; any rule wording change needs "
    "the owner's own words."),
   ("What if a gate runs during the cutover?", "The cutover is scheduled between gates; the gate worktree pins its "
    "commit, so a running gate keeps the old tools.")],
  "tools/ledger, tests and docs; no product source change.")

F(265, "Gate workflow preset, job limits and the gate manifest in CMake", "AG", [R + "001", PROC], "T34", "build",
  "offline", ["C20-R3"], [],
  ["CMakePresets.json", "cmake/gate.cmake", "scripts/run-gates.ps1", "scripts/check-repro.ps1", "scripts/preflight.ps1",
   "tests/governance/CMakeLists.txt", "tests/r6/gate_workflow/"],
  "Add a `gate` workflow preset (`cmake --workflow --preset gate`: configure, Release build, Release tests, core "
  "configure, core Release build, core Release tests) and job limits through `CMAKE_BUILD_PARALLEL_LEVEL` or a job "
  "pool in place of `cmd //c start /belownormal`. Write cmake/gate.cmake (`cmake -P`) that runs the steps with "
  "execute_process into per-step logs, hashes them with file(SHA256), supports the worktree/commit pinning and resume "
  "of run-gates.ps1 (`git worktree add --detach` via execute_process), includes the repro step (clean rebuild, "
  "compare hashes; replaces check-repro.ps1) and the preflight step (compiler, CMake and Qt kit found; replaces "
  "preflight.ps1), and writes the gate manifest with string(JSON) using exactly the keys and order ledger.py record "
  "reads. run-gates.ps1 becomes a three-line wrapper calling the script until the close feature removes it. Proven with one "
  "shadow gate: old and new on the same commit, manifests equal apart from times and run ids. Runs only between "
  "scheduled gates. " + PORTABLE,
  ["governance.run_gates_worktree", "governance.r6_gate_workflow_manifest_equal", "governance.r6_gate_workflow_resume"],
  "`cmake --workflow --preset gate` runs all six steps; the shadow gate's two manifests have the same keys, order, "
  "step names, exit codes and log hashes for identical logs; a resumed gate skips completed steps; `ledger.py "
  "record` (or mg_ledger record once ported) accepts the new manifest; tests named here pass",
  [".autonomy/evidence/<MG>/shadow-gate.md"],
  "Behaviour: a gate is one standard CMake command and writes the same manifest as before.",
  "The new manifest is rejected by record, or a step result differs from the old runner.",
  "One shadow gate on the feature's base commit; a planted failing step; an interrupted run for resume.",
  [("Does the Debug build come back?", "No: the gate keeps the owner's step list (no Debug); CI keeps its Debug "
    "compile check.")],
  "CMake presets and scripts; no product source change; the presets are configure-only changes.")

F(266, "Build slots as a CMake script", "AG", [R + "265"], "T34", "build", "offline", ["C20-R3"], [],
  ["cmake/agent_slot.cmake", "scripts/agent_slot.ps1", "tests/r6/agent_slot/"],
  "Port scripts/agent_slot.ps1 to `cmake -P cmake/agent_slot.cmake -DSLOT=N -DACTION=prepare|release|check|list "
  "[-DBRANCH=b]`: git worktree and checkout through execute_process, the same refusal rules (dirty slot, failed "
  "pre-merge), configure with the Release preset (no core preset, owner rule B6), and the pre-merge call through a "
  "cache variable so it can use mg_ledger premerge after the cutover. agent_slot.ps1 becomes a three-line wrapper until "
  "the close feature. Runs only while no slot is mid-merge; slots in use keep working. " + PORTABLE,
  ["governance.r6_agent_slot_cmake", "governance.r6_agent_slot_refusals"],
  "on a scratch clone, prepare/check/release/list produce the same git state and the same refusals as agent_slot.ps1 "
  "(dirty slot refused, failed pre-merge refused); tests named here pass",
  [".autonomy/evidence/<MG>/slot-parity.md"],
  "Behaviour: slots are prepared and released by a portable CMake script.",
  "A dirty slot is released, or a slot state differs from the PowerShell version.",
  "A scratch clone with planted dirty and failing slots.",
  [("Does it touch the live slots?", "Tests use a scratch clone only.")],
  "CMake script and wrapper; no product source change.")

F(267, "Independent oracles in C++, part 1: metric families and the independence rule", "AG", [SK], "T34", "build",
  "offline", ["C20-R3"], [],
  ["tests/oracles/", "cmake/MidiGenesisOracles.cmake", "tests/oracles/metric_family_oracle.py"],
  "Port tests/oracles/metric_family_oracle.py (1,517 lines) to a C++ oracle target that does not link mg_core, "
  "include its headers or copy its code (the oracle's value is that it shares nothing with the product). Add "
  "governance.oracle_independence: it reads each oracle target's link libraries and include directories from a "
  "CMake-generated list and fails on any mg_* library or include/midigenesis path. Keep the oracle's CTest names. "
  + HARNESS + " " + PARITY + " " + PORTABLE,
  ["governance.oracle_independence", "governance.r6_oracle_metric_family_parity"],
  "the C++ metric-family oracle gives the same values (to the tolerance the Python oracle used) on every case of its "
  "tests; a planted mg_core link on an oracle target fails governance.oracle_independence; existing oracle test names "
  "pass; tests named here pass",
  [".autonomy/evidence/<MG>/parity.md"],
  "Behaviour: the metric oracle stays independent of the product and is C++.",
  "An oracle value differs beyond tolerance, or an oracle links product code unnoticed.",
  "The existing oracle cases; a planted oracle target linking mg_core.",
  [("Why not reuse mg_core's metric code?", "That would make the oracle check the product against itself.")],
  "tests/oracles and CMake; no product source change.")

# ------------------------------------------------------------------ check batches, largest first
F(268, "Checks batch: UX inventory and capability", "AG", [SK], "T34", "build", "offline", ["C20-R3"], [],
  [RC, "tests/qt/CMakeLists.txt", "tests/round3_ux.cmake", "tests/governance/CMakeLists.txt", "scripts/ux_inventory.py",
   "scripts/ux_gui_inventory.py", "scripts/ux_capability_check.py", "scripts/ia_catalogue_check.py"],
  batch_scope("ux_inventory.py, ux_gui_inventory.py (library), ux_capability_check.py, ia_catalogue_check.py",
              "ux_inventory's generator mode keeps writing the same inventory file byte for byte. "),
  ["ux.inventory_drift", "ux.capability_map", "governance.ia_catalogue", "governance.r6_repo_check_batch_parity"],
  batch_accept(4), [".autonomy/evidence/<MG>/parity.md"],
  "Behaviour: the UX inventory checks run in C++ with unchanged verdicts.", "A verdict or generated byte differs.",
  "The current tree and the planted negatives of the existing tests.", [], "Checks and registrations only.")

F(269, "Checks batch: UX baseline, wireframes and design tokens", "AG", [SK], "T34", "build", "offline", ["C20-R3"], [],
  [RC, "tests/qt/CMakeLists.txt", "tests/round3_ux.cmake", "scripts/ux_baseline.py", "scripts/ux_wireframes.py",
   "scripts/design_tokens.py"],
  batch_scope("ux_baseline.py, ux_wireframes.py, design_tokens.py (also used by core.pianoroll tests via harness)"),
  ["ux.usability_baseline", "ux.wireframes", "design.tokens", "governance.r6_repo_check_batch_parity"],
  batch_accept(3), [".autonomy/evidence/<MG>/parity.md"],
  "Behaviour: unchanged verdicts in C++.", "A verdict differs.", "The current tree and planted negatives.", [],
  "Checks and registrations only.")

F(270, "Checks batch: UX glossary, trust language, task analysis, journeys and task success", "AG", [SK], "T34",
  "build", "offline", ["C20-R3"], [],
  [RC, "tests/round3_ux.cmake", "tests/governance/CMakeLists.txt", "tests/usability.cmake", "scripts/ux_glossary_check.py",
   "scripts/ux_trust_check.py", "scripts/task_analysis_check.py", "scripts/keyboard_journey_check.py",
   "scripts/task_success_check.py"],
  batch_scope("ux_glossary_check.py, ux_trust_check.py, task_analysis_check.py, keyboard_journey_check.py, "
              "task_success_check.py"),
  ["ux.glossary", "ux.trust_language", "ux.task_analysis", "governance.keyboard_journey",
   "governance.keyboard_journey_negative", "usability.autonomous_record", "usability.collaborative_record",
   "governance.r6_repo_check_batch_parity"],
  batch_accept(5), [".autonomy/evidence/<MG>/parity.md"],
  "Behaviour: unchanged verdicts in C++.", "A verdict differs.", "The current tree and planted negatives.", [],
  "Checks and registrations only.")

F(271, "Checks batch: accessibility review, owner walkthrough and screenshot inventory", "AG", [SK], "T34", "build",
  "offline", ["C20-R3"], [],
  [RC, "tests/governance/CMakeLists.txt", "scripts/accessibility_review_check.py", "scripts/owner_walkthrough_check.py",
   "scripts/screenshot_inventory.py"],
  batch_scope("accessibility_review_check.py, owner_walkthrough_check.py, screenshot_inventory.py (its capture "
              "subcommand drives the studio only through a CTest driver with QT_QPA_PLATFORM=offscreen and a timeout)"),
  ["governance.accessibility_review", "governance.accessibility_review_negative", "governance.owner_walkthrough",
   "governance.owner_walkthrough_negative", "governance.screenshot_inventory", "governance.screenshot_inventory_selftest",
   "governance.r6_repo_check_batch_parity"],
  batch_accept(3), [".autonomy/evidence/<MG>/parity.md"],
  "Behaviour: unchanged verdicts in C++.", "A verdict differs.", "The current tree and planted negatives.",
  [("Does a window open?", "No: any studio run is offscreen with a timeout.")], "Checks and registrations only.")

F(272, "Checks batch: governance core (architecture, Qt-free core, privacy, threat model)", "AG", [SK], "T34", "build",
  "offline", ["C20-R3"], [],
  [RC, "tests/governance/CMakeLists.txt", "scripts/arch_check.py", "scripts/qt_free_core_check.py",
   "scripts/qt_forward_decl_check.py", "scripts/workspace_access_check.py", "scripts/accessibility_claims_check.py",
   "scripts/provider_privacy_check.py", "scripts/threat_check.py"],
  batch_scope("arch_check.py, qt_free_core_check.py, qt_forward_decl_check.py, workspace_access_check.py, "
              "accessibility_claims_check.py, provider_privacy_check.py, threat_check.py",
              "governance.qt_free_core and governance.architecture are CLAUDE.md guards: their verdicts must not "
              "change, and the configure-time mg_core link check stays as it is. "),
  ["governance.architecture", "governance.architecture_negative", "governance.qt_free_core",
   "governance.qt_free_core_selftest", "governance.qt_forward_decl", "governance.qt_forward_decl_negative",
   "governance.workspace_access", "governance.workspace_access_negative", "governance.accessibility_claims",
   "governance.provider_privacy", "governance.threat_model", "governance.r6_repo_check_batch_parity"],
  batch_accept(7), [".autonomy/evidence/<MG>/parity.md"],
  "Behaviour: the core guards run in C++ with unchanged verdicts.", "A guard verdict differs.",
  "The current tree; planted Qt include in core, planted architecture and privacy violations.", [],
  "Checks and registrations only.")

F(273, "Checks batch: user guides (guide facts, audit facts, audit fields, song and album guide)", "AG", [SK], "T34",
  "build", "offline", ["C20-R3"], [],
  [RC, "tests/governance/CMakeLists.txt", "tests/round5_song_album_guide.cmake", "scripts/guide_facts_check.py",
   "scripts/guide_audit_facts_check.py", "scripts/audit_fields_doc_check.py", "scripts/song_album_guide_check.py"],
  batch_scope("guide_facts_check.py, guide_audit_facts_check.py, audit_fields_doc_check.py, song_album_guide_check.py",
              "song_album_guide_check's PENDING_IDS list is updated in the same commit (MG-636/637/638/641 passed). "),
  ["docs.guide_ai_composer", "docs.guide_developer_architecture", "docs.guide_privacy_security",
   "docs.guide_audit_facts", "docs.guide_audit_facts_negative", "docs.audit_fields", "docs.audit_fields_selftest",
   "docs.song_album_guide_mg640", "docs.song_album_guide_negative", "governance.r6_repo_check_batch_parity"],
  batch_accept(4), [".autonomy/evidence/<MG>/parity.md"],
  "Behaviour: the guide checks run in C++ with unchanged verdicts.", "A verdict differs.",
  "The current guides and planted wrong facts.", [], "Checks and registrations only.")

F(274, "Checks batch: round 3-5 research and the round 3 guides", "AG", [SK], "T34", "build", "offline", ["C20-R3"], [],
  [RC, "tests/round3_research.cmake", "tests/round4_research.cmake", "tests/round5_research.cmake",
   "tests/round3_guides.cmake", "scripts/round3_research_check.py", "scripts/round4_research_check.py",
   "scripts/round5_research_check.py", "scripts/round3_guides_check.py", "scripts/source_register.py"],
  batch_scope("round3_research_check.py, round4_research_check.py, round5_research_check.py, round3_guides_check.py, "
              "and the source_register.py library they import (the C++ version lives in the helper layer)"),
  ["research.round3_mg304", "docs.round4_research_mg583", "docs.round5_research_mg613", "docs.round5_research_negative",
   "docs.round4_guide_mg604", "governance.r6_repo_check_batch_parity"],
  batch_accept(5), [".autonomy/evidence/<MG>/parity.md"],
  "Behaviour: unchanged verdicts in C++.", "A verdict differs.", "The current tree and planted negatives.",
  [("Are all generated test names kept?", "Yes: every name from the foreach loops (research.round3_mg3NN, "
    "docs.round3_guide_mgNNN) is in the before/after -N list.")], "Checks and registrations only.")

F(275, "Checks batch: handoffs and the evaluation protocol", "AG", [SK], "T34", "build", "offline", ["C20-R3"], [],
  [RC, "tests/governance/CMakeLists.txt", "tests/round5_handoff.cmake", "scripts/handoff_check.py",
   "scripts/round5_handoff_check.py", "scripts/evaluation_protocol_check.py"],
  batch_scope("handoff_check.py, round5_handoff_check.py, evaluation_protocol_check.py"),
  ["governance.handoff", "governance.handoff_negative", "docs.round5_handoff", "docs.round5_handoff_negative",
   "governance.evaluation_protocol", "governance.r6_repo_check_batch_parity"],
  batch_accept(3), [".autonomy/evidence/<MG>/parity.md"],
  "Behaviour: unchanged verdicts in C++.", "A verdict differs.", "The current tree and planted negatives.", [],
  "Checks and registrations only.")

F(276, "Checks batch: performance report checks", "AG", [SK], "T34", "build", "offline", ["C20-R3"], [],
  [RC, "tests/performance.cmake", "tests/perf/", "scripts/frame_budget_check.py", "scripts/interaction_latency_check.py",
   "scripts/memory_budget_check.py", "scripts/perf_baseline_check.py", "scripts/performance_gate.py",
   "scripts/startup_resume_check.py", "scripts/workspace_scale_check.py"],
  batch_scope("frame_budget_check.py, interaction_latency_check.py, memory_budget_check.py, perf_baseline_check.py, "
              "performance_gate.py (run and compare), startup_resume_check.py, workspace_scale_check.py"),
  ["perf.studio_baseline_checker", "perf.studio_baseline_record", "perf.performance_gate_checker",
   "perf.performance_gate_record", "governance.r6_repo_check_batch_parity"],
  batch_accept(7), [".autonomy/evidence/<MG>/parity.md"],
  "Behaviour: unchanged verdicts in C++.", "A verdict differs.", "Recorded perf reports and planted over-budget ones.",
  [], "Checks and registrations only.")

F(277, "Checks batch: docs check, MGL grammar, release docs and online-offer docs", "AG", [SK], "T34", "build",
  "offline", ["C20-R3"], [],
  [RC, "tests/governance/CMakeLists.txt", "tests/round4_online.cmake", "scripts/docs_check.py",
   "scripts/check_mgl_grammar_doc.py", "scripts/release_docs_check.py", "scripts/online_offer_docs_check.py"],
  batch_scope("docs_check.py (the program runs it verifies are executed by a `cmake -P` driver with execute_process; "
              "mg_repo_check compares the captured outputs), check_mgl_grammar_doc.py, release_docs_check.py, "
              "online_offer_docs_check.py", "docs_check's sample regeneration keeps the sample files byte-identical. "),
  ["docs.check", "docs.mgl_grammar_complete", "docs.mgl_grammar_complete_negative", "governance.release_docs",
   "governance.release_docs_negative", "docs.online_offer_policy", "governance.r6_repo_check_batch_parity"],
  batch_accept(4), [".autonomy/evidence/<MG>/parity.md"],
  "Behaviour: unchanged verdicts in C++; documented commands are still executed and compared.", "A verdict differs.",
  "The current docs and planted wrong commands, counts and links.", [], "Checks and registrations only.")

F(278, "Checks batch: research register, source register and research review", "AG", [SK], "T34", "build", "offline",
  ["C20-R3"], [],
  [RC, "tests/governance/CMakeLists.txt", "tests/round3_research.cmake", "scripts/research_check.py",
   "scripts/source_register_check.py", "scripts/research_review_check.py", "scripts/protocol_check.py"],
  batch_scope("research_check.py, source_register_check.py, research_review_check.py, protocol_check.py"),
  ["governance.research_register", "governance.source_register_duplicates", "research.review_gate",
   "governance.protocol", "governance.r6_repo_check_batch_parity"],
  batch_accept(4), [".autonomy/evidence/<MG>/parity.md"],
  "Behaviour: unchanged verdicts in C++.", "A verdict differs.", "The current registers and planted duplicates.", [],
  "Checks and registrations only.")

F(279, "Checks batch: round 4 and 5 doc checks (panel reference, A/B guides, journeys, accessibility gate)", "AG",
  [SK], "T34", "build", "offline", ["C20-R3"], [],
  [RC, "tests/governance/CMakeLists.txt", "tests/round5_prompt_kit.cmake", "tests/round5_songwriter_guide.cmake",
   "scripts/panel_reference.py", "scripts/prompt_kit_ab_check.py", "scripts/songwriter_guide_ab_check.py",
   "scripts/round4_journeys_report.py", "scripts/round4_accessibility_gate_check.py"],
  batch_scope("panel_reference.py, prompt_kit_ab_check.py, songwriter_guide_ab_check.py, round4_journeys_report.py, "
              "round4_accessibility_gate_check.py"),
  ["docs.panel_reference", "docs.prompt_kit_ab_mg625", "docs.prompt_kit_ab_negative", "docs.songwriter_guide_ab_mg628",
   "docs.songwriter_guide_ab_negative", "docs.round4_scripted_journeys", "docs.round4_scripted_journeys_negative",
   "governance.round4_accessibility_gate", "governance.r6_repo_check_batch_parity"],
  batch_accept(5), [".autonomy/evidence/<MG>/parity.md"],
  "Behaviour: unchanged verdicts in C++.", "A verdict differs.", "The current docs and planted negatives.", [],
  "Checks and registrations only.")

F(280, "Checks batch: metric validity table, role toolsets doc and DAW report comparers", "AG", [SK, R + "286"], "T34", "build",
  "offline", ["C20-R3"], [],
  [RC, "tests/r6_metric_validity.cmake", "tests/mcp/CMakeLists.txt", "tests/governance/CMakeLists.txt",
   "scripts/metric_validity_table.py", "scripts/role_toolsets_doc.py", "scripts/daw/reaper_report_compare.py",
   "scripts/daw/ableton_report_compare.py"],
  batch_scope("metric_validity_table.py (generator and check; generated table byte-identical), role_toolsets_doc.py "
              "(generated doc byte-identical), daw/reaper_report_compare.py and daw/ableton_report_compare.py (they "
              "compare stored DAW reports with an independent SMF reader: the C++ comparer uses the independent C++ "
              "SMF oracle (R6-286), not mg_core's reader)"),
  ["governance.r6_metric_validity_table", "core.role_toolsets_doc", "governance.daw_reaper_reports",
   "governance.daw_ableton_reports", "governance.r6_repo_check_batch_parity"],
  batch_accept(4), [".autonomy/evidence/<MG>/parity.md"],
  "Behaviour: unchanged verdicts and generated files in C++.", "A verdict or generated byte differs.",
  "The stored DAW reports and planted mismatches.", [], "Checks and registrations only.")

# ------------------------------------------------------------------ release and packaging
F(281, "Release tools: Qt attribution at install, package check, SBOM and distribution", "AG", [SK], "T34", "build",
  "offline", ["C20-R3"], [],
  [RC, "cmake/MidiGenesisInstall.cmake", "cmake/qt_attribution.cmake", "tests/governance/CMakeLists.txt",
   "scripts/qt_attribution.py", "scripts/check_package.py", "scripts/sbom.py", "scripts/distribution_check.py"],
  batch_scope("check_package.py, sbom.py, distribution_check.py; qt_attribution.py becomes cmake/qt_attribution.cmake "
              "run by install(CODE) (cmake/MidiGenesisInstall.cmake:97), so packaging needs no Python",
              "The installed attribution page, the SBOM and the package report are byte-identical to the Python "
              "output for the same install tree. "),
  ["governance.qt_attribution", "governance.sbom", "governance.distribution", "governance.r6_install_without_python",
   "governance.r6_repo_check_batch_parity"],
  "an install with Python removed from PATH succeeds and writes the same attribution page, SBOM and package report as "
  "before (byte comparison recorded); the listed tests keep names and verdicts; tests named here pass",
  [".autonomy/evidence/<MG>/parity.md"],
  "Behaviour: packaging needs only CMake and the C++ tools.", "An install needs Python or a release file changes.",
  "One install tree at the base commit.", [("Is Qt documentation still needed?", "Yes, as today (owner OD-3); only "
                                            "the tool that reads it changes.")], "CMake install code and checks.")

F(282, "Release tools: offline probe, release readiness and the release regression runner", "AG", [SK], "T34", "build",
  "offline", ["C20-R3"], [],
  [RC, "cmake/release_regression.cmake", "tests/governance/CMakeLists.txt", "tests/regression/CMakeLists.txt",
   "scripts/offline_probe.py", "scripts/release_readiness.py", "scripts/release_regression.ps1"],
  batch_scope("offline_probe.py, release_readiness.py; release_regression.ps1 becomes cmake/release_regression.cmake "
              "(per-step TEMP/TMP through execute_process ENVIRONMENT, same manifest keys)"),
  ["governance.offline_probe_selftest", "release.offline_pre_acceptance", "governance.release_readiness",
   "governance.r6_repo_check_batch_parity"],
  batch_accept(3), [".autonomy/evidence/<MG>/parity.md"],
  "Behaviour: unchanged verdicts in C++ and CMake.", "A verdict differs.", "The current tree and planted negatives.",
  [("Does the offline probe open a connection?", "No: it inspects binaries and configuration offline, as today.")],
  "Checks, CMake script and registrations.")

F(283, "Release tools: gate evidence and the quality gate", "AG", [SK], "T34", "build", "offline", ["C20-R3"], [],
  [RC, "tests/governance/CMakeLists.txt", "tests/regression/CMakeLists.txt", "scripts/gate_evidence_check.py",
   "scripts/quality_gate.py"],
  batch_scope("gate_evidence_check.py, quality_gate.py"),
  ["governance.gate_evidence", "governance.gate_evidence_negative", "governance.quality_gate",
   "governance.r6_repo_check_batch_parity"],
  batch_accept(2), [".autonomy/evidence/<MG>/parity.md"],
  "Behaviour: unchanged verdicts in C++.", "A verdict differs.", "Recorded gate evidence and planted gaps.", [],
  "Checks and registrations only.")

F(284, "Goldens, re-pin cause and lab binaries drop", "AG", [SK, GOLD], "T34", "build", "offline", ["C20-R3"], [],
  [RC, "tests/r6/goldens/", "tests/lab_bin.cmake", "scripts/update_goldens.py", "scripts/repin_cause_check.py",
   "scripts/lab_bin_drop.py"],
  batch_scope("update_goldens.py (`mg_repo_check goldens update`), repin_cause_check.py, lab_bin_drop.py; the R6-249 "
              "tests under tests/r6/goldens/ move to CTest fixtures", "Starts only after R6-249 has passed. "),
  ["governance.r6_update_goldens_report", "governance.r6_repin_cause", "governance.lab_bin_drop",
   "governance.r6_repo_check_batch_parity"],
  batch_accept(3), [".autonomy/evidence/<MG>/parity.md"],
  "Behaviour: goldens are updated and checked by C++ with the same results.", "A golden or report differs.",
  "The R6-249 golden fixtures.", [], "Tools and registrations only.")

F(285, "MusicXML schema validation with libxml2", "AG", [SK], "T34", "build", "offline", ["C20-R3"], [],
  ["tests/cmake/musicxml_xsd_test.cmake", "tests/cmake/mcp_musicxml_xsd_test.cmake", "tools/musicxml_xsd/",
   "scripts/validate_musicxml.ps1", "docs/licenses/THIRD_PARTY_NOTICES.md", "docs/licenses/dependencies.json"],
  "Replace scripts/validate_musicxml.ps1 (MSXML6 and .NET) with a small C++ validator against libxml2 (MIT), found "
  "with find_package(LibXml2) and never downloaded. When libxml2 is not installed the export.musicxml_xsd tests are "
  "skipped with a stated reason (SKIP_RETURN_CODE, reason printed), never passed. Record libxml2's license and source "
  "in docs/licenses (development dependency, not shipped). Keep the test names (export.musicxml_xsd, "
  "mcp.export_musicxml_xsd); the `_dotnet` variant is retired with a note in the parity record. " + PORTABLE,
  ["export.musicxml_xsd", "mcp.export_musicxml_xsd", "governance.r6_musicxml_xsd_skip_reason"],
  "with libxml2 present, every MusicXML export that MSXML accepted is accepted and a planted invalid file is rejected "
  "with the element named; with libxml2 absent the tests report skipped with the reason; tests named here pass",
  [".autonomy/evidence/<MG>/parity.md"],
  "Behaviour: MusicXML exports are validated by a portable validator.", "A valid export is rejected, an invalid one "
  "accepted, or a missing libxml2 shows as a pass.",
  "The existing MusicXML exports and one planted invalid file.",
  [("Is libxml2 shipped?", "No: it is a test-time dependency only.")], "Test tool and CMake; no product change.")

F(286, "Independent oracles in C++, part 2: SMF reader, tempo map, visual feed and bundle", "AG", [R + "267"], "T34",
  "build", "offline", ["C20-R3"], [],
  ["tests/oracles/", "tests/oracles/smf_reader_independent.py", "tests/oracles/tempo_map_oracle.py",
   "tests/oracles/visual_adapter.py", "tests/oracles/visual_feed_oracle.py", "tests/oracles/bundle_oracle.py"],
  "Port smf_reader_independent.py, tempo_map_oracle.py, visual_adapter.py, visual_feed_oracle.py and bundle_oracle.py "
  "to C++ oracle targets under the R6-267 independence rule (no mg_core link, include or copied code). " + HARNESS +
  " " + PARITY + " " + PORTABLE,
  ["governance.oracle_independence", "governance.r6_oracle_smf_parity"],
  "each oracle gives identical results on every case of its tests, independence passes; tests named here pass",
  [".autonomy/evidence/<MG>/parity.md"],
  "Behaviour: the file-format oracles stay independent and are C++.", "A result differs or independence fails.",
  "The existing oracle cases and SMF fixtures.", [], "tests/oracles only.")

F(287, "Independent oracles in C++, part 3: statistics, ranking and small oracles", "AG", [R + "267"], "T34", "build",
  "offline", ["C20-R3"], [],
  ["tests/oracles/", "tests/oracles/calibration_oracle.py", "tests/oracles/ranking_oracle.py",
   "tests/oracles/study_stats_oracle.py", "tests/oracles/validity_stats_oracle.py", "tests/oracles/song_fit_oracle.py",
   "tests/oracles/reference_song_check.py", "tests/oracles/math_oracle.py", "tests/oracles/euclid_oracle.py",
   "tests/oracles/xoshiro_oracle.py"],
  "Port the remaining nine oracles (calibration, ranking, study statistics, validity statistics, song fit, reference "
  "song, math, Euclid, xoshiro) to C++ oracle targets under the R6-267 independence rule. " + HARNESS + " " + PARITY +
  " " + PORTABLE,
  ["governance.oracle_independence", "governance.r6_oracle_stats_parity"],
  "each oracle gives identical results (statistics to the stated tolerance) on every case; independence passes; "
  "tests/oracles holds no .py file; tests named here pass",
  [".autonomy/evidence/<MG>/parity.md"],
  "Behaviour: every oracle is C++ and independent.", "A result differs or independence fails.",
  "The existing oracle cases.", [], "tests/oracles only.")

# ------------------------------------------------------------------ owner, DAW and perf runners
F(288, "Performance, timing and campaign runners as CMake scripts", "AG", [R + "276"], "T34", "build", "offline",
  ["C20-R3"], [],
  ["cmake/perf_gate.cmake", "cmake/build_timing.cmake", "cmake/campaign.cmake", "scripts/run-performance-gate.ps1",
   "scripts/build_timing.ps1", "scripts/run-campaign.ps1", "docs/guides/build.md", "docs/guides/campaigns.md"],
  "Port run-performance-gate.ps1, build_timing.ps1 and run-campaign.ps1 to `cmake -P` scripts: programs run with "
  "execute_process TIMEOUT, wall-clock times from CMake timestamps; host CPU-load sampling and nvidia-smi probing are "
  "dropped (stated in the guides) because they need operating-system APIs. Update the two guides and the docs checks "
  "that name these scripts in the same commit. " + PARITY + " " + PORTABLE,
  ["governance.r6_perf_runner_cmake", "governance.r6_repo_check_batch_parity"],
  "each CMake runner produces a report the R6-276 checks accept, with the same fields minus the dropped host "
  "sampling; the guides name the new commands and their docs checks pass; tests named here pass",
  [".autonomy/evidence/<MG>/parity.md"],
  "Behaviour: perf, timing and campaign runs are portable CMake commands.", "A report is rejected or a guide is stale.",
  "One short run of each runner on the base commit.", [], "CMake scripts and guides.")

F(289, "DAW import runners and owner device checks as CMake scripts", "AG", [R + "280"], "T34", "build", "offline",
  ["C20-R3"], [],
  ["cmake/owner/", "scripts/daw/reaper_import_check.lua", "scripts/daw/ableton/MidiGenesisCheck/__init__.py",
   "scripts/daw/run_reaper_import.ps1", "scripts/daw/run_ableton_import.ps1", "scripts/owner/gpu-console-check.ps1",
   "scripts/owner/midi-device-check.ps1", "scripts/owner/owner-common.ps1", "scripts/owner_scripts_check.py",
   "docs/guides/daw-compatibility.md", "docs/lab/owner/owner-validation.md"],
  "Owner tools, outside the build and CTest runs: (1) REAPER: the Lua script quits REAPER itself when done, and "
  "cmake/owner/reaper_import.cmake starts `reaper -nosplash -new <script>` with execute_process TIMEOUT (no window "
  "handling); (2) Ableton: the Remote Script writes a done file and cmake/owner/ableton_import.cmake stages it and "
  "waits for that file with a timeout (no process polling); the Remote Script stays Python because Live runs it; "
  "(3) gpu-console and midi-device checks become cmake -P scripts (the remote-session check reads $ENV{SESSIONNAME}; "
  "the MIDI check runs midi_roundtrip_probe.exe); owner-common.ps1 is deleted; (4) owner_scripts_check.py is "
  "rewritten as a mg_repo_check subcommand that checks the CMake owner scripts and hyperv-clean-vm.ps1 (the one "
  "PowerShell exception, owner-only). Update the two guides and their docs checks. " + PARITY + " " + PORTABLE,
  ["governance.owner_scripts", "governance.owner_scripts_selftest", "governance.r6_owner_tools_cmake"],
  "the owner scripts parse and their dry-run mode prints the planned steps without starting REAPER, Live or the "
  "studio; scripts/owner and scripts/daw hold no .ps1 except hyperv-clean-vm.ps1; the guides name the new commands; "
  "tests named here pass",
  [".autonomy/evidence/<MG>/parity.md"],
  "Behaviour: owner checks run from CMake scripts; only the Hyper-V check stays PowerShell.",
  "A dry run starts a program, or a guide names a deleted script.",
  "Dry runs only; the owner runs the real checks on their machine.",
  [("Who runs the real DAW and device checks?", "The owner, as today; agents only dry-run them.")],
  "Owner scripts and guides; no product change.")

# ------------------------------------------------------------------ Round 6 Python test folders
R6_TEST_OWNERS = sorted({"R6-%03d" % f["n"] for f in FEATURES
                         if any(p.startswith(("tests/r6/holdout_sealed", "tests/r6/claims_docs", "tests/r6/hardening",
                                              "tests/r6/style_bands", "tests/r6/fixture_manifest", "tests/r6/critique",
                                              "tests/cli/studio")) for p in f["files"])})

F(290, "Round 6 Python test folders to CTest: claims docs, hardening, holdout seal, fixture manifest, style bands",
  "AG", [SK] + R6_TEST_OWNERS, "T34", "build", "offline", ["C20-R3"], [],
  [RC, "tests/r6/claims_docs/", "tests/r6/hardening/", "tests/r6/holdout_sealed/", "tests/r6/fixture_manifest/",
   "tests/r6/style_bands/", "tests/r6/critique/stored/", "tests/cli/studio/core/studio_cli_check.py"],
  batch_scope("the Python checks and harnesses under tests/r6/claims_docs (check_claims_docs.py: readme-status, "
              "loopback and the other modes), tests/r6/hardening, tests/r6/holdout_sealed, tests/r6/fixture_manifest, "
              "tests/r6/style_bands, tests/r6/critique/stored and tests/cli/studio/core/studio_cli_check.py", "Starts only after the features that own these folders have "
              "passed (predecessors). "),
  ["governance.r6_readme_status", "governance.r6_repo_check_batch_parity"],
  "every CTest name registered for these folders still exists and passes, each negative still fails on its planted "
  "defect, the parity record covers every ported file, and these folders hold no .py file; tests named here pass",
  [".autonomy/evidence/<MG>/parity.md"],
  "Behaviour: the Round 6 governance tests are C++ and CTest.", "A verdict differs.",
  "The current tree and the planted negatives of each folder.",
  [("Which tests/r6 folders stay Python?", "Only those that test the scripts/experiments experiment pipeline (paper, corpus, "
    "and the critique statement generator tests); the close test lists them with the reason.")],
  "Tests and registrations only.")

# ------------------------------------------------------------------ owner decision, guard, close
F(291, "Retire the round 3-5 migration audits and the R1/R2 frozen-history checks", "AG", [SK], "T34", "build",
  "offline", ["C20-R3"], [],
  [RC, "scripts/round3_migration_check.py", "scripts/round4_migration_check.py", "scripts/round5_migration_check.py",
   "scripts/benchmark_audit.py", "scripts/evidence_map.py", "scripts/research_backlog.py", "scripts/final_reconcile.py",
   "scripts/round6_migration_check.py", "tests/governance/CMakeLists.txt", "tests/catalog/CMakeLists.txt",
   "tests/regression/CMakeLists.txt", "tests/scripts/", "docs/lab/engineering/rounds/round6/retired-checks.md"],
  "Plan step 7, owner decision 2026-12-04 (\"Yes, retire them\", relayed by engineering): the round 3-5 migration "
  "audits (round3/4/5_migration_check.py) and the R1/R2 frozen-history checks (benchmark_audit.py, evidence_map.py, "
  "research_backlog.py, final_reconcile.py; about 5,300 lines) are retired with their tests, not ported. (1) On the "
  "feature's base commit run each one once and record in docs/lab/engineering/rounds/round6/retired-checks.md, per "
  "CTest name: last verdict, exit code, output sha256 (output files kept under .autonomy/evidence/<MG>/retired/), "
  "the commit and the script's blob hash. (2) In one commit delete the seven scripts, their harnesses under "
  "tests/scripts/ and their CTest registrations, and remove every reference to them from the remaining checks, CMake "
  "files and scripts (the ledger tools that import final_reconcile or baseline helpers keep working; anything still "
  "needed moves into mg_ledger or mg_repo_check). (3) round6_migration_check.py is still needed by Round 6: port it "
  "to a mg_repo_check subcommand under governance.round6_migration. " + HARNESS + " " + PARITY + " " + PORTABLE,
  ["governance.r6_retired_checks_recorded", "governance.round6_migration", "governance.r6_repo_check_batch_parity"],
  "retired-checks.md lists every retired CTest name with its last verdict, exit code, output sha256, commit and "
  "script blob hash, and the stored outputs match those hashes; `ctest -N` differs from the base commit by exactly "
  "the retired names; `git grep` finds no reference to the seven deleted scripts or their test names outside "
  "docs/lab, specs/ and .autonomy/; governance.round6_migration keeps its name and verdict in C++; tests named here "
  "pass",
  ["docs/lab/engineering/rounds/round6/retired-checks.md", ".autonomy/evidence/<MG>/retired/",
   ".autonomy/evidence/<MG>/parity.md"],
  "Behaviour: frozen-history checks are retired with their last results kept as evidence.",
  "A retired check has no recorded result, a live check is removed, or a remaining check still references a retired "
  "one.", "The current tree.",
  [("Are the historical records changed?", "No: specs, the ledger, evidence folders and docs/lab records that name "
    "these checks stay as they are; only live code, CMake and tests stop referencing them.")],
  "Deletions, one record page, one ported check and registrations; no product source change.")

F(292, "Portability guard for the tooling", "AG", [SK, LB], "T34", "build", "offline", ["C20-R3"], [],
  [RC, "tests/governance/CMakeLists.txt"],
  "Add governance.r6_tooling_portable: it scans tools/, tests/oracles/, cmake/*.cmake (except cmake/owner/) and the "
  "CTest drivers for windows.h, objbase.h, comdef.h, `#import`, Win32 calls, `cmd /c`, `cmd.exe`, `powershell` and "
  "Windows-only CMake commands, and fails on any hit outside an explicit allowlist (cmake/owner/ and "
  "scripts/owner/hyperv-clean-vm.ps1, each with a reason). Self-test with planted hits. " + PORTABLE,
  ["governance.r6_tooling_portable", "governance.r6_tooling_portable_selftest"],
  "a planted windows.h include in tools/ and a planted `powershell` call in a CTest driver each fail the guard; the "
  "current tooling passes; tests named here pass",
  [".autonomy/evidence/<MG>/portability.md"],
  "Behaviour: the tooling stays portable as it is written.", "A Windows API or shell call enters the tooling unnoticed.",
  "Planted hits.", [], "One check and its registration.")

A13 = ["R6-%03d" % i for i in range(260, 293)]
F(293, "Close: no Python or PowerShell tooling outside the allowed places, docs switched, wrappers removed", "AG",
  A13, "T34", "build", "offline", ["C20-R3"], [],
  [RC, "tests/governance/CMakeLists.txt", "scripts/run-gates.ps1", "scripts/agent_slot.ps1", "scripts/README.md",
   "CLAUDE.md", "CONTRIBUTING.md", "docs/guides/build.md", "docs/lab/engineering/process/regression-and-ci.md",
   "docs/guides/developer-architecture.md"],
  "Add governance.r6_no_python_tooling: `git ls-files '*.py' '*.ps1'` may list only the allowed places, each with "
  "its reason: docs/lab/** (research and experiments), .specify/** (vendored Spec Kit), .autonomy/evidence/** "
  "(frozen evidence measurements), scripts/experiments/** and the tests/r6 folders that test it (the Round 6 experiment and "
  "paper-evidence pipeline, owner's experiments exception), scripts/daw/ableton/** (Live runs it), "
  "scripts/owner/hyperv-clean-vm.ps1 (Hyper-V). Remove "
  "the run-gates.ps1 and agent_slot.ps1 wrappers and any `runpy` stubs; write scripts/README.md (what is left and "
  "why); switch CLAUDE.md (engineering sections, command names only), CONTRIBUTING.md and the guides to `cmake "
  "--workflow --preset gate`, `cmake -P cmake/agent_slot.cmake` and mg_ledger, with their docs checks. The guard then holds the rule for every later feature. " + PORTABLE,
  ["governance.r6_no_python_tooling", "governance.r6_no_python_tooling_selftest"],
  "a planted scripts/new_check.py and a planted tests/foo/bar.ps1 fail the guard; the current tree passes; CLAUDE.md, "
  "CONTRIBUTING.md and the guides name no deleted script (docs checks pass); tests named here pass",
  [".autonomy/evidence/<MG>/allowlist.md"],
  "Behaviour: the repository's tooling is C++ and CMake, and a test keeps it so.",
  "A new Python or PowerShell tool lands outside the allowed places unnoticed.",
  "Planted files.", [("Is Round 6 experiment code affected?", "No: scripts/experiments/** stays Python under the owner's "
                      "experiments exception.")],
  "Checks, docs and wrapper removal; no product source change.")
