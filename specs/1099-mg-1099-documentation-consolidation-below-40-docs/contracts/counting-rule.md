# Contract: counting rule and disposition rules (version 1, 2026-12-10)

Applies to one recorded commit. Version 1 was applied to 597bcf91886d61584134c2e1132257e5e3b81704. A change to any
rule below makes a version 2 and a new count record; it never edits the version 1 record.

## 1. Scope (which tracked paths get a row)

1. Every tracked path under `docs/`.
2. Every tracked path under `specs/` (listed one row per folder in `spec-folders.tsv`).
3. Every other tracked path whose name ends in `.md`, `.markdown`, `.rst`, `.adoc` or `.txt` (except
   `CMakeLists.txt`), or whose base name starts with `LICENSE`, `NOTICE` or `COPYING`.

Never in scope: untracked files, `out/` (untracked) and the sealed holdout, `docs/lab/pdf` (untracked; protected).

## 2. Counts

- **Owner rule (headline)**: rows outside `specs/` with `in_count` 1.
- **Spec-inclusive union**: the owner rule plus every file under `specs/`.
- **Q7 prose measure**: owner-rule rows whose name is prose-like (scope item 3 extensions or licence names), with the
  protected and generated subsets given separately.
- **Cap**: fewer than 40 (hard maximum 39) under the owner rule.

## 3. Ordered rules (first match wins)

| Rule | Matches | Class | Disposition | Target / reason | in_count |
|---|---|---|---|---|---|
| R01 | `.claude/**`; `.specify/**` except `.specify/memory/constitution.md` | tool-config | out of count | approved tool-config exception | 0 |
| R02 | `.github/**`; `tools/*/data/**` | machine-resource | out of count | CI or tool data | 0 |
| R03 | repath.cpp `kRegistrationFixed`; a base name containing `frozen.json`, `deviation-log`, `deviations.md`, `experiments-r6.md`, `multiplicity_registry` or `claim-table-rules`; a `docs/` path named in a tracked `*frozen.json` (outside `tests/`) | registration (or test-input-registration under `tests/`) | keep untouched (protected) | registration list (repath.cpp) | 1 (0 under `tests/`) |
| R04 | `docs/lab/engineering/rounds/round6/{evidence-build.json, evidence-build-preconditions.json, freeze-env.json, qt-listing.txt}`, `docs/lab/engineering/rounds/round6/contracts/**` | frozen-record | keep untouched (protected) | MG-769 freeze record 3b30d4a9b, frozen Round 6 contracts | 1 |
| R05 | `docs/lab/paper/**` | paper | keep untouched (protected) | research-owned paper (PM steer; steer 11.10 Q9) | 1 |
| R06 | `LICENSE`, `docs/licenses/**` | legal | keep untouched (protected) | MIT and third-party notices | 1 |
| R07 | `specs/<folder>/**` | spec-record | keep untouched (protected) if the folder's ledger state is pass or the folder is `rp-*`; keep otherwise | Q6: retired only in signed waves after X06 and an amendment | excluded by the owner rule; counted in the union |
| R08 | a `docs/` path named exactly in `.autonomy/ledger.json` | record-evidence | keep untouched (protected) | recorded feature evidence or check | 1 |
| R09 | `docs/lab/round6/**`, `docs/lab/engineering/protocol/**` | pinned-run-input | keep untouched (protected) | pinned RC1 inputs until X06 closeout | 1 |
| R10 | `CLAUDE.md`, `.specify/memory/constitution.md`, `README.md`, `CONTRIBUTING.md` | governance | keep | canonical instructions and entry points | 1 |
| R11 | `docs/lab/engineering/steer.md` | steering | keep | after X06: operative rules into CLAUDE.md, history by git ref | 1 |
| R12 | `tests/**/README*`, `tests/**/SOURCE*`, `tests/**/NOTES*` | test-prose | keep | MG-1100 testing volume (test READMEs) | 1 |
| R13 | any other `tests/**` in scope | machine-resource | out of count | test input | 0 |
| R14 | `examples/**`, `scripts/**` in scope | tool-prose | keep | MG-1100 engineering guide / examples | 1 |
| R15 | a `docs/` file with a generated marker line | generated | generated | generator named in the header; counts until it stops writing to `docs/` | 1 |
| R16 | a `docs/` path with a live reader (exact, or parent folder of depth >= 3 except `docs/lab/engineering` and `docs/lab/engineering/rounds`) in src, include, tools, tests, cmake, CMakeLists.txt, CMakePresets.json, scripts, .github | machine-read | keep | retire or relocate only after reader migration (MG-1018/F02) | 1 |
| R17a | `.gitignore` under `docs/` | config | keep | keeps the private PDF cache untracked | 1 |
| R17b | a path outside `docs/lab/engineering/rounds/round8/` and `steer.md` named by the Round 8 plan files or steer.md (exact, or a cited folder of depth >= 4) | plan-cited | keep | retire only after the citing Round 8 feature or steering item is recorded | 1 |
| R17 | `docs/lab/engineering/research/register/**` (left after R16) | register-data | keep | relocation candidate outside `docs/` | 1 |
| R18 | `docs/guides/**`; other public `docs/*/**` and `docs/README.md` | public-guide / public-reference (`.md`) / public-data (other) | merge into MG-1100 first-song or composer guide / merge into MG-1100 reference / keep | public docs fold into MG-1100; data stays as machine resource | 1 |
| R19 | `docs/lab/engineering/rounds/{round2,round3,round4,round5,round7,archive}/**` | closed-round-history | retire | history by git ref | 1 |
| R20 | `docs/lab/engineering/rounds/round8/**` | active-plan | merge into MG-1100 engineering guide | then retire (master plan: prune the temporary plan once absorbed) | 1 |
| R21 | `docs/lab/engineering/rounds/round6/metric-cards/**`; other `docs/lab/engineering/rounds/**` | round6-evidence | merge into MG-1100 reference (metrics) / retire | after X06 evidence closeout | 1 |
| R22 | `docs/lab/engineering/{security,process}/**`, `release/packaging.md`; other `docs/lab/engineering/**` | engineering-guide / engineering-record | merge into MG-1100 engineering guide / retire | history by git ref | 1 |
| R23 | `docs/lab/agents/{readiness,steering}/**`; other `docs/lab/agents/**` | steering-history / navigation-duplicate | retire / merge into CLAUDE.md | single canonical instructions | 1 |
| R24 | `docs/lab/process/**` | process | merge into MG-1100 engineering guide | (no path reached this rule at version 1) | 1 |
| R25 | `docs/lab/reference/**` | reference | merge into MG-1100 reference | | 1 |
| R26 | `docs/lab/{design,prompt-kit}/**`, `docs/lab/{songwriter-guide,production-strategy,engine-cookbook}.md`; `docs/lab/README.md` | composer-guidance / navigation-duplicate | merge into MG-1100 composer guide / research guide | | 1 |
| R27 | any other `docs/lab/**` | research-history | retire | history by git ref (research to confirm) | 1 |
| R99 | anything else | unknown | unknown | makes the count incomplete | 1 |

Owner column: `PM` for `steer.md`; `engineering` for `docs/lab/engineering/**`, public `docs/`, `specs/<NNN>-mg-*`
and root/tool files; `research` for the rest of `docs/lab/**` and `specs/rp-*`; `owner` for `LICENSE`,
`docs/licenses/**`, `CLAUDE.md` and the constitution. Research rows that are not protected read
"research (proposal, research to confirm)".

## 4. Invariants every version must keep

- I1: every in-scope path has exactly one row (spec files through their folder row).
- I2: R03-R09 rows are "keep untouched (protected)" and no later wave may change them without a separate owner
  amendment naming the path.
- I3: no row is "retire" or "merge" while it has a live reader (R16) or plan citation (R17b).
- I4: R99 rows > 0 means the count is incomplete and is reported as such.
- I5: the record names the commit, the rule version and the sha256 of both TSVs.
- I6: applying any row needs X06, reader migration and the owner's approval for that path.
