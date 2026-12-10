# RC1: the eleven corpus entries and the regenerated corpus (ruling draft, 2026-12-09)

Status: draft for the PM and the owner. Research reading of code and docs only, at the frozen commit 3190b5597
(`git show` / `git grep`). Nothing was run. No file under out/, .autonomy/evidence or the results repository was opened.

Entries: E02 E04 E07 E13 E29 E44 E48 E56 E57 E58 E59. Also E26 (question 4).

The runs of record use the root rc1-exec at 3b30d4a9b (disclosure register, addendum "offline root at the
freeze-record commit"). 3b30d4a9b adds three files under docs/lab/engineering/rounds/round6/ only. Every file cited
below is the same at 3190b5597 and 3b30d4a9b.

## 1. Findings

### 1.1 The source list is fixed at `<root>/scripts/experiments/corpus_sources.json`

- The list names only the lost original folders: `.autonomy/evidence/MG-286/real-claude-20261201T2103Z`, the MG-286
  Qwen run, the MG-286 report and run meta, six MG-375 wire trees, two MG-375 comparison files, `MG-642/real-song`, and
  the MG-201 session (scripts/experiments/corpus_sources.json:4-102). It has no regen-* path.
- Python: `SOURCES_FILE = "scripts/experiments/corpus_sources.json"` (scripts/experiments/corpus.py:33-34).
  `missing_local_sources(root, sources_path=None)` and `load(root, sources_path=None)` fall back to
  `root / SOURCES_FILE` when no list is given (corpus.py:413-418, :421-427). `REPO` is the parent of the script's
  folder (corpus.py:32).
- C++: `kSourcesFile = "scripts/experiments/corpus_sources.json"` (include/midigenesis/analysis/corpus.h:25). An
  empty sources path means `<root>/kSourcesFile` (src/analysis/corpus.cpp:705).
- Every source path is relative to the root: `path = self.root / src["path"]` (corpus.py:292).
- The loader refuses the whole read when any listed path is absent: `UnknownSource ... does not exist`
  (corpus.py:292-294).

### 1.2 No override on the run-of-record path

- `mg_evidence run-all` takes root, registry, out, only, bin-root, dev-bin, clock, resume, jobs, python, runner,
  cleanroom-record and test-* options (tools/evidence/runall.cpp:592-597). No sources option.
- run-all starts each entry as `run --entry Exx --root R --out F` plus bins, clock, python and runner
  (runall.cpp:206-210, :368-372). Nothing else is passed.
- `mg_evidence run` takes entry, bin-root, dev-bin, seeds, out, evidence-dir, root, clock, python, runner, bin,
  cleanroom-record (tools/evidence/run.cpp:761-762). `--evidence-dir` only copies run files out (run_render.cpp:244-256).
- The analysis step runs `python -I <runner> analysis-step`; the runner defaults to
  `<root>/scripts/experiments/run_experiment.py` (run.cpp:653-655).
- Every entry calls `corpus.missing_local_sources(ctx.root)` and `corpus.load(ctx.root)` with no sources argument
  (table below). E48 calls `L.load()` with no argument at all, so it uses `REPO`, which is the root when the runner is
  the root's own run_experiment.py (scripts/experiments/e48/analysis.py:41-43).
- No environment variable selects a corpus. The only environment reads on this path are MG_EVIDENCE (the binary,
  refused unless frozen; run_experiment.py:1231, :1259-1264) and MG_EVIDENCE_PYTHON (the interpreter;
  runall.cpp:611-612). corpus.py reads no environment variable, and corpus.cpp, corpus_attributes.cpp and
  studio_corpus.cpp call no getEnv.
- A sources option exists only on the studio corpus commands (`studio corpus census|read|attributes|taxonomy
  --sources`, src/cli/studio_corpus.cpp:78-79, :110-111, :244) and on the corpus.py CLI. The entries call
  `studio corpus census|read --root R` without it (e13/analysis.py:29, e04/analysis.py:69, e56/analysis.py:52,
  e58/analysis.py:58).
- `--runner FILE` could point at another run_experiment.py. With `-I`, that file's folder would then supply `corpus`.
  That swaps executed code, so it is not a lawful override (see option (c)).
- The engineering record says the same: "The runner has no corpus-root hook to refuse from"
  (specs/769-mg-769-evidence-build-freeze/amendments/001.md:134-135).

### 1.3 Per entry: what happens with the sources absent

All-or-nothing: one absent listed path empties the corpus part. In a fresh rc1-exec worktree `.autonomy/evidence/`
is gitignored (.gitignore:85) and not created, so all 14 listed paths are expected absent, MG-201 included. This was
not checked on disk.

| Entry | Corpus read at 3190b5597 | Stratum lost | Other results still produced | Outcome label |
|---|---|---|---|---|
| E02 | `missing_local_sources` then `load(ctx.root)` (e02/analysis.py:38-43) | S1 and S2: `not_estimable`, "recorded MG-286 sources absent", coverage = the absent paths (tools/evidence/entries/e02.cpp:774-780) | S3 (R6-004 songs) runs in full and carries the primary (e02.cpp:945-950) | from S3 (support / null / contrary, or not_estimable only if no S3 pair) |
| E04 | `steps["mg286_missing"]`; `corpus read` only when none absent (e04/analysis.py:67-69) | negative source c: `not_estimable`, "MG-286 evidence absent from this checkout" (e04.cpp:231-236, :694-697) | primary recall and sources a, b run | from the primary |
| E07 | `recorded_units` (e07/analysis.py:54-60) | recorded-plan secondary: `not_estimable`, missing_sources listed (e07.cpp:216, :312) | engine-fixture and R6-004 round-trip census and primary | from the census |
| E13 | `steps["absent"]`; no census or read call when any absent (e13/analysis.py:47-51) | the whole census | only the audit-export arm (e13.cpp:305-322) | `not_estimable`: "recorded sources absent from this checkout (n ...): no census without them" |
| E29 | `recorded` stratum (e29/analysis.py:60-62) | recorded-plan stratum (descriptive): `not_estimable` with absent_reason (e29.cpp:541-544) | L vs O primary on the R6-004 briefs, census, secondaries | from the primary |
| E44 | `recorded()` (e44/analysis.py:37-46) | recorded-plan stratum: the loader's not_estimable record (e44.cpp:420-424, :875) | primary on the R6-004 songs | from the primary |
| E48 | `load_stored`: `import corpus`, `import stored_subset`, `L.load()` (e48/analysis.py:36-47) | stage 2 stored arm: `{"run": false, "reason": ...}` (e48.cpp:573-575) | stage 1 primary, mock arms, critic arm, consistency | `support` or `contrary` from stage 1 (e48.cpp:583) |
| E56 | `steps["missing"]`; `corpus read --kind cell` only when none absent (e56/analysis.py:49-52) | everything | nothing | `not_estimable`: "recorded sources absent from this checkout (n); no cell is synthesised" (e56.cpp:160-167, :211-216) |
| E57 | `missing` then `load(ctx.root)` (e57/analysis.py:78-82) | everything | nothing | `not_estimable`, same reason (e57.cpp:349-356) |
| E58 | as E56 (e58/analysis.py:55-58) | everything | nothing | `not_estimable`, same reason (e58.cpp:229-240, :271) |
| E59 | `recorded_plans` (e59/analysis.py:46-55) | recorded-plan secondary: `not_estimable` with absent_reason (e59.cpp:537-540, :588) | songs-vs-controls primary and secondaries | from the primary (or not_estimable for its own reasons, D2/D7) |

A `not_estimable` result needs a non-empty coverage table (tools/evidence/runner_checks.cpp:583-587). E13, E56, E57
and E58 supply one, so these are valid results, not run failures. The `recorded_sources missing` lines are check
records only (run_experiment.py:469-470).

E48 note. The stored arm fails at 3190b5597 even with the original corpus present:
- e48/analysis.py:40-42 puts `<root>/tests/r6/critique/stored` on sys.path and imports `stored_subset`. That folder
  holds only README.md and manifest.json; the module moved to tests/r6/corpus/critique_stored/stored_subset.py
  (commit 7a8c68ce6, MG-866). So the import raises ModuleNotFoundError, caught as "stored critiques unavailable".
- The stored manifest is the frozen MG-672 one (last changed d81b79134, 2026-12-04). It pins the original MG-642
  bytes: `source_path .autonomy/evidence/MG-642/real-song/stages/S5a.json`, `source_sha256 b6f5dc76...`
  (tests/r6/critique/stored/manifest.json:57-69). `item_object` refuses any other bytes ("source_sha256 differs",
  tests/r6/corpus/critique_stored/stored_subset.py:249-251).
- Deviation item 23 says E48 stage 2 "runs on regenerated MG-642 critique items with a rebuilt stored manifest"
  (docs/lab/paper/deviations.md:189-190). That manifest was never rebuilt at 3190b5597.

### 1.4 The clean-tree check does not see .autonomy/evidence

- A registered run refuses a non-empty `git status --porcelain` (runner_checks.cpp:318, :509-511). Plain porcelain
  leaves out ignored files, and `.autonomy/evidence/` is ignored (.gitignore:85).
- The `--ignored` listing covers only `scripts` and `tests/fixtures` (runner_checks.h:42; runner_checks.cpp:274-279).
- So data placed under `<root>/.autonomy/evidence/` would not be refused as dirty_tree. Any change to
  scripts/experiments/corpus_sources.json would be.

### 1.5 Nothing in the loader pins source bytes, but the old names carry old facts

- corpus_sources.json pins only the two prompt sidecars (`frozen`, corpus_sources.json:120-123; checked in
  src/analysis/corpus_attributes.cpp:167). It has no per-source hash.
- The loader's hash checks are internal to a folder: a plan against its own cell's `mgl_sha256` (corpus.py:194-203),
  an MG-642 stage's listed files against the stage's own `sha256` (corpus.py:258-262). Regenerated bytes under an old
  name would pass them.
- So no loader check would refuse a junction. But the list attaches old facts to each path: `date` 2026-12-01/02/03
  becomes every record's label "recorded <model> <date>" (corpus.py:186, :301-302), and `provider` is taken from the
  list (corpus.py:183-184).
- The shapes do not match one to one. The X38 census used 17 sources: one mg286_run per seed folder of four MG-286
  runs, six MG-375 trees, the MG-642 regen song and MG-201 (docs/lab/engineering/rounds/round7/equivalence/e13.md:72-74).
  The default list has two mg286_run folders plus a report and run-meta files that X38 did not produce.
- The only byte pins that would refuse regenerated data are E48's stored manifest pins (1.3).

## 2. Was a route for runs of record on the regenerated corpus specified or built before the freeze?

No.
- MG-947 amendment 001: the committed list "still names the lost original paths"; the X38 sources "have new names and
  paths and no committed source list yet"; T019 used a scratch list, not committed (sha256 38abc301...)
  (specs/947-mg-947-migrate-e13-e60-e14-to-cli/amendments/001.md:5-9).
- MG-944 amendment 002: the I comparison used "a scratch source list that is not committed"; it says the X38 corpus
  "is the corpus E56 and E58 read in their runs of record" but names no mechanism
  (specs/944-mg-944-migrate-e56-e58-to-cli/amendments/002.md:5-11).
- The operator contract only says to verify the X38 MANIFEST.sha256 before E13 and E56..E58
  (docs/lab/engineering/rounds/round6/operator/operator-contract.md:104). It does not say how the loader reaches it.
- MG-769 amendment 001: "Enforced by: operator step. The runner has no corpus-root hook to refuse from"
  (specs/769-mg-769-evidence-build-freeze/amendments/001.md:134-135).
- x38-verification-2026-12-08.md covers integrity of `x38/MG-286/regen-*` and `x38/MG-375/regen-*` in the results
  repository only (lines 3-5). It names no source list.
- The post-experiments sweep and the Round 8 plan carry no regen source-list item
  (docs/lab/engineering/rounds/post-experiments-sweep.md; round8-master-plan.md).
- The registered intent is in deviations.md item 23 ("The new sources get new names and paths and a new census. Old
  names and hashes are never reused for new bytes", :185-187; "The listed entries run on the regenerated corpus",
  :188-194) and the 2026-12-07 row of docs/lab/paper/v2/deviation-log.md:58.

The intent was registered; the route was not built. The frozen code cannot meet item 23's "Effect on entries".

## 3. Is there a lawful option that changes no frozen file and no class path?

- A source list through an argument the frozen code already accepts: no, on the run-of-record path (1.2). The
  argument exists only on `studio corpus ...` and corpus.py, which the entries call without it.
- A path the default list resolves relative to --root: the paths are root-relative (1.1), and data under
  `.autonomy/evidence` passes the clean-tree check (1.4). But the only paths the list resolves are the original
  names. Placing X38 bytes there presents regenerated data under the original names. Item 23 forbids that ("Old names
  and hashes are never reused for new bytes"). It would also need files X38 never made (report, run meta, comparison
  files), and it would stamp the original dates on new records (1.5).
- Byte checks: no loader check refuses regen data under old names, so a junction would "work" for 10 entries. E48's
  stored arm would still refuse it (sha pins), and its import is broken anyway.
- E26 adds a second reason (4): a junction in rc1-exec only would make arm A read data arm B cannot.

So there is no lawful option that both changes no frozen file and reaches the regenerated corpus. The lawful
no-change option is to run as frozen and record the corpus parts as not estimable.

## 4. Does E26 read any corpus source?

Not directly. scripts/experiments/e26/analysis.py imports only `evidence` (line 19). But its arms run the whole
pipeline: arm A runs `evidence.py run-all --root ctx.root --rerun-all` (:34-36), and arm B runs the same in a fresh
detached clean-room worktree (:39-53). Those runs include the eleven entries, which read the default list from each
arm's own root.
- As frozen, both roots lack `.autonomy/evidence`, so both arms produce the same not_estimable corpus parts. E26's
  comparison stays symmetric.
- If regenerated data were junctioned into rc1-exec, arm A would read it and the clean room would not. E26 would then
  report content differences caused by the operator, not by the build.

## 5. Options

### (a) Run as frozen; the corpus parts end not_estimable (recommended)

- What: run the eleven entries unchanged from rc1-exec. E13, E56, E57 and E58 end `not_estimable` ("recorded sources
  absent"). E02 (S1/S2), E04 (source c), E07, E29, E44 and E59 report their non-corpus primaries, with the corpus
  stratum not_estimable. E48 reports stage 1, with the stored arm "not run".
- Pros: no frozen file, class path or root content changes. The outcome is exactly what the frozen code does.
  Honest and auditable. E26 stays symmetric. No spend. RC1 is exploratory (owner 2026-12-09), so the loss is in
  exploratory evidence only.
- Cons: no RC1 result on the regenerated corpus. The X38 spend (about 58.73 USD) buys nothing in RC1 entries.
- Registered row: item 23's "Effect on entries" and the 2026-12-07 deviation-log row are not met for these entries.
- Deviation: needs a new owner-approved deviations.md item and deviation-log row. Proposed text: the frozen build has
  no route to a non-default source list on the run-of-record path (MG-769 amendment 001 item 4; MG-947 amendment 001),
  so these entries ran with the committed list, whose sources are lost; their corpus parts are not_estimable. E48's
  stored arm also did not run, for two reasons that hold even with the original corpus: a stale import path, and a
  manifest pinned to the original MG-642 bytes and never rebuilt. No question, unit, measure, threshold, test, family
  or decision rule changes.

### (b) Put the X38 data at the original paths in rc1-exec (junction or copy)

- Pros: frozen code unchanged; the clean-tree check passes (1.4); ten entries would read X38 data.
- Cons: breaks item 23's own rule, "Old names and hashes are never reused for new bytes". Records get the original
  dates and providers from the list. The shapes do not map (two mg286_run folders vs four runs by seed; report and
  run-meta files that do not exist would have to be made). E48 still refuses. E26 becomes asymmetric.
- Registered row: would claim the regenerated corpus while presenting it as the original sources.
- Deviation: a new deviation that contradicts item 23. Not recommended; research would not certify it.

### (c) Commit a regenerated source list, or a `--sources` pass-through, after the freeze

- What: a new corpus_sources.json (or a second list plus code that passes it) under scripts/ or tools/.
- Pros: the route item 23 intended. New names stay new. E13/E56..E58 become estimable.
- Cons: changes a class path (scripts/) or build input (tools/). The frozen runner refuses it (dirty_tree, and the
  class-hash and reuse-key checks). It means a new evidence build and freeze. Not possible in RC1 without an owner
  amendment. The E48 manifest rebuild and the import fix would also be needed.
- Registered row: met only on a new build, which is a different evidence build from RC1.
- Deviation: an owner-approved amendment and a new freeze. Fits Round 8 or the 400 USD study.

### (d) A labelled side analysis outside the run of record

- What: with the frozen binary, run `midigenesis_studio_core studio corpus census --root R --sources S` on a source
  list kept outside scripts/ and tests/fixtures (for example the scratch list 38abc301... or a committed copy under
  docs/lab). This argument already exists. Report counts only, labelled "outside the run of record".
- Pros: no frozen file changes. Gives E13-like census counts on the regenerated corpus. MG-947 T019 already did this
  once on a slot build (e13.md:70-86).
- Cons: only census and read. The E56..E58 analyses and the other strata need the Python step lists, which take no
  sources argument. Building steps.json by hand is not the registered path. Not an entry result.
- Registered row: not met; this is an extra description, not a run of record.
- Deviation: none if labelled as unregistered and kept out of claim tables. Mention it beside the (a) deviation.

## 6. Recommendation

Option (a), with (d) as an optional labelled add-on for the census only. Defer (c) to Round 8 or the 400 USD study,
together with the E48 stored-manifest rebuild and the stale import path. Reject (b).

Before the runs: the owner approves the (a) deviation text, the PM tells the lead not to place any file under
rc1-exec/.autonomy/evidence, and the operator drops the "verify X38 MANIFEST before E13 and E56..E58" step for RC1
(contract item 4), or records it as "not applicable: no route", since the runs will not read the corpus.
