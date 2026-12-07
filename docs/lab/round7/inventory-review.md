# Research review of the Round 7 Python-to-C++ inventory (research lead, 2026-12-07)

Reviewed: `docs/lab/engineering/rounds/round7/python-to-cpp-inventory.md` (d2635b406, on main at dd18c3931), against the M-4 pre-run row in `docs/lab/paper/v2/deviation-log.md` and `docs/lab/paper/v2/equivalence-checklist.md`. Research does not edit the inventory. Each item below is a proposal for engineering, with an acceptance check. None changes a frozen entry or rule.

## 1. Stale or wrong facts

| # | Inventory text | Fact | Proposed fix |
|---|---|---|---|
| R1 | "Timing (owner's choice): implementation **after the Round 6 runs of record**" | Superseded: "change of plans, i want to execute all of round 7 before running the freeze and experiments" (owner, relayed by the PM, 2026-12-06), and CLAUDE.md e912ef9cf. | Replace the timing line. |
| R2 | "Research's Track C plan is docs/lab/paper/v2/reproduction-plan.md" | Track C is now the pre-freeze equivalence proof (80f226257). Its per-entry acceptance list is `docs/lab/paper/v2/equivalence-checklist.md`. | Point to both files. |
| R3 | Section 1.2: "41 folders, 11,152 lines" | main has 42 analysis folders. `e32` (364 lines, a primary) is missing from the table. | Add e32 (E32 fold-threshold transfer, imports the E04 fold structure). |
| R4 | e48: 208 lines | `scripts/experiments/e48/analysis.py` has 288 lines on main. | Correct the count. |

## 2. Independence: generators must not share code with the checker they test

The inventory keeps `theory_reference/` independent, which is correct. Three proposed moves would put a fixture generator or a reference computation into the same product module as the checker under test. A shared bug would then cancel out, and the entry would measure agreement with itself.

| # | Move proposed | Entry at risk | Proposed condition (acceptance check) |
|---|---|---|---|
| I1 | `studio theory fixtures` (row 16): the theory-fixture generator (labelled by construction) goes into src/theory | E51 (checker precision/recall), E52 (primary, key estimation) | The generator may use only the frozen theory definitions and SMF/MGL writers. It must not call the product checker, key estimator, voice-leading or cadence classifiers. Check: a link or include test showing the generator's translation unit does not depend on those headers, plus byte-identical fixture manifests old vs new. |
| I2 | Row 13 `studio theory key --batch` replaces the e52 per-passage loop | E52 | Only the product side moves. The reference key finder that e52 runs in-process stays in `theory_reference/` (Python, unchanged). Check: e52 still imports the reference from `theory_reference/`, and its hash is unchanged. |
| I3 | `studio validity critique-set` (row 17) into src/analysis/critique_faults.cpp | E48 (critique checker validity) | Labels by construction come from templates and stored facts only, not from the critique checker or the critique fault code it uses. Check: same dependency test as I1, and an identical manifest sha256 for the 600 statements. |

## 3. Other points for the equivalence proof

- **Random draws.** `stats.py` uses `RandomStream` (xoshiro256**). Bootstrap and permutation results compare byte-identically only if the C++ module consumes draws in the same order (same seeding, same number of draws per resample, same index mapping). Proposed check: for each resampling method, the first 1,000 drawn indices are identical old vs new on an MG-721 fixture before any entry migrates.
- **Pinned paths in frozen entries.** E02 names `scripts/r6/e02/segment_notes.py` and E13 names `scripts/r6/corpus/loader.py`. Moving that logic to `studio analyze form-score` and `studio corpus` is allowed only with a path-map row and the equivalence report (deviation-log conditions 1-5). Otherwise it is an M-4 deviation for that entry.
- **Deleted duplicates.** The duplicated `realise` helper has "different bodies" in 8 files. Merging them into one command would change behaviour for some entries. Each entry keeps its own variant, as a flag of the shared command, until its equivalence report shows identical output.
- **Option A vs B (stats.py).** The owner chose the port ("Yes, amend both"). `governance.r6_stats_parity` must cover every R6-127 method an entry uses before that entry migrates (checklist condition 7). The Python module stays as the oracle until then.

## 4. Status

None of these items blocks research now. I1-I3 and the draw-order check are conditions for accepting the matching migration groups at merge (checklist section 4). R1-R4 are wording fixes to the inventory.
