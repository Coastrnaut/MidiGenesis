# Implementation Plan: `mg_evidence release assemble/check`: the release manifest and README (MG-955)

**Branch**: `feat/mg-953-955-orchestration-2` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

A port of evidence.py's release path (scripts/experiments/evidence.py:2660-2991) into the MG-906 evidence tool:

- **assemble**: the source check (exactly one of `--bin-root`, `--dev-bin`, `--run`), the docs/lab/paper refusal, then
  evidence.py's ten steps in order with the same names. run-all is a child `mg_evidence run-all`; verify, claims holm,
  claims table, tables, lineage, reproduce, cli-reference and drift-check are in-process library calls wrapped in a
  `captured` equivalent (exit code, JSON document, last error line); citations is the retained Python tool started
  through the process helper with a 900 s bound.
- **Manifest and README**: `releaseRows`, `tableList` and `readmeMd` ported line for line; release-manifest.json and
  README.md written through MG-950's `atomic_write` in evidence.py's `dumps` form.
- **check**: the registry completeness, bundle hash, bundle verify and roots, output hashes, self-check, claim statuses
  and Holm values recomputed through MG-911's `claimTable` and `familyTable`, and the reproduce rule, in evidence.py's
  defect order.

The equivalence test runs evidence.py and the new tool side by side under `mg_evidence equiv` (MG-907) on the MG-826
planted root: assembly from the same `--run` folder, a `--dev-bin` assembly, the four planted assemble failures and the
six planted check cases.

## Technical Context

**Language/Version**: C++20 in tools/evidence (portable standard C++). CMake script-mode test; the MG-826 Python harness
gains a tool switch.
**Primary Dependencies**:
- mg_evidence_lib: MG-906 canonjson, files, proc and cli; MG-907 refusals and equiv; MG-908 registry loader; MG-910
  bundle verify, `openBundle` and lineage write; MG-911 family table, claim table, tables render and drift; MG-912
  results registry (`resultsBuild`); MG-914 table specs; MG-916 build record reader and the CLI catalog page target;
  MG-950 run-all (child) and `atomic_write`; MG-953 `relTo`; MG-954 reproduce.
- mg_core `mg::Json`.
**Storage**: `--out` (default the committed evidence release folder, never committed by the tool); the work folder
`<root>/out/r6-release/<stamp>/` (pipeline, reproduce, citations); in `--run` mode the release table list is written
into the run folder (as evidence.py). In of-record mode (only `--bin-root` with a registered summary and an evidence
build record) re-run run files replace the committed results before the claims, as evidence.py; tests reach that path
only on the planted root.
**Testing**:
- `evidence.r7_release` (new): tests/evidence/release/release.cmake.
- `governance.r6_release_complete`, `governance.r6_release_verify`, `governance.r6_release_reuse`: existing names
  (tests/r6/release/release.cmake), with a second pass over the new tool through `--tool evidence`.
**Target Platform**: Windows x64 (runs of record); portable code, built by the Linux presets.
**Project Type**: repository tooling CLI.
**Performance Goals**: the test stays within its 900 s timeout; assemble from `--run` on the planted root adds under
5 s over its steps (logged, not asserted).
**Constraints**:
- Byte-equal manifest, README and output files to evidence.py apart from the declared fields.
- No network library; no git command at all; child processes only through the process helper, each bounded
  (run-all and reproduce 7200 s, cli-reference 600 s, citations 900 s).
- No stage, commit, tag, upload, push or release (owner release hold).
**Scale/Scope**: about 600 lines of C++, one CMake test script, two schema files, a tool switch in test_release.py.

## Research condition 10 census (keys the release reads from another program)

| key | file / stream | class | emitter citation | old default kept |
|---|---|---|---|---|
| summary.json as a whole | run folder | required | evidence.py:970-976 (`run_all`); new emitter MG-950 | absent or not an object: outcome run_failed "the pipeline run left no summary.json" (evidence.py:2795-2799), kept: a record, not a silent default |
| `outcome` | summary.json | required | evidence.py:970 | missing: exit 5 naming `outcome` and summary.json (declared difference: evidence.py wrote null) |
| `mode` | summary.json | required | evidence.py:971 | missing: exit 5 (declared difference: evidence.py read None, so of_record false) |
| `counts` | summary.json | optional (absent on stale_journal, evidence.py:863) | evidence.py:974 | null |
| `entries[].id`, `.status` | summary.json | required in each row | evidence.py:401-418 (`summarize_status`) | missing: exit 5 naming `entries[].status` |
| `entries[].rerun_because`, `.reason`, `.blocked_by` | summary.json | optional | evidence.py:401-418 (written only on their paths) | `""` / the status / "not in the run" (evidence.py:2752-2754) |
| `checks[].check`, `.status`, `outcome` | selfcheck.json | optional (absent before the self-check runs) | evidence.py:728-730 (`selfcheck_doc`) | outcome "missing", failed [] (evidence.py:2873-2874) |
| `content_root`, `environment_root` | bundle-manifest.json (run folder and in the zip) | optional in the run folder, compared only when present in the zip | evidence.py:532, 545-546 (bundle write); MG-910 census | null; check compares only keys present (evidence.py:2949-2951) |
| `outcome`, `mismatches` | verify result | required | evidence.py:578-579 (`verify`); MG-910 | verify raising: `unreadable` with the text (evidence.py:2942-2945), kept |
| `families[].family`, `.m`, `.members[].id`, `.adjusted_p`, `.p1_named[].id`, `round_level.m`, `round_level.members[]` | family-table.json | required when the file exists | evidence.py:1868-1879 (`family_table`); MG-911 census | file absent: `{}` (evidence.py:2865), every list empty |
| `reasons[].id`, `.after`, `round_level.count`, `.threshold`, `.met` | claim-table.json | required when the file exists | evidence.py:1917-1947 (`claim_table`); MG-911 census | file absent: `{}`; round_level keys null |
| `id`, `outcome`, `p_raw`, `reason` | results registry rows | required (`p_raw`, `reason` may be null) | evidence.py:1072-1078 (`results_build`); new emitter MG-912 | an entry absent from the registry: `{}` (evidence.py:2744) |
| `outcome`, `reason` | results/E-26/result.json | optional (absent before E26 runs) | evidence.py:3326 (entry runner result) | outcome "not_run", reason null (evidence.py:2883) |
| `source_commit`, `configurations.release.preset`, `.compiler` | evidence-build.json | optional (absent until MG-769) | evidence.py:3683-3689, 3702, 3710 (`config_record`, `freeze_record`); new emitter MG-916 | null (evidence.py:2867-2868) |
| `outcome`, integer keys | drift document | required when the step printed JSON | evidence.py:2435-2437 (`drift`); MG-911 census | no JSON: not_run with the error and exit (evidence.py:2839-2840) |
| `outcome`, `first_difference` | reproduce report | optional | evidence.py:2269, 2314 (`reproduce`); MG-954 | outcome "not_run", reason the step error or null (evidence.py:2830-2831) |
| `ok`, `result.outcome` | citation report on stdout | optional | scripts/experiments/citations.py:422-423 | no JSON: not_run with the error and exit (evidence.py:2857-2859) |
| `primary` / top-level field names | bundle result.json (table list) | not keys: field presence decides `field` | evidence.py:2722-2724 | `primary` |
| registry `schema`, `entries[].id` | the results registry file | required | MG-908 census | malformed: exit 5 (MG-908's text) |

A missing required key exits 5 naming the key and the file (spec FR-008); in a run of record that means fix and rerun.
The equivalence report lists every silent default above (`.get(...)`, `or {}`, `or "missing"`, `or "not_run"`) with its
class.

## Research condition 5 map (each raise of the old path to its record)

| old raise or failure (evidence.py) | line | new record |
|---|---|---|
| argparse error (unknown option, bad action) | 2972-2976 | exit 2 (cli usage text; declared: text differs, code equal) |
| `Fail(EXIT_USAGE, "assemble needs exactly one of --bin-root, --dev-bin, --run")` | 2982-2983 | exit 2, same text |
| `Fail(EXIT_USAGE, "release never writes under docs/lab/paper/")` | 2767-2768 | exit 2, same text |
| `Fail(EXIT_IO, "run folder <name> missing")` | 2787-2788 | exit 3, same text |
| registry load failure | 2769 (`load_registry`) | exit 3 / 5 with MG-908's text |
| a step's `Fail` (any ported command) | 2672-2674 (`captured`) | that step's record: exit = the code, error = `error: <text>` scrubbed |
| citations `ValueError` / `TimeoutExpired` / `OSError` | 2851-2852 | citations step exit null, error the text; citations block not_run |
| an unexpected exception inside a step (traceback, exit 1, assemble ends) | 2668-2674 | that step's record with exit 3 and `internal: <what>`; the remaining steps run (declared difference) |
| `Fail(EXIT_IO, "<name>/release-manifest.json missing or unreadable")` (check) | 2920-2921 | exit 3, same text |
| `Fail(EXIT_IO, "bundle <name> missing")` (check) | 2935-2936 | exit 3, same text |
| `OSError` writing manifest or README (traceback) | 2894-2895 | exit 3 `error: cannot write <name>` (declared difference) |

## Record identity (rule 5.3), declared before merge in the path map

- Volatile: the work-folder stamp in `run.folder` and `bundle.path` when the pipeline ran in the work folder
  (`--bin-root`, `--dev-bin`), and in step errors that name it. The equivalence run uses the same `--run` folder for both
  tools, where no stamp appears.
- Code-identity: the step error text of a usage failure inside a step (argparse text vs the mg_evidence cli text), if
  any appears; the cli-reference step's command (MG-916 target vs evidence.py's cli-reference) leaves cli.md bytes
  equal, so none is expected there.
- Every other difference returns the group.

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: C++ and CMake; evidence.py stays only as the oracle until MG-964; citations.py is retained Python by rule |
| II Offline, deterministic | pass: no network; byte-equal manifest and README; no git write |
| III Modular, safe integrations | pass: child processes only through the proc helper, bounded; MG-907 refusals and secret-like refusal on path options |
| IV Verified MIDI correctness | n/a (no songs written; bundle hashes checked) |
| V Test-first, evidence | pass: oracle comparison on the planted root, 4 planted assemble failures, 6 planted check cases, refs census |
| VI Honest quality | pass: a missing required key is exit 5; OK line only on a full pass; findings never hidden (assembled_with_findings) |
| VII Provenance, license | pass: root-relative paths, `<root>` scrub in errors; no tag or release (owner hold) |

Post-design re-check: pass. No new dependency; the mg_evidence link guard keeps the tool Qt-free and network-free.

## Project Structure

### Documentation (this feature)

```text
specs/955-mg-955-mg-evidence-release/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/release-cli.md
├── equivalence.md          # written at implement
└── checklists/
```

### Source Code

```text
tools/evidence/
├── release.h / .cpp              # captured, studioProgram, tableList, releaseRows, readmeMd, assemble, check
└── release_commands.cpp          # registers `release assemble|check` (options, usage rules, exits)
docs/cli/schema/
├── evidence-release-manifest.schema.json   # midigenesis.r6.release_manifest.v1 in the envelope
└── evidence-release-check.schema.json      # midigenesis.r6.release_check.v1 in the envelope
tests/evidence/release/
└── release.cmake                 # evidence.r7_release: old vs new assemble and check, planted failures, refs census, one planted failing verdict
tests/r6/release/test_release.py  # + --tool python|evidence switch; both passes in the three CTests
tests/evidence/CMakeLists.txt     # registers evidence.r7_release inside if(... TARGET midigenesis_ws ...)
tests/r6/experiments.cmake        # passes --evidence to the three release CTests where the targets exist
tools/evidence/CMakeLists.txt     # + the two source files
docs/lab/round6/experiments-path-map.md
docs/lab/engineering/rounds/round7/equivalence/orchestration.md
```

**Structure Decision**: one library file and one registration file, as MG-953 and MG-954.

## Estimate and implementability

- Estimate 2.5 h (spec Assumptions), under the 3 h split limit: no split.
- Implementable after MG-953, MG-954, MG-910, MG-911, MG-912, MG-916 and MG-950 (with MG-951 and MG-952) are on main.

## Complexity Tracking

| Deviation | Why needed | Simpler alternative rejected because |
|---|---|---|
| Steps in-process, run-all as a child | `captured` semantics and MG-950's driver isolation | all children would need JSON round trips for library calls and change step error texts |
| A crashed step recorded instead of ending assemble | the remaining steps' findings must still be recorded | ending with a traceback leaves no manifest (declared difference) |
