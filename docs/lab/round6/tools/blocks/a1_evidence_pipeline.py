"""Round 6 block A1: autonomous evidence pipeline and paper provenance (R6-076..R6-090, E26).

Carries the Round 6 deliverable "Paper v2 evidence pack" (lead decision D1, 2026-12-03): (a) Results v2 tables
rendered from result files (the recorded-LLM study of block a10, the paper-concession reruns and the mechanism
results); (b) a claim table for C01..C20, before and after, in which a reason counts as newly backed only through a
contrast entry whose family is that reason and whose support_rule holds on the Holm-adjusted p computed once over the
family's final primaries (R6-242; census, check, by_construction and reanalysis results never move a claim; a shipped
instrument alone backs nothing); (c) `scripts/experiments/evidence.py` (R6-243), which rebuilds every reported number from
committed data on the evidence build and exits non-zero on any difference outside the declared timing and volatile
fields; (d) the studio CLI shipped as a product feature with its guide (R6-244). Review 3 (F1, F5): R6-090 was split
into R6-242 (claim table), R6-243 (reproduce.py), R6-244 (CLI ship docs) and R6-090 (pack assembly, the final id);
every registered run, E26 included, happens on the R6-230 evidence build, and reuse matches on the reuse key
(r6_features.REUSE_KEY: entry hash, source commit, preset, compiler version, seeds, fixtures, driving-tree commit,
sha256 of scripts/experiments/** and runner version), never on binary sha256. One unattended command runs every
registered experiment through the studio CLI (R6-061) and the R6-002 runner, resumes after a crash, checks itself and
writes a hashed bundle; a drift check fails when manuscript numbers differ from results; every table has a lineage
record; citation integrity is checked. Rework (D4): E27 became the R6-083 acceptance tests, E28 the R6-077 acceptance
tests; the dashboard (R6-084) and the update proposals (R6-085) are merged into R6-082's claim table.

Research basis (each verified through the Crossref API on 2026-12-03, or the W3C site for PROV-DM):
  Peng 2011, Science, doi:10.1126/science.1213847 (reproducibility spectrum: code and data linked to results)
  Sandve et al. 2013, PLoS Comput Biol, doi:10.1371/journal.pcbi.1003285 (ten rules: record how every result was
    produced, avoid manual steps, archive exact versions, store raw data behind plots, connect text to results)
  Gentleman and Temple Lang 2007, J Comput Graph Stat, doi:10.1198/106186007X178663 (compendium: text generated from
    the code and data that produce its numbers)
  Knuth 1984, The Computer Journal, doi:10.1093/comjnl/27.2.97 (literate programming: one source for text and code)
  Stodden et al. 2016, Science, doi:10.1126/science.aah6168 (share data, code and workflow; cite them; persistent ids)
  Lamb and Zacchiroli 2022, IEEE Software, doi:10.1109/MS.2021.3073045 (reproducible builds: independent rebuild
    reaches bit-identical artefacts; canonicalise timestamps, paths and ordering)
  Moreau et al. 2011, Future Gener Comput Syst, doi:10.1016/j.future.2010.07.005 (Open Provenance Model)
  W3C PROV-DM Recommendation 2013, https://www.w3.org/TR/prov-dm/ (entities, activities, used, wasGeneratedBy)
  Pimentel et al. 2019, ACM Comput Surv, doi:10.1145/3311955 (provenance capture from scripts)
  Murta et al. 2015, IPAW (LNCS), doi:10.1007/978-3-319-16462-5_6 (noWorkflow: script provenance)
  Chirigati et al. 2016, SIGMOD, doi:10.1145/2882903.2899401 (ReproZip: packing an experiment for re-execution)
  Nuijten et al. 2015, Behav Res Methods, doi:10.3758/s13428-015-0664-2 (reported statistics often inconsistent with
    their own computations; automated checking finds them)
  Nosek et al. 2018, PNAS, doi:10.1073/pnas.1708274114 (preregistration separates confirmatory from exploratory)
"""
from r6_features import F, PH, THEMES, R, FIX, REUSE_KEY, HOLM_M, HOLM_ROUND, ROUND_THRESHOLD
from r6_themes import th, OFF
from r6_experiments import X

PH.update({"M": "Round 6 autonomous evidence pipeline", "N": "Round 6 paper provenance"})
THEMES.update({"T16": "Autonomous evidence pipeline", "T17": "Reproducible paper build and provenance"})

PEN = "Peng 2011, doi:10.1126/science.1213847"
SAN = "Sandve et al. 2013, doi:10.1371/journal.pcbi.1003285"
GTL = "Gentleman and Temple Lang 2007, doi:10.1198/106186007X178663"
STO = "Stodden et al. 2016, doi:10.1126/science.aah6168"
LZ = "Lamb and Zacchiroli 2022, doi:10.1109/MS.2021.3073045"
OPM = "Moreau et al. 2011, doi:10.1016/j.future.2010.07.005"
PROV = "W3C PROV-DM Recommendation 2013 (https://www.w3.org/TR/prov-dm/)"
PIM = "Pimentel et al. 2019, doi:10.1145/3311955"
NOW = "Murta et al. 2015, doi:10.1007/978-3-319-16462-5_6"
RZ = "Chirigati et al. 2016, doi:10.1145/2882903.2899401"
NUI = "Nuijten et al. 2015, doi:10.3758/s13428-015-0664-2"
NOS = "Nosek et al. 2018, doi:10.1073/pnas.1708274114"
KNU = "Knuth 1984, doi:10.1093/comjnl/27.2.97"

PYONLY = ("Python 3 standard library only, run with `python -I`; no C++ or CMake change except the ctest registration "
          "file inside the feature's own tests/r6/ directory; mg_core (src/core, midi, theory, generators, analysis, "
          "evolution, export) is untouched and stays Qt-free; the scripts reach the product only through the "
          "shipped studio CLI (R6-061) and the R6-002 runner, never by linking or importing product code.")
PYFILES = ("Python 3 standard library only, run with `python -I`; no C++ or CMake change except the ctest registration "
           "file inside the feature's own tests/r6/ directory; mg_core is untouched and stays Qt-free; the script reads "
           "result, inventory and source files only and calls no product binary.")
EXITS = ("Exit codes use the R6-061 studio classes only (0 ok, 2 usage, 3 io, 5 validation): a completed check or run "
         "exits 0 and states its verdict (for example run_failed, entry_hash_mismatch, stale_journal, drift or a failed "
         "self-check) in the JSON `outcome` field of the summary on stdout; non-zero codes mean only that the tool "
         "itself could not do its job (bad arguments, unreadable input, malformed registry), never a verdict and never "
         "a new exit code.")
PAPER_RO = ("docs/lab/paper/ is read-only for every Round 6 feature (only the research lead edits the paper); "
            "outputs go to docs/lab/engineering/rounds/round6/evidence-release/ and out/.")
VOLATILE = ("start and end UTC, durations, host name, absolute paths, process ids and the sha256 of executables and "
            "build trees (MSVC binaries embed paths and link timestamps)")

th("T16", "C20-R1, C20-R3, C20-R4, C19-R1",
   "One unattended command runs every registered Round 6 experiment end to end through the studio CLI and the "
   "preregistered runner, resumes after a crash without changing any result (R6-077 acceptance tests), and emits an "
   "evidence bundle whose content root hash is identical when the whole pipeline is rerun from a clean checkout (E26).",
   "Any content file of the bundle differs between two complete runs or between an interrupted-and-resumed run and an "
   "uninterrupted one, outside the frozen volatile-field list (" + VOLATILE + ").",
   "Same-build repeat as baseline; clean-room worktree rebuild as the independent arm; uninterrupted run as the "
   "reference for kill-and-resume; positive controls: a planted nondeterministic stage and a torn journal record "
   "must be detected.",
   OFF,
   "The paper's method section claims preregistered, re-executable evidence; today each experiment is run by hand and "
   "its numbers are copied. Basis: " + PEN + "; " + SAN + "; " + LZ + ". One command with a self-check makes the "
   "Round 6 evidence release re-executable by anyone holding the repository, with no human step.",
   "Support: the paper may say every Round 6 number was produced by one recorded, re-executed pipeline and name the "
   "bundle root hash. Null: not applicable (census). Contrary: the differing files and stages are listed and the paper "
   "states the evidence is reproducible only for the stages that matched.")

th("T17", "C20-R3, C20-R4, C19-R1, C13-R4",
   "Every number in the paper's Round 6 tables is rendered from result files with a lineage record (result -> run "
   "manifest -> binary, fixture and entry hashes), a drift check catches hand edits of those numbers (R6-083 acceptance "
   "tests), and a claim table states each reason's status before and after Round 6 by fixed rules (R6-082).",
   "A planted edit of a rendered number inside a marked region is missed, a planted benign edit alarms, or a claim "
   "reason is marked newly backed by an entry of weight by_construction or by an instrument alone.",
   "Current practice (numbers typed by hand into manuscript.md) as the comparison point; planted edits by class with "
   "labels from construction; benign edits (whitespace, prose, reflow) as negatives.",
   OFF,
   "Reported statistics are often inconsistent with their own computations (" + NUI + "); a compendium in which text "
   "is generated from the code and data closes that gap (" + GTL + "; " + KNU + "). Lineage follows " + PROV + ". It "
   "also makes nulls and contrary results visible per claim reason instead of selectable.",
   "Support: the paper may say its Round 6 tables are generated and checked against results, with lineage per table, "
   "and print the claim table. Null: not applicable (build features). Contrary: drift classes the check misses are "
   "named, and the release lists every number of those classes as unverified instead of relying on a hand step.")

# ---------------------------------------------------------------- M autonomous evidence pipeline
F(76, "Unattended evidence pipeline orchestrator", "M", [R + "002", R + "004", R + "061", R + "230"], "T16", "build", "offline",
  ["C20-R3", "C20-R4"], [],
  ["scripts/experiments/evidence.py", "scripts/experiments/evidence_registry.json", "tests/r6/pipeline/orchestrator/"],
  "One command, `python -I scripts/experiments/evidence.py run-all --out out/r6-pipeline/<run-id>`, runs every experiment "
  "registered in scripts/experiments/evidence_registry.json (entry id, runner invocation, studio CLI steps, inputs, outputs, "
  "dependencies between experiments) in a deterministic topological order through the R6-002 runner, which calls only "
  "the studio CLI (R6-061) with JSON in and out. Offline-cost entries run; entries whose cost class needs a new owner "
  "cap or LM Studio are recorded as `not_run` with the reason, never attempted. Results are not computed twice: an "
  "entry whose committed docs/lab/engineering/rounds/round6/results/E-NN/ result (written when its experiment feature ran) has a manifest "
  "matching the reuse key (" + REUSE_KEY + ") is consumed "
  "as is (recorded as `reused` with the matched hashes); only an entry with a missing or mismatching manifest is "
  "re-run; `--rerun-all` forces every entry (E26 uses it). " + EXITS + " Outcomes (all exit 0, in `outcome`): `complete`, "
  "`run_failed` (others still run unless they depend on it), `entry_hash_mismatch`, `selfcheck_failed`. "
  "`--dry-run` prints the plan, including which entries would be reused, as JSON; `--only E-NN` runs one entry and "
  "its dependencies.",
  ["governance.r6_pipeline_plan", "governance.r6_pipeline_order", "governance.r6_pipeline_not_run",
   "governance.r6_pipeline_reuse"],
  "The registry lists every entry of docs/lab/round6/experiments-r6.md exactly once (checked against the entry list); a "
  "synthetic three-entry registry runs in dependency order with R6-061 exit classes and the documented `outcome` "
  "values; an entry with a matching committed manifest is reused and one with a planted manifest mismatch is re-run; "
  "an optional-extension arm (paid or live-local) is never part of the registry, so no process is ever started for it; the dry-run plan is byte-identical across two "
  "invocations; tests named here pass",
  ["tests/r6/pipeline/orchestrator/plan-golden.json", ".autonomy/evidence/<MG>/pipeline-dry-run.json"],
  "Behaviour: the Round 6 evidence is produced by one recorded, unattended command rather than by hand-run scripts. "
  "Basis: " + SAN + " (avoid manual steps; record how every result was produced); " + PEN + ".",
  "A registered entry is skipped without a `not_run` record, a run order depends on file-system order, or any step "
  "calls a product binary other than through the studio CLI and runner.",
  "Synthetic registry and stub CLI responses in tests/r6/pipeline/orchestrator/fixtures/; real entries from " + FIX + ".",
  [("Python or a C++ subcommand?",
    "Python with `python -I` over the shipped CLI, like the R6-002 runner; a studio CLI alias may call it later but "
    "is not part of this feature."),
   ("How are paid or local-model arms handled?",
    "Not in the registry at all: every Round 6 entry is offline (recorded data and offline engines), so the pipeline "
    "never waits on the owner. A paid or live-local rerun is an optional extension (not part of pass; needs a new "
    "owner cap)."),
   ("Parallelism?", "Sequential by default for determinism; `--jobs N` (max 4, the helper-process cap) only across "
    "independent entries, with output order fixed by entry id."),
   ("Where does the run id come from?", "The source commit short hash plus a counter; never a timestamp inside "
    "bundle content (timestamps go to the run log)."),
   ("What if an experiment fails?", "Its attempt log and exit code are kept, dependants are marked `blocked_by`, "
    "the others still run, and the pipeline exits 0 with outcome `run_failed`; a failure is reported, never retried "
    "silently."),
   ("Why reuse committed results?", "Each experiment feature already ran its entry through the same runner; "
    "re-running it in the pipeline would compute every result twice. Reuse is allowed only on an exact manifest "
    "match, so the pipeline remains the source of record and any drift forces a re-run.")],
  "Script-only: registry JSON plus a stdlib orchestrator that builds a DAG, calls `scripts/experiments/run_experiment.py` "
  "(R6-002) per entry and collects its manifest and result. " + PYONLY)

F(77, "Crash-resumable pipeline journal", "M", [R + "076"], "T16", "build", "offline", ["C20-R4"], [],
  ["scripts/experiments/evidence.py", "tests/r6/pipeline/resume/"],
  "An append-only stage journal (JSON lines, one record per stage start and completion, each with the sha256 of the "
  "stage's inputs and outputs and a per-record checksum) plus atomic output writes (temporary file, flush, rename). "
  "`run_all.py --resume <run-dir>` re-verifies every completed stage by its output hashes, reuses only stages whose "
  "inputs and outputs still match, re-runs the first incomplete or mismatching stage and everything downstream, "
  "ignores a torn last journal record (logged as a deviation), and never sends a provider request (offline "
  "and recorded-data entries only; an uncertain stage is re-run from its frozen inputs, not resumed mid-call).",
  ["governance.r6_journal_atomic", "governance.r6_journal_resume", "governance.r6_journal_torn_record",
   "governance.r6_journal_kill_points"],
  "A run killed after any stage resumes to the same outputs as an uninterrupted run on the synthetic registry; a "
  "torn last record and a stage output altered after completion are both detected and that stage re-runs; no "
  "partially written file is ever read as complete; the former E28 kill-point census is an acceptance test here: "
  "governance.r6_journal_kill_points kills the orchestrator process tree (`taskkill /F /T`) at 60 seeded journal "
  "points of a reduced registry (stage start, stage completion, inside an atomic write before rename, during "
  "bundling) and requires every resumed content root to equal the uninterrupted reference, and a test-only "
  "no-verification flag must reuse a planted altered output (showing that verification is what prevents it); tests "
  "named here pass",
  ["tests/r6/pipeline/resume/logs/", ".autonomy/evidence/<MG>/resume-selftest.json"],
  "Behaviour: an interrupted unattended run resumes without changing any result and without trusting unverified "
  "outputs. Basis: " + SAN + " (record intermediate results in standard formats); " + RZ + ".",
  "A resumed run's outputs differ from an uninterrupted run, or a torn or altered record is accepted.",
  "Synthetic stages with planted kill points and torn journal lines in tests/r6/pipeline/resume/fixtures/.",
  [("Granularity of a stage?", "One runner invocation per experiment arm; finer steps stay inside the runner's own "
    "attempt log."),
   ("Journal format?", "JSON lines with sorted keys and a sha256 per record over its canonical bytes; the journal "
    "lives in the run directory, outside the bundle content."),
   ("Resume after a code change?", "Refused: the journal records the source commit and the binary sha256; a "
    "mismatch is a verdict: exit 0 with outcome `stale_journal`, nothing is resumed, and the summary asks for a "
    "fresh run."),
   ("Windows rename semantics?", "`os.replace` within the same directory; tested with a reader holding the old "
    "file open.")],
  "Script-only module used by the orchestrator (R6-076). " + PYONLY)

F(78, "Pipeline self-check", "M", [R + "076", R + "003", R + "047", R + "230"], "T16", "build", "offline", ["C20-R3", "C20-R1"], [],
  ["scripts/experiments/evidence.py", "tests/r6/pipeline/selfcheck/"],
  "Preflight and postflight checks, run by `run_all.py` and standalone (`python -I scripts/experiments/evidence.py selfcheck "
  "<run-dir>`): preflight verifies frozen entry hashes, fixture manifest hash (R6-004), the R6-230 evidence build "
  "(source commit, preset and compiler version; binary sha256 informational) and `midigenesis --version --json` fields (R6-003), and zero outbound connections during a probe run, measured out of "
  "process as the primary check (polling `Get-NetTCPConnection -OwningProcess <pid>` for the runner's child processes "
  "every 100 ms; no administrator rights needed) with the in-process counters of scripts/offline_probe.py and the "
  "R6-047 loopback-bind check as secondary checks; postflight verifies every registered entry has either a result with outcome, interval "
  "and MDE or a `not_run` reason, every attempt log is complete and its exclusions are counted, every deviation is "
  "listed, and no result file was written outside its declared output directory. Output: selfcheck.json with one "
  "line per check, an overall pass/fail and an `outcome` field. " + EXITS,
  ["governance.r6_selfcheck_preflight", "governance.r6_selfcheck_postflight", "governance.r6_selfcheck_planted"],
  "Each of 8 planted defects (changed entry, changed fixture, swapped binary, result without MDE, missing outcome, "
  "unlisted exclusion, stray output file, outbound attempt to a non-loopback address) fails the right check with "
  "outcome `selfcheck_failed` (exit 0); a clean synthetic run has outcome `pass`; tests named here pass",
  ["tests/r6/pipeline/selfcheck/planted-report.json"],
  "Behaviour: the pipeline refuses to call its own output evidence when any precondition or completeness rule is "
  "broken. Basis: " + NOS + " (frozen analysis); " + SAN + ".",
  "A planted defect passes the self-check.",
  "Planted defects on a synthetic run directory in tests/r6/pipeline/selfcheck/fixtures/.",
  [("Is the outbound probe a packet capture?", "No: the primary is an out-of-process poll of the OS connection "
    "table per child process (sees connections the product does not know it makes); the in-process counters of "
    "scripts/offline_probe.py and the R6-047 loopback check are secondary. An ETW or packet capture would need "
    "elevated rights and is an optional extension outside the Round 6 pass."),
   ("Warnings vs failures?", "Only the listed checks fail; `not_run` entries are reported, not failures."),
   ("Exit code?", "0 whenever the check ran (verdict `pass` or `selfcheck_failed` in `outcome`); 2 usage error; "
    "3 unreadable run directory.")],
  "Script-only checker shared by the orchestrator and the release. " + PYONLY)

F(79, "Hashed evidence bundle", "M", [R + "076"], "T16", "build", "offline", ["C20-R4", "C19-R1"], [],
  ["scripts/experiments/evidence.py", "tests/r6/pipeline/bundle/"],
  "Assemble the run into a canonical bundle: content part (results, manifests without volatile fields, attempt logs, "
  "deviations, rendered tables, lineage, claim table) and a separate environment part (" + VOLATILE + "). Canonical "
  "form: UTF-8, LF line endings, JSON with sorted keys and fixed float formatting, files in sorted path order, a "
  "deterministic zip (fixed timestamp 1980-01-01, fixed permissions, stored order). bundle-manifest.json lists "
  "every file with size and sha256; the content root hash is the sha256 of the canonical content manifest; the "
  "environment root is recorded separately. `bundle.py verify <bundle>` recomputes every hash.",
  ["governance.r6_bundle_canonical", "governance.r6_bundle_verify", "governance.r6_bundle_volatile_split"],
  "Two bundles built from the same run directory are byte-identical; changing any content byte changes the content "
  "root and `verify` names the file; volatile fields never appear in the content part (checked by scanning for the "
  "listed field names and ISO timestamps); tests named here pass",
  ["tests/r6/pipeline/bundle/golden-manifest.json"],
  "Behaviour: the evidence of a run is one archive with a single content hash that anyone can verify offline. Basis: "
  + LZ + " (canonicalise timestamps, paths and ordering); " + STO + "; " + RZ + ".",
  "Two builds of the same run directory differ, or a volatile field leaks into the content part.",
  "Synthetic run directories in tests/r6/pipeline/bundle/fixtures/.",
  [("Signed?", "Hashed, not signed: the content root hash is recorded in the release manifest and the commit that "
    "adds it. A detached signature with an owner key is an optional extension (not part of pass; needs the owner's "
    "key and decision)."),
   ("Why split environment fields?", "MSVC executables embed paths and link timestamps, so binary hashes differ "
    "between build trees; the content root must stay comparable across clean-room rebuilds while the environment "
    "part still records exactly which binaries ran."),
   ("Float formatting?", "Values are written by the runner as decimal strings with the entry's declared precision; "
    "the bundler never reformats numbers."),
   ("Large files?", "Bundle content excludes rendered audio (none is produced) and keeps MIDI outputs by sha256 "
    "reference plus the files themselves under out/.")],
  "Script-only bundler (zipfile, hashlib, json). " + PYONLY)

F(80, "Clean-room rebuild check", "M", [R + "079", R + "077"], "T16", "build", "offline", ["C20-R1", "C20-R4"], [],
  ["scripts/experiments/evidence.py", "tests/r6/pipeline/cleanroom/"],
  "`python -I scripts/experiments/evidence.py cleanroom --commit <sha> --reference <bundle>`: create a fresh detached git "
  "worktree under out/cleanroom/ (never committing, removed afterwards), configure with the committed presets, build "
  "the Release targets the pipeline calls (`-j 8`, below-normal priority), run the whole pipeline there into a new "
  "run directory, bundle it, and compare: the content root and every content file must be byte-identical to the "
  "reference; environment differences are listed file by file with the field that differs. Report: "
  "cleanroom-report.json and .md.",
  ["governance.r6_cleanroom_compare", "governance.r6_cleanroom_planted_diff"],
  "On synthetic bundles the comparator reports identity, names a single planted content-byte change with its file "
  "and first differing offset, and classifies a binary-hash-only change as environment; the real clean-room run is "
  "exercised by E26; the worktree is removed afterwards and the main checkout's status is unchanged; tests named here "
  "pass",
  ["tests/r6/pipeline/cleanroom/compare-golden.json"],
  "Behaviour: a second, independent checkout and build reproduce the evidence bundle byte for byte. Basis: " + LZ +
  " (independent rebuild reaches bit-identical artefacts); " + PEN + ".",
  "The comparator reports identity for bundles that differ, or the worktree leaks commits, branches or files into the "
  "main checkout.",
  "Pairs of synthetic bundles with planted differences in tests/r6/pipeline/cleanroom/fixtures/.",
  [("Worktree or archive export?", "Detached `git worktree add` under out/cleanroom/, removed with `git worktree "
    "remove` afterwards; no branch, commit or tag is created."),
   ("Same machine counts as clean room?", "Yes for this check (fresh source tree, fresh build tree, fresh run "
    "directory); a second machine is an optional extension (not part of pass)."),
   ("Build cost?", "Release targets only, `-j 8` at below-normal priority; no Debug build."),
   ("Binary identity?", "Not required: binary hashes are environment fields; making binaries reproducible "
    "(/Brepro, path mapping) is outside this block and would be a separate product feature.")],
  "Script-only driver around git, cmake presets, the orchestrator and the bundler. " + PYONLY)

# ---------------------------------------------------------------- N paper provenance
F(81, "Per-table lineage records (PROV)", "N", [R + "079"], "T17", "build", "offline", ["C19-R1", "C20-R4"], [],
  ["scripts/experiments/evidence.py", "tests/r6/paper/lineage/"],
  "For every rendered table and figure, write a lineage record as W3C PROV-JSON: the table entity wasGeneratedBy the "
  "render activity, which used the result file, which wasGeneratedBy the runner activity, which used the frozen entry "
  "(sha256), the fixture set (manifest sha256), the executables (sha256 and `--version --json` fields), the seeds and "
  "the studio CLI command lines. `lineage.py query <table-id>` prints the chain; `lineage.py check` verifies every "
  "hash in every chain against the bundle.",
  ["governance.r6_lineage_chain", "governance.r6_lineage_check", "governance.r6_lineage_prov_schema"],
  "Every rendered table in a synthetic bundle has a complete chain to entry, fixture and binary hashes; a broken link "
  "(missing manifest, hash mismatch) fails `check` and names the table; the output validates against the PROV-JSON "
  "structure (entity, activity, used, wasGeneratedBy, wasDerivedFrom); tests named here pass",
  ["tests/r6/paper/lineage/golden-lineage.json"],
  "Behaviour: each paper number can be traced to the exact inputs, binaries and command that produced it. Basis: "
  + PROV + "; " + OPM + "; " + PIM + "; " + NOW + ".",
  "A table without a complete chain passes `check`.",
  "Synthetic bundles in tests/r6/paper/lineage/fixtures/.",
  [("Which PROV serialisation?", "PROV-JSON (W3C member submission layout) written with the standard library; no "
    "PROV library dependency."),
   ("Granularity?", "Per table and per inline number marker; figures (if any) like tables."),
   ("Where is lineage stored?", "In the bundle content part (no volatile fields) and copied to "
    "docs/lab/engineering/rounds/round6/evidence-release/lineage/ by the release.")],
  "Script-only. " + PYONLY + " " + PAPER_RO)

F(82, "Paper v2 evidence pack: Results v2 tables", "N", [R + "058", R + "079", R + "242"], "T17",
  "build", "offline", ["C20-R3", "C13-R4", "C20-R4"], [],
  ["scripts/experiments/evidence.py", "docs/lab/engineering/rounds/round6/evidence-release/table-specs/", "tests/r6/paper/tables/"],
  "Part (a) of the Paper v2 evidence pack (lead decision D1). Results v2: table specs (JSON, one per paper table: "
  "the recorded-LLM study of block a10, the paper-concession reruns, the mechanism results) name the result files and "
  "fields, column headings, precision and rounding (round half to even with `decimal`), interval style `[lo, hi]` "
  "(only where the entry samples; censuses and checks print counts), n, MDE, weight, family, the raw p and the "
  "Holm-adjusted p from the R6-242 family table, and the outcome word; `render_tables.py` reads only result files from "
  "the bundle, the R6-058 registry and the R6-242 family table and writes Markdown fragments to "
  "docs/lab/engineering/rounds/round6/evidence-release/tables/<table-id>.md framed by `<!-- r6:table <id> sha256=<content> "
  "lineage=<id> -->` markers, plus inline-number fragments `<!-- r6:num E-NN/<field> -->value`; every registered entry "
  "appears in the summary table, including null, contrary, not_estimable and not_run rows, and reanalysis entries are "
  "labelled as re-analysis of units X8 already examined. The claim table is R6-242",
  ["governance.r6_tables_render", "governance.r6_tables_deterministic", "governance.r6_tables_all_outcomes"],
  "Rendering twice gives identical bytes; every number in a fragment equals the result-file value under the spec's "
  "rounding (checked by re-parsing); null, contrary, not_estimable and not_run results appear with the same columns as "
  "supporting ones; reanalysis rows carry their label; no file under docs/lab/paper/ is written; tests named here pass",
  ["tests/r6/paper/tables/golden/", "docs/lab/engineering/rounds/round6/evidence-release/tables/"],
  "Behaviour: the paper's Round 6 numbers are generated from results, never typed by hand. Basis: " + GTL + "; " +
  KNU + "; " + SAN + ".",
  "Any rendered number differs from its result value, or an entry is missing from the summary table.",
  "Synthetic result sets covering every weight and outcome in tests/r6/paper/tables/fixtures/.",
  [("Who puts tables into the manuscript?", "The research lead, by pasting the marked fragments; this feature never "
    "edits docs/lab/paper/."),
   ("Rounding rule?", "Declared per column in the spec; half to even; p values below 0.001 render as `< 0.001`."),
   ("Mock-only results?", "There are none in Round 6 entries (the readiness entries are removed); a mock pipeline "
    "check is never a table row."),
   ("Where did the dashboard and update proposals go?", "The claim table (R6-242) replaces them; no diff against the "
    "manuscript is generated (forking-path risk of a second analysis of the same data).")],
  "Script-only renderer (json, decimal). " + PYONLY + " " + PAPER_RO)

F(83, "Manuscript drift check", "N", [R + "082"], "T17", "build", "offline", ["C20-R3"], [],
  ["scripts/experiments/evidence.py", "tests/r6/paper/drift/"],
  "`python -I scripts/experiments/evidence.py drift-check --manuscript docs/lab/paper/manuscript.md --tables "
  "docs/lab/engineering/rounds/round6/evidence-release/tables/` compares every `r6:table` and `r6:num` region in the manuscript with the "
  "freshly rendered fragment (byte compare after LF normalisation) and, inside sections marked `<!-- "
  "r6:results-section -->`, flags any numeral that is not inside a marker as hand-typed. Outcomes `clean` and "
  "`drift` (both exit 0; each drift with line, marker id, manuscript value and rendered value); usage error (exit 2) "
  "and missing fragment (exit 3) are the only non-zero codes. " + EXITS + " Also reports "
  "marker coverage (marked numbers / numbers in results sections) so the research lead sees what is still "
  "hand-typed.",
  ["governance.r6_drift_clean", "governance.r6_drift_planted", "governance.r6_drift_unmarked"],
  "A fixture manuscript with fragments pasted unchanged passes; the former E27 study is an acceptance test here: "
  "governance.r6_drift_planted plants 8 edit classes (digit change, rounding beyond the declared precision, interval "
  "bound change, sign flip, outcome word change, row swap, n change, unmarked hand-typed number in a results "
  "section) at 40 seeded positions each, and every planted edit inside a marker is reported with the right line and "
  "marker; 4 benign classes (whitespace, reflow, prose outside markers, identical re-paste) at 40 positions each "
  "raise no alarm; tests named here pass",
  ["tests/r6/paper/drift/report-golden.json"],
  "Behaviour: a number in the paper cannot silently drift from its result. Basis: " + NUI + " (automated "
  "consistency checking of reported statistics); " + GTL + ".",
  "A planted number edit inside a marker passes, or an unchanged manuscript fails.",
  "Fixture manuscripts built from a copy of docs/lab/paper/manuscript.md with synthetic fragments in "
  "tests/r6/paper/drift/fixtures/.",
  [("Does the real manuscript have markers yet?", "Not until the research lead adds them; until then the check "
    "reports coverage 0 and passes with a warning, and the acceptance tests use fixture manuscripts."),
   ("Numerals in prose?", "Only inside sections marked as results; years, section numbers and citation numbers "
    "outside them are ignored."),
   ("Run where?", "As a ctest (governance.r6_drift_*) and as a release step; never modifies the manuscript.")],
  "Script-only checker. " + PYONLY + " " + PAPER_RO)

F(86, "Citation integrity check in the release", "N", [R + "001"], "T17", "build", "offline", [], [],
  ["scripts/experiments/citations.py", "tests/r6/paper/citations/"],
  "Offline, read-only check of the paper's sources, reusing the research tools' rules: recount counted links per "
  "reason from docs/lab/paper/evidence/literature/C##.json and lit/review-*.json with the same counting rule as "
  "docs/lab/paper/tools/integrate.py (`countable`: identity ok, locator checked, finding accurate, verdict supports; "
  "loaded from that file by path, not copied), compare with the summary in docs/lab/paper/sources.json and "
  "SOURCES.md, recompute sha256 of cached PDFs (docs/pdf/, gitignored) against each record's cache_sha256 as "
  "docs/lab/paper/tools/build_sources.py does in `--offline` mode, and check that every DOI and citation key in "
  "manuscript.md resolves to bibliography.bib and sources.json. No network; writes citation-integrity.json and .md "
  "under the run directory.",
  ["governance.r6_citations_recount", "governance.r6_citations_cache_hashes", "governance.r6_citations_keys"],
  "On fixtures: a review with `verdict: partial` is not counted, a changed cached byte is reported as hash-mismatch, "
  "a manuscript DOI absent from the bibliography fails; on the real paper the recount equals the sources.json "
  "summary (366 counted links at the time of writing, or the current value with any difference listed); an absent "
  "PDF cache is reported `cache absent` (not a failure) so CI without docs/pdf/ still runs; tests named here pass",
  ["tests/r6/paper/citations/report-golden.json"],
  "Behaviour: the release carries a recomputed, offline check that the paper's counted sources and cached copies "
  "are what its source register says. Basis: " + STO + " (cite data and code with persistent identifiers); " + SAN +
  ".",
  "A counted link that fails the counting rule is counted, a hash mismatch passes, or the check opens a network "
  "connection.",
  "Small synthetic lit/review/sources sets in tests/r6/paper/citations/fixtures/ plus the real docs/lab/paper/ files "
  "read-only.",
  [("Import or copy the counting rule?", "Import `countable` from docs/lab/paper/tools/integrate.py by path with "
    "importlib (single source); a parity test fails if its behaviour changes."),
   ("Run build_sources.py itself?", "No: it writes into docs/lab/paper/; the check reimplements only its read-only "
    "offline hash comparison and never writes there."),
   ("OpenAlex or Crossref?", "Neither: the check is offline; resolution data come from the resolution cache already "
    "in sources.json."),
   ("Disagreement with SOURCES.md?", "Reported line by line for the research lead; the check does not edit the "
    "register.")],
  "Script-only. " + PYFILES + " " + PAPER_RO)

# ---------------------------------------------------------------- experiments
F(87, "E26 end-to-end autonomous rerun reproducibility", "M", [R + "002", R + "080", R + "078", R + "081"], "T16", "experiment",
  "offline", ["C20-R1", "C20-R4"], ["E26"], ["tests/r6/e26/", "docs/lab/engineering/rounds/round6/results/E-26/"],
  "Run E26 (weight check) after every other registered entry has a result: two complete unattended pipeline runs "
  "(main checkout and clean-room worktree, both at the R6-230 evidence build's source commit and preset) plus a "
  "same-build repeat, and a census of every bundle content file",
  ["research.r6_e26"], "Registered analysis ran; result recorded with manifest",
  ["docs/lab/engineering/rounds/round6/results/E-26/result.md", "docs/lab/engineering/rounds/round6/results/E-26/census.json"],
  "See E26. Basis: " + LZ + "; " + PEN + ".", "See E26 null rule.",
  "All registered offline entries over " + FIX + ".",
  [("Which entries run?", "Every registered entry with cost class offline (recorded data and offline engines); others "
    "appear as `not_run` in both runs and must match as records."),
   ("Volatile fields?", "Frozen list in E26 (" + VOLATILE + "); they live in the environment part and are compared "
    "only descriptively."),
   ("Positive control?", "A test-only planted stage that writes a random token must be reported as the only "
    "mismatch; it is excluded from the release bundle.")],
  "Experiment via the R6-002 runner (`python -I scripts/experiments/run_experiment.py E26`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.")

# ---------------------------------------------------------------- preregistration entries
X(26, "End-to-end autonomous rerun reproducibility",
  "Does a second complete, unattended run of the Round 6 evidence pipeline from a clean checkout and fresh build "
  "reproduce the evidence bundle's content byte for byte?",
  ["C20-R1", "C20-R4", "C20-R3"], [R + "087"],
  "Runs after every other registered entry has a result. Arms: (A) pipeline run in the main checkout's Release "
  "build of the R6-230 evidence build; (B) clean-room run (R6-080): fresh detached worktree at the evidence build's "
  "source commit and preset, fresh configure and Release build, fresh run directory. Both arms run with `--rerun-all`, so "
  "no committed result is reused (reuse by manifest hash applies to normal pipeline runs only). Baseline: arm A repeated in the same "
  "build tree (same-build repeat). Positive control: a test-only stage that writes a random token, which must be "
  "the only reported mismatch when enabled (excluded from the release bundle). Volatile fields frozen: " + VOLATILE +
  "; they are kept in the environment part and compared descriptively only.",
  "Census of every content file of the bundle (every registered offline entry and its recorded-data and offline-engine arms "
  "over the frozen R6-004 sets). Descriptive census of a frozen set checked against an invariant frozen in this entry: no "
  "inferential test and no interval (a frozen set, not a sample); any single mismatch fails the check; counts and the "
  "file identity proportion are reported.",
  "Content root hash identity A vs B, and file-level identity rate A vs B.",
  "Same-build repeat identity A vs A'; environment differences by field; wall time per stage; count of `not_run` "
  "entries (must be equal across arms); positive-control detection.",
  "Census: counts and the file identity proportion, no interval; every mismatch classified by entry, stage and first "
  "differing byte, and traced through lineage (R6-081) to the engine or script that wrote it.",
  "Stop after both complete runs and the census; no early stop; a run that fails is reported with its exit code and "
  "not silently repeated.", "offline",
  "Any content file differs between A and B (or between A and A'), or the positive control is not detected.",
  "The paper may say the Round 6 evidence bundle was regenerated from a clean checkout with an identical content "
  "root hash, naming the hash and the two runs (same machine, two build trees).",
  "Not applicable for a census; an incomplete run is reported as incomplete and the paper does not claim "
  "end-to-end reproducibility.",
  "The differing files are listed with their engines or scripts; the paper limits its reproducibility statement to "
  "the matching entries and names the rest.",
  seeds="Seeds from the 20261203 family listed in the manifest; the R6-230 evidence build (source commit, preset and "
        "compiler version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner. "
        "Recorded data and offline engines only (0 USD); no provider or LM Studio connection; zero outbound connections "
        "checked by the self-check (R6-078).",
  weight="check", methods=[], fallback="descriptive", moves=[],
  support_rule="content_root_hash(A) == content_root_hash(B) == content_root_hash(A repeat) and positive_control_detected")

# ---------------------------------------------------------------- release (review 3 F5: split into R6-242, R6-243, R6-244 and R6-090)
REUSE = "reuse matches on the reuse key: " + REUSE_KEY
TIMING = ("start_utc, end_utc, wall_ms, duration_s, per-stage durations and the E46 timing values")

F(242, "Paper v2 claim table with Holm computed once per family", "N", [R + "002", R + "058", R + "079"], "T17",
  "build", "offline", ["C20-R3", "C13-R4"], [],
  ["scripts/experiments/evidence.py", "scripts/experiments/stats.py", "tests/r6/paper/claims/"],
  "Part (b) of the Paper v2 evidence pack. `family_holm.py` reads every committed result file and, for each claim "
  "reason that is the family of at least one entry, applies Holm once over the raw p values of the "
  "preregistered members of that family (" + HOLM_M + "; m is never reduced to the members that ran), and applies "
  "the round-level rule (" + HOLM_ROUND + "), writing family-table.json; individual "
  "result files are never rewritten. `claim_table.py` then writes claim-table.md and .json: for every reason "
  "C01-R1..C20-R4 of docs/lab/round6/inventory.md, the before status (the inventory row as frozen at the round start), "
  "the entries that target it with weight, family, moves, raw p, Holm-adjusted p, support_rule and outcome, and the "
  "after status by the rules R6-002 froze in docs/lab/engineering/rounds/round6/claim-table-rules.md before any registered run (newly "
  "backed only through a contrast entry whose family is the reason and whose support_rule holds on the adjusted p, with "
  "no contrary contrast; any contrary gives `measured: contrary`; census, check, by_construction and reanalysis "
  "entries are listed as checks or descriptions and never change a status; a shipped instrument never does). The "
  "round-level count of newly backed reasons, decided with Holm across all registered primaries, is printed against "
  "the frozen threshold (" + ROUND_THRESHOLD + "). Nothing is proposed into or "
  "applied to the paper",
  ["governance.r6_family_holm_once", "governance.r6_claim_table_rules", "governance.r6_claim_table_no_instrument_backing",
   "governance.r6_claim_table_weights"],
  "On synthetic results: Holm over a three-member family equals the reference implementation; a not_run or "
  "not_estimable member is named and counted with p = 1 (m stays the preregistered member count); the round-level "
  "count uses Holm across all registered primaries; a contrast support with its rule holding yields `newly backed`, a contrary in the same family "
  "yields `measured: contrary`, a reanalysis or check support yields no status change, a build feature with passing "
  "tests and no entry yields `untested`; the rules file hash equals the one R6-002 froze; every inventory reason "
  "appears once; tests named here pass",
  ["docs/lab/engineering/rounds/round6/evidence-release/family-table.json", "docs/lab/engineering/rounds/round6/evidence-release/claim-table.md"],
  "Behaviour: claim statuses follow from results by rules frozen before the data, and each family is adjusted once. "
  "Basis: " + NOS + " (outcome handling fixed before data); " + GTL + ".",
  "A reason is marked newly backed without a contrast entry of that family whose rule holds, Holm is applied per entry "
  "or more than once, m differs from the preregistered member count, or the rules differ from the frozen file.",
  "Synthetic result sets in tests/r6/paper/claims/fixtures/; docs/lab/round6/inventory.md and claim-table-rules.md "
  "(read-only).",
  [("Why once?", "Recomputing a family as entries finish could flip an outcome already recorded; adjusting once over "
    "the final primaries keeps every recorded raw result fixed."),
   ("Unrun members?", "Named in the family table and the claim table and counted with p = 1, so m is the "
    "preregistered member count and a missing member can never make the adjustment milder.")],
  "Script-only rule engine (json, decimal). " + PYONLY + " " + PAPER_RO)

F(243, "reproduce.py: rebuild every reported number on the evidence build", "M", [R + "079", R + "230", R + "242"],
  "T16", "build", "offline", ["C20-R1", "C20-R4"], [],
  ["scripts/experiments/evidence.py", "tests/r6/reproduce/"],
  "Part (c) of the Paper v2 evidence pack: `python -I scripts/experiments/evidence.py reproduce --build-dir <dir>` first checks that the "
  "given build was made from the R6-230 source commit and preset with the same compiler version (the build is an "
  "explicit step: the person configures and builds that commit with the recorded preset; binaries are never "
  "committed), then re-runs every registered entry through the R6-002 runner on recorded data and frozen fixtures, "
  "re-renders tables/ and claim-table.md and compares every number. Tolerance classes are declared in the script: "
  "exact (every reported number, hash and count), excluded-volatile (host name, absolute paths, process ids, binary "
  "sha256) and timing (" + TIMING + "; compared descriptively, never failing). Any difference outside the timing and "
  "volatile classes gives outcome `differs` with the first differing number and exit code 5 (the R6-061 validation "
  "class), so CI fails; `reproduced` exits 0; a build that does not match the evidence build exits 5 with outcome "
  "`wrong_build`; tool failures use the other R6-061 classes (2 usage, 3 io). It never contacts a provider and never "
  "reads out/ caches",
  ["governance.r6_reproduce_rebuilds", "governance.r6_reproduce_planted_difference",
   "governance.r6_reproduce_timing_tolerated", "governance.r6_reproduce_wrong_build"],
  "On a clean checkout with a build of the evidence commit, every number of tables/ and claim-table.md is rebuilt and "
  "the script exits 0; a planted one-digit change in a committed result exits 5 with outcome `differs` naming that "
  "number; a planted change in a timing field only exits 0 and lists it; a build of another commit exits 5 with "
  "`wrong_build`; tests named here pass",
  [".autonomy/evidence/<MG>/reproduce-report.json"],
  "Behaviour: anyone with the repository and the recorded toolchain can rebuild every Round 6 number with one command "
  "that fails loudly on a difference. Basis: " + PEN + "; " + LZ + ".",
  "A planted difference outside the timing class exits 0, or a timing-only difference fails.",
  "Committed results, recorded evidence and frozen fixtures; planted-difference fixtures in tests/r6/reproduce/.",
  [("Which timing fields?", "Exactly " + TIMING + "; the list is frozen in the script and printed in the report."),
   ("Binaries?", "Built by the person from the recorded commit and preset; matched on commit, preset and compiler "
    "version, never on binary sha256.")],
  "Script-only. " + PYONLY)

F(244, "Studio CLI shipped as a product feature: pack documentation", "M", [R + "002", R + "061", R + "072"], "T16", "build",
  "offline", ["C20-R4", "C20-R2"], [],
  ["docs/lab/engineering/rounds/round6/evidence-release/cli.md", "scripts/experiments/evidence.py", "tests/r6/cli_docs/"],
  "Part (d) of the Paper v2 evidence pack: a generated command reference of the `midigenesis_ws studio` family (read "
  "from the R6-061 command table through `studio --help --json`) written to docs/lab/engineering/rounds/round6/evidence-release/cli.md, "
  "linked to the studio CLI guide (R6-072), with a check that every studio command any registered entry or feature "
  "calls is documented and every documented command exists",
  ["governance.r6_cli_reference_complete", "governance.r6_cli_reference_deterministic"],
  "The reference lists every command of the studio command table with its JSON envelope and exit classes; a planted "
  "undocumented command used by an entry fails the check; regenerating gives identical bytes; tests named here pass",
  ["docs/lab/engineering/rounds/round6/evidence-release/cli.md"],
  "Behaviour: the studio CLI that produced the evidence ships with a complete, generated reference.",
  "A command used by an entry is missing from the reference, or the reference names a command that does not exist.",
  "The R6-061 command table output; the R6-072 guide.",
  [("Who writes the guide?", "R6-072 (block a0); this feature generates only the reference and the completeness "
    "check.")],
  "Script-only generator over `studio --help --json`. " + PYONLY + " " + PAPER_RO)

# R6-090 must depend on every experiment feature of the round and on the pipeline (review finding 7).
# build_proposal.py (finalize_release) adds every experiment feature centrally; the pipeline tools, the claim table,
# reproduce.py and the CLI documentation are listed here.
_rel_preds = [R + "076", R + "078", R + "080", R + "081", R + "082", R + "083", R + "086", R + "242", R + "243",
              R + "244"]

F(90, "Paper v2 evidence pack assembly", "M", _rel_preds, "T16", "build",
  "offline", ["C20-R3", "C20-R4", "C20-R2"], [],
  ["scripts/experiments/evidence.py", "docs/lab/engineering/rounds/round6/evidence-release/README.md",
   "docs/lab/engineering/rounds/round6/evidence-release/release-manifest.json"],
  "The final step of the Round 6 deliverable, the Paper v2 evidence pack (lead decision D1): `python -I "
  "scripts/experiments/evidence.py` runs the full pipeline (R6-076) unattended on the R6-230 evidence build, the "
  "self-check (R6-078), the bundle (R6-079), lineage (R6-081), the Results v2 tables (R6-082), the family table and "
  "claim table (R6-242: per family Holm over the preregistered members, " + HOLM_M + "; " + HOLM_ROUND + "), reproduce.py (R6-243), the CLI reference (R6-244), the drift check against the current "
  "manuscript (R6-083) and the citation check (R6-086), and writes docs/lab/engineering/rounds/round6/evidence-release/: "
  "release-manifest.json (evidence source commit, preset and compiler version, content root hash, environment root, "
  "entry list with weight, family, raw p, Holm-adjusted p, outcome or not_run reason and whether the result was reused "
  "or re-run, E26 outcome, reproduce outcome, self-check and drift summaries), tables/, claim-table.md, lineage/, "
  "cli.md and README.md. It depends on every experiment feature of the round, so it runs only after each entry has a "
  "committed result; it consumes result files whose manifests match and re-runs an entry only on a mismatch (" + REUSE +
  "). Round 6 registers no optional entry: optional extensions (for example the operator-authored arm) live in the "
  "plan's Optional extensions table, never enter the manifest and never block the release. " + EXITS,
  ["governance.r6_release_complete", "governance.r6_release_verify", "governance.r6_release_reuse"],
  "The release manifest lists every registered entry with weight, family, raw and adjusted p and a result or a "
  "`not_run` reason; the content root hash verifies against the bundle; the self-check passes; a planted result whose "
  "manifest matches on the reuse key but differs in binary sha256 is reused, and one whose source commit, driving-tree "
  "commit, scripts/experiments/** sha256 or runner version differs is re-run; the round-level count uses Holm across all "
  "registered primaries and a not_run member enters its family with p = 1; README.md links the claim table, reproduce.py and the CLI reference; "
  "docs/lab/paper/ is unchanged; drift and claim statuses are reported findings for the research lead, never a "
  "release failure; tests named here pass",
  ["docs/lab/engineering/rounds/round6/evidence-release/release-manifest.json", ".autonomy/evidence/<MG>/release-selfcheck.json"],
  "Behaviour: one command assembles the Paper v2 evidence pack (generated Results v2 tables, the claim before/after "
  "table, a reproduce command and the shipped studio CLI reference), without a human step. Basis: " + PEN + "; " +
  SAN + "; " + STO + ".",
  "A registered entry is missing from the release, a hash does not verify, a result is reused on a binary sha256 match "
  "alone or without a source commit match, or a reason is marked newly backed outside the frozen rules.",
  "Everything produced by the pipeline and the committed experiment results; no new fixtures.",
  [("Publish or tag?", "No: the release is committed files and a local bundle; tags, GitHub releases and uploads "
    "need separate owner authorisation."),
   ("Drift found on release?", "Reported in the manifest; the release still completes, because fixing the paper is "
    "the research lead's step."),
   ("Predecessors?", "Generated from the feature table: the pipeline tools above plus every experiment feature, E26 "
    "(R6-087) last among them."),
   ("Relation to the round integration feature?", "Integration reconciles the ledger and depends on this release.")],
  "Script-only release driver over the M and N tools. " + PYONLY + " " + PAPER_RO)
