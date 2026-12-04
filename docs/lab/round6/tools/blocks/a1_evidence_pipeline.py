"""Round 6 block A1: autonomous evidence pipeline and paper provenance (R6-076..R6-090, E26..E28).

Carries the Round 6 deliverable "Round 6 evidence release": one unattended command runs every registered experiment
end to end through the studio CLI (R6-061) and the preregistered runner (R6-002), resumes after a crash, checks
itself, and writes a hashed evidence bundle; results are rendered into the paper's tables from result files, a drift
check fails when manuscript numbers differ from results, every table has a lineage record, a claim-status dashboard
and outcome-to-claim update proposals are generated (never applied to the paper), and citation integrity is checked.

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
from r6_features import F, PH, THEMES, R, FIX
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
            "outputs go to docs/round6/evidence-release/ and out/.")
VOLATILE = ("start and end UTC, durations, host name, absolute paths, process ids and the sha256 of executables and "
            "build trees (MSVC binaries embed paths and link timestamps)")

th("T16", "C20-R1, C20-R3, C20-R4, C19-R1",
   "One unattended command runs every registered Round 6 experiment end to end through the studio CLI and the "
   "preregistered runner, resumes after a crash without changing any result, and emits an evidence bundle whose "
   "content root hash is identical when the whole pipeline is rerun from a clean checkout (E26, E28).",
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
   "manifest -> binary, fixture and entry hashes), and a drift check catches hand edits of those numbers (E27).",
   "A planted edit of a rendered number inside a marked region is missed, recall on hand-typed numbers in results "
   "sections is below 0.9, or the false-alarm rate on benign edits has a Wilson upper bound above 0.05.",
   "Current practice (numbers typed by hand into manuscript.md) as the comparison point; planted edits by class with "
   "labels from construction; benign edits (whitespace, prose, reflow) as negatives.",
   OFF,
   "Reported statistics are often inconsistent with their own computations (" + NUI + "); a compendium in which text "
   "is generated from the code and data closes that gap (" + GTL + "; " + KNU + "). Lineage follows " + PROV + ". It "
   "also makes nulls and contrary results visible per claim reason instead of selectable.",
   "Support: the paper may say its Round 6 tables are generated and checked against results, with lineage per table. "
   "Null: not applicable. Contrary: drift classes the check misses are named, and the release lists every number "
   "of those classes as unverified (blocked from the generated tables) instead of relying on a hand step.")

# ---------------------------------------------------------------- M autonomous evidence pipeline
F(76, "Unattended evidence pipeline orchestrator", "M", [R + "002", R + "004", R + "061"], "T16", "build", "offline",
  ["C20-R3", "C20-R4"], [],
  ["scripts/r6/pipeline/run_all.py", "scripts/r6/pipeline/registry.json", "tests/r6/pipeline/orchestrator/"],
  "One command, `python -I scripts/r6/pipeline/run_all.py --out out/r6-pipeline/<run-id>`, runs every experiment "
  "registered in scripts/r6/pipeline/registry.json (entry id, runner invocation, studio CLI steps, inputs, outputs, "
  "dependencies between experiments) in a deterministic topological order through the R6-002 runner, which calls only "
  "the studio CLI (R6-061) with JSON in and out. Offline-cost entries run; entries whose cost class needs a new owner "
  "cap or LM Studio are recorded as `not_run` with the reason, never attempted. Results are not computed twice: an "
  "entry whose committed docs/round6/results/E-NN/ result (written when its experiment feature ran) has a manifest "
  "matching the current frozen entry sha256, fixture manifest sha256, pinned binary sha256 and seed list is consumed "
  "as is (recorded as `reused` with the matched hashes); only an entry with a missing or mismatching manifest is "
  "re-run; `--rerun-all` forces every entry (E26 uses it). " + EXITS + " Outcomes (all exit 0, in `outcome`): `complete`, "
  "`run_failed` (others still run unless they depend on it), `entry_hash_mismatch`, `selfcheck_failed`. "
  "`--dry-run` prints the plan, including which entries would be reused, as JSON; `--only E-NN` runs one entry and "
  "its dependencies.",
  ["governance.r6_pipeline_plan", "governance.r6_pipeline_order", "governance.r6_pipeline_not_run",
   "governance.r6_pipeline_reuse"],
  "The registry lists every entry of docs/round6/experiments-r6.md exactly once (checked against the entry list); a "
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
    "Not in the registry at all: every Round 6 entry is offline (mock and record/replay arms), so the pipeline "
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
  "Script-only: registry JSON plus a stdlib orchestrator that builds a DAG, calls `scripts/r6/run_experiment.py` "
  "(R6-002) per entry and collects its manifest and result. " + PYONLY)

F(77, "Crash-resumable pipeline journal", "M", [R + "076"], "T16", "build", "offline", ["C20-R4"], [],
  ["scripts/r6/pipeline/journal.py", "tests/r6/pipeline/resume/"],
  "An append-only stage journal (JSON lines, one record per stage start and completion, each with the sha256 of the "
  "stage's inputs and outputs and a per-record checksum) plus atomic output writes (temporary file, flush, rename). "
  "`run_all.py --resume <run-dir>` re-verifies every completed stage by its output hashes, reuses only stages whose "
  "inputs and outputs still match, re-runs the first incomplete or mismatching stage and everything downstream, "
  "ignores a torn last journal record (logged as a deviation), and never re-sends a provider request (mock and "
  "replay arms only; an uncertain stage is re-run from its frozen inputs, not resumed mid-call).",
  ["governance.r6_journal_atomic", "governance.r6_journal_resume", "governance.r6_journal_torn_record"],
  "A run killed after any stage resumes to the same outputs as an uninterrupted run on the synthetic registry; a "
  "torn last record and a stage output altered after completion are both detected and that stage re-runs; no "
  "partially written file is ever read as complete; tests named here pass",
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

F(78, "Pipeline self-check", "M", [R + "076", R + "003", R + "047"], "T16", "build", "offline", ["C20-R3", "C20-R1"], [],
  ["scripts/r6/pipeline/selfcheck.py", "tests/r6/pipeline/selfcheck/"],
  "Preflight and postflight checks, run by `run_all.py` and standalone (`python -I scripts/r6/pipeline/selfcheck.py "
  "<run-dir>`): preflight verifies frozen entry hashes, fixture manifest hash (R6-004), pinned binary sha256 and "
  "`midigenesis --version --json` fields (R6-003), and zero outbound connections during a probe run, measured out of "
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
  ["scripts/r6/pipeline/bundle.py", "tests/r6/pipeline/bundle/"],
  "Assemble the run into a canonical bundle: content part (results, manifests without volatile fields, attempt logs, "
  "deviations, rendered tables, lineage, dashboard) and a separate environment part (" + VOLATILE + "). Canonical "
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
  ["scripts/r6/pipeline/cleanroom.py", "tests/r6/pipeline/cleanroom/"],
  "`python -I scripts/r6/pipeline/cleanroom.py --commit <sha> --reference <bundle>`: create a fresh detached git "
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
  ["scripts/r6/paper/lineage.py", "tests/r6/paper/lineage/"],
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
    "docs/round6/evidence-release/lineage/ by the release.")],
  "Script-only. " + PYONLY + " " + PAPER_RO)

F(82, "Results-to-paper table generator", "N", [R + "058", R + "079"], "T17", "build", "offline",
  ["C20-R3", "C13-R4"], [],
  ["scripts/r6/paper/render_tables.py", "docs/round6/evidence-release/table-specs/", "tests/r6/paper/tables/"],
  "Table specs (JSON, one per paper table) name the result files and fields, column headings, precision and rounding "
  "(round half to even with `decimal`), interval style `[lo, hi]`, n and MDE columns and the outcome word. "
  "`render_tables.py` reads only result files from the bundle and the R6-058 registry and writes Markdown fragments "
  "to docs/round6/evidence-release/tables/<table-id>.md, each framed by `<!-- r6:table <id> sha256=<content> "
  "lineage=<id> -->` markers, plus inline-number fragments `<!-- r6:num E-NN/<field> -->value`. Every registered "
  "entry appears in the summary table, including null, contrary, `not_run` and mock-only rows.",
  ["governance.r6_tables_render", "governance.r6_tables_deterministic", "governance.r6_tables_all_outcomes"],
  "Rendering twice gives identical bytes; every number in a fragment equals the result-file value under the spec's "
  "rounding (checked by re-parsing); null and contrary results appear with the same columns as supporting ones; no "
  "file under docs/lab/paper/ is written; tests named here pass",
  ["tests/r6/paper/tables/golden/"],
  "Behaviour: the paper's Round 6 numbers are generated from results, never typed by hand. Basis: " + GTL + "; " +
  KNU + "; " + SAN + " (connect textual statements to underlying results).",
  "Any rendered number differs from its result value under the declared rounding, or an entry is missing from the "
  "summary table.",
  "Synthetic result sets covering support, null, contrary, not_run and mock-only in tests/r6/paper/tables/fixtures/.",
  [("Who puts tables into the manuscript?", "The research lead, by pasting the marked fragments; this feature never "
    "edits docs/lab/paper/."),
   ("Rounding rule?", "Declared per column in the spec; half to even; intervals and estimates share precision; p "
    "values below 0.001 render as `< 0.001`."),
   ("Mock-only results?", "Rendered in a separate column group labelled `mock arm (not a real model)`; never merged "
    "with real-model rows."),
   ("Missing results?", "Rendered as `not run` with the reason; never as zero or blank.")],
  "Script-only renderer. " + PYONLY + " " + PAPER_RO)

F(83, "Manuscript drift check", "N", [R + "082"], "T17", "build", "offline", ["C20-R3"], [],
  ["scripts/r6/paper/drift_check.py", "tests/r6/paper/drift/"],
  "`python -I scripts/r6/paper/drift_check.py --manuscript docs/lab/paper/manuscript.md --tables "
  "docs/round6/evidence-release/tables/` compares every `r6:table` and `r6:num` region in the manuscript with the "
  "freshly rendered fragment (byte compare after LF normalisation) and, inside sections marked `<!-- "
  "r6:results-section -->`, flags any numeral that is not inside a marker as hand-typed. Outcomes `clean` and "
  "`drift` (both exit 0; each drift with line, marker id, manuscript value and rendered value); usage error (exit 2) "
  "and missing fragment (exit 3) are the only non-zero codes. " + EXITS + " Also reports "
  "marker coverage (marked numbers / numbers in results sections) so the research lead sees what is still "
  "hand-typed.",
  ["governance.r6_drift_clean", "governance.r6_drift_planted", "governance.r6_drift_unmarked"],
  "A fixture manuscript with fragments pasted unchanged passes; each planted edit class in the E27 list fails with "
  "the right line and marker; whitespace-only and prose-outside-marker edits pass; tests named here pass",
  ["tests/r6/paper/drift/report-golden.json"],
  "Behaviour: a number in the paper cannot silently drift from its result. Basis: " + NUI + " (automated "
  "consistency checking of reported statistics); " + GTL + ".",
  "A planted number edit inside a marker passes, or an unchanged manuscript fails.",
  "Fixture manuscripts built from a copy of docs/lab/paper/manuscript.md with synthetic fragments in "
  "tests/r6/paper/drift/fixtures/.",
  [("Does the real manuscript have markers yet?", "Not until the research lead adds them; until then the check "
    "reports coverage 0 and passes with a warning, and E27 uses fixture manuscripts."),
   ("Numerals in prose?", "Only inside sections marked as results; years, section numbers and citation numbers "
    "outside them are ignored."),
   ("Run where?", "As a ctest (governance.r6_drift_*) and as a release step; never modifies the manuscript.")],
  "Script-only checker. " + PYONLY + " " + PAPER_RO)

F(84, "Claim-status dashboard", "N", [R + "058"], "T17", "build", "offline", ["C20-R3"], [],
  ["scripts/r6/paper/claim_status.py", "docs/round6/evidence-release/claim-status-rules.md",
   "tests/r6/paper/claim-status/"],
  "Derive, for every reason C##-R# in docs/lab/round6/inventory.md, a status from result files and the experiment "
  "entries' target lists: `supported` (every run entry targeting it reports support), `null`, `contrary` (any "
  "contrary), `mixed` (support and null/contrary), `untested` (no run result; reason given: not_run, needs owner "
  "cap, mock only), plus the instruments (build features with passing tests) that serve it. Writes "
  "dashboard.json and dashboard.md (one row per reason, sorted by claim; counts per status; links to result and "
  "lineage). Rules are written once in claim-status-rules.md and applied mechanically.",
  ["governance.r6_claim_status_rules", "governance.r6_claim_status_all_reasons"],
  "Every inventory reason appears exactly once; each rule is exercised by a synthetic result set (supported, null, "
  "contrary, mixed, untested, mock-only); a mock-only result never yields `supported`; tests named here pass",
  ["tests/r6/paper/claim-status/golden-dashboard.json"],
  "Behaviour: the status of every claim reason is computed from results, so nulls and contrary results cannot be "
  "left out. Basis: " + NOS + "; " + PEN + ".",
  "A reason is missing, or its status disagrees with the rules applied to its results.",
  "Synthetic result sets in tests/r6/paper/claim-status/fixtures/; real reasons from docs/lab/round6/inventory.md "
  "(read-only).",
  [("Which inventory copy?", "docs/lab/round6/inventory.md read-only (or its relocated copy if the plan documents "
    "move); its sha256 is recorded in the dashboard."),
   ("Mock-only evidence?", "Status `untested (mock only)`: a deterministic mock is not a real model."),
   ("Who decides the paper wording?", "The research lead; the dashboard only reports status.")],
  "Script-only. " + PYFILES + " " + PAPER_RO)

F(85, "Outcome-to-claim update proposals", "N", [R + "084"], "T17", "build", "offline", ["C20-R3"], [],
  ["scripts/r6/paper/propose_updates.py", "docs/round6/evidence-release/update-rules.json",
   "tests/r6/paper/proposals/"],
  "Apply each run entry's frozen back-to-the-paper rule (the `if supported / if null / if contrary` text of "
  "docs/round6/experiments-r6.md, compiled once into update-rules.json with the entry hash) to its outcome and the "
  "reasons it targets, and write a proposal set to docs/round6/evidence-release/proposals/: one Markdown file per "
  "claim with the rule applied, the result line, the manuscript paragraphs carrying that claim's `<!-- node: C## -->` "
  "marker, and a unified diff `paper-update.diff` against docs/lab/paper/manuscript.md that (a) replaces stale marked "
  "regions with rendered fragments and (b) inserts the rule's sentence as a clearly labelled PROPOSED line after the "
  "first node paragraph. The diff is never applied; a test asserts docs/lab/paper/ is unchanged after a run.",
  ["governance.r6_proposals_rules", "governance.r6_proposals_diff_applies", "governance.r6_proposals_paper_untouched"],
  "For synthetic outcomes (support, null, contrary per entry) the proposal uses the matching frozen rule text; "
  "`paper-update.diff` applies cleanly with `git apply --check` to the manuscript revision it names; null and contrary "
  "proposals are produced like supporting ones; docs/lab/paper/ has no changes after a run; tests named here pass",
  ["tests/r6/paper/proposals/golden/"],
  "Behaviour: results reach the paper through reviewable proposals made by fixed rules, not by selective editing. "
  "Basis: " + NOS + " (outcome handling fixed before data); " + GTL + ".",
  "A proposal uses a rule other than the one frozen for that outcome, a null or contrary outcome yields no proposal, "
  "or any file under docs/lab/paper/ changes.",
  "Synthetic outcomes and a copy of the manuscript in tests/r6/paper/proposals/fixtures/.",
  [("Auto-commit to the paper?", "Never; the proposals and diff are files for the research lead to accept, edit or "
    "reject."),
   ("Rule source?", "The frozen entry text; compiling it into update-rules.json records each entry's sha256 so a "
    "changed entry is refused."),
   ("Conflicting outcomes on one claim?", "One proposal lists every applicable rule side by side with status "
    "`mixed`; no rule is dropped."),
   ("Diff base?", "The manuscript blob sha recorded in the proposal header; a stale base is reported, not rebased.")],
  "Script-only (difflib for the unified diff). " + PYFILES + " " + PAPER_RO)

F(86, "Citation integrity check in the release", "N", [R + "001"], "T17", "build", "offline", [], [],
  ["scripts/r6/paper/citation_integrity.py", "tests/r6/paper/citations/"],
  "Offline, read-only check of the paper's sources, reusing the research tools' rules: recount counted links per "
  "reason from docs/lab/paper/lit/C##.json and lit/review-*.json with the same counting rule as "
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
  "offline", ["C20-R1", "C20-R4"], ["E26"], ["tests/r6/e26/", "docs/round6/results/E-26/"],
  "Run E26: two complete unattended pipeline runs (main checkout and clean-room worktree at the same commit) plus a "
  "same-build repeat, and a census of every bundle content file",
  ["research.r6_e26"], "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-26/result.md", "docs/round6/results/E-26/census.json"],
  "See E26. Basis: " + LZ + "; " + PEN + ".", "See E26 null rule.",
  "All registered offline entries over " + FIX + ".",
  [("Which entries run?", "Every registered entry with cost class offline, plus mock and record/replay arms; others "
    "appear as `not_run` in both runs and must match as records."),
   ("Volatile fields?", "Frozen list in E26 (" + VOLATILE + "); they live in the environment part and are compared "
    "only descriptively."),
   ("Positive control?", "A test-only planted stage that writes a random token must be reported as the only "
    "mismatch; it is excluded from the release bundle.")],
  "Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E26`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.")

F(88, "E27 drift check sensitivity", "N", [R + "002", R + "083"], "T17", "experiment", "offline", ["C20-R3"],
  ["E27"], ["tests/r6/e27/", "docs/round6/results/E-27/"],
  "Run E27: planted number edits by class and benign edits on fixture manuscripts; recall and false-alarm rate of the "
  "drift check",
  ["research.r6_e27"], "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-27/result.md"], "See E27. Basis: " + NUI + ".", "See E27 null rule.",
  "Fixture manuscripts from a copy of docs/lab/paper/manuscript.md with rendered fragments from a synthetic result "
  "set; edits generated from seed family 20261203 and frozen as files before the run.",
  [("Real manuscript edited?", "No; copies under tests/r6/e27/fixtures/ only."),
   ("Who labels edits?", "Labels come from construction (each planted file records its class and position).")],
  "Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E27`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.")

F(89, "E28 kill-and-resume of the evidence pipeline", "M", [R + "002", R + "077", R + "079"], "T16", "experiment",
  "offline", ["C20-R4"], ["E28"], ["tests/r6/e28/", "docs/round6/results/E-28/"],
  "Run E28: abrupt termination of the orchestrator at sampled journal points, resume, and compare the bundle with an "
  "uninterrupted reference",
  ["research.r6_e28"], "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-28/result.md"], "See E28. Basis: " + SAN + "; " + RZ + ".", "See E28 null rule.",
  "A reduced registry (all offline entries with their smallest frozen unit set) over " + FIX + ".",
  [("Kill method?", "`taskkill /F /T` on the orchestrator process tree (TerminateProcess), not a graceful signal."),
   ("Power loss?", "Not covered (process kill only); stated in the result.")],
  "Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E28`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.")

# ---------------------------------------------------------------- preregistration entries
X(26, "End-to-end autonomous rerun reproducibility",
  "Does a second complete, unattended run of the Round 6 evidence pipeline from a clean checkout and fresh build "
  "reproduce the evidence bundle's content byte for byte?",
  ["C20-R1", "C20-R4", "C20-R3"], [R + "087"],
  "Arms: (A) pipeline run in the main checkout's Release build; (B) clean-room run (R6-080): fresh detached worktree "
  "at the same commit, fresh configure and Release build, fresh run directory. Both arms run with `--rerun-all`, so "
  "no committed result is reused (reuse by manifest hash applies to normal pipeline runs only). Baseline: arm A repeated in the same "
  "build tree (same-build repeat). Positive control: a test-only stage that writes a random token, which must be "
  "the only reported mismatch when enabled (excluded from the release bundle). Volatile fields frozen: " + VOLATILE +
  "; they are kept in the environment part and compared descriptively only.",
  "Census of every content file of the bundle (every registered offline entry and its mock and record/replay arms "
  "over the frozen R6-004 sets). Descriptive census: no inferential test; any single mismatch falsifies; Wilson 95% "
  "interval for the file identity rate.",
  "Content root hash identity A vs B, and file-level identity rate A vs B.",
  "Same-build repeat identity A vs A'; environment differences by field; wall time per stage; count of `not_run` "
  "entries (must be equal across arms); positive-control detection.",
  "Census with Wilson 95% interval for the file identity rate; every mismatch classified by entry, stage and first "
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
  seeds="Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version "
        "and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner. "
        "Mock and record/replay arms only (0 USD); no provider or LM Studio connection; zero outbound connections "
        "checked by the self-check (R6-078).")

X(27, "Drift check sensitivity on planted manuscript edits",
  "Does the manuscript drift check catch hand edits of generated numbers and hand-typed numbers in results sections, "
  "without alarming on benign edits?",
  ["C20-R3"], [R + "088"],
  "Fixture manuscripts: a copy of docs/lab/paper/manuscript.md with rendered fragments (R6-082) from a synthetic "
  "result set pasted into marked results sections. Planted edit classes (labels from construction): digit change, "
  "rounding change beyond the declared precision, interval bound change, sign flip, outcome word change, row swap, "
  "n change, unmarked hand-typed number added to a results section. Negatives: whitespace change, line reflow, prose "
  "edit outside markers, re-paste of an identical fragment. Baseline: no check (current practice: every planted "
  "edit goes undetected by construction). Ablation: check without the unmarked-number scan.",
  "8 planted classes x 40 seeded positions = 320 positives; 4 benign classes x 40 = 160 negatives; one edit per "
  "fixture file. Wilson half-width about 0.09 at a recall of 0.9 per class with n = 40; about 0.03 at a false-alarm "
  "rate near 0.01 with n = 160.",
  "Recall of planted edits inside marked regions (classes 1-7 pooled), with Wilson 95% interval.",
  "Recall per class; recall on the unmarked-number class with and without the scan (ablation); false-alarm rate on "
  "benign edits; correctness of the reported line and marker id.",
  "Wilson 95% intervals per class and pooled; Holm across the 8 per-class comparisons to the 0.9 target; the "
  "ablation difference reported with an exact McNemar test on the paired unmarked-number fixtures.",
  "Fixed set; no early stop.", "offline",
  "Any planted edit inside a marked region is missed (census rule for classes 1-7), recall on unmarked hand-typed "
  "numbers is below 0.9, or the false-alarm Wilson upper bound exceeds 0.05.",
  "The paper may say its generated tables are checked against results and that the check caught all planted edits "
  "inside generated regions, with the measured rate for hand-typed numbers.",
  "Rates reported with their intervals; the paper says generated numbers are checked and hand-typed numbers are "
  "checked only at the measured rate.",
  "Missed classes are named; the release blocks the generated tables for every number of a missed class and lists "
  "those numbers as unverified (no hand step); the paper says so.",
  seeds="Edit positions drawn with seed family 20261203 and frozen as files with a sha256 manifest before the run; "
        "scripts pinned by sha256; entry hash checked by the R6-002 runner; no binaries other than Python are "
        "involved.")

X(28, "Kill-and-resume of the evidence pipeline",
  "Does a pipeline run that is abruptly terminated and then resumed produce the same bundle content as an "
  "uninterrupted run?",
  ["C20-R4"], [R + "089"],
  "Reference: one uninterrupted run of a reduced registry. Arm: for each kill point, start a fresh run, terminate "
  "the orchestrator process tree with `taskkill /F /T` when the journal reaches the sampled record, then `run_all.py "
  "--resume`. Kill points sampled uniformly over journal records (stage start, stage completion, during an atomic "
  "write before rename, during bundling). Ablation (test-only flag): resume without output-hash re-verification, "
  "with a planted altered output, to show the verification is what prevents silent reuse. Process kill only; power "
  "loss is not covered.",
  "60 kill points (seed family 20261203); census; Wilson 95% half-width about 0.06 if all 60 match.",
  "Fraction of resumed runs whose content root hash equals the reference.",
  "Stages re-executed per resume; journal torn-record detections; ablation outcome (altered output reused or not); "
  "extra wall time.",
  "Census with Wilson 95% interval; every mismatch classified by kill position and stage; ablation reported "
  "descriptively.",
  "Stop after all 60 kill points; no early stop.", "offline",
  "Any resumed run's content root differs from the reference, or a planted altered output is reused when "
  "verification is on.",
  "The paper may say the evidence pipeline resumed to identical content after all tested process kills (with "
  "interval; process kill, not power loss).",
  "Not applicable for a census; incomplete sets are reported as incomplete.",
  "The failing kill positions are named and the paper says the pipeline must be rerun from scratch after a crash.")

# ---------------------------------------------------------------- release
# R6-090 must depend on every experiment feature of the round and on the pipeline (review finding 7).
# build_proposal.py (finalize_release) adds every experiment feature centrally; the pipeline tools are listed here.
_rel_preds = [R + "076", R + "078", R + "080", R + "081", R + "083", R + "085", R + "086"]

F(90, "Round 6 evidence release", "M", _rel_preds, "T16", "build",
  "offline", ["C20-R3", "C20-R4"], [],
  ["scripts/r6/pipeline/release.py", "docs/round6/evidence-release/README.md",
   "docs/round6/evidence-release/release-manifest.json"],
  "The Round 6 deliverable: `python -I scripts/r6/pipeline/release.py` runs the full pipeline (R6-076) unattended, "
  "the self-check (R6-078), the bundle (R6-079), lineage (R6-081), table rendering (R6-082), the drift check against "
  "the current manuscript (R6-083), the dashboard (R6-084), update proposals (R6-085) and the citation check "
  "(R6-086), and writes docs/round6/evidence-release/: release-manifest.json (source commit, content root hash, "
  "environment root, entry list with outcome or not_run reason and whether the result was reused by manifest match "
  "or re-run, E26/E27/E28 outcomes, self-check and drift summaries), tables/, lineage/, dashboard.md, proposals/ and "
  "README.md (how to re-execute and verify, what is not covered: paid and live-local arms, second machine, power "
  "loss, listening). It depends on every experiment feature of the round, so it runs only after each entry has a "
  "committed result; it consumes those result files when their manifest hashes (entry, fixtures, binaries, seeds) "
  "match the current build and re-runs an entry only on a mismatch, so no result is computed twice. The bundle "
  "archive stays under out/ and its content root hash is recorded in the manifest. " + EXITS,
  ["governance.r6_release_complete", "governance.r6_release_verify", "governance.r6_release_reuse"],
  "The release manifest lists every registered entry with a result or a `not_run` reason and marks each as reused or "
  "re-run with the matched or mismatching hashes, the content root hash verifies against the bundle, the self-check "
  "passes, the drift check result and marker coverage are reported, E26, E27 and E28 results are present whatever "
  "their outcome, and docs/lab/paper/ is unchanged; paper integration is not part of the pass: drift, dashboard "
  "status and update proposals are reported findings for the research lead, never a release failure and never "
  "applied; tests named here pass",
  ["docs/round6/evidence-release/release-manifest.json", "docs/round6/evidence-release/dashboard.md",
   ".autonomy/evidence/<MG>/release-selfcheck.json"],
  "Behaviour: one command produces the Round 6 evidence release with every claim reason's status, generated tables "
  "and verifiable hashes, without a human step. Basis: " + PEN + "; " + SAN + "; " + STO + ".",
  "A registered entry is missing from the release, a hash does not verify, a result is reused without a full "
  "manifest match, or the release claims a status the dashboard rules do not give.",
  "Everything produced by the pipeline and the committed experiment results; no new fixtures.",
  [("Publish or tag?", "No: the release is committed files and a local bundle; tags, GitHub releases and uploads "
    "need separate owner authorisation."),
   ("Drift found on release?", "Reported in the manifest and proposals; the release still completes, because "
    "fixing the paper is the research lead's step and is not part of this feature's pass."),
   ("Re-run cost?", "Offline only; reused results cost nothing, mismatching entries are re-run; the full rerun plus "
    "one clean-room rebuild is measured in E26; no provider budget."),
   ("Predecessors?", "Generated from the feature table: the pipeline tools above plus every experiment feature, so "
    "the release cannot run before any entry has its result."),
   ("Relation to the round integration feature?", "Integration reconciles the ledger and depends on this release; "
    "this feature produces the evidence integration cites.")],
  "Script-only release driver over the M and N tools. " + PYONLY + " " + PAPER_RO)
