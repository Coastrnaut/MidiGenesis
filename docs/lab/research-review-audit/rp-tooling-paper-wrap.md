# Tool and paper leftovers: nine research items (2026-12-22)

Items RP-424, RP-462, RP-486, RP-490, RP-491, RP-702, RP-708, RP-725 and RP-762 of `docs/lab/paper/ledger.json`.
Product code and engineering ids were read on origin/main at b05065ef58. Nothing was built, no product program ran and no
model was called. "Pass" and "pending" are the states in engineering's ledger, not results of this page.

| Item | Verdict | What is left |
|---|---|---|
| RP-424 test harness equals the product | not met, engineering | five pending ids and one new task (E2 below) |
| RP-462 release check of citations and numbers | check written and run; two real gaps | two source records (literature work) |
| RP-486 manuscript fixes | mostly met | one sentence for the lead; three points not settled |
| RP-490 fixtures for tools and schemas | partly met | one engineering defect (E1 below); three points not tested |
| RP-491 report tables and grades | met by a new check | nothing |
| RP-702 small tool leftovers | partly met | two pending ids; the cost of flushing to disk was never measured |
| RP-708 song index complete | met | nothing |
| RP-725 validity checks | mostly met | the time limit on real songs, two pending ids |
| RP-762 inventory spot check | met | nothing |

## RP-424

The repair count is still a constant (`include/midigenesis/orchestration/llm_song_plan.h:64`, one repair turn).
Existing ids cover most points:

- Pending: repair count MG-1775; tool-turn and output limits and tools off MG-2675; tempo from the brief MG-1728; order of
  arms MG-1816; reused seed label refused MG-2093 and MG-2158; local model with a custom prompt MG-1940.
- Pass: full diagnostics in the repair turn MG-1964; diagnostics per turn MG-1255; whole-song inputs MG-1133; no default
  tempo or metre sent to the planner MG-1288. `midigenesis generate` has `--duration`, `--meter` and `--tempo`.

A keyword search found no id for a pinned settings file or for a run that states where it differs from the product: task E2.

## RP-462

New option: `python -I docs/lab/paper/tools/build_sources.py --check-release --pdf-dir <folder>`. It recounts works and
links against SOURCES.md, hashes the cached copies, and resolves the bibliography keys and the DOIs and arXiv ids printed
in the three papers. It takes about 3 s. It found faults planted in a copy: a wrong count, an unknown key, an
unknown DOI and an altered PDF.

Result on 2026-12-22: 693 works, 501 links and 534 contrary entries agree with SOURCES.md; 626 of 626 cached copies have the
recorded hash. **It ends with exit 1, because two works have no source record**: `Li2024music` (arXiv 2406.15885) and
`Zhang2023loop` (arXiv 2310.12404), both cited in `mgchart-manuscript.md` (lines 1126 and 1204). They need a record
or must leave the text. Two other identifiers are named exceptions in the script, each with its reason.

SOURCES.md's "Audit scope" sentence still says 540 contrary entries, against 534 in its summary; that number is typed into
`build_sources.py`. Not changed, because it may describe the day of the audit.

If engineering retires these scripts (MG-1116, pending), `--check-release` and `bibliography-extra.bib` must move too.

## RP-486

**Sentence to change**, `docs/lab/paper/manuscript.md:2270-2271`. The outcome is printed above this paragraph.

- Old: "The Linux step has been completed and reviewed; its outcome is below."
- New: "The Linux step has been completed and reviewed; its outcome is above."

Optional, in the unused draft `docs/lab/paper/v2/sections-5-7-draft.md:19`:

- Old: "Independent reproduction with `python -I scripts/experiments/evidence.py reproduce` on a build"
- New: "Reproduction with `mg_evidence reproduce --build-dir <build folder>` on a build"

Done here: `integrate.py` was rerun and its outputs agree with the records. The outline prints search records as sentences. A
rebuild used to delete 13 hand-written bibliography entries; they now live in `bibliography-extra.bib`. The "at least ten reasons" wording is no longer in the papers.

The regrade worksheet has a grade for only the 15 reasons that the experiments do not touch. The other 65 are empty, and
`technical-report.md:1753` records that no grade rises.

Not settled: whether each row of `rev17-findings.csv` has a disposition; whether the red team with four separate readers
was held on the filled results (no record of it was found); and the first-person account of practice. No paper has that
account, and no recorded composer session was found to support one, so the proposal is to reject it. The lead decides.
Whether every rule in the songwriter guide links its evidence was not checked rule by rule either.

## RP-490

Each fixture was a small made-up input. The schemas were tested with a short evaluator written for the keywords they use,
not with a standard library, which is not installed here.

| Finding | Fixture result |
|---|---|
| Two sources share an id | Confirmed. Splitting into files keeps only the second, and the check afterwards is silent. The check before splitting reports it. Run the check first. |
| Same ids, altered field | Confirmed. Comparing ids calls the two registers equal; comparing content does not. |
| Four-digit feature id | Confirmed. `MG-1000.json` is refused as a bad file name. |
| Feature names an absent source | Confirmed. No message. |
| Bundle schema | Confirmed defect on main, task E1. |
| Transcript schema | Already fixed on main. The older copy in `docs/cli/schema/` on this branch is not valid JSON. |
| Envelope says ok beside a failed verdict | True and intended: the command worked, the verdict is in the result. The schema also accepts ok without a result. |
| Claim table changed after assembly | By reading: `tools/evidence/release.cpp` recomputes it and reports `claim_status_mismatch`. |
| Withheld values in a comparison report | By reading: `tests/evidence/equiv/compare.cmake:225` tests it. |

The first four concern tools for a move of the source register that is finished, so no change is proposed. Not tested, because they
need a product run: consent on a copied song against a song made twice from one seed (the design text says a copy carries
no consent); whether diff and trace answer how an edit changed a song; and altered registry rows.

## RP-491

New script `docs/lab/paper/tools/check_tables.py`: every table row must have as many cells as its header, and a grade in
the regrade worksheet needs an outcome or a note that the experiments do not move it. The `grade_if_...` columns stay plans.
Result: 0 problems in 59 files of `docs/lab/paper` and its `v2` folder. It skips `decision-rules.md` and `deviation-log.md`,
which are not edited. An earlier wider scan showed two split rows in the deviation log.

One split row was repaired: `v2/placeholders.md:498`. One known wrong row stays in an old engineering report:
`eng-support/bug-audit/verification.md:74` shows "other / yes" for W3-01, because a bar inside a cell split the source row.

## RP-702

- Done on main: hashing of files and lanes (`tools/evidence/hash_commands.cpp:11`); metrics for many songs MG-3703;
  portable error function MG-898; named method of the paired test MG-909; Visual Studio 2022 and Ninja presets
  (`CMakePresets.json:44-54`); source register checks MG-854 and MG-3535.
- `export.io` needs no change. Only the studio's export window can raise it, and `src/shell/recovery.cpp:107` handles it.
- Pending: keeping songs MG-1759; register field checks MG-3446.
- The cost of flushing to disk has no measurement and no id. MG-2460 (pending) is about failed flushes. Proposal: close
  it as low value unless saving is found to be slow.

## RP-708

Met by MidiGenesis-out commit e7b6e01a78 (MG-3456, pass). Recount: 12 folders, 33,325 rows, each committed `.mid` file has
exactly one row and no row lacks its file. Up to 150 files per folder, chosen with a fixed seed, were hashed and all agreed.
The rest were not hashed.

## RP-725

- Sealed records and the root folder at the freeze commit: MG-2084 and MG-1743, both pass.
- The specification curve covers 8 of 17 main measures; `docs/lab/paper/experiments.md:490` says so.
- E44 has its analysis-only rerun (`docs/lab/paper/v2/deviation-log.md:192`).
- Open: `studio validity metamorphic` has a time limit (MG-3066, pass), but the limits for `studio analyze` (MG-1842) and
  for each analysis step under load (MG-1755) are pending.

## RP-762

Fifty rows of `docs/lab/process/cleanup-2026-12/lab-inventory.csv` were drawn with seed 762 from the 2,655 rows whose
paths may be opened (6 rows were left out). They were compared with commit 9b6750ccc1, which last rewrote the file.

- Path and content hash: 50 of 50 agree.
- Bytes: 23 agree directly. The other 27 are larger by exactly one byte per line, the size with Windows line ends.
- Owner: 50 of 50 follow the rule seen in the file, engineering for `docs/lab/engineering/` and research for the rest.

Over all 2,655 rows, 38 have another hash at that commit. A later check traced 34 of them: each holds
the hash of an older committed version, so the inventory was only out of date. The other 4 sit under closed paths and were not opened.
The inventory describes 2026-12-07 and is not a list of today's files.

## Tasks for engineering

**E1. The bundle schema refuses every valid manifest.** In `tools/evidence/record-schemas.json`, the entry
`evidence-bundle.schema.json` asks that exactly one of six shapes match. The last shape, `lineage_query`, is any object. A
correct write, verify or lineage-check record therefore matches two shapes and is refused, while `{"hello": 1}` is
accepted. Give `lineage_query` its real required fields. Acceptance: a test takes one real output of each of the six
commands and each matches exactly one shape; `{"hello": 1}` and a write record without `content_root` match none. No
existing id was found.

**E2. Settings file for a run, and a stated difference from the product.** After MG-1775 and MG-2675 exist, let
a song run read its settings (model, effort, repair turns, turn and token limits, tools on or off) from one file named with its
sha256, and write into the run record each setting that differs from the studio's default. Acceptance: with a file
that holds the defaults, the outgoing request in a no-send test is byte-identical to the product's and the list of
differences is empty; changing one setting lists exactly that one; a file whose hash differs is refused before any send. No existing id was found.
