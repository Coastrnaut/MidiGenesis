# b55: T6 C16 / XC-04 dry merge of research/paper with origin/main (2026-12-10)

Dry pass only. The merge ran with `--no-commit --no-ff` in a throwaway detached worktree under the session scratchpad.
It was aborted and the worktree was removed and pruned. The research-paper worktree, its branch and its index were not
touched. Nothing was built, tested, committed or pushed, and no holdout path was opened or listed.

## Inputs

| Item | Value |
|---|---|
| research/paper (merged side) | `bd650a915` (b5 listening packet spec Revision 2). The task snapshot was `c46cdb8d6`. The branch moved during the pass. |
| origin/main (fetched 2026-12-10) | `1c5fcbf2a` |
| merge base | `74914b0cf` |
| ahead / behind | research/paper 381 commits ahead of main, 16 behind |
| commits after the pass | `7388ec987`, `4fd7d28ac`, `d18586c67` (rulings 55, 52 relay, 56). They touch only `docs/lab/research-review-audit/` (rulings file, `agents-1210b/t2-result/`), so they do not change any result below. |

## Result

| Check | Result |
|---|---|
| Conflicts | **None.** One file needed an automatic text merge: `CLAUDE.md`, which merged cleanly ("Automatic merge went well"). |
| Merged tree vs main | 313 paths differ (250 added, 63 modified, 0 deleted). All are under `docs/lab/` except `CLAUDE.md`. |
| Frozen/registered files differ from main | **None.** These are byte-equal to main after the merge (`git diff --quiet` rc 0): `scripts/experiments/frozen.json`, `multiplicity_registry.json`, `docs/lab/round6/experiments-r6.md`, `docs/lab/engineering/rounds/round6/claim-table-rules.md`, `docs/lab/paper/v2/decision-rules.md`, `docs/lab/paper/deviations.md`, `docs/lab/paper/v2/deviation-log.md`, `docs/lab/round6/prompts.md`, any `preregistration.json`, all of `scripts/`, `tools/`, `specs/` (which covers the spec amendments 001-004), and every tracked `*frozen.json` and the paths those files name. |
| Registration paths (`tools/ledger/repath.cpp`: fixed list plus registration words) | None touched. |
| Deviation items | `deviations.md` has items 1-46 and is byte-equal to main. No new item came from main. |
| PDFs committed by the merge | **None.** The merged tree has 0 tracked `.pdf` files under `docs/lab`. No binaries, MIDI or `out/` paths. |
| Total size of the changed files | about 18 MB. The largest are `docs/lab/paper/sources.json` (about 1.8 MB) and `evidence-register.json` (about 1.4 MB). |

Note on amendments 001-004: the only amendments numbered 003/004 are under `specs/*/amendments/` (unchanged) and
`docs/lab/research-review-audit/study400-funding-triggers-amendment-00{3,4}*.md` (research files that are new in the
audit folder, not registered). If "amendments 001-004" means a different set, name the paths and this check can be
re-run.

## Files outside docs/lab/research-review-audit and docs/lab/paper

| Status | Path | Note |
|---|---|---|
| M | `CLAUDE.md` | One line in the research-lead section ("Steering through the PM") now records the owner's 12-09 "resume full working with 6 to 8 agents". Research owns this section, so the edit is allowed. Two rules apply: it should reach main as its own small commit touching only CLAUDE.md, and the new line is about 190 characters, beyond the file's ~120-column wrap. |
| M | `docs/lab/research-review.md` | +3/-3 lines. |
| A | `docs/lab/round7/baseline-readiness-note.md` | New (161 lines). Cert B baseline-readiness note. |
| A | `docs/lab/round7/certificate-b-checklist-2026-12-09.md` | New (108 lines). |
| M | `docs/lab/round7/run-readiness-matrix-2026-12-08.md` | +25 lines. |
| M | `docs/lab/songwriter-guide.md` | 114 lines changed. |

Added files outside the two research folders: **2**, both in `docs/lab/round7/`. They are research verdict records
(cert B and the readiness note), and that folder is research-owned.

## docs/lab file count vs the owner's <40-docs target

| Tree | All files under docs/lab | .md | research-review-audit | paper | PDFs |
|---|---|---|---|---|---|
| origin/main `1c5fcbf2a` | 2764 | 934 | 31 | 555 | 0 |
| merged | 3014 | 1167 | 272 | 562 | 0 |

The merge adds 250 files (+233 `.md`), and 241 of them are in `research-review-audit/`. Both trees are far above the
target of under 40 docs. That target belongs to the Round 8 documentation reduction ("delete, not archive"). This merge
does not meet it and does not claim to. In the merged tree, the largest folders under docs/lab are engineering (1837),
paper (562), research-review-audit (272), reference (67) and round6 (56).

## Proposed resolutions

1. Conflicts: none to resolve. The real XC-04 (b21 section 3.1) can run as written. Redo `git merge-tree --write-tree
   --name-only research/paper main` at T6, because main has 16 commits not yet on the branch and will keep moving.
2. CLAUDE.md: before the real merge, check whether main has changed the "Steering through the PM" line. If both sides
   change it, keep research's wording (research owns the section) and keep anything main added. Wrap the line at about
   120 columns in a CLAUDE.md-only commit.
3. <40 target: do not delete anything during XC-04. Give the PM/Round 8 docs lane the folder counts: the
   `research-review-audit/agents-1210b` working notes (about 240 files) are the obvious candidates to fold into a few
   records after T6. Deleting them before X06 would remove cited T6 evidence.
4. XC-05 still has to run after the real merge, on a current Release tree and through the test token (b21 section 3.2).
   No `governance.*` or `docs.*` input outside docs/lab changed in this merge, so no CMake re-configure is expected.
