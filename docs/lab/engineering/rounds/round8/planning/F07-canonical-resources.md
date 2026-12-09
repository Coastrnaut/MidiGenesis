# F07 planning note: canonical resources and docs-independent execution

Static planning only (no MG ids yet, no Spec Kit, no build). Branch `round8/plan-f07-f08`, cut from round8/integ
e2e2415c6. Line numbers are at that commit.

## 1. Scope

Plan handle R8F07 (master plan §6), phase 2A, entry F05 and F02. Owner/reviewer: architecture/resource engineer.
Decision rows 11B, B07, B08, 33B (optional generated output), L04, DM-008/011/019/051, R8-33 (with F29/F37/F46).

Acceptance references (§6.2):
- **R8F07-AC01** design tokens/icons: same bytes before and after the move; missing resource fails clearly.
- **R8F07-AC02** grammar: same canonical plan and note events before and after; malformed grammar/version refused.
- **R8F07-AC03** prompts: same structured prompt payload with a mock provider; missing prompt fails, no prose fallback.
- **R8F07-AC04** runtime docs absence (shared with R8F42-AC02): every required path works with no docs reads; a
  planted doc dependency is caught.
- **R8F07-AC05** install resources: install under a path with spaces and Unicode, no checkout; offline generation
  and export work; no access to the checkout parent or an unknown cwd.
- **R8F07-AC06** malformed resource: wrong schema version, duplicate stable id, traversal path: bounded refusal with
  location, nothing partly registered.

Exit: independent resource digests, path/schema refusal, native configure/build/test/dry/mock/replay without docs
at final F41. No hidden prose copies. Not in F07: the typed experiment-definition loader (F46), prose-check
retirement (F03), the spec reader seam (F02), shared helpers (F08), regex/redaction (F10).

## 2. Current code facts

Counts (grep for `docs/`, comments included): src 86 files / 165 lines, include 72 / 91, tools 117 / 549
(evidence 34 files, repo_check 72, ledger 10), cmake 17 / 39, tests 441 / 1,104 (141 test files hold a docs path
literal in code), scripts 19 / 145. Most src/include hits are provenance strings or comments, not reads. The
execution readers are below. F05's census must confirm the list, including dynamic paths built from parts (for
example `a.src / "docs" / "mgl" / ...` in tests/r6/e58/test_e58.cpp:138).

### 2.1 Build-time reads (configure embeds product bytes from docs)

| Resource | Reader | Note |
|---|---|---|
| design tokens `docs/lab/engineering/rounds/round3/design/tokens.json` | src/CMakeLists.txt:52-66 (embed into mg_core) | palette; include/midigenesis/pianoroll/palette.h:41 |
| icons `.../round3/design/icons/*.svg` | src/CMakeLists.txt:70-103 (GLOB, embed) | mg::shell::builtinIcons |
| IA catalogue `docs/lab/engineering/rounds/round4/ux/ia-catalogue.json` | src/CMakeLists.txt:106-121 (embed) | shell commands/panels/settings |
| licence notices and texts `docs/licenses/...` | cmake/MidiGenesisInstall.cmake:16-17, :76-77 | install inputs |

The evidence build record already names these three embeds as build inputs:
tools/evidence/build_record.cpp:336-339 (MG-769 amendment 001). Moving them changes that input list, so the move
needs a build_record update and must not touch the frozen MG-769 record.

### 2.2 Product runtime reads (src/, default path into docs under a `root`)

| Reader | file:line | Docs path |
|---|---|---|
| corpus taxonomy registry default | src/analysis/corpus_taxonomy.cpp:300, include/midigenesis/analysis/corpus.h:26 | docs/mgl/grammar/diagnostics.json |
| corpus P1 results default | corpus_taxonomy.cpp:312, corpus.h:27 | docs/lab/p1/RESULTS.md |
| corpus sidecars and hash check | src/analysis/corpus_attributes.cpp:18-20, :85-86, :148 | protocol/prompts/{tuning,holdout}.json, preregistration-v1.json |
| evidence source commit | src/analysis/corpus_holdout.cpp:20, :95 | rounds/round6/evidence-build.json |
| stats power entry form default | src/cli/studio_stats_power.cpp:202 | docs/lab/round6/experiments-r6.md (registration file) |
| theory fixtures v1 definitions | src/cli/studio_theory_fixtures.cpp:38, :260 | round6/contracts/theory-definitions.md (hashed) |
| theory fixtures v2 hashes | studio_theory_fixtures.cpp:115, include/midigenesis/theory/fixtures.h:46-50 | theory-definitions-v2*.md (hashed) |

All are research/corpus commands of `studio`. The GUI, generation, MGL compile and SMF export read no docs at
runtime (src/gui and src/shell have no docs reads; the only `docs` hits there are the user's Documents folder,
src/gui/mainwindow.cpp:1968).

### 2.3 Already in code (no runtime read), docs copy is generated or a provenance label

- MGL grammar: built in code (`mgl::mglGrammarEbnf`/`mglGrammarJsonText`, src/cli/studio_mgl.cpp:91). docs/mgl/grammar
  is a generated copy checked by tests/r6/mgl/grammar/fresh_check.cpp:67-68 and tests/r6/mgl/cli/mcp_grammar_tool.cmake:60.
  The CLI still reports a docs path as output: studio_mgl.cpp:94, src/mcp/mgl_tools.cpp:392, src/mgl/grammar_export.cpp:269, :384.
- Prompts: text is C++ raw strings in src/orchestration/prompt_kit.cpp; `labSource` (prompt_kit.cpp:303-324,
  include/midigenesis/orchestration/prompt_kit.h:27) is a provenance label. Text hashes are pinned in
  tests/core_standalone/prompt_kit_check.cpp. So AC03 is a "stays identical" proof unless the PM wants prompts as data.
- Provenance strings emitted in outputs: src/analysis/blind_listening.cpp:262, :442-443; metric_registry.cpp:214-253;
  metric_song.cpp:33-44; evolution/melody_guards.cpp:15-17; studio_validity.cpp:120; export/package.cpp:552;
  export/production_midi.cpp:477; generators/engine_limits.cpp:131. They change output text if edited, so they stay
  (actual-output preservation) unless a feature separately approves the change.
- Metric check rule requires a `docs/lab/paper/` citation: include/midigenesis/analysis/metric_registry.h:40,
  src/analysis/metric_registry.cpp:54. String rule only, no read; F43 decides when the paper folder changes.

### 2.4 Host scripts (owner DAW tools)

- REAPER ReaScript: docs/lab/engineering/owner-tools/daw/reaper_import_check.lua, read by cmake/owner/reaper_import.cmake:47, :58.
- Ableton control surface (required host Python): docs/lab/engineering/owner-tools/daw/ableton/MidiGenesisCheck/__init__.py,
  copied by cmake/owner/ableton_import.cmake:180.

### 2.5 Research and tooling readers (mg_evidence, repo_check, ledger, cmake scripts)

- mg_evidence (34 files): the run inputs `experiments-r6.md` (regex Markdown parse), `claim-table-rules.md`,
  `inventory.md`, `prompts.md`, operator schema `round6/operator/schema/transcript.schema.json`, table specs,
  `parser-inputs.json`, `id-map.json`, `evidence-build.json` (build_record.cpp:34, :378; cleanroom.cpp:163;
  reproduce.cpp:260), the diagnostic registry (registry_commands.cpp:19; release.cpp:955; runall.cpp:602), grammar
  (entries/e57.cpp:67, e58.cpp:62), and the results/release folders as outputs.
- repo_check (72 files) and ledger (10 files): governance and report readers/writers of docs. These are F03 (retire or
  relabel) and F02 (spec readers), not F07.
- cmake scripts: cmake/perf_gate.cmake:45 (round3 performance gate manifest), cmake/QualityGate.cmake:80 (writes
  release/quality-gate.json), cmake/goldens_update.cmake:249-267 and cmake/regen_generated.cmake:116-120 (regenerate
  docs outputs).

Registration files (tools/ledger/repath.cpp:21-34 plus paths named in scripts/experiments/frozen.json) must never be
moved or edited: `experiments-r6.md` and `claim-table-rules.md` are among them. F07 cannot relocate them; their
readers lose their docs default instead (§3.3).

## 3. Proposed design

### 3.1 One canonical `resources/` tree (repo root, Qt-free data)

```
resources/
  design/tokens.json            (moved from round3/design, bytes unchanged)
  design/icons/*.svg            (moved, bytes unchanged, same names)
  ux/ia-catalogue.json          (moved from round4/ux, bytes unchanged)
  mgl/diagnostics.json          (moved from docs/mgl/grammar; generated by its existing freshness writer)
  licenses/                     (open question 2; default: move from docs/licenses)
tools/daw/                      (host scripts, plan §3.5; not under resources/)
tools/daw/reaper_import_check.lua
tools/daw/ableton/MidiGenesisCheck/__init__.py
```

- `resources/MANIFEST.json`: one row per resource: stable id, path, schema version, sha256, consumer target,
  "embed" or "install". It is the single list the build, install and tests use. No prose copies.
- Generated docs views (grammar EBNF/JSON, metric pages, command catalog) stay generated outputs. Their writers may
  keep writing into docs until F43 decides which generated views stay (33B is optional).

### 3.2 Build and install seam

- New `cmake/MidiGenesisResources.cmake` with one function `mg_embed_resource(target id symbol)` that reads the manifest,
  checks the sha256 and schema version at configure time, embeds the bytes, and fails configure with the resource id and
  path when the file is missing or differs (AC01, AC06 negative). The three copy-pasted embed blocks in
  src/CMakeLists.txt:50-121 become three calls. Generated C++ symbol names and bytes stay the same, so mg_core
  output is identical.
- Install: an `install(FILES ...)` rule only for resources marked "install". Today nothing at runtime needs a resource
  file in the install tree (all embedded), so AC05 mostly proves the installed binaries never look at a checkout.
- tools/evidence/build_record.cpp:336-339: the configure-input rule names `resources/` paths for new records; old
  records keep their old paths (read-only history).

### 3.3 Runtime seam for research readers

- A small resolver `mg::resources::locate(id)` is not needed for the product (everything is embedded). For the
  research `studio` commands in §2.2, remove the implicit `<root>/docs/...` defaults: the input becomes an explicit
  argument (`--registry`, `--p1`, `--definitions`, `--experiments`) or the embedded/`resources/` copy where the file is
  a product resource (diagnostics registry). A missing argument is a usage error naming the parameter, never a silent
  default into docs. Historical command lines in frozen runs keep working through F46's explicit historical-reproduction
  mode, not through a docs default.
- Registered research inputs (experiments-r6.md, claim-table-rules.md, protocol prompts, preregistration, theory
  definitions) are not product resources. F46 replaces them with typed definitions outside docs; until then they are
  passed explicitly. This keeps registration files untouched.
- Output provenance strings stay unchanged (actual-output preservation, §2.3).

### 3.4 Host scripts

- Move the Lua and Ableton `__init__.py` with `git mv` (bytes unchanged) to tools/daw/, update the two cmake/owner
  scripts, the dry-run message, and any guide link. No Lua or Python dependency in the native gate (the scripts run only
  in owner host qualification). The Ableton Python file stays a declared host-required exception (F35 policy list).

## 4. File ownership (F07)

Will touch: `resources/**` (new), `cmake/MidiGenesisResources.cmake` (new), the three embed blocks only in
`src/CMakeLists.txt:50-121` (coordinate with F09, which owns target definitions in that file; F07 lands first or F09
rebases on one include line), `cmake/MidiGenesisInstall.cmake` (resource install rule), `tools/daw/**` (new),
`cmake/owner/reaper_import.cmake`, `cmake/owner/ableton_import.cmake`, `tools/evidence/build_record.cpp` (input rule),
the runtime readers in §2.2 (`src/analysis/corpus_taxonomy.cpp`, `corpus_attributes.cpp`, `corpus_holdout.cpp`,
`include/midigenesis/analysis/corpus.h`, `src/cli/studio_stats_power.cpp`, `studio_theory_fixtures.cpp`,
`studio_corpus.cpp` schema text), `tools/evidence/registry_commands.cpp`, `release.cpp:955`, `runall.cpp:602`
(registry default only), and the tests that pin those paths (tests/core_standalone/pianoroll_palette_check.cpp,
shell_*_check.cpp argv, tests/cli/studio/parity/parity_check.cpp:62, tests/evidence/build_record/build_record.cmake:157-159,
tests/r6/mgl/cli/mgl_diagnostics.cmake, tests/r6/mgl/diagnostics/fresh_check.cpp), plus new tests under
`tests/resources/` (new).

Will not touch: F08 helpers (core json/fs/hash/process), F02 spec readers and `tools/ledger/*`, F03 prose checks in
`tools/repo_check/*`, F46 definition loader and `tools/evidence/experiments.cpp`, registration files, docs/lab/paper/*,
the frozen MG-769 record, output provenance strings.

## 5. Predecessors

F05 census (complete dynamic reader list), F02 reader/provenance seam (no deletion of a docs file before its readers
are mapped). F07 must land before F46 typed inputs (KIT-01) and before F08's final caller map for path helpers. F43
removes the old docs copies only after F07 has moved every consumer.

## 6. Independent oracle and test plan

- AC01: before the move, record sha256 of each generated embed `.cpp` and of the source files (hand list in the test,
  not read from the manifest). After the move the same digests must match; plus the existing palette/icon/shell UI
  smoke tests. Negative: configure a scratch copy with one icon removed and one token byte changed: configure fails with
  the resource id (CMake script test, no full build).
- AC02: compile the existing MGL samples with theme/harmony/patch before and after; compare canonical plan and note
  events to the committed goldens. Negative: diagnostics registry with wrong `schema_version` and a malformed copy:
  refused with file and position.
- AC03: mock provider, capture the structured request for each prompt id before/after; digest of the redacted payload
  equal; secrets absent. Negative: an unknown prompt id fails with `prompt.unknown`, no fallback text.
- AC04: a docs-absence test: copy the tracked tree to a temp folder without `docs/` (and without `specs/`), configure,
  build the product targets, run offline generate, MGL compile, SMF export, mock and replay commands; trace file opens
  (Windows: a wrapper that records every path passed to the resolver plus a planted-read negative; portable: the
  test plants a `docs/` tripwire file and fails if its access time or a sentinel read is seen). Planted negative: a
  test-only build flag that adds one docs read must fail the check. The full run belongs to the F41/F42 qualification;
  F07 ships the check and runs it on the product subset.
- AC05: `cmake --install` into `%TEMP%\mg install é\`, run from an unrelated cwd, no checkout on the path (temp copy
  of the install tree only): offline generate and export succeed; installed-tree manifest recorded.
- AC06: negative manifest fixtures: wrong schema version, duplicate id, `../` path, absolute path: refusal names the
  manifest row; no partial embed (configure stops before writing any generated file).
- Independence: expected digests and expected event lists are hand-entered or taken from committed goldens, never
  recomputed by the code under test.

## 7. Risks

- Embedded bytes change by accident (line endings on checkout): keep `.gitattributes` binary/eol rules for
  `resources/**`; the digest test catches it.
- Evidence build record: the configure-input list changes; old records must still validate (path list is per record).
- Moving `docs/mgl/grammar/diagnostics.json` touches its freshness writer and the corpus taxonomy default; the
  generated docs copy may be wanted by users until F43.
- Research command lines in old run logs name the docs defaults; historical replay must use the explicit flag or
  the exact historical release.
- `src/CMakeLists.txt` is shared with F09: one writer at a time.

## 8. Proposed MG groupings (one group branch, about 5 features)

1. **Resource manifest and build embed seam**: resources/ tree for tokens, icons, IA catalogue; manifest; CMake
   embed function with digest/schema refusal; build_record input rule (AC01, AC06).
2. **MGL diagnostics registry and grammar outputs**: move diagnostics.json to resources/mgl, update corpus taxonomy and
   mg_evidence defaults, keep grammar code-generated, fresh checks pointed at resources (AC02).
3. **Prompt resources proof**: prompt ids stay embedded; unknown-id refusal; mock payload digests (AC03). Small; can
   merge into 1 if the PM prefers.
4. **Explicit research inputs**: remove the implicit docs defaults in corpus attributes/holdout, stats power and theory
   fixtures (explicit flags, usage errors); historical mode handed to F46 (part of AC04).
5. **Host scripts to tools/daw and install/docs-absence checks**: git mv Lua and Ableton script, owner cmake updates;
   install-tree test outside checkout; docs-absence trace check with planted negative (AC04, AC05).

## 9. Open questions (recommended default)

1. Prompts as data files in resources/ (AC03 wording "move") or kept as C++ text? Default: keep in C++, since they are
   already not in docs; AC03 becomes a parity proof. Moving them adds a loader with no user gain.
2. docs/licenses (install inputs): move to resources/licenses? Default: move, because packaging is execution and AC04
   covers configure/install; legal text bytes unchanged.
3. Generated docs views (grammar, metric pages, command catalog): keep writing into docs until F43? Default: yes, as
   optional generated output (33B); the product never reads them.
4. Research `studio` commands with docs defaults: break the default (usage error) or keep a deprecation warning for one
   release? Default: usage error now; these are internal research commands and runs of record use the frozen build.
5. Docs-absence trace method on Windows: file-open tracing (ETW/Process Monitor) is heavy. Default: delete `docs/`
   in a temp copy and run the paths (failure = dependency), plus the planted-read negative.
