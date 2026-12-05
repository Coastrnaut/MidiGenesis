# Scripts consolidation plan (research proposal, 2026-12-04, revised the same day)

## Owner direction

The owner asked (2026-12-04) for fewer scripts a developer has to learn, PowerShell removed, and everything that is
not a product or build tool moved into docs/lab. The owner then set the direction for how it is done:

> this repo should stay primarily c++ there should be most of the work done in c++. scripts in python should be
> reserved for experiments and absolutely when needed for building, otherwise it should run through standard cmake
> commands

So the target is **C++ and CMake, not Python**:

- Checks and tools become C++ programs built by CMake and registered with CTest.
- Day-to-day work runs through standard commands: `cmake --preset`, `cmake --build --preset`, `ctest --preset` and
  `cmake --workflow --preset`.
- Python remains only for (a) research experiments under docs/lab, (b) a build or install step that cannot be done
  otherwise, (c) code that a third-party host runs in Python (the Ableton Live Remote Script), and (d) the upstream
  Spec Kit scripts under `.specify/`, which are vendored and not ours to rewrite.
- PowerShell is removed, except where the plan says why it cannot be.
- **Portable (owner, 2026-12-04):** the build tooling must not use Windows APIs, so it can move to Linux later. New
  checks and tools are standard C++20 plus CMake and CTest only: no `windows.h`, COM, .NET or Win32 calls. Running
  programs, timeouts, logs and hashes are done by CMake (`execute_process`, `file(SHA256)`) and CTest (`TIMEOUT`,
  fixtures), which behave the same on Linux. Operating-system-specific code is allowed only in owner tools that are
  not part of the build or CTest. This covers the tooling only: the product itself stays Windows-only under the
  CLAUDE.md hard rule (DPAPI, Credential Manager, WinMM, MSVC presets); a Linux product build is a separate decision.

An earlier version of this plan proposed Python entry points (`dev.py`, `release.py`). That version is withdrawn.

Under the agreed split, research wrote this plan and the inventories. Engineering makes every change under
`scripts/`, `tests/`, `.github/` and CMake, as chores or the Round 6 amendment features below. The per-file table (115 files, callers
with CTest names and `file:line`) is in [cleanup-2026-12/scripts-inventory.md](cleanup-2026-12/scripts-inventory.md).

## Placement

Owner decision (2026-12-04, engineering session): "round 6, start it imediately, try to implement it and save time by
doing so". The plan is Round 6 amendment block A13, entries R6-260..R6-293 in docs/lab/round6/prompts.md (generator
block docs/lab/round6/tools/blocks/a13_cpp_tooling.py); engineering appended them as MG-836..MG-869 (MG-836 `mg_repo_check`, MG-837 `mg_ledger validate` and MG-841 the
gate preset were running on 2026-12-04).

## What is there now

| Where | Files | Lines | What they are |
|---|---|---|---|
| `scripts/*.py` | 96 | about 29,000 | 78 CTest check bodies, 3 helper modules, the ledger and evidence tools, release and packaging tools, a few one-off measurements |
| `scripts/*.ps1` | 15 | about 2,100 | gate runner, build slots, timing, repro, preflight, regression, perf gate, campaign, MusicXML XSD check, DAW runners, owner checks |
| `tests/**/*.py` | 120 | about 23,500 | test harnesses that drive the checks, and independent oracles (`tests/oracles/`: SMF reader, tempo map, metrics, ranking, statistics) |
| `scripts/` other | 4 | | 3 corpus JSON files, 1 REAPER Lua script |

CI calls no script directly: everything reaches CI through CTest. The C++ side already has what the ports need: a
Qt-free JSON reader and writer in `mg_core` (`include/midigenesis/core/json.h`), `std::filesystem` and `std::regex`,
and the C++ tool programs under `tests/tools/` (about 40) built the same way.

## Target layout

| Need | Today | Target |
|---|---|---|
| Configure, build, test | presets plus hand-typed `cmd //c start /belownormal ...` lines | presets only (job limits through `CMAKE_BUILD_PARALLEL_LEVEL` or a job pool instead of `start /belownormal`); a `gate` workflow preset (`cmake --workflow --preset gate`) runs configure, Release build, Release tests, core configure, core build and core tests in order |
| Repository and docs checks (78) | one Python file each | one Qt-free C++ program, `mg_repo_check`, with one subcommand per check (`mg_repo_check docs-links`, `mg_repo_check qt-free-core`, ...), each registered with `add_test` under the same CTest name |
| Independent oracles (`tests/oracles/`) | Python, deliberately separate from the product code | C++ oracles that do **not** link `mg_core` or share its sources, so they stay independent (see "Independence" below) |
| Test harnesses (`tests/**/*.py`) | Python drivers around checks and tools | CTest properties (`WILL_FAIL`, `PASS_REGULAR_EXPRESSION`, fixtures) or `cmake -P` drivers; negative tests become fixture files plus an expected-failure test |
| Gate evidence, ledger, feature evidence, Spec Kit binding | `run-gates.ps1`, `ledger.py`, `feature_evidence.py`, `speckit_feature.py`, `premerge_check.py` | one Qt-free C++ program, `mg_ledger` (`validate`, `record`, `set`, `evidence`, `owner-review`, `bind`, `premerge`), built by CMake; the gate log and manifest are written by a `cmake -P` step at the end of the `gate` workflow |
| Build slots | `agent_slot.ps1` | `cmake -P cmake/agent_slot.cmake` (git worktree and configure through `execute_process`) |
| Install-time Qt attribution page | `qt_attribution.py` called by `install(CODE)` | `cmake -P` script or a small C++ tool run by `install(CODE)`; no Python needed to package |
| Package, SBOM, offline probe, readiness | Python release tools | subcommands of `mg_ledger` or a `mg_release` program; the package check becomes a CTest test on the install tree |
| Timing, perf gate, campaign, repro, preflight | `.ps1` | CTest tests with `TIMEOUT` and `cmake -P` drivers; wall-clock timing from CTest and `std::chrono`; host CPU-load sampling is dropped from the build tools (an owner tool may keep it behind a platform guard) |
| DAW import runners | `.ps1` driving REAPER and Ableton windows | owner tools outside the build. REAPER: `reaper -nosplash -new <script>` with the Lua script quitting REAPER itself when done, so no window handling is needed (REAPER also runs on Linux). Ableton: the Remote Script stays Python because Live runs it; Live has no Linux version |
| MusicXML XSD validation | `validate_musicxml.ps1` (MSXML/.NET) | C++ against libxml2 (MIT), found with `find_package(LibXml2)` and never downloaded; when it is not installed the test is skipped with a stated reason (`SKIP_RETURN_CODE`). The license and provenance go into docs/licenses. No MSXML or .NET |
| Clean-VM check | `owner/hyperv-clean-vm.ps1` (Hyper-V module, PowerShell Direct) | stays PowerShell: the Hyper-V management API is a PowerShell module, and a C++ port would only call PowerShell. Owner-only, never in CTest. The GPU-console and remote-desktop owner check is likewise Windows-specific: keep it as an owner tool behind a platform guard or drop it |
| Round 3-5 migration audits and R1/R2 frozen-history checks (about 5,300 lines) | Python CTest bodies | retired with their tests, last results kept as evidence (owner, 2026-12-04: "Yes, retire them"); not ported |
| One-off measurements with no callers | `register_layout_measure.py`, `source_register_replay.py` | move to `docs/lab/eng-support/tools/` (experiments may stay Python) |

A developer then needs four commands: `cmake --preset`, `cmake --build --preset`, `ctest --preset` and
`cmake --workflow --preset gate`, plus `mg_ledger` for feature bookkeeping.

## Independence

Several Python files are independent oracles: a second implementation, written without the product's code, that
checks what the product writes (the SMF reader, the tempo map, metric families, ranking and statistics oracles, the DAW
report comparers). Their value is that they share nothing with `mg_core`. Porting them to C++ keeps that value only if
the C++ oracle is a separate target that does not link `mg_core`, include its headers or copy its code. A CTest rule
(`governance.oracle_independence`) should check the oracle targets' link and include lists.

## Order of work

Each step keeps every test name and passes the full Release suite before the next. Steps 2-5 can run in parallel
slots on disjoint files.

1. **Workflow presets.** Add the `gate` workflow preset and job-limit settings; switch CLAUDE.md, briefs and
   guides to `cmake --workflow --preset gate`. `run-gates.ps1` becomes a wrapper around the workflow while the
   manifest step is ported.
2. **`mg_repo_check`.** A Qt-free, portable C++20 program in `tools/` with a shared helper layer (repo root discovery, file walk,
   Markdown link and table parsing, JSON). Port the checks in batches of about ten, one CMake file per batch, each
   keeping its CTest name. Delete each Python file in the same commit as its replacement.
3. **`mg_ledger`.** Port `ledger.py` (1,264 lines) first, with a differential test that runs both on copies of the
   ledger and compares the output byte for byte; then `feature_evidence.py`, `speckit_feature.py`, `premerge_check.py`
   and the gate manifest. Switch CLAUDE.md in the same commit.
4. **Oracles.** Port `tests/oracles/` to separate C++ targets with the independence rule.
5. **Harnesses.** Replace Python harnesses with CTest properties and `cmake -P` drivers as each check moves.
6. **Release and owner tools.** Qt attribution, package check, SBOM, MusicXML XSD, DAW runners and owner checks.
7. **Retire** the round 3-5 migration audits and frozen-history checks (owner agreed 2026-12-04), and move the two
   no-caller scripts to docs/lab.
8. **Portability guard.** A governance test checks that `mg_repo_check`, `mg_ledger`, the oracles and the `cmake/*.cmake`
   tool scripts include no `windows.h`, `objbase.h` or `comdef.h`, call no `cmd`/`powershell`, and use no Windows-only
   CMake commands; owner tools are listed as the only exceptions.
9. **Close.** `git ls-files '*.py' '*.ps1'` outside `docs/lab/` and `.specify/` lists only the Ableton Remote Script
   and `hyperv-clean-vm.ps1`; a governance test keeps it that way.

## Size

About 52,000 lines of Python and 2,100 lines of PowerShell are in scope. The checks are mostly text, regex and JSON
work, which ports roughly line for line to C++20 with `std::filesystem` and `std::regex`; the ledger needs care
because the gate and every agent depend on it. A rough estimate is 20-30 engineer-days, less the retired history
checks. This is larger than a chore, so it runs as the Round 6 amendment block A13 (one feature per step or check
batch, split where a step is over 3 hours).

## Risks

1. The ledger and gate manifest are the contract every gate and agent uses: port them with a byte-for-byte
   differential test and switch between scheduled gates.
2. Oracles lose their value if the C++ port shares code with `mg_core`: enforce independence with a test.
3. About 140 CMake lines in 27 files and 70 harnesses reference `scripts/` paths: move one CMake file per batch.
4. Docs checks assert the script commands written in the guides: change the guides and the check in the same commit.
5. Checks are product-adjacent code now: they need the same review and tests as the product.

## Documentation moves that need engineering

These files are read by a check, CMake, product code or the ledger, so engineering moved them with the reader
changed in the same commit (main f6b5114c and 14285769, 2026-12-04).

| File | Read by | Outcome |
|---|---|---|
| `examples/` | `docs.check` (the `scripts/docs_check.py` check, C++ since MG-853), README, tutorial.md | stays at the root as a user-facing folder (engineering decision) |
| `docs/guides/owner-validation.md`, `docs/guides/listening-loop.md` | `governance.owner_scripts`, `owner_walkthrough`, `final_reconcile`, ledger evidence MG-299/MG-351 | moved to `docs/lab/owner/` |
| `docs/catalog/integration.md`, `docs/catalog/semantic-diversity.md` | generated by `tests/tools/catalog_tool.cpp` | moved to `docs/lab/catalog/`; catalog_tool writes there |
| `docs/guides/regression-and-ci.md` | guides and docs checks | moved to `docs/lab/engineering/process/` |
| `docs/production/daw-import-checklist.md` | `production_midi.cpp` writes its path into exported bundles | stays |
| `docs/process/speckit.md` | evidence path in `.autonomy/ledger.json` | not moved yet |
| `docs/architecture/portability.md` | linked from `docs/lab/engineering/reports/final-report.md:98` | not moved yet |
| comment naming `docs/orchestration/revision-specialist.md` | `include/midigenesis/orchestration/revision_specialist.h:16` | fixed to `docs/lab/design/orchestration/revision-specialist.md` |
