# Count record 1: documentation count and dispositions (MG-1099 pilot, applied to nothing)

- Commit: 597bcf91886d61584134c2e1132257e5e3b81704 (`origin/round8/integ` when the pilot started, 2026-12-10)
- Rule: [contracts/counting-rule.md](contracts/counting-rule.md) version 1
- Procedure: [quickstart.md](quickstart.md) (git objects only; no working-tree walk; nothing under `out/` read)
- Lists: [disposition-list.tsv](disposition-list.tsv) (3,443 rows), [spec-folders.tsv](spec-folders.tsv) (1,143 rows)
- TSV sha256 (LF bytes as committed): section 7; quickstart steps 1-3 reproduce both files byte for byte (checked 2026-12-10)

**Nothing in this record has been applied.** No document was deleted, moved, renamed, retired or edited. Every
"merge" or "retire" below is a proposal; it can be applied only after X06, after its readers are migrated, in a small
wave, with the owner's approval for that path. Spec folders additionally need the Q6 amendment and signed waves.
Registration and deviation files, frozen records, pinned documents, gated specs, the paper and `docs/lab/pdf` are
keep untouched in every case.

## 1. Headline

| Measure | Files |
|---|---:|
| **Owner rule (2026-12-09, "Also count tool READMEs")** | **2,898** |
| Spec-inclusive master-plan union (adds 10,638 spec files) | 13,536 |
| Out of count (in scope, excluded by rule) | 545 |
| Unknown (R99) | 0 (count complete) |
| Cap | 39 |

Out of count: 507 test inputs under `tests/`, 4 CI and tool data files, 8 test inputs carrying registration names
(also keep untouched), 26 `.claude`/`.specify` tool-config files.

## 2. Owner-rule count by area and by class

| Area | Files |
|---|---:|
| `docs/lab/engineering/` | 1,842 |
| rest of `docs/lab/` | 927 |
| public `docs/` (outside `docs/lab`) | 76 |
| test READMEs (`README*`, `SOURCE*` under `tests/`) | 45 |
| root (`README.md`, `CONTRIBUTING.md`, `CLAUDE.md`, `LICENSE`), constitution, `scripts/` and `examples/` READMEs | 8 |
| **Total** | **2,898** |

| Rule and class | Disposition | Files |
|---|---|---:|
| R03 registration | keep untouched | 8 |
| R04 frozen record | keep untouched | 25 |
| R05 paper | keep untouched | 553 |
| R06 legal | keep untouched | 5 |
| R08 record evidence (ledger-cited) | keep untouched | 122 |
| R09 pinned RC1 run input | keep untouched | 58 |
| R10 governance | keep | 4 |
| R11 steering (`steer.md`) | keep | 1 |
| R12 test prose | keep | 45 |
| R14 tool prose | keep | 3 |
| R15 generated | generated | 164 |
| R16 machine-read (live reader) | keep | 1,491 |
| R17a config / R17b plan-cited | keep | 1 / 25 |
| R18 public data / public reference | keep / merge into MG-1100 reference | 5 / 2 |
| R19 closed-round history | retire | 274 |
| R20 Round 8 planning notes (the plan and master plan are ledger-cited, R08) | merge into MG-1100 engineering guide | 3 |
| R21 Round 6 evidence | retire | 1 |
| R22 engineering guide / record | merge into MG-1100 engineering guide / retire | 1 / 10 |
| R23 agent runbooks / steering history | merge into CLAUDE.md / retire | 5 / 4 |
| R25 lab reference | merge into MG-1100 reference | 9 |
| R26 composer guidance / lab README | merge into MG-1100 composer guide / research guide | 18 / 1 |
| R27 research history | retire (research to confirm) | 60 |

By disposition: keep untouched 771, keep 1,575, generated 164, merge 39 (CLAUDE.md 5, MG-1100 composer guide 18,
reference 11, engineering guide 4, research guide 1), retire 349.

By owner: engineering 1,963; research 632 protected plus 295 proposals for research to confirm; owner 7; PM 1.

## 3. Steer 11.10 Q7 measures

- No canonical manual tree exists yet, so "standalone maintained prose outside the manual" equals all in-count
  prose-like files: **1,012** (`.md`, `.markdown`, `.rst`, `.adoc`, `.txt`, licence names).
- Of these, 249 are protected and 164 carry a generated marker; 599 are ordinary maintained prose.
- Total tracked files at the commit: see `git ls-tree -r` (the in-scope set is 14,081 paths).
- Spec folders: 1,143 (931 gated pass, 152 research `rp-*`, 57 pending, 3 blocked), 10,638 files.

## 4. Navigation and steering duplicate groups (R8F43-AC06)

| Group | Paths | Proposed canonical | History kept | Loss blocker |
|---|---|---|---|---|
| Role runbooks | `docs/lab/agents/{README,build-engineer,engineering-lead,project-manager,research-lead}.md` | CLAUDE.md role sections | git history; CLAUDE.md cites the commit | none found; the research-lead runbook carries research rules that CLAUDE.md's research section must absorb first |
| Repository navigation | `README.md`, `docs/README.md`, `docs/lab/README.md`, `docs/lab/reference/README.md` (generated) | `README.md` (first-song entry) plus the MG-1100 research guide for lab navigation | git history | `docs/lab/reference/README.md` is generated; its generator must stop first |
| Steering and plans | `docs/lab/engineering/steer.md`, `round8-master-plan.md`, `round8-plan.md`, `autocreator.md`, `rounds/post-experiments-sweep.md` | `steer.md` until X06, then CLAUDE.md (operative rules) and the ledger (scope) | git history; the ledger's records | `round8-plan.md`, `round8-master-plan.md` and `autocreator.md` are ledger-cited (R08, keep untouched); `post-experiments-sweep.md` retires only after the sweep closes |
| Spec Kit process | `docs/lab/process/speckit.md` (live reader), CLAUDE.md "Spec Kit" section | CLAUDE.md | git history | reader must move first |
| Earlier documentation inventories | `docs/lab/process/cleanup-2026-12/docs-inventory.md`, `docs/lab/process/documentation-modernization.md`, research's `doc-count-40.md` and MAP (research/paper) | this count record (engineering rows) and research's MAP (research rows) | git history | none |

## 5. Projection and the gap to 39 (unapplied)

| Step (each would need X06 and per-path owner approval) | Owner-rule files |
|---|---:|
| Now | 2,898 |
| P0: apply every proposed disposition (349 retired, 39 merged into 4 new MG-1100 documents plus CLAUDE.md) | about 2,514 |
| P1: P0 plus relocating the 1,350 non-prose "keep" machine resources (register JSON, schemas, songs, data) out of `docs/` after reader migration | about 1,164 |
| Left in P1: 771 protected, 225 kept prose with readers or roles, 164 generated, 4 new MG-1100 documents | |
| **Gap to 39 after P1** | **about 1,125** |

The cap is not reachable from this pilot's dispositions. Owner decisions that would close the gap (none taken here):

1. **Protected files and the count.** 771 protected files count under the owner rule (553 paper, 122 ledger-cited,
   58 pinned run inputs, 25 frozen records, 8 registration, 5 legal). Either they are counted and moved out of
   `docs/` by an amendment after X06, or the rule reports them as a separate protected count (steer 11.10 Q7 already
   asks for protected counts to be reported separately).
2. **The paper.** The PM steer keeps all 553 paper files untouched; research's owner-approved decision packet
   (research/paper) merges them into 11 topic files plus 8 read-only records. The two must be reconciled before any
   paper row changes; the owner decides, through the PM, with research's view.
3. **Generated files.** 164 generated files count until their generators write outside `docs/` (master plan: no
   generated-file loophole).
4. **Kept prose with readers.** 171 prose files are read by code or tests; each needs its reader moved (MG-1018 and
   the other F02 work) before it can merge or retire.
5. **Test READMEs.** 45 count under the owner rule; the owner's option 2 folds them into one testing volume (MG-1100).

Research's packet case (34 planned, about 32 landed) assumes all five are resolved in favour of the cut.

## 6. Paths cited but not tracked at the commit

17 paths named by the Round 8 plan files or `steer.md` are not tracked at 597bcf918 (research and backlog files on
`research/paper` and `chore/r8-living-backlog`, for example `docs/lab/research-review-audit/rev10-round8-handoff.md`
and `docs/lab/engineering/backlog.md`). They add to the count when merged and need rows in the next record.

## 7. Integrity

- `disposition-list.tsv` sha256 (LF, as committed): ca5f7451cac0abac24e0ecd945a0b86817cc5599904fb5e96c144b3005b463f5
- `spec-folders.tsv` sha256 (LF, as committed): 064335207c2aca8b122594ba5d09c3246697234e7ca5d6880b647ed90db9a5ab
- Invariants I1-I6 of the contract hold for version 1 (I4: 0 unknown).
